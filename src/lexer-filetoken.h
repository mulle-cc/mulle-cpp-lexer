#ifndef mulle_cpp_lexer_filetoken_h__
#define mulle_cpp_lexer_filetoken_h__

#include "include.h"

#include "lexer-types.h"
#include "lexer-filerange.h"

#include <stdint.h>


//
// The currently parsed token, together with code this is what you
// want to inspect on callback. This is an experiment to store the
// mulle_cpp_lexer_fileranges as offsets for file_start. This has the advantage, that
// one can save the mulle_cpp_lexer_fileranges and resume parsing with a changed
// file_start. But are we ever going to do that ?
//
// TODO: Move extra_newlines into own storage array so we can fetch them if
// code is mulle_cpp_lexer_ignored/multiline
//
struct mulle_cpp_lexer_filetoken64
{
   uint64_t         n_ranges;
   mulle_cpp_lexer_code_t   code;
};


struct mulle_cpp_lexer_filetoken32
{
   uint32_t         n_ranges;
   mulle_cpp_lexer_code_t   code;
};


struct mulle_cpp_lexer_filetoken16
{
   uint16_t         n_ranges;
   mulle_cpp_lexer_code_t   code;
};


#if 0
static inline void
   mulle_cpp_lexer_filetoken16_set_newlines( struct mulle_cpp_lexer_filetoken16 *t, uint64_t extra_newlines)
{
   t->extra_newlines = (uint16_t) extra_newlines;
}

static inline void
   mulle_cpp_lexer_filetoken32_set_newlines( struct mulle_cpp_lexer_filetoken32 *t, uint64_t extra_newlines)
{
   t->extra_newlines = (uint32_t) extra_newlines;
}


static inline void
   mulle_cpp_lexer_filetoken64_set_newlines( struct mulle_cpp_lexer_filetoken64 *t, uint64_t extra_newlines)
{
   t->extra_newlines = (uint64_t) extra_newlines;
}
#endif

#endif
