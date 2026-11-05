#ifndef lexer_token_h__
#define lexer_token_h__

#include "lexer-types.h"
#include "lexer-range.h"

#include <stdint.h>
#include <setjmp.h>


// If a token spans multiple lines (has extra_newlines), the number of lines is the
// number of continuations (lexer_ranges). The number of extra_newlines contained is
// that number minus 1.
//
// The only tokens that have extra_newlines but no continuation is
// { multiline, lexer_ignored }.
// It therefore must remember the number of extra_newlines contained, all other
// tokens don't.
//
struct lexer_multiline
{
   struct lexer_range        range;
};


struct lexer_token
{
   lexer_code_t              code;
   struct lexer_rangearray   ranges;
   uintptr_t                 extra_newlines;  // only valid for lexer_ignored/multiline
};


static inline void   _lexer_token_init( struct lexer_token *t,
                                        struct mulle_allocator *allocator)
{
   _lexer_rangearray_init( &t->ranges, 256, allocator);

   t->extra_newlines = 0;
   t->code = lexer_unknown;
}

static inline void   _lexer_token_done( struct lexer_token *t)
{
   _lexer_rangearray_done( &t->ranges);
}


//static inline struct mulle_allocator  *_lexer_token_get_allocator( struct lexer *l)
//{
//   return( _lexer_rangearray_get_allocator( &l->ranges));
//}

static inline enum lexer_state   _lexer_token_get_state( struct lexer_token *t)
{
   assert( t->code < 32);
   return( t->code);
}


static inline lexer_code_t   _lexer_token_get_code( struct lexer_token *t)
{
   return( t->code);
}


// not super happy of those being here
static inline int   lexer_code_has_hash( lexer_code_t  code)
{
   return( lexer_code_is_identifier( code));
}

static inline int   lexer_code_has_extra_newlines( lexer_code_t  code)
{
   return( lexer_code_is_ignored_or_multiline_comment( code));
}

static inline int   _lexer_token_has_extra_newlines( struct lexer_token *t)
{
   return( lexer_code_is_ignored_or_multiline_comment( t->code));
}

static inline uintptr_t   _lexer_token_get_extra_newlines( struct lexer_token *t)
{
   assert( _lexer_token_has_extra_newlines( t));
   return( t->extra_newlines);
}


static inline uintptr_t   _lexer_token_get_newlines( struct lexer_token *t)
{
   if( _lexer_token_has_extra_newlines( t))
      return( t->extra_newlines);

   assert( _lexer_rangearray_get_count( &t->ranges));
   return( _lexer_rangearray_get_count( &t->ranges) - 1);
}


static inline lexer_code_t   lexer_token_get_code( struct lexer_token *t)
{
   return( t ? t->code : lexer_eof);
}


static inline int   _lexer_token_is_space_or_comment( struct lexer_token *t)
{
   return( lexer_code_is_space_or_comment( t->code));
}


static inline int   _lexer_token_is_space( struct lexer_token *t)
{
   return( lexer_code_is_space( t->code));
}


static inline int   lexer_token_is_space( struct lexer_token *t)
{
   return( t  ? _lexer_token_is_space( t) : 0);
}


static inline int   _lexer_token_is_identifier( struct lexer_token *t)
{
   return( lexer_code_is_identifier( t->code));
}


static inline int   lexer_token_is_identifier( struct lexer_token *t)
{
   return( t  ? _lexer_token_is_identifier( t) : 0);
}



static inline int   _lexer_token_has_hash( struct lexer_token *t)
{
   return( lexer_code_is_identifier( t->code));
}



static inline struct lexer_rangearray   *
   _lexer_token_get_rangearray( struct lexer_token *t)
{
   return( &t->ranges);
}


static inline void   _lexer_token_add( struct lexer_token *t,
                                       struct lexer_range range)
{
   _lexer_rangearray_add( &t->ranges, range);
}


static inline void   _lexer_token_reset( struct lexer_token *t)
{
   _lexer_rangearray_reset( &t->ranges);
}


static inline size_t   _lexer_token_get_rangearray_count( struct lexer_token *t)
{
   return( _lexer_rangearray_get_count( &t->ranges));
}


