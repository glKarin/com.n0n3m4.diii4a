/*
===========================================================================

Doom 3 GPL Source Code
Copyright (C) 1999-2011 id Software LLC, a ZeniMax Media company.

This file is part of the Doom 3 GPL Source Code (?Doom 3 Source Code?).

Doom 3 Source Code is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Doom 3 Source Code is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Doom 3 Source Code.  If not, see <http://www.gnu.org/licenses/>.

In addition, the Doom 3 Source Code is also subject to certain additional terms. You should have received a copy of these additional terms immediately following the terms and conditions of the GNU General Public License which accompanied the Doom 3 Source Code.  If not, please request a copy in writing from id Software at the address below.

If you have questions concerning this license or the applicable additional terms, you may contact in writing id Software LLC, c/o ZeniMax Media Inc., Suite 120, Rockville, Maryland 20850 USA.

===========================================================================
*/

#ifndef __LIST_H__
#define __LIST_H__

/*
===============================================================================

	List template
	Does not allocate memory until the first item is added.

===============================================================================
*/


/*
================
idListSortCompare<type>
================
*/
#ifdef __INTEL_COMPILER
// the intel compiler doesn't do the right thing here
template< class type >
ID_INLINE int idListSortCompare(const type *a, const type *b)
{
	assert(0);
	return 0;
}
#else
template< class type >
ID_INLINE int idListSortCompare(const type *a, const type *b)
{
	return *a - *b;
}
#endif

/*
================
idListNewElement<type>
================
*/
template< class type >
ID_INLINE type *idListNewElement(void)
{
	return new type;
}

#if !defined(_SPLASHDAMAGE) //karin: move to Sort.h for Sort function
/*
================
idSwap<type>
================
*/
template< class type >
ID_INLINE void idSwap(type &a, type &b)
{
	type c = a;
	a = b;
	b = c;
}
#endif

template< class type >
class idList
{
#ifdef MOD_BOTS // cusTom3 - aas extensions - HACK to get around different heaps
	friend class BotAASBuild;
#endif
	public:

		typedef int		cmp_t(const type *, const type *);
		typedef type	new_t(void);
#ifdef _RAVEN
		typedef int     filter_t( const type * );
#endif

#ifdef _SPLASHDAMAGE
	    typedef const type		ConstType;
	    typedef type			Type;
	    typedef Type*			Iterator;
	    typedef ConstType*		ConstIterator;
	    template< class Iter >
	    explicit		idList( Iter begin, Iter end ) :
	        list( NULL ),
	        granularity( DEFAULT_GRANULARITY )
	    {
	        Clear();
	        CopyFromRange( begin, end );
	    }
		static const int		DEFAULT_GRANULARITY = 16;
#endif

		idList(int newgranularity = 16);
		idList(const idList<type> &other);
		~idList<type>(void);

		void			Clear(void);										// clear the list
		int				Num(void) const;									// returns number of elements in list
#ifdef _SPLASHDAMAGE
    	bool			Empty( void ) const;								// returns true if number elements in list is 0
#endif
		int				NumAllocated(void) const;							// returns number of elements allocated for
		void			SetGranularity(int newgranularity);				// set new granularity
		int				GetGranularity(void) const;						// get the current granularity

		size_t			Allocated(void) const;							// returns total size of allocated memory
		size_t			Size(void) const;									// returns total size of allocated memory including size of list type
		size_t			MemoryUsed(void) const;							// returns size of the used elements in the list

		idList<type> &	operator=(const idList<type> &other);
		const type 	&operator[](int index) const;
		type 			&operator[](int index);

		void			Condense(void);									// resizes list to exactly the number of elements it contains
		void			Resize(int newsize);								// resizes list to the given number of elements
		void			Resize(int newsize, int newgranularity);			// resizes list and sets new granularity
		void			SetNum(int newnum, bool resize = true);			// set number of elements in list and resize to exactly this number if necessary
		void			AssureSize(int newSize);							// assure list has given number of elements, but leave them uninitialized
		void			AssureSize(int newSize, const type &initValue);	// assure list has given number of elements and initialize any new elements
		void			AssureSizeAlloc(int newSize, new_t *allocator);	// assure the pointer list has the given number of elements and allocate any new elements
#ifdef _SPLASHDAMAGE
    	void			PreAllocate( int newSize );
#endif

