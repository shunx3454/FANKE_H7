#ifndef __FS_TEST_H_
#define __FS_TEST_H_

#include "ff.h"

#ifdef __cplusplus
extern "C" {
#endif

void FATfs_Mount(FATFS *fs, const TCHAR *path);
void FATfs_Test(void);

#ifdef __cplusplus
}
#endif

#endif