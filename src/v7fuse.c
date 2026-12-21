/*
 * Copyright 2021 Jay Logue
 * 
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 * 
 *     http://www.apache.org/licenses/LICENSE-2.0
 * 
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/**
 * @file  FUSE filesystem implementation for Unix v7 filesystems.
 */

#include <fcntl.h>
#include <string.h>
#include <strings.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <inttypes.h>
#include <errno.h>
#include <unistd.h>
#include <ctype.h>

#include "fusecommon.h"
#include "v7fs.h"
#include "dskio.h"

struct adddir_context {
    void *buf;
    fuse_fill_dir_t filler;
};

const uint32_t retrofuse_maxuidgid = V7FS_MAX_UID_GID;

/* The v7fs variant in use, selected by the -o blocksize option. */
static const struct v7fs_ops *v7fs = &v7fs_ops512;

/* Select the v7fs variant for the block size given with -o blocksize. */
static int selectvariant(const struct retrofuse_config *cfg)
{
    switch (cfg->blocksize) {
    case 0:
    case 512:
        v7fs = &v7fs_ops512;
        return 0;
    case 1024:
        v7fs = &v7fs_ops1024;
        return 0;
    default:
        fprintf(stderr, "%s: ERROR: Unsupported block size: %" PRIu32 " (expected 512 or 1024)\n",
                retrofuse_cmdname, cfg->blocksize);
        return -1;
    }
}

/* Convert a size in 512-byte disk blocks (the unit of the fssize option)
   to filesystem blocks. */
static inline uint32_t dskblktofsblk(uint32_t dskblk)
{
    return dskblk / (v7fs->blocksize / DSK_BLKSIZE);
}

int retrofuse_parseinitfsopt(struct retrofuse_config *cfg, const char *arg)
{
    cfg->initfs = 1;
    cfg->initfsparams.isize = 0;
    cfg->initfsparams.n = 500;
    cfg->initfsparams.m = 3;

    int matchend = -1;
    int scanres = sscanf(arg, " initfs %n= %" SCNu32 " %n: %" SCNu16 " : %" SCNu16 " %n",
                         &matchend, &cfg->initfsparams.isize, &matchend, 
                         &cfg->initfsparams.n, &cfg->initfsparams.m, &matchend);
    /* match -oinitfs */
    if (scanres == EOF && arg[matchend] == 0)
        return 0;
    /* match -oinitfs=<isize> */
    if (scanres == 1 && arg[matchend] == 0)
        return 0;
    /* match -oinitfs=<isize>:<n>:<m> */
    if (scanres == 3 && arg[matchend] == 0) {
        if (cfg->initfsparams.n < 1 || cfg->initfsparams.n > V7FS_MAXFN) {
            fprintf(stderr, "%s: ERROR: invalid initfs option: free list parameter n must be between 1 and %d\n", 
                    retrofuse_cmdname, V7FS_MAXFN);
            return -1;
        }
        if (cfg->initfsparams.m < 1 || cfg->initfsparams.m > cfg->initfsparams.n) {
            fprintf(stderr, "%s: ERROR: invalid initfs option: free list parameter m must be between 1 and the value given for n (%" PRIu16 ")\n", 
                    retrofuse_cmdname, cfg->initfsparams.n);
            return -1;
        }
        return 0;
    }
    fprintf(stderr, "%s: ERROR: invalid initfs option: -o %s\nExpected -o initfs=<isize>[:<n>:<m>]\n", retrofuse_cmdname, arg);
    return -1;
}

