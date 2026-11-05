#ifndef lexer_range_h__
#define lexer_range_h__

#include "include.h"

#include <stdint.h>
#include <stddef.h>
#include <assert.h>


#pragma mark - range


struct lexer_range
{
   char   *start;
   char   *end;       // end is exclusive: end - start == length
};


static inline struct lexer_range
   lexer_range_make( char *start, size_t length)
{
   return( (struct lexer_range) { .start = start, .end = &start[ length] });
}


// useful for testing
static inline struct lexer_range
   _lexer_range_make_cstring( char *s)
{
   return( (struct lexer_range) {
                                  .start = (char *) s,
                                  .end   = (char *) &s[ strlen( s)]
                                });
}



static inline size_t   _lexer_range_get_length( struct lexer_range *range)
{
   return( (size_t) (range->end - range->start));
}



static inline size_t   _lexer_range_get_bytes( struct lexer_range *range,
                                               char *dst,
                                               size_t max)
{
   ptrdiff_t   length;

   length = range->end - range->start;
   if( length > max)
      length = max;
   memcpy( dst, range->start, (size_t) length);
   return( length);
}


#pragma mark - range array

// this is a growable array
struct lexer_rangearray
{
   struct mulle_structarray   _array;
};


static inline void   _lexer_rangearray_init( struct lexer_rangearray *array,
                                             uintptr_t capacity,
                                             struct mulle_allocator *allocator)
{
   assert( mulle_pow2round( sizeof( struct lexer_range)) == sizeof( struct lexer_range));

   _mulle_structarray_init( &array->_array,
                            sizeof( struct lexer_range),
                            alignof( struct lexer_range),
                            capacity,
                            allocator);
}


static inline struct mulle_allocator *
   _lexer_rangearray_get_allocator( struct lexer_rangearray *array)
{
   return( _mulle_structarray_get_allocator( &array->_array));
}


static inline void  _lexer_rangearray_done( struct lexer_rangearray *array)
{
   _mulle_structarray_done( &array->_array);
}


static inline void   _lexer_rangearray_reset( struct lexer_rangearray *array)
{
   _mulle_structarray_reset( &array->_array);
}


# pragma mark - petty accessors

static inline unsigned int
   _lexer_rangearray_get_count( struct lexer_rangearray *array)
{
   size_t   length;

   length = _mulle_structarray_get_used_as_length( &array->_array);
   return( (unsigned int) (length / sizeof( struct lexer_range)));
}


static inline unsigned int
   lexer_rangearray_get_count( struct lexer_rangearray *array)
{
   if( ! array)
      return( 0);
   return( _lexer_rangearray_get_count( array));
}


# pragma mark - array operations

static inline void
   _lexer_rangearray_add( struct lexer_rangearray *array,
                          struct lexer_range range)
{
   _mulle_structarray_add( &array->_array, &range);
}

static inline struct lexer_range *
   _lexer_rangearray_reserve( struct lexer_rangearray *array)
{
   struct mulle__structarray   *base;
   struct lexer_range          *range;

   // The array keeps its storage across a reset, so the slot for the next
   // token is nearly always already allocated. Take it inline and only call
   // the out-of-line guarantee when storage is missing or exhausted.
   base = &array->_array.base;
   if( base->_curr != base->_sentinel)
   {
      range        = (struct lexer_range *) base->_curr;
      base->_curr  = &((char *) base->_curr)[ base->_sizeof_struct];
      assert( (char *) base->_curr <= (char *) base->_sentinel);
      return( range);
   }

   return( _mulle_structarray_reserve( &array->_array));
}


// reset + reserve of the first slot. A reset puts _curr back at _storage, so
// the capacity test of _lexer_rangearray_reserve can be decided from _storage
// alone, and _curr is written once instead of twice.
static inline struct lexer_range *
   _lexer_rangearray_reset_and_reserve( struct lexer_rangearray *array)
{
   struct mulle__structarray   *base;
   struct lexer_range          *range;

   base = &array->_array.base;
   if( base->_storage != base->_sentinel)
   {
      range        = (struct lexer_range *) base->_storage;
      base->_curr  = &((char *) base->_storage)[ base->_sizeof_struct];
      return( range);
   }

   _lexer_rangearray_reset( array);
   return( _lexer_rangearray_reserve( array));
}


static inline struct lexer_range *
   _lexer_rangearray_get( struct lexer_rangearray *array, unsigned int i)
{
   return( _mulle_structarray_get( &array->_array, i));
}


static inline struct lexer_range *
   lexer_rangearray_get_last( struct lexer_rangearray *array)
{
   return( array ? mulle_structarray_get_last( &array->_array) : NULL);
}


static inline struct lexer_range *
   _lexer_rangearray_get_last( struct lexer_rangearray *array)
{
   return( _mulle_structarray_get_last( &array->_array));
}