		type 			*Ptr(void);										// returns a pointer to the list
		const type 	*Ptr(void) const;									// returns a pointer to the list
		type 			&Alloc(void);										// returns reference to a new data element at the end of the list
		int				Append(const type &obj);							// append element
		int				Append(const idList<type> &other);				// append list
		int				AddUnique(const type &obj);						// add unique element
		int				Insert(const type &obj, int index = 0);			// insert the element at the given index
		int				FindIndex(const type &obj) const;				// find the index for the given element
		type 			*Find(type const &obj) const;						// find pointer to the given element
#ifdef _SPLASHDAMAGE
	    int				FindIndexBinary ( const type & key, cmp_t *compare = ( cmp_t * )&idListSortCompare<type> ) const;
	    type *			FindElement( const type & obj ) const;				// find pointer to the given element
#endif
		int				FindNull(void) const;								// find the index for the first NULL pointer in the list
#ifdef _SPLASHDAMAGE

    void			Fill( int num, const type & obj );					// resize the list, if neccessary and set all items to obj

#endif
		int				IndexOf(const type *obj) const;					// returns the index for the pointer to an element in the list
		bool			RemoveIndex(int index);							// remove the element at the given index
#ifdef _SPLASHDAMAGE
    	bool			RemoveIndexFast( int index );						// remove the element at the given index and put the last
#endif
		bool			Remove(const type &obj);							// remove the element
#ifdef _SPLASHDAMAGE
    	bool			RemoveFast( const type & obj );						// remove the element, move the last element into its spot
#endif
		void			Sort(cmp_t *compare = (cmp_t *)&idListSortCompare<type>);
		void			SortSubSection(int startIndex, int endIndex, cmp_t *compare = (cmp_t *)&idListSortCompare<type>);
		void			Swap(idList<type> &other);						// swap the contents of the lists
		void			DeleteContents(bool clear);						// delete the contents of the list
#ifdef _RAVEN
        // gcc 4.0: see ListGame.h
        void			RemoveContents( bool clear );
        void                    RemoveNull();
    // ddynerman: range remove
        bool			RemoveRange( int low, int high );
        int				TypeSize() const { return sizeof(type); }

    // cdr : added Heap & Stack & Sort functionality
        void			StackAdd( const type & obj );						// add to the stack
        void			StackPop( void );									// remove from the stack
        type &			StackTop( void );									// get the top element of the stack
        void			HeapAdd( const type & obj );						// add to the heap, and resort
        void			HeapPop( void );									// pop off the top of the heap & resort
#endif

#ifdef _SPLASHDAMAGE
	    // members for compatibility with STL algorithms
	    Iterator		Begin( void );										// return list[ 0 ]
	    Iterator		End( void );										// return list[ num ]	(one past end)

	    ConstIterator	Begin( void ) const;								// return list[ 0 ]
	    ConstIterator	End( void ) const;									// return list[ num ]	(one past end)

	    type&			Front();											// return *list[ 0 ]
	    const type&		Front() const;										// return *list[ 0 ]

	    type&			Back();												// return *list[ num - 1 ]
	    const type&		Back() const;										// return *list[ num - 1 ]

	    bool			Remove( Iterator iter );

	    // Comparison functions
	    // find an object that passes the predicate
	    // IMPORTANT: unlike Find, this returns End() if the element is not found, NOT NULL
	    template< class Cmp >
	    Iterator		FindIteratorIf( Cmp predicate )
	    {
	        Iterator begin = Begin();
	        Iterator end = End();
	        while( begin != end ) {
	            if( predicate( *begin ) ) {
	                break;
	            }
	            ++begin;
	        }
	        return begin;
	    }

	    // find an object that passes the predicate
	    // IMPORTANT: unlike Find, this returns End() if the element is not found, NOT NULL
	    template< class Cmp >
	    ConstIterator	FindIteratorIf( Cmp predicate ) const
	    {
	        ConstIterator begin = Begin();
	        ConstIterator end = End();
	        while( begin != end ) {
	            if( predicate( *begin ) ) {
	                break;
	            }
	            ++begin;
	        }
	        return begin;
	    }

	    // Comparison functions
	    // find an object that passes the predicate
	    // IMPORTANT: unlike Find, this returns End() if the element is not found, NOT NULL
	    template< class Cmp >
	    Iterator		FindIteratorIf( const type& element, const Cmp predicate )
	    {
	        Iterator begin = Begin();
	        Iterator end = End();
	        while( begin != end ) {
	            if( predicate( element, *begin ) ) {
	                break;
	            }
	            ++begin;
	        }
	        return begin;
	    }

	    // find an object that passes the predicate
	    // IMPORTANT: unlike Find, this returns End() if the element is not found, NOT NULL
	    template< class Cmp >
	    ConstIterator	FindIteratorIf( const type& element, Cmp predicate ) const
	    {
	        ConstIterator begin = Begin();
	        ConstIterator end = End();
	        while( begin != end ) {
	            if( predicate( element, *begin ) ) {
	                break;
	            }
	            ++begin;
	        }
	        return begin;
	    }