int retrofuse_checkinitfsconfig(const struct retrofuse_config * cfg)
{
    if (selectvariant(cfg) != 0)
        return -1;

    /* if given, verify that the fssize argument is within range. */
    uint32_t fssize = dskblktofsblk(cfg->fssize);
    if (cfg->fssize != 0) {
        if (fssize < V7FS_MIN_FS_SIZE) {
            fprintf(stderr, "%s: ERROR: Filesystem size is too small (must be >= %d %" PRIu32 "-byte blocks).\n",
                    retrofuse_cmdname, V7FS_MIN_FS_SIZE, v7fs->blocksize);
            return -1;
        }
        if (fssize > V7FS_MAX_FS_SIZE) {
            fprintf(stderr, "%s: ERROR: Filesystem size is too big (must be <= %d %" PRIu32 "-byte blocks).\n",
                    retrofuse_cmdname, V7FS_MAX_FS_SIZE, v7fs->blocksize);
            return -1;
        }
    }

    /* if given, verify that the inode table size argument is within range. */
    if (cfg->initfsparams.isize != 0) {
        if (cfg->initfsparams.isize < V7FS_MIN_ITABLE_SIZE) {
            fprintf(stderr, "%s: ERROR: Specified inode table size is too small (must be >= %d blocks).\n", 
                    retrofuse_cmdname, V7FS_MIN_ITABLE_SIZE);
            return -1;
        }
        if (cfg->initfsparams.isize > v7fs->maxitablesize) {
            fprintf(stderr, "%s: ERROR: Specified inode table size is too big (must be <= %" PRIu32 " blocks).\n",
                    retrofuse_cmdname, v7fs->maxitablesize);
            return -1;
        }
        if (cfg->fssize != 0 && cfg->initfsparams.isize > (fssize - 4)) {
            fprintf(stderr, "%s: ERROR: Specified inode table size too big (must be <= filesystem size - 4 blocks).\n",
                    retrofuse_cmdname);
            return -1;
        }
    }

    return 0;
}

int retrofuse_initfs(const struct retrofuse_config * cfg)
{
    int res;

    if (selectvariant(cfg) != 0)
        return -1;

    /* initialize the new filesystem with the specified parameters. */
    struct v7fs_flparams flparams = { .n = cfg->initfsparams.n, .m = cfg->initfsparams.m };
    res = v7fs->op_mkfs(dskblktofsblk(cfg->fssize), cfg->initfsparams.isize, &flparams);
    if (res != 0) {
        fprintf(stderr, "%s: ERROR: Failed to initialize filesystem: %s\n", retrofuse_cmdname, strerror(-res));
        return -1;
    }

    return 0;
}

/* id maps are added to both variants because they may be given before
   the -o blocksize option. */
int retrofuse_adduidmap(uid_t hostid, uint32_t fsid)
{
    int res = v7fs_ops512.op_adduidmap(hostid, fsid);
    return (res != 0) ? res : v7fs_ops1024.op_adduidmap(hostid, fsid);
}

int retrofuse_addgidmap(gid_t hostid, uint32_t fsid)
{
    int res = v7fs_ops512.op_addgidmap(hostid, fsid);
    return (res != 0) ? res : v7fs_ops1024.op_addgidmap(hostid, fsid);
}

int retrofuse_mount(const struct retrofuse_config * cfg)
{
    int res;

    if (selectvariant(cfg) != 0)
        return -1;

    /* 'mount' the v7 filesystem */
    res = v7fs->op_init(cfg->readonly);
    if (res != 0) {
        fprintf(stderr, "%s: ERROR: Failed to mount %s filesystem: %s\n", retrofuse_cmdname, v7fs->name, strerror(-res));
        return -1;
    }

    return 0;
}

