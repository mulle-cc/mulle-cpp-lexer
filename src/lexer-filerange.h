//
//  lexer-filerange.h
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

#ifndef mulle_cpp_lexer_filerange_h__
#define mulle_cpp_lexer_filerange_h__

#include "include.h"

#include <stdint.h>

//
// We want to use different kind of lexer range sizes to store the
// range as we would like to persist them and also to just use less memory.
// We'd like to support 64 bit, but expect 99% use of mulle_cpp_lexer_filerange_16 and
// 0.99% use of mulle_cpp_lexer_filerange_32 (think of all the headers!)
//
// As we mmap ahead of time, we know the size of the file in advance so its
// simple to pick the proper range
//
struct mulle_cpp_lexer_filerange64
{
   uint64_t   start;
   uint64_t   end;
};


struct mulle_cpp_lexer_filerange32
{
   uint32_t   start;
   uint32_t   end;
};


struct mulle_cpp_lexer_filerange16
{
   uint16_t   start;
   uint16_t   end;
};



static inline struct mulle_cpp_lexer_filerange64
   mulle_cpp_lexer_filerange64_make( uint64_t start, uint64_t end)
{
   assert( end >= start);
   return( (struct mulle_cpp_lexer_filerange64) { .start = start, .end = end });
}


static inline struct mulle_cpp_lexer_filerange32
   mulle_cpp_lexer_filerange32_make( uint32_t start, uint32_t end)
{
   assert( end >= start);
   return( (struct mulle_cpp_lexer_filerange32) { .start = start, .end = end });
}


static inline struct mulle_cpp_lexer_filerange16
   mulle_cpp_lexer_filerange16_make( uint16_t start, uint16_t end)
{
   assert( end >= start);
   return( (struct mulle_cpp_lexer_filerange16) { .start = start, .end = end });
}

//
// The idea is, that we have an inexhaustible array of mulle_cpp_lexer_filerange
//
// A token can be composed of multiple ranges. The lexer will allocate ranges
// an inexhaustible array with increasing indexes. So if a token needs 5
// mulle_cpp_lexer_fileranges , and 8 have already been allocated, we can store the
// mulle_range [ 8, 5] in the token. But for those we also would like to
//

#endif