	    Iterator		FindIterator( type const & obj )
	    {
	        Iterator begin = Begin();
	        Iterator end = End();
	        while( begin != end ) {
	            if( *begin == obj ) {
	                break;
	            }
	            ++begin;
	        }
	        return begin;
	    }

	    ConstIterator	FindIterator( type const & obj ) const
	    {
	        ConstIterator begin = Begin();
	        ConstIterator end = End();
	        while( begin != end ) {
	            if( *begin == obj ) {
	                break;
	            }
	            ++begin;
	        }
	        return begin;
	    }

	    // Sorting functions
	    template< class Cmp >
	    void			Sort( Cmp compare )
	    {
	        sdQuickSort( Begin(), End(), compare );
	    }

	    // Searching functions
	    // IMPORTANT: unlike FindElement, this returns End() if the element is not found, NOT NULL
	    template< class Cmp >
	    Iterator		FindIteratorBinary( const type& searchElement, Cmp compare )
	    {
	        return sdBinarySearch( searchElement, Begin(), End(), compare );
	    }

	    // IMPORTANT: unlike FindElement, this returns End() if the element is not found, NOT NULL
	    template< class Cmp >
	    ConstIterator	FindIteratorBinary( const type& searchElement, Cmp compare ) const
	    {
	        return sdBinarySearch( searchElement, Begin(), End(), compare );
	    }

	    template< class Iter >
	    void			CopyFromRange( Iter begin, Iter end )
	    {
	        AssureSize( end - begin );
	        for( int i = 0; i < num; i++, ++begin ) {
	            list[ i ] = *begin;
	        }
	    }
#endif

		void			AppendPODData(const void *data, int length);

#if defined(_HUMANHEAD) || defined(_SPLASHDAMAGE)
	protected:
#elif defined(_HEXENEOC)
	public:
#else
	private:
#endif
		int				num;
		int				size;
		int				granularity;
		type 			*list;
};

/*
================
idList<type>::idList( int )
================
*/
template< class type >
ID_INLINE idList<type>::idList(int newgranularity)
{
	assert(newgranularity > 0);

	list		= NULL;
	granularity	= newgranularity;
	Clear();
}

/*
================
idList<type>::idList( const idList<type> &other )
================
*/
template< class type >
ID_INLINE idList<type>::idList(const idList<type> &other)
{
	list = NULL;
	*this = other;
}

/*
================
idList<type>::~idList<type>
================
*/
template< class type >
ID_INLINE idList<type>::~idList(void)
{
	Clear();
}

/*
================
idList<type>::Clear

Frees up the memory allocated by the list.  Assumes that type automatically handles freeing up memory.
================
*/
template< class type >
ID_INLINE void idList<type>::Clear(void)
{
	if (list) {
		delete[] list;
	}

	list	= NULL;
	num		= 0;
	size	= 0;
}

/*
================
idList<type>::DeleteContents

Calls the destructor of all elements in the list.  Conditionally frees up memory used by the list.
Note that this only works on lists containing pointers to objects and will cause a compiler error
if called with non-pointers.  Since the list was not responsible for allocating the object, it has
no information on whether the object still exists or not, so care must be taken to ensure that
the pointers are still valid when this function is called.  Function will set all pointers in the
list to NULL.
================
*/
template< class type >
ID_INLINE void idList<type>::DeleteContents(bool clear)
{
	int i;

	for (i = 0; i < num; i++) {
		delete list[ i ];
		list[ i ] = NULL;
	}

	if (clear) {
		Clear();
	} else {
		memset(list, 0, size * sizeof(type));
	}
}

/*
================
idList<type>::Allocated

return total memory allocated for the list in bytes, but doesn't take into account additional memory allocated by type
================
*/
template< class type >
ID_INLINE size_t idList<type>::Allocated(void) const
{
	return size * sizeof(type);
}

/*
================
idList<type>::Size

return total size of list in bytes, but doesn't take into account additional memory allocated by type
================
*/
template< class type >
ID_INLINE size_t idList<type>::Size(void) const
{
	return sizeof(idList<type>) + Allocated();
}

/*
================
idList<type>::MemoryUsed
================
*/
template< class type >
ID_INLINE size_t idList<type>::MemoryUsed(void) const
{
	return num * sizeof(*list);
}

/*
================
idList<type>::Num

Returns the number of elements currently contained in the list.
Note that this is NOT an indication of the memory allocated.
================
*/
template< class type >
ID_INLINE int idList<type>::Num(void) const
{
	return num;
}

