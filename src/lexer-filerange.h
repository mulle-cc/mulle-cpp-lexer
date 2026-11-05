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

