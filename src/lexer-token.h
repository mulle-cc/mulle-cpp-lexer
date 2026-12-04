//
//  lexer-token.h
//  mulle-cpp-lexer
//
//  Copyright (c) 2026 Nat! - Mulle kybernetiK.
//  All rights reserved.
//
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//
//  Redistributions of source code must retain the above copyright notice, this
//  list of conditions and the following disclaimer.
//
//  Redistributions in binary form must reproduce the above copyright notice,
//  this list of conditions and the following disclaimer in the documentation
//  and/or other materials provided with the distribution.
//
//  Neither the name of Mulle kybernetiK nor the names of its contributors
//  may be used to endorse or promote products derived from this software
//  without specific prior written permission.
//
//  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
//  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
//  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
//  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
//  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
//  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
//  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
//  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
//  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
//  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
//  POSSIBILITY OF SUCH DAMAGE.
//

#ifndef mulle_cpp_lexer_token_h__
#define mulle_cpp_lexer_token_h__

#include "lexer-types.h"
#include "lexer-range.h"

#include <stdint.h>
#include <setjmp.h>


// If a token spans multiple lines (has extra_newlines), the number of lines is the
// number of continuations (mulle_cpp_lexer_ranges). The number of extra_newlines contained is
// that number minus 1.
//
// The only tokens that have extra_newlines but no continuation is
// { multiline, mulle_cpp_lexer_ignored }.
// It therefore must remember the number of extra_newlines contained, all other
// tokens don't.
//
struct mulle_cpp_lexer_multiline
{
   struct mulle_cpp_lexer_range        range;
};


struct mulle_cpp_lexer_token
{
   mulle_cpp_lexer_code_t              code;
   struct mulle_cpp_lexer_rangearray   ranges;
   uintptr_t                 extra_newlines;  // only valid for mulle_cpp_lexer_ignored/multiline
};


static inline void   _mulle_cpp_lexer_token_init( struct mulle_cpp_lexer_token *t,
                                        struct mulle_allocator *allocator)
{
   _mulle_cpp_lexer_rangearray_init( &t->ranges, 256, allocator);

   t->extra_newlines = 0;
   t->code = mulle_cpp_lexer_unknown;
}

static inline void   _mulle_cpp_lexer_token_done( struct mulle_cpp_lexer_token *t)
{
   _mulle_cpp_lexer_rangearray_done( &t->ranges);
}


//static inline struct mulle_allocator  *_mulle_cpp_lexer_token_get_allocator( struct mulle_cpp_lexer *l)
//{
//   return( _mulle_cpp_lexer_rangearray_get_allocator( &l->ranges));
//}

static inline enum mulle_cpp_lexer_state   _mulle_cpp_lexer_token_get_state( struct mulle_cpp_lexer_token *t)
{
   assert( t->code < 32);
   return( t->code);
}


static inline mulle_cpp_lexer_code_t   _mulle_cpp_lexer_token_get_code( struct mulle_cpp_lexer_token *t)
{
   return( t->code);
}


// not super happy of those being here
static inline int   mulle_cpp_lexer_code_has_hash( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_is_identifier( code));
}

static inline int   mulle_cpp_lexer_code_has_extra_newlines( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_is_ignored_or_multiline_comment( code));
}

static inline int   _mulle_cpp_lexer_token_has_extra_newlines( struct mulle_cpp_lexer_token *t)
{
   return( mulle_cpp_lexer_code_is_ignored_or_multiline_comment( t->code));
}

static inline uintptr_t   _mulle_cpp_lexer_token_get_extra_newlines( struct mulle_cpp_lexer_token *t)
{
   assert( _mulle_cpp_lexer_token_has_extra_newlines( t));
   return( t->extra_newlines);
}