/*
================
idList<type>::NumAllocated

Returns the number of elements currently allocated for.
================
*/
template< class type >
ID_INLINE int idList<type>::NumAllocated(void) const
{
	return size;
}

/*
================
idList<type>::SetNum

Resize to the exact size specified irregardless of granularity
================
*/
template< class type >
ID_INLINE void idList<type>::SetNum(int newnum, bool resize)
{
	assert(newnum >= 0);

	if (resize || newnum > size) {
		Resize(newnum);
	}

	num = newnum;
}

/*
================
idList<type>::SetGranularity

Sets the base size of the array and resizes the array to match.
================
*/
template< class type >
ID_INLINE void idList<type>::SetGranularity(int newgranularity)
{
	int newsize;

	assert(newgranularity > 0);
	granularity = newgranularity;

	if (list) {
		// resize it to the closest level of granularity
		newsize = num + granularity - 1;
		newsize -= newsize % granularity;

		if (newsize != size) {
			Resize(newsize);
		}
	}
}

/*
================
idList<type>::GetGranularity

Get the current granularity.
================
*/
template< class type >
ID_INLINE int idList<type>::GetGranularity(void) const
{
	return granularity;
}

/*
================
idList<type>::Condense

Resizes the array to exactly the number of elements it contains or frees up memory if empty.
================
*/
template< class type >
ID_INLINE void idList<type>::Condense(void)
{
	if (list) {
		if (num) {
			Resize(num);
		} else {
			Clear();
		}
	}
}

/*
================
idList<type>::Resize

Allocates memory for the amount of elements requested while keeping the contents intact.
Contents are copied using their = operator so that data is correnctly instantiated.
================
*/
template< class type >
ID_INLINE void idList<type>::Resize(int newsize)
{
	type	*temp;
	int		i;

	assert(newsize >= 0);

	// free up the list if no data is being reserved
	if (newsize <= 0) {
		Clear();
		return;
	}

	if (newsize == size) {
		// not changing the size, so just exit
		return;
	}

	temp	= list;
	size	= newsize;

	if (size < num) {
		num = size;
	}

	// copy the old list into our new one
	list = new type[ size ];

	for (i = 0; i < num; i++) {
		list[ i ] = temp[ i ];
	}

	// delete the old list if it exists
	if (temp) {
		delete[] temp;
	}
}

/*
================
idList<type>::Resize

Allocates memory for the amount of elements requested while keeping the contents intact.
Contents are copied using their = operator so that data is correnctly instantiated.
================
*/
template< class type >
ID_INLINE void idList<type>::Resize(int newsize, int newgranularity)
{
	type	*temp;
	int		i;

	assert(newsize >= 0);

	assert(newgranularity > 0);
	granularity = newgranularity;

	// free up the list if no data is being reserved
	if (newsize <= 0) {
		Clear();
		return;
	}
	
#ifdef _SPLASHDAMAGE
    if ( newsize == size ) {
        // not changing the size, so just exit
        return;
    }
#endif

	temp	= list;
	size	= newsize;

	if (size < num) {
		num = size;
	}

	// copy the old list into our new one
	list = new type[ size ];

	for (i = 0; i < num; i++) {
		list[ i ] = temp[ i ];
	}

	// delete the old list if it exists
	if (temp) {
		delete[] temp;
	}
}

/*
================
idList<type>::AssureSize

Makes sure the list has at least the given number of elements.
================
*/
template< class type >
ID_INLINE void idList<type>::AssureSize(int newSize)
{
	int newNum = newSize;

	if (newSize > size) {

		if (granularity == 0) {	// this is a hack to fix our memset classes
			granularity = 16;
		}

		newSize += granularity - 1;
		newSize -= newSize % granularity;
		Resize(newSize);
	}

	num = newNum;
}

/*
================
idList<type>::AssureSize

Makes sure the list has at least the given number of elements and initialize any elements not yet initialized.
================
*/
template< class type >
ID_INLINE void idList<type>::AssureSize(int newSize, const type &initValue)
{
	int newNum = newSize;

	if (newSize > size) {

		if (granularity == 0) {	// this is a hack to fix our memset classes
			granularity = 16;
		}

		newSize += granularity - 1;
		newSize -= newSize % granularity;
		num = size;
		Resize(newSize);

		for (int i = num; i < newSize; i++) {
			list[i] = initValue;
		}
	}

	num = newNum;
}

#ifdef _SPLASHDAMAGE
/*
================
idList< class type >::PreAllocate

Makes sure the list has at least the given number of elements
allocated but don't actually change the number of items.
================
*/
template< class type >
ID_INLINE void idList< type >::PreAllocate( int newSize )
{
    int newNum = newSize;

    if ( newSize > size ) {

        if ( granularity == 0 ) {	// this is a hack to fix our memset classes
            granularity = 16;
        }

        newSize += granularity - 1;
        newSize -= newSize % granularity;
        Resize( newSize );
    }
}
#endif

