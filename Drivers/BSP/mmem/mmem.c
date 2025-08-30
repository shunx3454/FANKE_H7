#include "mmem.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// configuration
#define configHEAP_REGIONS_MAX (16U)
#define configBYTE_ALIGNMENT (8U)
#define configASSERT(x)                                                                                                \
    if (!(x))                                                                                                          \
    {                                                                                                                  \
        printf("configASSER Error:\r\n\t%s:%d\r\n", __FILE__, __LINE__);                                               \
    }

typedef struct A_BLOCK_LINK
{
    struct A_BLOCK_LINK* pxNextFreeBlock;
    uint32_t             ThisBlockSize;
} BlockLink_t;

#define heapBYTE_ALIGNMENT_MASK (configBYTE_ALIGNMENT - 1)
#define heapBLOCK_STRUCT_SIZE ((sizeof(BlockLink_t) + heapBYTE_ALIGNMENT_MASK) & (~(heapBYTE_ALIGNMENT_MASK)))
#define heapMIN_BLOCK_SIZE (heapBLOCK_STRUCT_SIZE << 2)
#define heapMAX_BLOCK_SIZE_BIT (1U << (sizeof(size_t) * 8U - 1))

static HeapRegion_t pxHeapRegions[configHEAP_REGIONS_MAX];
static BlockLink_t  xStart, xEnd;
static uint32_t     HeapRegionsNumber = 0;

static void vInsertFreeBlock(BlockLink_t* pxBlock);

// 内存块之间不能连续
// 内存空间定义不要重叠
// 且最后一个Region的RegionSize必须为0
void vDefineHeapRegions(HeapRegion_t* pxRegions)
{
    HeapRegion_t* pxRegion;
    BlockLink_t*  pxNewFreeBlock;
    size_t        RegionTotalSize;
    size_t        RegionStartAddress;

    // 该函数只能调用一次
    if (HeapRegionsNumber > 0)
    {
        configASSERT(HeapRegionsNumber == 0);
        return;
    }

    pxRegion           = pxRegions;
    RegionTotalSize    = pxRegion->RegionSize;
    RegionStartAddress = (size_t) pxRegion->RegionBaseAddress;

    // RegionSize = 0 作为结束标志 && 最多区域限制
    while (RegionTotalSize != 0 && HeapRegionsNumber < configHEAP_REGIONS_MAX)
    {
        // 起始地址对齐
        if ((RegionStartAddress & heapBYTE_ALIGNMENT_MASK) != 0)
        {
            // 向高地址对齐
            RegionStartAddress += heapBYTE_ALIGNMENT_MASK;
            RegionStartAddress &= ~heapBYTE_ALIGNMENT_MASK;
            RegionTotalSize -= (RegionStartAddress - (size_t) pxRegion->RegionBaseAddress);
        }
        // 末尾地址对齐，向下对齐
        RegionTotalSize &= ~heapBYTE_ALIGNMENT_MASK;

        // 内存块大小限制
        if (RegionTotalSize > heapMIN_BLOCK_SIZE && (RegionTotalSize & heapMAX_BLOCK_SIZE_BIT) == 0)
        {
            // 初始化内存块链表
            if (HeapRegionsNumber == 0)
            {
                // 初始化End 节点
                xEnd.pxNextFreeBlock = NULL;
                xEnd.ThisBlockSize   = 0;

                // 初始化Start节点
                xStart.pxNextFreeBlock = &xEnd;
                xStart.ThisBlockSize   = 0;
            }

            // 初始化 新的内存块
            pxNewFreeBlock                  = (BlockLink_t*) RegionStartAddress;
            pxNewFreeBlock->pxNextFreeBlock = NULL;
            pxNewFreeBlock->ThisBlockSize   = RegionTotalSize;

            // 已经形成了空闲链表，直接加入
            vInsertFreeBlock(pxNewFreeBlock);

            // 记录该内存块地址和大小
            pxHeapRegions[HeapRegionsNumber].RegionBaseAddress = (uint8_t*) RegionStartAddress;
            pxHeapRegions[HeapRegionsNumber].RegionSize        = RegionTotalSize;
            HeapRegionsNumber++;
        }
        else
        {
            // 内存块太小
            configASSERT(RegionTotalSize > heapMIN_BLOCK_SIZE);
            // 内存块太大
            configASSERT((RegionTotalSize & heapMAX_BLOCK_SIZE_BIT) == 0);
        }

        pxRegion++;
        RegionTotalSize    = pxRegion->RegionSize;
        RegionStartAddress = (size_t) pxRegion->RegionBaseAddress;
    }
}