static inline int
   _lexer_token_rangearray_memeq( struct lexer_token *t,
                                  void *other,
                                  size_t other_len)
{
   return( _lexer_rangearray_memeq( &t->ranges, other, other_len));
}



static inline struct lexer_range *
   _lexer_token_start( struct lexer_token *t, char *s)
{
   struct lexer_range   *range;

   range              = _lexer_rangearray_reset_and_reserve( &t->ranges);
   range->start       = s;
   t->extra_newlines  = 0;
   return( range);
}


//
// used for continuation lines. As a continuation also implies a linefeed
// and we need to keep track of them for error messages, we can't optimize
// empty ranges away.
//
static inline struct lexer_range *
   _lexer_token_split( struct lexer_token *t, char *s1, char *s2)
{
   struct lexer_range   *range;

   range = _lexer_rangearray_get_last( &t->ranges);
#if 0
   if( range->start == s1)
   {
      range->start = s2;
      return( range);
   }

   //
   // If the first range would be empty, then reuse it ?
   // This would probably suck for reconstitution of original source though
   // We allow start == s1 for <EOL>\<EOL>
   //
   assert( range->start < s1);
#endif
   range->end   = s1;

   range        = _lexer_rangearray_reserve( &t->ranges);
   range->start = s2;
   return( range);
}


//
// Same as _lexer_token_end, but skips the emptiness test. Valid after
// _lexer_token_start, which always reserves one range: grabbers only add or
// split ranges, none of them removes the last one.
//
static inline struct lexer_range *
   _lexer_token_end_unchecked( struct lexer_token *t, char *s)
{
   struct mulle__structarray   *base;
   struct lexer_range          *range;

   base = &t->ranges._array.base;
   assert( base->_curr != base->_storage);
   range       = (struct lexer_range *) ((char *) base->_curr - base->_sizeof_struct);
   range->end  = s;
   return( range);
}


static inline struct lexer_range *
   _lexer_token_end( struct lexer_token *t, char *s)
{
   struct lexer_range   *range;

   range = _lexer_rangearray_get_last( &t->ranges);
#if 0
   if( s != range->start)
   {
#endif
      range->end = s;
      return( range);
#if 0
   }
   _lexer_rangearray_remove_last( &t->ranges);
   return( lexer_rangearray_get_last( &t->ranges));
#endif
}



static inline size_t   _lexer_token_get_length( struct lexer_token *t)
{
   return( _lexer_rangearray_get_length( &t->ranges));
}


static inline size_t   _lexer_token_get_bytes( struct lexer_token *t,
                                               char *dst,
                                               size_t max)
{
   return( _lexer_rangearray_get_bytes( &t->ranges, dst, max));
}


static inline int  _lexer_token_get_byte( struct lexer_token *t, unsigned int i)
{
   return( _lexer_rangearray_get_byte( &t->ranges, i));
}


static inline int  _lexer_token_is_single_byte_no_continuations( struct lexer_token *t)
{
   return( _lexer_rangearray_is_single_byte_no_continuations( &t->ranges));
}


static inline  int  _lexer_token_is_eof( struct lexer_token *t)
{
   return( t->code == lexer_eof);
}


static inline  int  lexer_token_is_eof( struct lexer_token *t)
{
   return( t ? _lexer_token_is_eof( t) : 1);    // 1 or ???
}


static inline void  _lexer_token_copy( struct lexer_token *dst,
                                       struct lexer_token *src,
                                       struct mulle_allocator *allocator)
{
   size_t                              n;
   struct lexer_rangearrayenumerator   rover;
   struct lexer_range                  range;

   dst->code   = src->code;
   dst->extra_newlines = src->extra_newlines;
   n             = _lexer_rangearray_get_count( &src->ranges);
   if( ! n)
   {
      memset( &dst->ranges, 0, sizeof( struct lexer_rangearray));
      return;
   }

   _lexer_rangearray_init( &dst->ranges, n, allocator);
   rover = lexer_rangearray_enumerate( &src->ranges);
   while( _lexer_rangearrayenumerator_next( &rover, &range))
      _lexer_rangearray_add( &dst->ranges, range);
   lexer_rangearrayenumerator_done( &rover);
}


size_t   lexer_token_c_string_description( struct lexer_token *t,
                                           char *buf,
                                           size_t length);

#endif