/*
================
idList<type>::AssureSizeAlloc

Makes sure the list has at least the given number of elements and allocates any elements using the allocator.

NOTE: This function can only be called on lists containing pointers. Calling it
on non-pointer lists will cause a compiler error.
================
*/
template< class type >
ID_INLINE void idList<type>::AssureSizeAlloc(int newSize, new_t *allocator)
{
	int newNum = newSize;

	if (newSize > size) {

		if (granularity == 0) {	// this is a hack to fix our memset classes
			granularity = 16;
		}

		newSize += granularity - 1;
		newSize -= newSize % granularity;
		num = size;
		Resize(newSize);

		for (int i = num; i < newSize; i++) {
			list[i] = (*allocator)();
		}
	}

	num = newNum;
}

/*
================
idList<type>::operator=

Copies the contents and size attributes of another list.
================
*/
template< class type >
ID_INLINE idList<type> &idList<type>::operator=(const idList<type> &other)
{
#ifdef _SPLASHDAMAGE
    if( &other == this ) {
        return *this;
    }
#endif
	int	i;

	Clear();

	num			= other.num;
	size		= other.size;
	granularity	= other.granularity;

	if (size) {
		list = new type[ size ];

		for (i = 0; i < num; i++) {
			list[ i ] = other.list[ i ];
		}
	}

	return *this;
}

/*
================
idList<type>::operator[] const

Access operator.  Index must be within range or an assert will be issued in debug builds.
Release builds do no range checking.
================
*/
template< class type >
ID_INLINE const type &idList<type>::operator[](int index) const
{
	assert(index >= 0);
	assert(index < num);

	return list[ index ];
}

/*
================
idList<type>::operator[]

Access operator.  Index must be within range or an assert will be issued in debug builds.
Release builds do no range checking.
================
*/
template< class type >
ID_INLINE type &idList<type>::operator[](int index)
{
	assert(index >= 0);
	assert(index < num);

	return list[ index ];
}

/*
================
idList<type>::Ptr

Returns a pointer to the begining of the array.  Useful for iterating through the list in loops.

Note: may return NULL if the list is empty.

FIXME: Create an iterator template for this kind of thing.
================
*/
template< class type >
ID_INLINE type *idList<type>::Ptr(void)
{
	return list;
}

/*
================
idList<type>::Ptr

Returns a pointer to the begining of the array.  Useful for iterating through the list in loops.

Note: may return NULL if the list is empty.

FIXME: Create an iterator template for this kind of thing.
================
*/
template< class type >
const ID_INLINE type *idList<type>::Ptr(void) const
{
	return list;
}

/*
================
idList<type>::Alloc

Returns a reference to a new data element at the end of the list.
================
*/
template< class type >
ID_INLINE type &idList<type>::Alloc(void)
{
	if (!list) {
		Resize(granularity);
	}

	if (num == size) {
		Resize(size + granularity);
	}

	return list[ num++ ];
}

/*
================
idList<type>::Append

Increases the size of the list by one element and copies the supplied data into it.

Returns the index of the new element.
================
*/
template< class type >
ID_INLINE int idList<type>::Append(type const &obj)
{
	if (!list) {
		Resize(granularity);
	}

	if (num == size) {
		int newsize;

		if (granularity == 0) {	// this is a hack to fix our memset classes
			granularity = 16;
		}

		newsize = size + granularity;
		Resize(newsize - newsize % granularity);
	}

	list[ num ] = obj;
	num++;

	return num - 1;
}


/*
================
idList<type>::Insert

Increases the size of the list by at leat one element if necessary
and inserts the supplied data into it.

Returns the index of the new element.
================
*/
template< class type >
ID_INLINE int idList<type>::Insert(type const &obj, int index)
{
	if (!list) {
		Resize(granularity);
	}

	if (num == size) {
		int newsize;

		if (granularity == 0) {	// this is a hack to fix our memset classes
			granularity = 16;
		}

		newsize = size + granularity;
		Resize(newsize - newsize % granularity);
	}

	if (index < 0) {
		index = 0;
	} else if (index > num) {
		index = num;
	}

	for (int i = num; i > index; --i) {
		list[i] = list[i-1];
	}

	num++;
	list[index] = obj;
	return index;
}

