//
//  lexer-private.h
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



#ifndef mulle_bitoperations_h__
# error "#include mulle_bitoperations.h before lexer-private.h"
#endif
/*
 *
 */
// 0x0D  00001101  // CR
// 0x0A  00001010  // LF
// 0x09  00001001  // TAB
// 0x20  00100000  // ' '
// 0x22  00100010  // '"'
// 0x27  00100111  // '\''
// 0x2F  00101111  // '/'
// ideas:
// if 0xD0 matches anything it isn't interesting except '\\'

// 0x5C  01011100  // '\\'

// 0x3F  00111111  // '?'  -- do not support

// conversely this matches a lot of punctuation and operators, but not
// A-Za-z0-9
static inline uint32_t   mulle_uint32_contains_no_cpp_chars( uint32_t v)
{
   return( ! (_mulle_uint32_contains_uint8_zero( v & 0xD0D0D0D0ULL) ||
              _mulle_uint32_contains_uint8_eq( v, '\\')));}


static inline uint64_t   mulle_uint64_contains_no_cpp_chars( uint64_t v)
{
   return( ! (_mulle_uint64_contains_uint8_zero( v & 0xD0D0D0D0D0D0D0D0ULL) ||
              _mulle_uint64_contains_uint8_eq( v, '\\')));
}


static inline uintptr_t   mulle_uintptr_contains_no_cpp_chars( uintptr_t v)
{
   if( sizeof( uintptr_t) == sizeof( uint32_t))
      return( mulle_uint32_contains_no_cpp_chars( v));
   return( mulle_uint64_contains_no_cpp_chars( v));
}


/*
 *
 */
static inline int   mulle_uintptr_is_aligned_pointer( void *s)
{
   return( ! ((uintptr_t) s & (alignof( uintptr_t) - 1)));
}


static inline uintptr_t   mulle_uintptr_aligned( uintptr_t l)
{
   return( l & ~( alignof( uintptr_t) - 1));
}


static inline void   *mulle_uintptr_aligned_pointer( void *l)
{
   return( (void *) mulle_uintptr_aligned( (uintptr_t) l));
}


// can be l, if its already aligned
static inline void   *mulle_uintptr_next_aligned_pointer( void *l)
{
   return( (void *) mulle_uintptr_aligned( (uintptr_t) l + (alignof( uintptr_t) - 1)));
}


/*
 *
 */
static inline int   mulle_cpp_lexer_peek_slow( struct mulle_cpp_lexer *l)
{
   if( l->s_curr >= l->file_end)
      return( -1);
   return( *l->s_curr);
}


static inline int  mulle_cpp_lexer_can_go_fast( struct mulle_cpp_lexer *l, void *s)
{
   return( mulle_uintptr_is_aligned_pointer( s) &&
           (uintptr_t *) s < l->f_sentinel);
}


static inline void  mulle_cpp_lexer_go_fast( struct mulle_cpp_lexer *l, void *s)
{
   assert( mulle_uintptr_is_aligned_pointer( s));

   l->f_curr = s;
}


static inline void   mulle_cpp_lexer_go_slow( struct mulle_cpp_lexer *l, void *s)
{
   l->s_curr = s;
}


