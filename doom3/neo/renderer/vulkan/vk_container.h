#ifndef _VULKAN_VKCONTAINER_H
#define _VULKAN_VKCONTAINER_H

#if 1
#define VKMALLOC(size, tag) malloc(size)
#define VKMALLOCT(size, tag) malloc(size)
#define VKFREE(ptr) free(ptr)
#else
#define _VULKAN_MEM_H
#define _VK_MEM_DEF
#include "vk_mem.inc.h"
#endif

#define VKMEM_ALIGN( x, a ) ( ( ( x ) + ((a)-1) ) & ~((a)-1) )

#define VKCMP_EQUALS(a, b) ((a) == (b))

#define VKUNUSED(x) (void)(x)

#define VKZERO(x) memset(&(x), 0, sizeof(x)) // non-pointer
#define VKPTRZERO(x) memset(x, 0, sizeof(*(x))) // pointer
#define VKARRZERO(x) memset(x, 0, sizeof(x)) // array
#define VKPTRNZERO(x, n) memset((x), 0, sizeof(*(x)) * (n))
#define VKSWAP(T, a, b) \
    { \
        T _vkc_tmp = a; \
        a = b; \
        b = _vkc_tmp; \
    }
#define VKPTRSWAP(T, a, b) \
    { \
        T *_vkc_tmp = a; \
        a = b; \
        b = _vkc_tmp; \
    }

#define VKBLOCK_NUM(initSizeVal, sizeVal, granularityVal) (sizeVal > 0 ? ( sizeVal > initSizeVal ? (1 + ((sizeVal - initSizeVal) / granularityVal) + ((sizeVal - initSizeVal) % granularityVal) > 0 ? 1 : 0) : 1 ) : 0)

#define VKFREE2(T, data) \
	if(data) { \
		VKFREE(data); \
		data = NULL; \
	} \

// array
#define VKARRAY(T) struct { \
	T *list; \
	int size; \
	int num; \
}

#define VKARRAY_ALLOC2(T, data, num) \
	data = (T *)VKMALLOC(sizeof(*(data)) * num, "ARRAY_ALLOC_" #T);

#define VKARRAY_ALLOC(T, arr) VKARRAY_ALLOC2(T, (arr).list, (arr).size)

#define VKARRAY_INIT(T, arr, sizeVal) \
	(arr).list = NULL; \
	(arr).num = 0; \
	(arr).size = sizeVal; \

#define VKARRAY_FREE2(T, data, num) \
	if(data) { \
		VKFREE(data); \
		data = NULL; \
	} \
	num = 0;

#define VKARRAY_FREE(T, arr) VKARRAY_FREE2(T, (arr).list, (arr).num)


// array(element is heap pointer)
#define VKPTRARRAY_FREE2(T, data, num) \
	if(data) { \
		for(int i = 0; i < num; i++) { \
			VKFREE(data[i]); \
		} \
		VKFREE(data); \
		data = (T **)0; \
	} \
	num = 0;


// list(element is built-in type)
#define VKLIST(T) struct { \
	T *list; \
	int size; \
	int num; \
	int granularity; \
}

#define VKLIST_INIT(T, lst, sizeVal, granularityVal) \
	(lst).list = NULL; \
	(lst).num = 0; \
	(lst).size = sizeVal; \
	(lst).granularity = granularityVal;