void retrofuse_showhelp()
{
    printf(
        "usage: %s [options] <device-or-image-file> <mount-point>\n"
        "\n"
        "OPTIONS\n"
        "  -o ro\n"
        "        Mount the filesystem in read-only mode.\n"
        "\n"
        "  -o rw\n"
        "        Mount the filesystem in read-write mode.  This is the default.\n"
        "\n"
        "  -o allow_root\n"
        "        Allow the root user to access the filesystem, in addition to the\n"
        "        mounting user.  Mutually exclusive with the allow_other option.\n"
        "\n"
        "  -o allow_other\n"
        "        Allow any user to access the filesystem, including root and the\n"
        "        mounting user.  Mutually exclusive with the allow_root option.\n"
        "\n"
        "  -o mapuid=<host-uid>:<fs-uid>\n"
        "  -o mapgid=<host-gid>:<fs-gid>\n"
        "        Map a particular user or group id on the host system to different\n"
        "        id on the mounted filesystem. The id mapping applies both ways.\n"
        "        Specifically, the uid/gid on the host is mapped to the corresponding\n"
        "        id for the purpose of access control checking, and when the id is\n"
        "        stored in an inode. Conversely, the filesystem id is mapped to the\n"
        "        host system id whenever a file is stat()ed or a directory is read.\n"
        "        Multiple map options may be given, up to a limit of 100.\n"
        "\n"
        "  -o blocksize=<bytes>\n"
        "        Block size of the filesystem: 512 (standard v7, the default) or\n"
        "        1024.  A block size of 1024 selects the MUTOS 1700 filesystem layout\n"
        "        (100 free block entries in the superblock and free list blocks,\n"
        "        16 inodes per block, s_clean flag).  A filesystem with block size\n"
        "        1024 that was not cleanly unmounted can only be mounted with -o ro.\n"
        "\n"
        "  -o fssize=<blocks>\n"
        "        The size of the filesystem, in 512-byte blocks (also when the\n"
        "        block size is 1024). This is used to\n"
        "        constrain I/O on the underlying device/image file.  Defaults to the\n"
        "        size given in the filesystem superblock.\n"
        "\n"
        "  -o fsoffset=<blocks>\n"
        "        Offset into the device/image at which the filesystem starts, in\n"
        "        512-byte blocks.  Defaults to 0.\n"
        "\n"
        "  -o initfs\n"
        "  -o initfs=<isize>\n"
        "  -o initfs=<isize>:<n>:<m>\n"
        "        Create an empty filesystem on the underlying device/image file before\n"
        "        mounting.  When using the initfs option on an image file the size of\n"
        "        the filesystem must be specified via the -ofssize option.\n"
        "\n"
        "        isize gives the size of the filesystem's inode table in filesystem\n"
        "        blocks (8 inodes per 512-byte block, 16 per 1024-byte block).  If not specified, or if 0 is given,\n"
        "        an appropriate inode table size is computed automatically from the size\n"
        "        of the filesystem, using the logic found in the original v7 mkfs command.\n"
        "\n"
        "        n and m are the interleave parameters for the initial free block list.\n"
        "        Specifying n=1,m=1 produces no interleave. The default is n=500,m=3,\n"
        "        which is the same as used in the original v7 mkfs command.\n"
        "\n"
        "  -o overwrite\n"
        "        When used with the initfs option, instructs the filesystem handler\n"
        "        to overwrite any existing filesystem image file. Without this option,\n"
        "        the `initfs` option will fail with an error if an image file exists.\n"
        "\n"
        "  -o <mount-options>\n"
        "        Comma-separated list of standard mount options. See man 8 mount\n"
        "        for further details.\n"
        "\n"
        "  -o <fuse-options>\n"
        "        Comma-separated list of FUSE mount options. see man 8 mount.fuse\n"
        "        for further details.\n"
        "\n"
        "  -f\n"
        "  --foreground\n"
        "        Run in foreground (useful for debugging).\n"
        "\n"
        "  -d\n"
        "  --debug\n"
        "        Enable debug output to stderr (implies -f)\n"
        "\n"
        "  -V\n"
        "  --version\n"
        "        Print version information\n"
        "\n"
        "  -h\n"
        "  --help\n"
        "        Print this help message.\n",
        retrofuse_cmdname);
}

/* The fssize and fsoffset options are always given in 512-byte blocks,
   whatever the filesystem block size. */
off_t retrofuse_fsblktodskblk(off_t fsblk)
{
    return fsblk;
}

off_t retrofuse_dskblktofsblk(off_t dskblk)
{
    return dskblk;
}

static inline void setfscontext()
{
    struct fuse_context *context = fuse_get_context();

    /* Set the real and effective uid/gid for v7 filesystem operations
       to the values from the FUSE client process.  */
    v7fs->op_setreuid(context->uid, context->uid);
    v7fs->op_setregid(context->gid, context->gid);
}

static void * retrofuse_init(struct fuse_conn_info * conn)
{
    /* Update FUSE configuration based on capabilities of filesystem. */
    conn->want = (conn->capable & (FUSE_CAP_ATOMIC_O_TRUNC|FUSE_CAP_EXPORT_SUPPORT|FUSE_CAP_BIG_WRITES));
    conn->async_read = 0;

    return NULL;
}

static void retrofuse_destroy(void * userdata)
{
    v7fs->op_shutdown();
    dsk_close();
}

static int retrofuse_getattr(const char *pathname, struct stat *statbuf)
{
    setfscontext();
    return v7fs->op_stat(pathname, statbuf);
}

static int retrofuse_access(const char *pathname, int mode)
{
    setfscontext();
    return v7fs->op_access(pathname, mode);
}