static inline uintptr_t   _mulle_cpp_lexer_token_get_newlines( struct mulle_cpp_lexer_token *t)
{
   if( _mulle_cpp_lexer_token_has_extra_newlines( t))
      return( t->extra_newlines);

   assert( _mulle_cpp_lexer_rangearray_get_count( &t->ranges));
   return( _mulle_cpp_lexer_rangearray_get_count( &t->ranges) - 1);
}


static inline mulle_cpp_lexer_code_t   mulle_cpp_lexer_token_get_code( struct mulle_cpp_lexer_token *t)
{
   return( t ? t->code : mulle_cpp_lexer_eof);
}


static inline int   _mulle_cpp_lexer_token_is_space_or_comment( struct mulle_cpp_lexer_token *t)
{
   return( mulle_cpp_lexer_code_is_space_or_comment( t->code));
}


static inline int   _mulle_cpp_lexer_token_is_space( struct mulle_cpp_lexer_token *t)
{
   return( mulle_cpp_lexer_code_is_space( t->code));
}


static inline int   mulle_cpp_lexer_token_is_space( struct mulle_cpp_lexer_token *t)
{
   return( t  ? _mulle_cpp_lexer_token_is_space( t) : 0);
}


static inline int   _mulle_cpp_lexer_token_is_identifier( struct mulle_cpp_lexer_token *t)
{
   return( mulle_cpp_lexer_code_is_identifier( t->code));
}


static inline int   mulle_cpp_lexer_token_is_identifier( struct mulle_cpp_lexer_token *t)
{
   return( t  ? _mulle_cpp_lexer_token_is_identifier( t) : 0);
}



static inline int   _mulle_cpp_lexer_token_has_hash( struct mulle_cpp_lexer_token *t)
{
   return( mulle_cpp_lexer_code_is_identifier( t->code));
}



static inline struct mulle_cpp_lexer_rangearray   *
   _mulle_cpp_lexer_token_get_rangearray( struct mulle_cpp_lexer_token *t)
{
   return( &t->ranges);
}


static inline void   _mulle_cpp_lexer_token_add( struct mulle_cpp_lexer_token *t,
                                       struct mulle_cpp_lexer_range range)
{
   _mulle_cpp_lexer_rangearray_add( &t->ranges, range);
}


static inline void   _mulle_cpp_lexer_token_reset( struct mulle_cpp_lexer_token *t)
{
   _mulle_cpp_lexer_rangearray_reset( &t->ranges);
}


static inline size_t   _mulle_cpp_lexer_token_get_rangearray_count( struct mulle_cpp_lexer_token *t)
{
   return( _mulle_cpp_lexer_rangearray_get_count( &t->ranges));
}


static inline int
   _mulle_cpp_lexer_token_rangearray_memeq( struct mulle_cpp_lexer_token *t,
                                  void *other,
                                  size_t other_len)
{
   return( _mulle_cpp_lexer_rangearray_memeq( &t->ranges, other, other_len));
}



static inline struct mulle_cpp_lexer_range *
   _mulle_cpp_lexer_token_start( struct mulle_cpp_lexer_token *t, char *s)
{
   struct mulle_cpp_lexer_range   *range;

   range              = _mulle_cpp_lexer_rangearray_reset_and_reserve( &t->ranges);
   range->start       = s;
   t->extra_newlines  = 0;
   return( range);
}


//
// used for continuation lines. As a continuation also implies a linefeed
// and we need to keep track of them for error messages, we can't optimize
// empty ranges away.
//
static inline struct mulle_cpp_lexer_range *
   _mulle_cpp_lexer_token_split( struct mulle_cpp_lexer_token *t, char *s1, char *s2)
{
   struct mulle_cpp_lexer_range   *range;

   range = _mulle_cpp_lexer_rangearray_get_last( &t->ranges);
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

   range        = _mulle_cpp_lexer_rangearray_reserve( &t->ranges);
   range->start = s2;
   return( range);
}