/*
================
idList<type>::Append

adds the other list to this one

Returns the size of the new combined list
================
*/
template< class type >
ID_INLINE int idList<type>::Append(const idList<type> &other)
{
	if (!list) {
		if (granularity == 0) {	// this is a hack to fix our memset classes
			granularity = 16;
		}

		Resize(granularity);
	}
#ifdef _SPLASHDAMAGE
 	else {
        Resize( num + other.Num() );
    }
#endif

	int n = other.Num();

	for (int i = 0; i < n; i++) {
		Append(other[i]);
	}

	return Num();
}

/*
================
idList<type>::AddUnique

Adds the data to the list if it doesn't already exist.  Returns the index of the data in the list.
================
*/
template< class type >
ID_INLINE int idList<type>::AddUnique(type const &obj)
{
	int index;

	index = FindIndex(obj);

	if (index < 0) {
		index = Append(obj);
	}

	return index;
}

#ifdef _SPLASHDAMAGE
/*
================
idList<type>::FindIndexBinary
Assumes the list is sorted and does a binary search for the given key
================
*/
template< class type >
ID_INLINE int idList<type>::FindIndexBinary ( const type & key, cmp_t *compare ) const
{

    typedef int cmp_c(const void *, const void *);
    cmp_c *vCompare = (cmp_c *)compare;

    type* found = (type*) bsearch( ( void * )( &key ), ( void * )list, ( size_t )num, sizeof( type ), vCompare );
    if (found) {
        return IndexOf(found);
    }
    return -1;
}
#endif

/*
================
idList<type>::FindIndex

Searches for the specified data in the list and returns it's index.  Returns -1 if the data is not found.
================
*/
template< class type >
ID_INLINE int idList<type>::FindIndex(type const &obj) const
{
	int i;

	for (i = 0; i < num; i++) {
		if (list[ i ] == obj) {
			return i;
		}
	}

	// Not found
	return -1;
}

/*
================
idList<type>::Find

Searches for the specified data in the list and returns it's address. Returns NULL if the data is not found.
================
*/
template< class type >
ID_INLINE type *idList<type>::Find(type const &obj) const
{
	int i;

	i = FindIndex(obj);

	if (i >= 0) {
		return &list[ i ];
	}

	return NULL;
}

#ifdef _SPLASHDAMAGE
/*
================
idList<type>::Find

Searches for the specified data in the list and returns its address. Returns NULL if the data is not found.
================
*/
template< class type >
ID_INLINE type *idList<type>::FindElement( type const & obj ) const
{
    int i;

    i = FindIndex( obj );
    if ( i >= 0 ) {
        return &list[ i ];
    }

    return NULL;
}
#endif

/*
================
idList<type>::FindNull

Searches for a NULL pointer in the list.  Returns -1 if NULL is not found.

NOTE: This function can only be called on lists containing pointers. Calling it
on non-pointer lists will cause a compiler error.
================
*/
template< class type >
ID_INLINE int idList<type>::FindNull(void) const
{
	int i;

	for (i = 0; i < num; i++) {
		if (list[ i ] == NULL) {
			return i;
		}
	}

	// Not found
	return -1;
}

/*
================
idList<type>::IndexOf

Takes a pointer to an element in the list and returns the index of the element.
This is NOT a guarantee that the object is really in the list.
Function will assert in debug builds if pointer is outside the bounds of the list,
but remains silent in release builds.
================
*/
template< class type >
ID_INLINE int idList<type>::IndexOf(type const *objptr) const
{
	int index;

	index = objptr - list;

	assert(index >= 0);
	assert(index < num);

	return index;
}

/*
================
idList<type>::RemoveIndex

Removes the element at the specified index and moves all data following the element down to fill in the gap.
The number of elements in the list is reduced by one.  Returns false if the index is outside the bounds of the list.
Note that the element is not destroyed, so any memory used by it may not be freed until the destruction of the list.
================
*/
template< class type >
ID_INLINE bool idList<type>::RemoveIndex(int index)
{
	int i;

	assert(list != NULL);
	assert(index >= 0);
	assert(index < num);

	if ((index < 0) || (index >= num)) {
		return false;
	}

	num--;

	for (i = index; i < num; i++) {
		list[ i ] = list[ i + 1 ];
	}

	return true;
}