#define VKLIST_RESIZE2(T, data, size, num, granularity) \
	if(data) { \
		if(num == size) { \
			T *_vkc_oldData = data; \
			size += granularity; \
			data = (T *)VKMALLOC(sizeof(*data) * size, "LIST_RESIZE_" #T); \
			memcpy(data, _vkc_oldData, sizeof(*data) * num); \
			VKFREE(_vkc_oldData); \
		} \
	} else { \
		data = (T *)VKMALLOC(sizeof(*data) * size, "LIST_ALLOC_" #T); \
		num = 0; \
	}

#define VKLIST_RESIZE(T, lst) VKLIST_RESIZE2(T, (lst).list, (lst).size, (lst).num, (lst).granularity)

#define VKLIST_FREE2(T, data, size, num) \
	if(data) { \
		VKFREE(data); \
		data = NULL; \
	} \
	num = size = 0;

#define VKLIST_FREE(T, lst) VKLIST_FREE2(T, (lst).list, (lst).size, (lst).num)

#define VKLIST_ALLOC2(T, data, size, num, granularity) \
	VKLIST_RESIZE2(T, data, size, num, granularity) \
	int _vkc_index = num++; \
	T *_vkc_value = &data[_vkc_index]; \
	memset(_vkc_value, 0, sizeof(*_vkc_value));

#define VKLIST_ALLOC(T, lst) VKLIST_ALLOC2(T, (lst).list, (lst).size, (lst).num, (lst).granularity)

#define VKLIST_HANDLE_IS_VALID2(T, num, index) ((index) >= 0 && (index) < (num))
#define VKLIST_HANDLE_IS_VALID(T, lst, index) VKLIST_HANDLE_IS_VALID2(T, (lst).num, index)

#define VKLIST_FREESLOT2(T, data, num, index) \
	if(data) { \
		if(VKLIST_HANDLE_IS_VALID2(T, num, index)) { \
			for(int i = index; i < num - 1; i++) { \
				data[i] = data[i + 1]; \
			} \
			num--; \
		} \
	}

#define VKLIST_FREESLOT(T, lst, index) VKLIST_FREESLOT2(T, (lst).list, (lst).num, index)

#define VKLIST_FINDINDEX2(T, data, num, val, cmp) \
	int _vkc_index; \
	if(data) { \
		for(_vkc_index = 0; _vkc_index < num; _vkc_index++) { \
			if(cmp(data[_vkc_index], val)) { \
				break; \
			} \
		} \
	} else { \
		_vkc_index = -1; \
	}

#define VKLIST_FINDINDEX(T, lst, val, cmp) VKLIST_FINDINDEX2(T, (lst).list, (lst).num, val, cmp)

#define VKLIST_FOREACH(T, lst, i) for(int i = 0; i < (lst).num; i++)

//#define VKLIST_BLOCK_NUM(T, lst, initSizeVal) VKBLOCK_NUM(initSizeVal, (lst).size, (lst).granularity)


typedef struct VKPoolRecycleNode_s
{
	void *ref;
	int slot;
} VKPoolRecycleNode_t;

#define VKFIFO(T) struct { \
	T *list; \
	int size; \
	int num; \
	int granularity; \
	int front; \
	int end; \
}

#define VKFIFO_INIT(T, lst, sizeVal, granularityVal) \
	(lst).list = NULL; \
	(lst).num = 0; \
	(lst).size = sizeVal; \
	(lst).granularity = granularityVal; \
	(lst).front = -1; \
	(lst).end = -1;

#define VKFIFO_RESIZE2(T, data, size, num, granularity, front, end) \
	if(data) { \
		if(num == size) { \
			T *_vkc_oldData = data; \
			size += granularity; \
			data = (T *)VKMALLOC(sizeof(*data) * size, "FIFO_RESIZE_" #T); \
			memcpy(data, _vkc_oldData, sizeof(*data) * num); \
			VKFREE(_vkc_oldData); \
		} \
		else if(end == (size - 1)) { \
			int i; \
			for(i = front; i <= end; i++) { \
				data[i - front] = data[i]; \
			} \
			end = i - front - 1; \
			front = 0; \
		} \
	} else { \
		data = (T *)VKMALLOC(sizeof(*data) * size, "FIFO_ALLOC_" #T); \
		num = 0; \
	}

#define VKFIFO_RESIZE(T, lst) VKFIFO_RESIZE2(T, (lst).list, (lst).size, (lst).num, (lst).granularity, (lst).front, (lst).end)

#define VKFIFO_ALLOC2(T, data, size, num, granularity, front, end) \
	VKFIFO_RESIZE2(T, data, size, num, granularity, front, end) \
	int _vkc_index = ++end; \
	if(front < 0) \
		front++; \
	num++; \
	T *_vkc_value = &data[_vkc_index]; \
	memset(_vkc_value, 0, sizeof(*_vkc_value));

#define VKFIFO_ALLOC(T, lst) VKFIFO_ALLOC2(T, (lst).list, (lst).size, (lst).num, (lst).granularity, (lst).front, (lst).end)

#define VKFIFO_POP2(T, data, size, num, front, end) \
	T *_vkc_pop; \
	if(data && num > 0 && front <= end && front >= 0) { \
		num--; \
		_vkc_pop = &data[front]; \
		front++; \
	} else { \
		_vkc_pop = NULL; \
	}

#define VKFIFO_POP(T, lst) VKFIFO_POP2(T, (lst).list, (lst).size, (lst).num, (lst).front, (lst).end)

#define VKFIFO_FREE2(T, data, size, num, front, end) \
	if(data) { \
		VKFREE(data); \
		data = NULL; \
	} \
	num = size = 0; \
	front = end = -1;

#define VKFIFO_FOREACH(T, lst, i) for(int i = (lst).front; i <= (lst).end; i++)

#define VKFIFO_FREE(T, lst) VKFIFO_FREE2(T, (lst).list, (lst).size, (lst).num, (lst).front, (lst).end)



#define VKSTACK VKLIST
#define VKSTACK_INIT VKLIST_INIT
#define VKSTACK_FOREACH VKLIST_FOREACH
#define VKSTACK_FINDINDEX2 VKLIST_FINDINDEX2
#define VKSTACK_FINDINDEX VKLIST_FINDINDEX
#define VKSTACK_FREESLOT2 VKLIST_FREESLOT2
#define VKSTACK_FREESLOT VKLIST_FREESLOT
#define VKSTACK_ALLOC2 VKLIST_ALLOC2
#define VKSTACK_ALLOC VKLIST_ALLOC
#define VKSTACK_PUSH VKSTACK_ALLOC
#define VKSTACK_RESIZE2 VKLIST_RESIZE2
#define VKSTACK_RESIZE VKLIST_RESIZE
#define VKSTACK_FREE2 VKLIST_FREE2
#define VKSTACK_FREE VKLIST_FREE
#define VKSTACK_POP2(T, data, num) \
	T *_vkc_pop; \
	if(data && num > 0) { \
		num--; \
		_vkc_pop = &data[num]; \
	} else { \
		_vkc_pop = NULL; \
	}

#define VKSTACK_POP(T, lst) VKSTACK_POP2(T, (lst).list, (lst).num)



#define VKPOOL2(T) struct { \
	T **list; \
	int size; \
	int num; \
	int granularity; \
	int base; \
	int next; \
	VKSTACK(VKPoolRecycleNode_t) recycle; \
}

#define VKPOOL2_INIT(T, pool, sizeVal, granularityVal, baseVal) \
	VKASSERT((sizeVal) > (baseVal)); \
	(pool).list = NULL; \
	(pool).num = 0; \
	(pool).size = sizeVal; \
	(pool).granularity = granularityVal; \
	(pool).base = baseVal; \
	(pool).next = baseVal; \
	VKSTACK_INIT(VKPoolRecycleNode_t, (pool).recycle, sizeVal, granularityVal)

#define VKPOOL2_RESIZE2(T, data, size, num, granularity) \
	if(data) { \
		T **_vkc_oldData = data; \
		int _vkc_oldSize = size; \
		size += granularity; \
		data = (T **)VKMALLOCT(sizeof(*data) * size, POOL_RESIZE_##T); \
		memset(data, 0, sizeof(*data) * size); \
		memcpy(data, _vkc_oldData, sizeof(*data) * _vkc_oldSize); \
		VKFREE(_vkc_oldData); \
	} else { \
		data = (T **)VKMALLOCT(sizeof(*data) * size, POOL_ALLOC_##T); \
		memset(data, 0, sizeof(*data) * size); \
		num = 0; \
	}

#define VKPOOL2_RESIZE(T, pool) VKPOOL2_RESIZE2(T, (pool).list, (pool).size, (pool).num, (pool).granularity)

#define VKPOOL2_FREE2(T, data, size, _num, base, next, recycle) \
	if(data) { \
		for(int _vkc_index = base; _vkc_index < size; _vkc_index++) { \
			if(data[_vkc_index]) { \
				VKFREE(data[_vkc_index]); \
			} \
		} \
		VKFREE(data); \
		data = (T **)0; \
	} \
	if((recycle).list) { \
		for(int _vkc_index = 0; _vkc_index < (recycle).num; _vkc_index++) { \
			VKFREE((recycle).list[_vkc_index].ref); \
		} \
	} \
	VKSTACK_FREE(VKPoolRecycleNode_t, recycle); \
	_num = size = 0; \
	next = base;

#define VKPOOL2_FREE(T, pool) VKPOOL2_FREE2(T, (pool).list, (pool).size, (pool).num, (pool).base, (pool).next, (pool).recycle)

#define VKPOOL2_ALLOC2(T, data, size, num, granularity, base, next, recycle) \
	int _vkc_index; \
	T *_vkc_value; \
	VKSTACK_POP(VKPoolRecycleNode_t, recycle); \
	if(_vkc_pop) { \
		_vkc_index = _vkc_pop->slot; \
		data[_vkc_index] = (T *)_vkc_pop->ref; \
	} else { \
		if(data) { \
			for(_vkc_index = next; _vkc_index < size; _vkc_index++) { \
				if(!data[_vkc_index]) { \
					break; \
				} \
			} \
		} else { \
			VKPOOL2_RESIZE2(T, data, size, num, granularity) \
			_vkc_index = next; \
		} \
		if(_vkc_index == size) { \
			VKPOOL2_RESIZE2(T, data, size, num, granularity) \
		} \
		data[_vkc_index] = (T *)VKMALLOCT(sizeof(*data[_vkc_index]), POOL_NEW_SLOT_##T); \
	} \
	num++; \
	_vkc_value = data[_vkc_index]; \
	next = _vkc_index + 1; \
	memset(_vkc_value, 0, sizeof(*_vkc_value));

#define VKPOOL2_ALLOC(T, pool) VKPOOL2_ALLOC2(T, (pool).list, (pool).size, (pool).num, (pool).granularity, (pool).base, (pool).next, (pool).recycle)

#define VKPOOL2_HANDLE_IS_VALID2(T, size, base, index) ((index) >= (base) && (index) < (size))

#define VKPOOL2_FREESLOT2(T, data, num, size, base, next, recycle, index) \
	if(data) { \
		if(VKPOOL2_HANDLE_IS_VALID2(T, size, base, index)) { \
			if(data[index]) { \
				VKSTACK_PUSH(VKPoolRecycleNode_t, recycle); \
				_vkc_value->slot = index; \
				_vkc_value->ref = data[index]; \
				data[index] = NULL; \
				num--; \
			} \
		} \
	}

#define VKPOOL2_FREESLOT(T, pool, index) VKPOOL2_FREESLOT2(T, (pool).list, (pool).num, (pool).size, (pool).base, (pool).next, (pool).recycle, index)

#define VKPOOL2_CHECK2(T, data, _size, _num, granularity, base, next, recycle, opt) \
	if(data) { \
		int numSkip = 0, numAlloc = 0, numEmpty = 0, numUsedEmpty = 0, minSlot = base, maxSlot = base; \
		for(int _vkc_index = base; _vkc_index < _size; _vkc_index++) { \
			if(data[_vkc_index]) { \
				numAlloc++; \
				if(_vkc_index > maxSlot) \
					maxSlot = _vkc_index; \
			} else { \
				numEmpty++; \
				if(minSlot == base) \
					minSlot = _vkc_index; \
				if(numAlloc < _num) \
					numSkip++; \
				if(numAlloc < _num) \
					numUsedEmpty++; \
			} \
		} \
		opt("Pool: num=%d, size=%d, base=%d, next=%d, allocated=%d, empty=%d, used empty=%d, min empty index=%d, max allocated index=%d, recycle=%d/%d\n", _num, _size - base, base, next, numAlloc, numEmpty, numUsedEmpty, minSlot, maxSlot, (recycle).num, (recycle).size); \
	}

#define VKPOOL2_CHECK(T, pool, opt) VKPOOL2_CHECK2(T, (pool).list, (pool).size, (pool).num, (pool).granularity, (pool).base, (pool).next, (pool).recycle, opt)


#define VKPOOL3(T) struct { \
	T **list; \
	int size; \
	int num; \
	int granularity; \
	int base; \
	int next; \
	VKFIFO(VKPoolRecycleNode_t) recycle; \
}

#define VKPOOL3_INIT(T, pool, sizeVal, granularityVal, baseVal) \
	VKASSERT((sizeVal) > (baseVal)); \
	(pool).list = NULL; \
	(pool).num = 0; \
	(pool).size = sizeVal; \
	(pool).granularity = granularityVal; \
	(pool).base = baseVal; \
	(pool).next = baseVal; \
	VKFIFO_INIT(VKPoolRecycleNode_t, (pool).recycle, sizeVal, granularityVal)

#define VKPOOL3_RESIZE2(T, data, size, num, granularity) \
	if(data) { \
		T **_vkc_oldData = data; \
		int _vkc_oldSize = size; \
		size += granularity; \
		data = (T **)VKMALLOCT(sizeof(*data) * size, POOL_RESIZE_##T); \
		memset(data, 0, sizeof(*data) * size); \
		memcpy(data, _vkc_oldData, sizeof(*data) * _vkc_oldSize); \
		VKFREE(_vkc_oldData); \
	} else { \
		data = (T **)VKMALLOCT(sizeof(*data) * size, POOL_ALLOC_##T); \
		memset(data, 0, sizeof(*data) * size); \
		num = 0; \
	}

#define VKPOOL3_RESIZE(T, pool) VKPOOL3_RESIZE2(T, (pool).list, (pool).size, (pool).num, (pool).granularity)

#define VKPOOL3_FREE2(T, data, size, num, base, next, recycle) \
	if(data) { \
		for(int _vkc_index = base; _vkc_index < size; _vkc_index++) { \
			if(data[_vkc_index]) { \
				VKFREE(data[_vkc_index]); \
			} \
		} \
		VKFREE(data); \
		data = (T **)0; \
	} \
	if((recycle).list) { \
		for(int _vkc_index = (recycle).front; _vkc_index <= (recycle).end; _vkc_index++) { \
			VKFREE((recycle).list[_vkc_index].ref); \
		} \
	} \
	VKFIFO_FREE(VKPoolRecycleNode_t, recycle); \
	num = size = 0; \
	next = base;

#define VKPOOL3_FREE(T, pool) VKPOOL3_FREE2(T, (pool).list, (pool).size, (pool).num, (pool).base, (pool).next, (pool).recycle)

#define VKPOOL3_ALLOC2(T, data, size, num, granularity, base, next, recycle) \
	int _vkc_index; \
	T *_vkc_value; \
	VKFIFO_POP(VKPoolRecycleNode_t, recycle); \
	if(_vkc_pop) { \
		_vkc_index = _vkc_pop->slot; \
		data[_vkc_index] = (T *)_vkc_pop->ref; \
	} else { \
		if(data) { \
			for(_vkc_index = next; _vkc_index < size; _vkc_index++) { \
				if(!data[_vkc_index]) { \
					break; \
				} \
			} \
		} else { \
			VKPOOL3_RESIZE2(T, data, size, num, granularity) \
			_vkc_index = next; \
		} \
		if(_vkc_index == size) { \
			VKPOOL3_RESIZE2(T, data, size, num, granularity) \
		} \
		data[_vkc_index] = (T *)VKMALLOCT(sizeof(*data[_vkc_index]), POOL_NEW_SLOT_##T); \
	} \
	num++; \
	_vkc_value = data[_vkc_index]; \
	next = _vkc_index + 1; \
	memset(_vkc_value, 0, sizeof(*_vkc_value));

#define VKPOOL3_ALLOC(T, pool) VKPOOL3_ALLOC2(T, (pool).list, (pool).size, (pool).num, (pool).granularity, (pool).base, (pool).next, (pool).recycle)

#define VKPOOL3_HANDLE_IS_VALID2(T, size, base, index) ((index) >= (base) && (index) < (size))

#define VKPOOL3_FREESLOT2(T, data, num, size, base, next, recycle, index) \
	if(data) { \
		if(VKPOOL3_HANDLE_IS_VALID2(T, size, base, index)) { \
			if(data[index]) { \
				VKFIFO_ALLOC(VKPoolRecycleNode_t, recycle); \
				_vkc_value->slot = index; \
				_vkc_value->ref = data[index]; \
				data[index] = NULL; \
				num--; \
			} \
		} \
	}

#define VKPOOL3_FREESLOT(T, pool, index) VKPOOL3_FREESLOT2(T, (pool).list, (pool).num, (pool).size, (pool).base, (pool).next, (pool).recycle, index)

#define VKPOOL3_CHECK2(T, data, _size, _num, granularity, base, next, recycle, opt) \
	if(data) { \
		int numSkip = 0, numAlloc = 0, numEmpty = 0, numUsedEmpty = 0, minSlot = base, maxSlot = base; \
		for(int _vkc_index = base; _vkc_index < _size; _vkc_index++) { \
			if(data[_vkc_index]) { \
				numAlloc++; \
				if(_vkc_index > maxSlot) \
					maxSlot = _vkc_index; \
			} else { \
				numEmpty++; \
				if(minSlot == base) \
					minSlot = _vkc_index; \
				if(numAlloc < _num) \
					numSkip++; \
				if(numAlloc < _num) \
					numUsedEmpty++; \
			} \
		} \
		opt("Pool: num=%d, size=%d, base=%d, next=%d, allocated=%d, empty=%d, used empty=%d, min empty index=%d, max allocated index=%d, recycle=%d - %d, %d/%d\n", _num, _size - base, base, next, numAlloc, numEmpty, numUsedEmpty, minSlot, maxSlot, (recycle).front, (recycle).end, (recycle).num, (recycle).size); \
	}

#define VKPOOL3_CHECK(T, pool, opt) VKPOOL3_CHECK2(T, (pool).list, (pool).size, (pool).num, (pool).granularity, (pool).base, (pool).next, (pool).recycle, opt)




// pool(element is heap pointer, allow VKFREE slots)
#define VKPOOL(T) struct { \
	T **list; \
	int size; \
	int num; \
	int granularity; \
	int base; \
	int next; \
}

#define VKPOOL_INIT(T, pool, sizeVal, granularityVal, baseVal) \
	VKASSERT((sizeVal) > (baseVal)); \
	(pool).list = NULL; \
	(pool).num = 0; \
	(pool).size = sizeVal; \
	(pool).granularity = granularityVal; \
	(pool).base = baseVal; \
	(pool).next = baseVal;

#define VKPOOL_FOREACH(T, pool, i) for(int i = (pool).base; i < (pool).size; i++)

#define VKPOOL_RESIZE2(T, data, size, num, granularity) \
	if(data) { \
		T **_vkc_oldData = data; \
		int _vkc_oldSize = size; \
		size += granularity; \
		data = (T **)VKMALLOCT(sizeof(*data) * size, POOL_RESIZE_##T); \
		memset(data, 0, sizeof(*data) * size); \
		memcpy(data, _vkc_oldData, sizeof(*data) * _vkc_oldSize); \
		VKFREE(_vkc_oldData); \
	} else { \
		data = (T **)VKMALLOCT(sizeof(*data) * size, POOL_ALLOC_##T); \
		memset(data, 0, sizeof(*data) * size); \
		num = 0; \
	}

#define VKPOOL_RESIZE(T, pool) VKPOOL_RESIZE2(T, (pool).list, (pool).size, (pool).num, (pool).granularity)

#define VKPOOL_FREE2(T, data, size, num, base, next) \
	if(data) { \
		for(int _vkc_index = base; _vkc_index < size; _vkc_index++) { \
			if(data[_vkc_index]) { \
				VKFREE(data[_vkc_index]); \
			} \
		} \
		VKFREE(data); \
		data = (T **)0; \
	} \
	num = size = 0; \
	next = base;

#define VKPOOL_FREE(T, pool) VKPOOL_FREE2(T, (pool).list, (pool).size, (pool).num, (pool).base, (pool).next)

#define VKPOOL_ALLOC2(T, data, size, num, granularity, base, next) \
	int _vkc_index; \
	if(data) { \
		for(_vkc_index = next; _vkc_index < size; _vkc_index++) { \
			if(!data[_vkc_index]) { \
				break; \
			} \
		} \
	} else { \
		VKPOOL_RESIZE2(T, data, size, num, granularity) \
		_vkc_index = next; \
	} \
	if(_vkc_index == size) { \
		VKPOOL_RESIZE2(T, data, size, num, granularity) \
	} \
	num++; \
	data[_vkc_index] = (T *)VKMALLOCT(sizeof(*data[_vkc_index]), POOL_NEW_SLOT_##T); \
	memset(data[_vkc_index], 0, sizeof(*data[_vkc_index])); \
	T *_vkc_value = data[_vkc_index]; \
	next = _vkc_index + 1;

#define VKPOOL_ALLOC(T, pool) VKPOOL_ALLOC2(T, (pool).list, (pool).size, (pool).num, (pool).granularity, (pool).base, (pool).next)

#define VKPOOL_HANDLE_IS_VALID2(T, size, base, index) ((index) >= (base) && (index) < (size))

#define VKPOOL_FREESLOT2(T, data, num, size, base, next, index) \
	if(data) { \
		if(VKPOOL_HANDLE_IS_VALID2(T, size, base, index)) { \
			if(data[index]) { \
				VKFREE(data[index]); \
				data[index] = NULL; \
				num--; \
			} \
			if(next > index) \
				next = index; \
		} \
	}

#define VKPOOL_FREESLOT(T, pool, index) VKPOOL_FREESLOT2(T, (pool).list, (pool).num, (pool).size, (pool).base, (pool).next, index)

#define VKPOOL_HANDLE_IS_VALID(T, pool, index) VKPOOL_HANDLE_IS_VALID2(T, (pool).size, (pool).base, index)

#define VKPOOL_SLOT_NOT_EMPTY2(T, data, size, base, index) (VKPOOL_HANDLE_IS_VALID2(T, size, base, index) && (data)[index])

#define VKPOOL_SLOT_NOT_EMPTY(T, pool, index) VKPOOL_SLOT_NOT_EMPTY2(T, (pool).list, (pool).size, (pool).base, index)


#define VKPOOL_CHECK2(T, data, size, num, granularity, base, next, opt) \
	if(data) { \
		int numSkip = 0, numAlloc = 0, numEmpty = 0, numUsedEmpty = 0, minSlot = base, maxSlot = base; \
		for(int _vkc_index = base; _vkc_index < size; _vkc_index++) { \
			if(data[_vkc_index]) { \
				numAlloc++; \
				if(_vkc_index > maxSlot) \
					maxSlot = _vkc_index; \
			} else { \
				numEmpty++; \
				if(minSlot == base) \
					minSlot = _vkc_index; \
				if(numAlloc < num) \
					numSkip++; \
				if(numAlloc < num) \
					numUsedEmpty++; \
			} \
		} \
		opt("Pool: num=%d, size=%d, base=%d, next=%d, allocated=%d, empty=%d, used empty=%d, min empty index=%d, max allocated index=%d\n", num, size - base, base, next, numAlloc, numEmpty, numUsedEmpty, minSlot, maxSlot); \
	}

#define VKPOOL_CHECK(T, pool, opt) VKPOOL_CHECK2(T, (pool).list, (pool).size, (pool).num, (pool).granularity, (pool).base, (pool).next, opt)


// list(element is heap pointer)
#define VKPTRLIST(T) struct { \
	T **list; \
	int size; \
	int num; \
	int granularity; \
}

#define VKPTRLIST_INIT(T, plst, sizeVal, granularityVal) \
	(plst).list = NULL; \
	(plst).num = 0; \
	(plst).size = sizeVal; \
	(plst).granularity = granularityVal;

#define VKPTRLIST_FOREACH(T, plst, i) for(int i = 0; i < (plst).num; i++)

#define VKPTRLIST_RESIZE2(T, data, size, num, granularity) \
	if(data) { \
		if(num == size) { \
			T **old = data; \
			int oldSize = size; \
			size += granularity; \
			data = (T **)VKMALLOCT(sizeof(*data) * size, PTRLIST_RESIZE_##T); \
			memset(data, 0, sizeof(*data) * size); \
			memcpy(data, old, sizeof(*data) * oldSize); \
			VKFREE(old); \
		} \
	} else { \
		data = (T **)VKMALLOCT(sizeof(*data) * size, PTRLIST_ALLOC_##T); \
		memset(data, 0, sizeof(*data) * size); \
		num = 0; \
	}

#define VKPTRLIST_RESIZE(T, plst) VKPTRLIST_RESIZE2(T, (plst).list, (plst).size, (plst).num, (plst).granularity)

#define VKPTRLIST_FREE2(T, data, size, num) \
	if(data) { \
		for(int i = 0; i < num; i++) { \
			VKFREE(data[i]); \
		} \
		VKFREE(data); \
		data = (T **)0; \
	} \
	num = size = 0;

#define VKPTRLIST_FREE(T, plst) VKPTRLIST_FREE2(T, (plst).list, (plst).size, (plst).num)

#define VKPTRLIST_ALLOC2(T, data, size, num, granularity) \
	VKPTRLIST_RESIZE2(T, data, size, num, granularity) \
	int _vkc_index = num++; \
	data[_vkc_index] = (T *)VKMALLOCT(sizeof(*data[_vkc_index]), PTRLIST_NEW_ITEM_##T); \
	memset(data[_vkc_index], 0, sizeof(*data[_vkc_index])); \
	T *_vkc_value = data[_vkc_index];

#define VKPTRLIST_ALLOC(T, plst) VKPTRLIST_ALLOC2(T, (plst).list, (plst).size, (plst).num, (plst).granularity)

#define VKPTRLIST_FREESLOT2(T, data, num, index) \
	if(data) { \
		if(VKLIST_HANDLE_IS_VALID2(T, num, index)) { \
			if(data[index]) { \
				VKFREE(data[index]); \
			} \
			for(int i = index; i < num - 1; i++) { \
				data[i] = data[i + 1]; \
			} \
			num--; \
			data[num] = NULL; \
		} \
	}

#define VKPTRLIST_FREESLOT(T, lst, index) VKPTRLIST_FREESLOT2(T, (lst).list, (lst).num, index)

#define VKPTRLIST_FINDINDEX2(T, data, num, val, cmp) \
	int _vkc_index; \
	if(data) { \
		for(_vkc_index = 0; _vkc_index < num; _vkc_index++) { \
			if(cmp(data[_vkc_index], val)) { \
				break; \
			} \
		} \
	} else { \
		_vkc_index = -1; \
	}

#define VKPTRLIST_FINDINDEX(T, lst, val, cmp) VKPTRLIST_FINDINDEX2(T, (lst).list, (lst).num, val, cmp)



// map(key-value double list)
#define VKMAP(T, I) struct { \
	T *list; \
	I *keys; \
	int size; \
	int num; \
	int granularity; \
}

#define VKMAP_INIT(T, I, map, sizeVal, granularityVal) \
	(map).list = NULL; \
	(map).keys = NULL; \
	(map).num = 0; \
	(map).size = sizeVal; \
	(map).granularity = granularityVal;

#define VKMAP_FINDINDEX2(T, I, keys, num, key, cmp) \
	int _vkc_index; \
	if(keys) { \
		for(_vkc_index = 0; _vkc_index < num; _vkc_index++) { \
			if(cmp(keys[_vkc_index], key)) { \
				break; \
			} \
		} \
	} else { \
		_vkc_index = -1; \
	}

#define VKMAP_FIND2(T, I, data, keys, num, key, cmp) \
	VKMAP_FINDINDEX2(T, I, keys, num, key, cmp) \
	T _vkc_value; \
	if(_vkc_index >= 0 && _vkc_index < num) { \
		_vkc_value = data[_vkc_index]; \
	} else { \
		_vkc_value = (T)0; \
	}

#define VKMAP_FINDINDEX(T, I, map, key, cmp) VKMAP_FINDINDEX2(T, I, (map).keys, (map).num, key, cmp)

#define VKMAP_FIND(T, I, map, key, cmp) VKMAP_FIND2(T, I, (map).list, (map).keys, (map).num, key, cmp)

#define VKMAP_RESIZE2(T, I, data, keys, size, num, granularity) \
	if(data) { \
		if(num == size) { \
			T *_vkc_oldData = data; \
			I *_vkc_oldKeys = keys; \
			int _vkc_oldSize = size; \
			size += granularity; \
			data = (T *)VKMALLOCT(sizeof(*data) * size, "MAP_RESIZE_LIST_" #T "_" #I); \
			memset(data, 0, sizeof(*data) * size); \
			keys = (I *)VKMALLOC(sizeof(*keys) * size, "MAP_RESIZE_KEY_" #T "_" #I); \
			memset(keys, 0, sizeof(*keys) * size); \
			memcpy(data, _vkc_oldData, sizeof(*data) * _vkc_oldSize); \
			memcpy(keys, _vkc_oldKeys, sizeof(*keys) * _vkc_oldSize); \
			VKFREE(_vkc_oldData); \
			VKFREE(_vkc_oldKeys); \
		} \
	} else { \
		data = (T *)VKMALLOCT(sizeof(*data) * size, "MAP_ALLOC_LIST_" #T "_" #I); \
		memset(data, 0, sizeof(*data) * size); \
		keys = (I *)VKMALLOC(sizeof(*keys) * size, "MAP_ALLOC_KEY_" #T "_" #I); \
		memset(keys, 0, sizeof(*keys) * size); \
		num = 0; \
	}

#define VKMAP_RESIZE(T, I, map) VKMAP_RESIZE2(T, I, (map).list, (map).keys, (map).size, (map).num, (map).granularity)

#define VKMAP_FREE2(T, I, data, keys, size, num) \
	if(data) { \
		VKFREE(data); \
		data = NULL; \
	} \
	if(keys) { \
		VKFREE(keys); \
		keys = NULL; \
	} \
	num = size = 0;

#define VKMAP_FREE(T, I, map) VKMAP_FREE2(T, I, (map).list, (map).keys, (map).size, (map).num)

#define VKMAP_ALLOC2(T, I, data, keys, size, num, granularity) \
	VKMAP_RESIZE2(T, I, data, keys, size, num, granularity) \
	T *_vkc_value = &data[num]; \
	memset(_vkc_value, 0, sizeof(*_vkc_value)); \
	I *_vkc_key = &keys[num]; \
	memset(_vkc_key, 0, sizeof(*_vkc_key)); \
	num++;

#define VKMAP_ALLOC(T, I, map) VKMAP_ALLOC2(T, I, (map).list, (map).keys, (map).size, (map).num, (map).granularity)

#define VKMAP_FOREACH(T, I, arr, i) for(int i = 0; i < (arr).num; i++)


// map(key-value double list)
#define VKPTRMAP(T, I) struct { \
	T **list; \
	I *keys; \
	int size; \
	int num; \
	int granularity; \
}

#define VKPTRMAP_INIT(T, I, pmap, sizeVal, granularityVal) \
	(pmap).list = NULL; \
	(pmap).keys = NULL; \
	(pmap).num = 0; \
	(pmap).size = sizeVal; \
	(pmap).granularity = granularityVal;

#define VKPTRMAP_FINDINDEX2(T, I, keys, num, key, cmp) \
	int _vkc_index; \
	if(keys) { \
		for(_vkc_index = 0; _vkc_index < num; _vkc_index++) { \
			if(cmp(keys[_vkc_index], key)) { \
				break; \
			} \
		} \
	} else { \
		_vkc_index = -1; \
	}

#define VKPTRMAP_FIND2(T, I, data, keys, num, key, cmp) \
	VKPTRMAP_FINDINDEX2(T, I, keys, num, key, cmp) \
	T _vkc_value; \
	if(_vkc_index >= 0 && _vkc_index < num) { \
		_vkc_value = data[_vkc_index]; \
	} else { \
		_vkc_value = (T)0; \
	}

#define VKPTRMAP_FINDINDEX(T, I, pmap, key, cmp) VKPTRMAP_FINDINDEX2(T, I, (pmap).keys, (pmap).num, key, cmp)

#define VKPTRMAP_FIND(T, I, pmap, key, cmp) VKPTRMAP_FIND2(T, I, (pmap).list, (pmap).keys, (pmap).num, key, cmp)

#define VKPTRMAP_RESIZE2(T, I, data, keys, size, num, granularity) \
	if(data) { \
		if(num == size) { \
			T **_vkc_oldData = data; \
			I *_vkc_oldKeys = keys; \
			int _vkc_oldSize = size; \
			size += granularity; \
			data = (T **)VKMALLOCT(sizeof(*data) * size, PTRMAP_RESIZE_LIST_##T##_##I); \
			memset(data, 0, sizeof(*data) * size); \
			keys = (I *)VKMALLOCT(sizeof(*keys) * size, PTRMAP_RESIZE_KEY_##T##_##I); \
			memset(keys, 0, sizeof(*keys) * size); \
			memcpy(data, _vkc_oldData, sizeof(*data) * _vkc_oldSize); \
			memcpy(keys, _vkc_oldKeys, sizeof(*keys) * _vkc_oldSize); \
			VKFREE(_vkc_oldData); \
			VKFREE(_vkc_oldKeys); \
		} \
	} else { \
		data = (T **)VKMALLOCT(sizeof(*data) * size, PTRMAP_ALLOC_LIST_##T##_##I); \
		memset(data, 0, sizeof(*data) * size); \
		keys = (I *)VKMALLOCT(sizeof(*keys) * size, PTRMAP_ALLOC_KEY_##T##_##I); \
		memset(keys, 0, sizeof(*keys) * size); \
		num = 0; \
	}

#define VKPTRMAP_RESIZE(T, I, pmap) VKPTRMAP_RESIZE2(T, I, (pmap).list, (pmap).keys, (pmap).size, (pmap).num, (pmap).granularity)

#define VKPTRMAP_FREE2(T, I, data, keys, size, num) \
	if(data) { \
		for(int i = 0; i < num; i++) { \
			VKFREE(data[i]); \
		} \
		VKFREE(data); \
		data = (T **)0; \
	} \
	if(keys) { \
		VKFREE(keys); \
		keys = (I *)0; \
	} \
	num = size = 0;

#define VKPTRMAP_FREE(T, I, pmap) VKPTRMAP_FREE2(T, I, (pmap).list, (pmap).keys, (pmap).size, (pmap).num)

#define VKPTRMAP_ALLOC2(T, I, data, keys, size, num, granularity) \
	VKPTRMAP_RESIZE2(T, I, data, keys, size, num, granularity) \
	data[num] = (T *)VKMALLOCT(sizeof(*data[num]), PTRMAP_NEW_ITEM_##T##_##I); \
	memset(data[num], 0, sizeof(*data[num])); \
	T *_vkc_value = data[num]; \
	I *_vkc_key = &keys[num]; \
	memset(_vkc_key, 0, sizeof(*_vkc_key)); \
	num++;

#define VKPTRMAP_ALLOC(T, I, pmap) VKPTRMAP_ALLOC2(T, I, (pmap).list, (pmap).keys, (pmap).size, (pmap).num, (pmap).granularity)

#define VKPTRMAP_FOREACH(T, I, pmap, i) for(int i = 0; i < (pmap).num; i++)


#define VKQUEUE(T) struct { \
	T *list; \
	int size; \
	int num; \
	int granularity; \
	int used; \
}

#define VKQUEUE_INIT(T, que, sizeVal, granularityVal) \
	(que).list = NULL; \
	(que).num = 0; \
	(que).size = sizeVal; \
	(que).granularity = granularityVal; \
	(que).used = 0;

#define VKQUEUE_RESIZE2(T, data, size, num, granularity, used) \
	if(data) { \
		if(num == size) { \
			T *_vkc_oldData = data; \
			size += granularity; \
			data = (T *)VKMALLOCT(sizeof(*data) * size, QUEUE_RESIZE_##T); \
			memcpy(data, _vkc_oldData, sizeof(*data) * num); \
			VKFREE(_vkc_oldData); \
		} \
	} else { \
		data = (T *)VKMALLOCT(sizeof(*data) * size, QUEUE_ALLOC_##T); \
		num = 0; \
		used = 0; \
	}

#define VKQUEUE_RESIZE(T, que) VKQUEUE_RESIZE2(T, (que).list, (que).size, (que).num, (que).granularity, (que).used)

#define VKQUEUE_FREE2(T, data, size, num, used) \
	if(data) { \
		VKFREE(data); \
		data = NULL; \
	} \
	num = size = used = 0;

#define VKQUEUE_FREE(T, que) VKQUEUE_FREE2(T, (que).list, (que).size, (que).num, (que).used)

#define VKQUEUE_ALLOC2(T, data, size, num, granularity, used) \
	VKQUEUE_RESIZE2(T, data, size, num, granularity, used) \
	int _vkc_index = num++; \
	T *_vkc_value = &data[_vkc_index]; \
	memset(_vkc_value, 0, sizeof(*_vkc_value));

#define VKQUEUE_ALLOC(T, que) VKQUEUE_ALLOC2(T, (que).list, (que).size, (que).num, (que).granularity, (que).used)

#define VKQUEUE_NEXT2(T, data, size, num, granularity, used) \
	T *_vkc_value; \
	int _vkc_index; \
	bool _vkc_isNew; \
	if(used < num - 1) { \
		used++; \
		_vkc_index = used; \
		_vkc_value = &data[_vkc_index]; \
		_vkc_isNew = false; \
	} else { \
		VKQUEUE_RESIZE2(T, data, size, num, granularity, used) \
		if(num > 0) { \
			used++; \
		} \
		num++; \
		_vkc_index = used; \
		_vkc_value = &data[_vkc_index]; \
		memset(_vkc_value, 0, sizeof(*_vkc_value)); \
		_vkc_isNew = true; \
	}

#define VKQUEUE_NEXT(T, que) VKQUEUE_NEXT2(T, (que).list, (que).size, (que).num, (que).granularity, (que).used)

#define VKQUEUE_ISFULL(T, que) ((que).used == ((que).num - 1))

#define VKQUEUE_CURRENT(T, que) ((que).list[(que).used])

#define VKQUEUE_RESET(T, que) (que).used = 0

#define VKQUEUE_FOREACH(T, que, i) for(int i = 0; i < (que).num; i++)


#define VKSTR_APPEND(str, fmt, ...) { \
		char tmp[1024]; \
		tmp[0] = '\0'; \
		int len = snprintf(tmp, sizeof(tmp) - 1, fmt, __VA_ARGS__); \
		tmp[len] = '\0'; \
		if(str) { \
			char *oldStr = str; \
			int oldLen = strlen(oldStr); \
			str = (char *)VKMALLOCT(oldLen + len + 1, STR_APPEND); \
			str[0] = '\0'; \
			strcat(str, oldStr); \
			strcat(str, tmp); \
			VKFREE(oldStr); \
		} else { \
			str = (char *)VKMALLOCT(len + 1, STR_APPEND); \
			strcpy(str, tmp); \
			str[len] = '\0'; \
		} \
	}

#define VKSTR() NULL

#define VKSTR_FREE(str) \
	if(str) { \
		VKFREE(str); \
	}

#ifdef _MSC_VER
#define VKSTRDUP(x) _strdup(x)
#else
#define VKSTRDUP(x) strdup(x)
#endif

#endif //_VULKAN_VKCONTAINER_H