//
// Same as _mulle_cpp_lexer_token_end, but skips the emptiness test. Valid after
// _mulle_cpp_lexer_token_start, which always reserves one range: grabbers only add or
// split ranges, none of them removes the last one.
//
static inline struct mulle_cpp_lexer_range *
   _mulle_cpp_lexer_token_end_unchecked( struct mulle_cpp_lexer_token *t, char *s)
{
   struct mulle__structarray   *base;
   struct mulle_cpp_lexer_range          *range;

   base = &t->ranges._array.base;
   assert( base->_curr != base->_storage);
   range       = (struct mulle_cpp_lexer_range *) ((char *) base->_curr - base->_sizeof_struct);
   range->end  = s;
   return( range);
}


static inline struct mulle_cpp_lexer_range *
   _mulle_cpp_lexer_token_end( struct mulle_cpp_lexer_token *t, char *s)
{
   struct mulle_cpp_lexer_range   *range;

   range = _mulle_cpp_lexer_rangearray_get_last( &t->ranges);
#if 0
   if( s != range->start)
   {
#endif
      range->end = s;
      return( range);
#if 0
   }
   _mulle_cpp_lexer_rangearray_remove_last( &t->ranges);
   return( mulle_cpp_lexer_rangearray_get_last( &t->ranges));
#endif
}



static inline size_t   _mulle_cpp_lexer_token_get_length( struct mulle_cpp_lexer_token *t)
{
   return( _mulle_cpp_lexer_rangearray_get_length( &t->ranges));
}


static inline size_t   _mulle_cpp_lexer_token_get_bytes( struct mulle_cpp_lexer_token *t,
                                               char *dst,
                                               size_t max)
{
   return( _mulle_cpp_lexer_rangearray_get_bytes( &t->ranges, dst, max));
}


static inline int  _mulle_cpp_lexer_token_get_byte( struct mulle_cpp_lexer_token *t, unsigned int i)
{
   return( _mulle_cpp_lexer_rangearray_get_byte( &t->ranges, i));
}


static inline int  _mulle_cpp_lexer_token_is_single_byte_no_continuations( struct mulle_cpp_lexer_token *t)
{
   return( _mulle_cpp_lexer_rangearray_is_single_byte_no_continuations( &t->ranges));
}


static inline  int  _mulle_cpp_lexer_token_is_eof( struct mulle_cpp_lexer_token *t)
{
   return( t->code == mulle_cpp_lexer_eof);
}


static inline  int  mulle_cpp_lexer_token_is_eof( struct mulle_cpp_lexer_token *t)
{
   return( t ? _mulle_cpp_lexer_token_is_eof( t) : 1);    // 1 or ???
}


static inline void  _mulle_cpp_lexer_token_copy( struct mulle_cpp_lexer_token *dst,
                                       struct mulle_cpp_lexer_token *src,
                                       struct mulle_allocator *allocator)
{
   size_t                              n;
   struct mulle_cpp_lexer_rangearrayenumerator   rover;
   struct mulle_cpp_lexer_range                  range;

   dst->code   = src->code;
   dst->extra_newlines = src->extra_newlines;
   n             = _mulle_cpp_lexer_rangearray_get_count( &src->ranges);
   if( ! n)
   {
      memset( &dst->ranges, 0, sizeof( struct mulle_cpp_lexer_rangearray));
      return;
   }

   _mulle_cpp_lexer_rangearray_init( &dst->ranges, n, allocator);
   rover = mulle_cpp_lexer_rangearray_enumerate( &src->ranges);
   while( _mulle_cpp_lexer_rangearrayenumerator_next( &rover, &range))
      _mulle_cpp_lexer_rangearray_add( &dst->ranges, range);
   mulle_cpp_lexer_rangearrayenumerator_done( &rover);
}


size_t   mulle_cpp_lexer_token_c_string_description( struct mulle_cpp_lexer_token *t,
                                           struct mulle_buffer *buf);

#endif