#ifdef _SPLASHDAMAGE
/*
===============
idList<type>::RemoveIndexFast

Removes the element at the specified index and moves the last element into
it's spot, rather than moving the whole array down by one.  Of course, this
doesn't maintain the order of elements!
The number of elements in the list is reduced by one.  Returns false if the
index is outside the bounds of the list. Note that the element is not destroyed,
so any memory used by it may not be freed until the destruction of the list.
===============
*/
template< class type >
ID_INLINE bool idList< type >::RemoveIndexFast( int index )
{
    assert( list != NULL );
    assert( index >= 0 );
    assert( index < num );

    if ( ( index < 0 ) || ( index >= num ) ) {
        return false;
    }

    num--;

    // nothing to do
    if( index == num )  {
        return true;
    }

    list[ index ] = list[ num ];

    return true;
}
#endif
/*
================
idList<type>::Remove

Removes the element if it is found within the list and moves all data following the element down to fill in the gap.
The number of elements in the list is reduced by one.  Returns false if the data is not found in the list.  Note that
the element is not destroyed, so any memory used by it may not be freed until the destruction of the list.
================
*/
template< class type >
ID_INLINE bool idList<type>::Remove(type const &obj)
{
	int index;

	index = FindIndex(obj);

	if (index >= 0) {
		return RemoveIndex(index);
	}

	return false;
}

#ifdef _SPLASHDAMAGE
/*
================
idList<type>::RemoveFast

Removes the element if it is found within the list and moves the last element into the gap.
The number of elements in the list is reduced by one.  Returns false if the data is not found in the list.  Note that
the element is not destroyed, so any memory used by it may not be freed until the destruction of the list.
================
*/
template< class type >
ID_INLINE bool idList<type>::RemoveFast( type const & obj )
{
    int index;

    index = FindIndex( obj );
    if ( index >= 0 ) {
        return RemoveIndexFast( index );
    }

    return false;
}
/*
================
idList<type>::Begin

Returns the first element of the list
================
*/
template< class type >
ID_INLINE typename idList<type>::Iterator idList<type>::Begin( void )
{
    if( num == 0 ) {
        return End();
    }
    return list;
}

/*
================
idList<type>::End

Returns one past the end of the list
================
*/
template< class type >
ID_INLINE typename idList<type>::Iterator idList<type>::End( void )
{
    return list + num;
}

/*
================
idList<type>::Begin

Returns the first element of the list
================
*/
template< class type >
ID_INLINE typename idList<type>::ConstIterator idList<type>::Begin( void ) const
{
    if( num == 0 ) {
        return End();
    }
    return list;
}

/*
================
idList<type>::End

Returns one past the end of the list
================
*/
template< class type >
ID_INLINE typename idList<type>::ConstIterator idList<type>::End( void ) const
{
    return list + num;
}

/*
================
idList<type>::Back

returns the last element
================
*/
template< class type >
ID_INLINE type& idList<type>::Back()
{
    assert( num != 0 );
    return list[ num - 1 ];
}

/*
================
idList<type>::Back

returns the last element
================
*/
template< class type >
ID_INLINE const type& idList<type>::Back() const
{
    assert( num != 0 );
    return list[ num - 1 ];
}

/*
================
idList<type>::Front

returns the first element
================
*/
template< class type >
ID_INLINE type& idList<type>::Front()
{
    assert( num != 0 );
    return list[ 0 ];
}

/*
================
idList<type>::Front

returns the first element
================
*/
template< class type >
ID_INLINE const type& idList<type>::Front() const
{
    assert( num != 0 );
    return list[ 0 ];
}

/*
================
idList<type>::Remove
================
*/
template< class type >
ID_INLINE bool idList<type>::Remove( Iterator iter )
{
    int index = iter - list;
    return RemoveIndex( index );
}

/*
================
idList<type>::Empty
================
*/
template< class type >
ID_INLINE bool idList<type>::Empty() const
{
    return num == 0 || list == NULL;
}

/*
============
idList<type>::Fill
============
*/
template< class type >
ID_INLINE void idList<type>::Fill( int num, const type & obj )
{

    // inserting one of the list items does not work because the list may be reallocated
    assert( &obj < list || &obj >= list + num );

    AssureSize( num );
    for( int i = 0; i < num; i++ ) {
        list[ i ] = obj;
    }
}

template< class type >
class idListGranularityOne : public idList<type>
{
public:
    idListGranularityOne( int gran = 1 ) : idList<type>( gran )
    {
    }
};
#endif

/*
================
idList<type>::Sort

Performs a qsort on the list using the supplied comparison function.  Note that the data is merely moved around the
list, so any pointers to data within the list may no longer be valid.
================
*/
template< class type >
ID_INLINE void idList<type>::Sort(cmp_t *compare)
{
	if (!list) {
		return;
	}

	typedef int cmp_c(const void *, const void *);

	cmp_c *vCompare = (cmp_c *)compare;
	qsort((void *)list, (size_t)num, sizeof(type), vCompare);
}