static inline void
   _lexer_rangearray_remove_last( struct lexer_rangearray *array)
{
   _mulle_structarray_remove_last( &array->_array);
}


static inline size_t
   _lexer_rangearray_get_used_as_length( struct lexer_rangearray *array)
{
   return( _mulle_structarray_get_used_as_length( &array->_array));
}


# pragma mark - parsing operations

static inline uintptr_t
   _lexer_rangearray_get_length( struct lexer_rangearray *array)
{
   struct lexer_range                   *p;
   uintptr_t                            total;
   struct mulle_structarrayenumerator   rover;

   total = 0;
   rover = mulle_structarray_enumerate( &array->_array);
   while( _mulle_structarrayenumerator_next( &rover, (void **) &p))
      total += p->end - p->start;
   mulle_structarrayenumerator_done( &rover);
   return( total);
}


static inline int
   _lexer_rangearray_is_single_byte_no_continuations( struct lexer_rangearray *array)
{
   struct lexer_range   *range;

   if( _lexer_rangearray_get_count( array) != 1)
      return( 0);

   range = _lexer_rangearray_get( array, 0);
   return( _lexer_range_get_length( range) == 1);
}


static inline uintptr_t
   lexer_rangearray_get_length( struct lexer_rangearray *array)
{
   if( ! array)
      return( 0);
   return( _lexer_rangearray_get_length( array));
}


static inline size_t
   _lexer_rangearray_get_bytes( struct lexer_rangearray *array,
                                char *dst,
                                size_t max)
{
   struct lexer_range                   *p;
   struct mulle_structarrayenumerator   rover;
   size_t                               n;
   size_t                               total;

   total = 0;
   rover = mulle_structarray_enumerate( &array->_array);
   while( _mulle_structarrayenumerator_next( &rover, (void **) &p))
   {
      n      = _lexer_range_get_bytes( p, dst, max);
      dst    = &dst[ n];
      max   -= n;
      total += n;
   }
   return( total);
}

static inline size_t
   lexer_rangearray_get_bytes( struct lexer_rangearray *array,
                               char *dst,
                               size_t max)
{
   if( ! array)
      return( 0);
   return( _lexer_rangearray_get_bytes( array, dst, max));
}


#pragma mark - rangearray enumerator

struct lexer_rangearrayenumerator
{
   struct mulle_structarrayenumerator   r;
};


static inline struct lexer_rangearrayenumerator
   lexer_rangearray_enumerate( struct lexer_rangearray *array)
{
   struct lexer_rangearrayenumerator   rover;

   rover.r = mulle_structarray_enumerate( &array->_array);
   return( rover);
}


static inline int
   _lexer_rangearrayenumerator_next( struct lexer_rangearrayenumerator *rover,
                                     struct lexer_range *range)
{
   int   rval;
   void  *adr;

   if( (rval = _mulle_structarrayenumerator_next( &rover->r, (void **) &adr)))
      *range = *(struct lexer_range *) adr;
   return( rval);
}


static inline void
   lexer_rangearrayenumerator_done( struct lexer_rangearrayenumerator *rover)
{
   mulle_structarrayenumerator_done( &rover->r);
}


#pragma mark - rangearray enumerator use

static inline int
   _lexer_rangearray_get_byte( struct lexer_rangearray *array, unsigned int i)
{
   struct lexer_range                  r;
   struct lexer_rangearrayenumerator   rover;

   rover = lexer_rangearray_enumerate( array);
   while( _lexer_rangearrayenumerator_next( &rover, &r))
   {
      if( &r.start[ i] < r.end)
      {
         lexer_rangearrayenumerator_done( &rover);
         return( r.start[ i]);
      }
      i -= r.end - r.start;
   }
   abort();
}


static inline int
   _lexer_rangearray_memeq( struct lexer_rangearray *array,
                            void *other,
                            size_t other_len)
{
   struct lexer_range                  r;
   struct lexer_rangearrayenumerator   rover;
   char                                *p;
   size_t                              length;
   size_t                              remain;
   int                                 rval;

   p      = other;
   remain = other_len;

   rover = lexer_rangearray_enumerate( array);
   while( _lexer_rangearrayenumerator_next( &rover, &r))
   {
      length = r.end - r.start;
      if( length > remain)
         break;

      if( memcmp( r.start, p, length))
         break;

      remain -= length;
      p       = &p[ length];
   }
   lexer_rangearrayenumerator_done( &rover);
   return( remain ? 0 : 1);
}


static inline void  _lexer_rangearray_add_rangearray( struct lexer_rangearray *dst,
                                                      struct lexer_rangearray *src)
{
   struct lexer_rangearrayenumerator   rover;
   struct lexer_range                  range;

   rover = lexer_rangearray_enumerate( src);
   while( _lexer_rangearrayenumerator_next( &rover, &range))
      _lexer_rangearray_add( dst, range);
   lexer_rangearrayenumerator_done( &rover);
}

#endif
