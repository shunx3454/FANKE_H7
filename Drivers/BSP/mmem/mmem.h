#ifndef __MMEM_H_
#define __MMEM_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

	/**
	 * @brief 内存块节点
	 */
	typedef struct HeapRegion {
		uint8_t* RegionBaseAddress;
		size_t RegionSize;
	}HeapRegion_t;

	/**
	 * @brief 释放内存
	 * @param p 内存指针
	 */
	void mfree(void* p);

	/**
	 * @brief 分配内存
	 * @param size 内存大小
	 * @param mIndex 内存块索引，根据定义顺序指定
	 * @return 内存指针
	 */
	void* mmalloc(size_t size, size_t mIndex);

	/**
	 * @brief 分配内存，并零初始化内存
	 * @param nitems 块大小
	 * @param size 块数
	 * @param index 内存块索引，根据定义顺序指定
	 * @return 内存指针
	 */
	void* mcalloc(size_t nitems, size_t size, size_t index);

	/**
	 * @brief 定义内存区域
	 * @param pxRegions 内存区域指针
	 * @example HeapRegion_t pxRegions[3] = 
	 * {
	 * 	{heap1, 1024},
	 * 	{heap2, 512},
	 * 	{0, 0}
	 * };
	 */
	void vDefineHeapRegions(HeapRegion_t *pxRegions);


#ifdef __cplusplus
}
#endif

#endif // __MMEM_H_