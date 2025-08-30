#include "fs_test.h"
#include "board_config.h"
#include "main.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MKFS_BUFSIZE 10240
BYTE mkfs_buf[MKFS_BUFSIZE] __ATTR_SDRAM __ALIGNED(4);

void FATfs_Mount(FATFS* fs, const TCHAR* path)
{
    FRESULT   res;
    DWORD     fre_clust, tot_sect, fre_sect;
    FATFS*    pfs;
    MKFS_PARM fsfm;
    fsfm.fmt     = FM_FAT32;
    fsfm.align   = 2048;
    fsfm.au_size = 4096;
    fsfm.n_fat   = 1;
    do
    {
        /* mount file system */
        res = f_mount(fs, path, 1);
        if (res == FR_NO_FILESYSTEM)
        {
            printf("Creating file system ...\r\n");
            res = f_mkfs(path, &fsfm, mkfs_buf, MKFS_BUFSIZE);
            if (res != FR_OK)
            {
                printf("Make file system fail.\r\n");
                break;
            }
            printf("File system create success!\r\n");
        }
        else if (res)
        {
            printf("Cannot mount file system.\r\n");
            break;
        }
        /* get file system free */
        /* Get volume information and free clusters of drive 1 */
        res = f_getfree(path, &fre_clust, &pfs);
        if (res == FR_OK)
        {
            /* Get total sectors and free sectors */
            tot_sect = (pfs->n_fatent - 2) * pfs->csize;
            fre_sect = fre_clust * pfs->csize;

            /* Print the free space (assuming 512 bytes/sector) */
            printf("\r\n%10lu KiB total drive space.\r\n%10lu KiB available.\r\n", tot_sect / 2, fre_sect / 2);
        }
    } while (0);
}

void FATfs_Test(void)
{
    FRESULT     res;
    UINT        nbw, nbr;
    FIL *       fl0, *fl1, *fl2;
    const char* text     = "This is a test file\r\n";
    const char* charzhcn = "中文字符测试，今天天气真好！";
    int         errcode  = 0;

    /* mem alloc */
    fl0 = (FIL*) malloc(sizeof(FIL) * 3);
    fl1 = fl0 + 1;
    fl2 = fl1 + 1;
    do
    {
        { /* file function test */
            res = f_open(fl0, "/SD/text1.txt", FA_CREATE_ALWAYS | FA_WRITE | FA_READ);
            if (res == FR_OK)
            {
                res = f_write(fl0, text, (UINT) strlen(text), &nbw);
                if (res != FR_OK)
                {
                    errcode = 2;
                }
                f_close(fl0);
            }
            else
            {
                errcode = 1;
            }
        }
        if (errcode)
            break;
        else
            printf("Create and write test1.txt success\r\n");

        { /* chinese char test */
            res = f_open(fl2, "/SD/这是一个中文件名测试文件.txt", FA_CREATE_ALWAYS | FA_WRITE | FA_READ);
            if (res == FR_OK)
            {
                res = f_write(fl2, charzhcn, strlen(charzhcn), &nbw);
                if (res == FR_OK)
                {
                    printf("Chinese char filename write %u bytes\r\n", strlen(charzhcn));
                }
                else
                {
                    printf("Chinese char filename write fail.\r\n");
                    errcode = 3;
                }
                f_close(fl2);
            }
            else
            {
                printf("Chinese char filename create fail.\r\n");
                errcode = 4;
            }
            if (errcode)
                break;

            printf("Chinese char filename reading ...\r\n");
            res = f_open(fl2, "/SD/这是一个中文件名测试文件.txt", FA_READ);
            if (res == FR_OK)
            {
                memset(mkfs_buf, 0, MKFS_BUFSIZE);
                res = f_read(fl2, mkfs_buf, MKFS_BUFSIZE, &nbr);
                if (res == FR_OK)
                {
                    printf("Chinese char filename read %u bytes \r\n%s\r\n", nbr, mkfs_buf);
                }
                else
                {
                    printf("Chinese char filename read fail.\r\n");
                    errcode = 7;
                }
                f_close(fl2);
            }
            else
            {
                printf("Chinese char filename open fail.\r\n");
                errcode = 8;
            }
            if (errcode)
                break;
        }

        {
            /* Multi files opt */
            res = f_open(fl0, "/SD/MUSIC/MUSIC.txt", FA_READ);
            if (res == FR_OK)
            {
                res = f_open(fl1, "/SD/text1.txt", FA_OPEN_EXISTING | FA_WRITE);
                if (res == FR_OK)
                {
                    memset(mkfs_buf, 0, MKFS_BUFSIZE);
                    f_read(fl0, mkfs_buf, MKFS_BUFSIZE, &nbr);
                    printf("/SD/MUSIC/MUSIC.txt: read %d bytes\n", nbr);
                    f_lseek(fl1, f_size(fl1));
                    f_write(fl1, mkfs_buf, nbr, &nbw);
                    printf("/SD/text1.txt: append %d bytes\n", nbw);

                    f_close(fl1);
                }
                else
                {
                    printf("open text1.txt fail.\r\n");
                }
                f_close(fl0);
            }
            else
            {
                printf("open MUSIC.txt fail.\r\n");
                errcode = 9;
            }
        }

    } while (0);

    free(fl0);
    if (errcode == 0)
        printf("FATfs_Test ok.\r\n");
    else
        printf("FATfs_Test fail. errcode:%d\r\n", errcode);
}