static int retrofuse_filldir(const char *entryname, const struct stat *statbuf, void *_context)
{
    struct adddir_context * context = (struct adddir_context *)_context;
    context->filler(context->buf, entryname, statbuf, 0);
    return 0;
}

static int retrofuse_readdir(const char *pathname, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi)
{
    struct adddir_context context = {
        .buf = buf,
        .filler = filler
    };
    setfscontext();
    return v7fs->op_enumdir(pathname, retrofuse_filldir, &context);
}

static int retrofuse_open(const char *pathname, struct fuse_file_info *fi)
{
    setfscontext();
    int res = v7fs->op_open(pathname, fi->flags, 0);
    if (res < 0)
        return res;
    fi->fh = (uint64_t)res;
    return 0;
}

static int retrofuse_read(const char *pathname, char *buf, size_t size, off_t offset, struct fuse_file_info *fi)
{
    setfscontext();
    return v7fs->op_pread((int)fi->fh, buf, size, offset);
}

static int retrofuse_write(const char *pathname, const char *buf, size_t size, off_t offset, struct fuse_file_info *fi)
{
    setfscontext();
    return v7fs->op_pwrite((int)fi->fh, buf, size, offset);
}

static int retrofuse_truncate(const char *pathname, off_t length)
{
    setfscontext();
    return v7fs->op_truncate(pathname, length);
}

static int retrofuse_flush(const char *pathname, struct fuse_file_info *fi)
{
    setfscontext();
    v7fs->op_sync();
    return 0;
}

static int retrofuse_fsync(const char *pathname, int datasync, struct fuse_file_info *fi)
{
    setfscontext();
    v7fs->op_sync();
    return 0;
}

static int retrofuse_release(const char *pathname, struct fuse_file_info *fi)
{
    setfscontext();
    return v7fs->op_close((int)fi->fh);
}

static int retrofuse_mknod(const char *pathname, mode_t mode, dev_t dev)
{
    setfscontext();
    return v7fs->op_mknod(pathname, mode, dev);
}

static int retrofuse_mkdir(const char *pathname, mode_t mode)
{
    setfscontext();
    return v7fs->op_mkdir(pathname, mode);
}

static int retrofuse_rmdir(const char *pathname)
{
    setfscontext();
    return v7fs->op_rmdir(pathname);
}

static int retrofuse_link(const char *oldpath, const char *newpath)
{
    setfscontext();
    return v7fs->op_link(oldpath, newpath);
}

static int retrofuse_unlink(const char *pathname)
{
    setfscontext();
    return v7fs->op_unlink(pathname);
}

static int retrofuse_rename(const char *oldpath, const char *newpath)
{
    setfscontext();
    return v7fs->op_rename(oldpath, newpath);
}

static int retrofuse_chmod(const char *pathname, mode_t mode)
{
    setfscontext();
    return v7fs->op_chmod(pathname, mode);
}

static int retrofuse_chown(const char *pathname, uid_t uid, gid_t gid)
{
    setfscontext();
    return v7fs->op_chown(pathname, uid, gid);
}

static int retrofuse_utimens(const char *pathname, const struct timespec tv[2])
{
    setfscontext();
    return v7fs->op_utimens(pathname, tv);
}

static int retrofuse_statfs(const char *pathname, struct statvfs *statvfsbuf)
{
    setfscontext();
    return v7fs->op_statfs(pathname, statvfsbuf);
}

const struct fuse_operations retrofuse_ops = 
{
    .init       = retrofuse_init,
    .destroy    = retrofuse_destroy,
    .getattr    = retrofuse_getattr,
    .access     = retrofuse_access,
    .readdir    = retrofuse_readdir,
    .open       = retrofuse_open,
    .read       = retrofuse_read,
    .write      = retrofuse_write,
    .truncate   = retrofuse_truncate,
    .flush      = retrofuse_flush,
    .fsync      = retrofuse_fsync,
    .release    = retrofuse_release,
    .mknod      = retrofuse_mknod,
    .mkdir      = retrofuse_mkdir,
    .rmdir      = retrofuse_rmdir,
    .link       = retrofuse_link,
    .unlink     = retrofuse_unlink,
    .rename     = retrofuse_rename,
    .chmod      = retrofuse_chmod,
    .chown      = retrofuse_chown,
    .utimens    = retrofuse_utimens,
    .statfs     = retrofuse_statfs,

    .flag_utime_omit_ok = 1
};