static void vInsertFreeBlock(BlockLink_t* pxToInsertBlock)
{
    BlockLink_t* pxPreBlock = &xStart;

    // 找到插入位置
    while (pxPreBlock->pxNextFreeBlock != &xEnd && pxPreBlock->pxNextFreeBlock < pxToInsertBlock)
    {
        pxPreBlock = pxPreBlock->pxNextFreeBlock;
    }

    // 找不到 pxPreBlock->pxNextFreeBlock = xEnd;
    // 找到
    // 都是在 pxPreBlock 后面插入

    // 重复插入相同块
    configASSERT(pxPreBlock->pxNextFreeBlock != pxToInsertBlock);

    // 下一块是否能合并
    if (pxPreBlock->pxNextFreeBlock != &xEnd &&
        (size_t) pxToInsertBlock + pxToInsertBlock->ThisBlockSize == (size_t) pxPreBlock->pxNextFreeBlock)
    {
        // 上一块是否能合并
        if (pxPreBlock != &xStart && (size_t) pxPreBlock + pxPreBlock->ThisBlockSize == (size_t) pxToInsertBlock)
        {
            pxPreBlock->ThisBlockSize += pxToInsertBlock->ThisBlockSize + pxPreBlock->pxNextFreeBlock->ThisBlockSize;
            pxPreBlock->pxNextFreeBlock = pxPreBlock->pxNextFreeBlock->pxNextFreeBlock;
        }
        else
        {
            pxToInsertBlock->pxNextFreeBlock = pxPreBlock->pxNextFreeBlock->pxNextFreeBlock;
            pxToInsertBlock->ThisBlockSize += pxPreBlock->pxNextFreeBlock->ThisBlockSize;
            pxPreBlock->pxNextFreeBlock = pxToInsertBlock;
        }
    }
    else // 下一块不能合并
    {
        // 上一块是否能合并
        if (pxPreBlock != &xStart && (size_t) pxPreBlock + pxPreBlock->ThisBlockSize == (size_t) pxToInsertBlock)
        {
            pxPreBlock->ThisBlockSize += pxToInsertBlock->ThisBlockSize;
        }
        else
        {
            pxToInsertBlock->pxNextFreeBlock = pxPreBlock->pxNextFreeBlock;
            pxPreBlock->pxNextFreeBlock      = pxToInsertBlock;
        }
    }
}

void mfree(void* p)
{
    BlockLink_t* pxBlock = NULL;
    if (p != NULL)
    {
        pxBlock = (BlockLink_t*) ((uint8_t*) p - heapBLOCK_STRUCT_SIZE);

        // 重复释放
        if ((pxBlock->ThisBlockSize & heapMAX_BLOCK_SIZE_BIT) == 0)
        {
            configASSERT(0);
            return;
        }

        // 取消标记
        pxBlock->ThisBlockSize &= ~heapMAX_BLOCK_SIZE_BIT;
        // 释放到空闲链表
        vInsertFreeBlock(pxBlock);
    }
}

void* mmalloc(size_t size, size_t mIndex)
{
    BlockLink_t *pxBlock, *pxNewAllocBlock, *pxPreviousBlock;
    size_t       RegionBaseAddress, RegionBoundAddress;
    void*        pvReturn = NULL;

    // 必须在初始化后使用
    if (xStart.pxNextFreeBlock == NULL)
    {
        configASSERT(0);
        return NULL;
    }
    // 索引合法检查
    if (mIndex >= HeapRegionsNumber)
    {
        configASSERT(0);
        return NULL;
    }

    if (size == 0)
    {
        return NULL;
    }

    // 没有空闲块
    if (xStart.pxNextFreeBlock == &xEnd)
    {
        return NULL;
    }

    // 向上对齐
    if ((size & (heapBYTE_ALIGNMENT_MASK)) != 0)
    {
        size += heapBYTE_ALIGNMENT_MASK;
        size &= ~heapBYTE_ALIGNMENT_MASK;
    }

    // 把结构体占用加上
    size += heapBLOCK_STRUCT_SIZE;

    if ((size & heapMAX_BLOCK_SIZE_BIT) != 0)
    {
        return NULL;
    }

    pxPreviousBlock    = &xStart;
    pxBlock            = pxPreviousBlock->pxNextFreeBlock;
    RegionBaseAddress  = (size_t) pxHeapRegions[mIndex].RegionBaseAddress;
    RegionBoundAddress = RegionBaseAddress + pxHeapRegions[mIndex].RegionSize;

    while (1)
    {
        // 非正常退出
        if (pxBlock == &xEnd || (size_t) pxBlock >= RegionBoundAddress)
        {
            return NULL;
        }
        else if ((size_t) pxBlock >= RegionBaseAddress && pxBlock->ThisBlockSize >= size &&
                 ((size_t) pxBlock + pxBlock->ThisBlockSize) <= RegionBoundAddress)
        {
            // 如果太大有必要分块
            if (pxBlock->ThisBlockSize - size > heapMIN_BLOCK_SIZE)
            {
                // 分配的块
                pxNewAllocBlock                = (BlockLink_t*) ((uint8_t*) pxBlock + pxBlock->ThisBlockSize - size);
                pxNewAllocBlock->ThisBlockSize = size;
                pxNewAllocBlock->ThisBlockSize |= heapMAX_BLOCK_SIZE_BIT;
                pxNewAllocBlock->pxNextFreeBlock = NULL;

                // 修改原来的块大小
                pxBlock->ThisBlockSize -= size;

                pvReturn = (void*) ((uint8_t*) pxNewAllocBlock + heapBLOCK_STRUCT_SIZE);
            }
            else
            {
                // 整块分配
                pxPreviousBlock->pxNextFreeBlock = pxBlock->pxNextFreeBlock;
                pxBlock->pxNextFreeBlock         = NULL;
                pxBlock->ThisBlockSize |= heapMAX_BLOCK_SIZE_BIT;

                pvReturn = (void*) ((uint8_t*) pxBlock + heapBLOCK_STRUCT_SIZE);
            }
            return pvReturn;
        }
        else
        {
            pxPreviousBlock = pxBlock;
            pxBlock         = pxBlock->pxNextFreeBlock;
        }
    }
}

void* mcalloc(size_t nitems, size_t size, size_t mIndex)
{
    void* pv = NULL;
    pv       = mmalloc(nitems * size, mIndex);
    if (pv != NULL)
    {
        memset(pv, 0, nitems * size);
    }
    return pv;
}