/*
================
idList<type>::SortSubSection

Sorts a subsection of the list.
================
*/
template< class type >
ID_INLINE void idList<type>::SortSubSection(int startIndex, int endIndex, cmp_t *compare)
{
	if (!list) {
		return;
	}

	if (startIndex < 0) {
		startIndex = 0;
	}

	if (endIndex >= num) {
		endIndex = num - 1;
	}

	if (startIndex >= endIndex) {
		return;
	}

	typedef int cmp_c(const void *, const void *);

	cmp_c *vCompare = (cmp_c *)compare;
	qsort((void *)(&list[startIndex]), (size_t)(endIndex - startIndex + 1), sizeof(type), vCompare);
}

/*
================
idList<type>::Swap

Swaps the contents of two lists
================
*/
template< class type >
ID_INLINE void idList<type>::Swap(idList<type> &other)
{
	idSwap(num, other.num);
	idSwap(size, other.size);
	idSwap(granularity, other.granularity);
	idSwap(list, other.list);
}

#ifdef _RAVEN

/*
================
idList<type>::StackAdd

Adds a value to the list as if the list was a stack

================
*/
template< class type >
ID_INLINE void idList<type>::StackAdd( const type & obj ) {
	Append( obj );
}

/*
================
idList<type>::StackPop

Removes a value to the list as if the list was a stack

================
*/
template< class type >
ID_INLINE void idList<type>::StackPop( void ) {
#if 0
	assert(num>0);
	if (num<=0)
	{
		return;
	}

// RAVEN BEGIN
// jsinger: Without this, this container will leak any dynamically allocated members from
//          contained class instances
// TTimo: that would cause a double destructor when the list is deleted in Clear()
	list[num].~type();
// RAVEN END
	num--;
#else
	RemoveIndex( num - 1 );
#endif
}

template< class type >
ID_INLINE type& idList<type>::StackTop( void ){
	assert( num > 0 );
	return list[ num-1 ];
}

/*
================
idList<type>::HeapAdd

Adds a value to the list as if the list was a heap by doing a bubble swap sort
First it appends the object, then swaps up the heap at successive parent positions
as needed

Complexity: O[n log n]
================
*/
template< class type >
ID_INLINE void idList<type>::HeapAdd( const type & obj ) {

	int pos = Append( obj );

	while (pos && list[((pos-1)/2)]<list[pos])
	{
		idSwap(list[((pos-1)/2)], list[pos]);
		pos = ((pos-1)/2);
	}
}

/*
================
idList<type>::HeapPop

Removes the top element from the heap and 
First swaps the top element of the heap with the lowest
element, destroys the lowest element (wich was the top),
and then sorts the new top element down the heap as
needed

Complexity: O[n log n]
================
*/
template< class type >
ID_INLINE void idList<type>::HeapPop( void ) {

	assert(num>0);
	if (num<=0)
	{
		return;
	}

	idSwap(list[0], list[num-1]);
	num--;

	int pos = 0;

	int largestChild = pos;
	if (((2*pos)+1)<num)
	{
		if (((2*pos)+2)<num)
		{
			largestChild = ( (list[((2*pos)+2)] < list[((2*pos)+1)]) ? (((2*pos)+1)) : (((2*pos)+2)) );
		}
		largestChild = ((2*pos)+1);
	}

	while (largestChild!=pos && list[pos]<list[largestChild])
	{
		idSwap(list[largestChild], list[pos]);
		pos = largestChild;

		largestChild = pos;
		if (((2*pos)+1)<num)
		{
			if (((2*pos)+2)<num)
			{
				largestChild = ( (list[((2*pos)+2)] < list[((2*pos)+1)]) ? (((2*pos)+1)) : (((2*pos)+2)) );
			}
			largestChild = ((2*pos)+1);
		}
	}
}

/*
================
idList<type>::RemoveRange

Removes the specified range of elements [low, high]
Only copies down the array once.
================
*/
template< class type >
ID_INLINE bool idList<type>::RemoveRange( int low, int high ) {
	int i;

	assert( list != NULL );
	assert( low >= 0 );
	assert( high < num );
	assert( low <= high );

	if ( ( low < 0 ) || ( high >= num ) || ( low > high ) ) {
		return false;
	}

	int range = (high - low) + 1;
	num -= range;
	for( i = low; i < num; i++ ) {
		list[ i ] = list[ i + range ];
	}

	return true;
}

#endif

template< class type >
ID_INLINE void idList<type>::AppendPODData(const void *data, int length)
{
	assert(length % sizeof(type) == 0);

	int oldOffset = num * sizeof(type);
	idList<type> tmp;
	tmp.SetNum(num + length / sizeof(type));
	memcpy(tmp.list, list, oldOffset);
	memcpy((byte *)tmp.list + oldOffset, data, length);
	Swap(tmp);
}

#endif /* !__LIST_H__ */
