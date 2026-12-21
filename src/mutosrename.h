/*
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
 * @file  Symbol renames for the 1024-byte block (MUTOS 1700) copy of the v7 code.
 *
 * The v7 kernel code, v7adapt.c and v7fs.c are compiled twice and linked into
 * the same v7fs program: once as is (512-byte blocks) and once with
 * -DMUTOS1700 -include mutosrename.h (1024-byte blocks).  This header gives
 * every global symbol of the second copy a mutos_ prefix so the two copies
 * do not clash.  The two copies are selected at runtime via the
 * v7fs_ops512 / v7fs_ops1024 tables (see v7fs.h).
 *
 * If a new global symbol is added to the v7 code, the link fails with a
 * duplicate symbol; add it here.  The list was generated with:
 *     nm -g --defined-only <MUTOS1700 objects> | awk 'NF==3{print $3}' | sort -u
 */

#ifndef __MUTOSRENAME_H__
#define __MUTOSRENAME_H__

#define v7_access mutos_v7_access
#define v7_alloc mutos_v7_alloc
#define v7_badblock mutos_v7_badblock
#define v7_bawrite mutos_v7_bawrite
#define v7_bcopy mutos_v7_bcopy
#define v7_bdevsw mutos_v7_bdevsw
#define v7_bdwrite mutos_v7_bdwrite
#define v7_bflush mutos_v7_bflush
#define v7_bfreelist mutos_v7_bfreelist
#define v7_binit mutos_v7_binit
#define v7_bmap mutos_v7_bmap
#define v7_bread mutos_v7_bread
#define v7_breada mutos_v7_breada
#define v7_brelse mutos_v7_brelse
#define v7_buf mutos_v7_buf
#define v7_buffers mutos_v7_buffers
#define v7_bwrite mutos_v7_bwrite
#define v7_cdevsw mutos_v7_cdevsw
#define v7_chmod mutos_v7_chmod
#define v7_close mutos_v7_close
#define v7_closef mutos_v7_closef
#define v7_clrbuf mutos_v7_clrbuf
#define v7_copyout mutos_v7_copyout
#define v7_falloc mutos_v7_falloc
#define v7_file mutos_v7_file
#define v7_free mutos_v7_free
#define v7_getblk mutos_v7_getblk
#define v7_geteblk mutos_v7_geteblk
#define v7_geterror mutos_v7_geterror
#define v7_getf mutos_v7_getf
#define v7_getfs mutos_v7_getfs
#define v7_ialloc mutos_v7_ialloc
#define v7_iexpand mutos_v7_iexpand
#define v7_ifree mutos_v7_ifree
#define v7_iget mutos_v7_iget
#define v7_iinit mutos_v7_iinit
#define v7_incore mutos_v7_incore
#define v7_inode mutos_v7_inode
#define v7_iodone mutos_v7_iodone
#define v7_iomove mutos_v7_iomove
#define v7_iowait mutos_v7_iowait
#define v7_iput mutos_v7_iput
#define v7_itrunc mutos_v7_itrunc
#define v7_iupdat mutos_v7_iupdat
#define v7_link mutos_v7_link
#define v7_maknode mutos_v7_maknode
#define v7_mapfree mutos_v7_mapfree
#define v7_max mutos_v7_max
#define v7_min mutos_v7_min
#define v7_mknod mutos_v7_mknod
#define v7_mount mutos_v7_mount
#define v7_mpxip mutos_v7_mpxip
#define v7_namei mutos_v7_namei
#define v7_nblkdev mutos_v7_nblkdev
#define v7_nchrdev mutos_v7_nchrdev
#define v7_notavail mutos_v7_notavail
#define v7_open1 mutos_v7_open1
#define v7_openi mutos_v7_openi
#define v7_owner mutos_v7_owner
#define v7_panic mutos_v7_panic
#define v7_plock mutos_v7_plock
#define v7_prdev mutos_v7_prdev
#define v7_prele mutos_v7_prele
#define v7_printf mutos_v7_printf
#define v7_rablock mutos_v7_rablock
#define v7_rdwr mutos_v7_rdwr
#define v7_readi mutos_v7_readi
#define v7_readp mutos_v7_readp
#define v7_refreshclock mutos_v7_refreshclock
#define v7_rootdev mutos_v7_rootdev
#define v7_rootdir mutos_v7_rootdir
#define v7_schar mutos_v7_schar
#define v7_sleep mutos_v7_sleep
#define v7_spl0 mutos_v7_spl0
#define v7_spl6 mutos_v7_spl6
#define v7_splx mutos_v7_splx
#define v7_stat1 mutos_v7_stat1
#define v7_suser mutos_v7_suser
#define v7_suword mutos_v7_suword
#define v7_time mutos_v7_time
#define v7_tloop mutos_v7_tloop
#define v7_u mutos_v7_u
#define v7_uchar mutos_v7_uchar
#define v7_ufalloc mutos_v7_ufalloc
#define v7_unlink mutos_v7_unlink
#define v7_update mutos_v7_update
#define v7_updlock mutos_v7_updlock
#define v7_wakeup mutos_v7_wakeup
#define v7_wdir mutos_v7_wdir
#define v7_writei mutos_v7_writei
#define v7_writep mutos_v7_writep
#define v7_xrele mutos_v7_xrele
#define v7_zerocore mutos_v7_zerocore
#define v7fs_access mutos_v7fs_access
#define v7fs_addgidmap mutos_v7fs_addgidmap
#define v7fs_adduidmap mutos_v7fs_adduidmap
#define v7fs_chmod mutos_v7fs_chmod
#define v7fs_chown mutos_v7fs_chown
#define v7fs_close mutos_v7fs_close
#define v7fs_enumdir mutos_v7fs_enumdir
#define v7fs_init mutos_v7fs_init
#define v7fs_link mutos_v7fs_link
#define v7fs_mkdir mutos_v7fs_mkdir
#define v7fs_mkfs mutos_v7fs_mkfs
#define v7fs_mknod mutos_v7fs_mknod
#define v7fs_open mutos_v7fs_open
#define v7fs_pread mutos_v7fs_pread
#define v7fs_pwrite mutos_v7fs_pwrite
#define v7fs_read mutos_v7fs_read
#define v7fs_rename mutos_v7fs_rename
#define v7fs_rmdir mutos_v7fs_rmdir
#define v7fs_seek mutos_v7fs_seek
#define v7fs_setregid mutos_v7fs_setregid
#define v7fs_setreuid mutos_v7fs_setreuid
#define v7fs_shutdown mutos_v7fs_shutdown
#define v7fs_stat mutos_v7fs_stat
#define v7fs_statfs mutos_v7fs_statfs
#define v7fs_sync mutos_v7fs_sync
#define v7fs_truncate mutos_v7fs_truncate
#define v7fs_unlink mutos_v7fs_unlink
#define v7fs_utimens mutos_v7fs_utimens
#define v7fs_write mutos_v7fs_write

#endif /* __MUTOSRENAME_H__ */
