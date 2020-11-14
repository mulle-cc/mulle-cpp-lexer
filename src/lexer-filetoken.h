#ifndef lexer_filetoken_h__
#define lexer_filetoken_h__

#include "include.h"

#include "lexer-types.h"
#include "lexer-filerange.h"

#include <stdint.h>


//
// The currently parsed token, together with opcode this is what you
// want to inspect on callback. This is an experiment to store the
// lexer_fileranges as offsets for file_start. This has the advantage, that
// one can save the lexer_fileranges and resume parsing with a changed
// file_start. But are we ever going to do that ?
//
// TODO: Move extra_newlines into own storage array so we can fetch them if
// opcode is lexer_ignored/multiline
//
struct lexer_filetoken64
{
   uint64_t         n_ranges;
   lexer_opcode_t   opcode;
};


struct lexer_filetoken32
{
   uint32_t         n_ranges;
   lexer_opcode_t   opcode;
};


struct lexer_filetoken16
{
   uint16_t         n_ranges;
   lexer_opcode_t   opcode;
};


#if 0
static inline void
   lexer_filetoken16_set_newlines( struct lexer_filetoken16 *t, uint64_t extra_newlines)
{
   t->extra_newlines = (uint16_t) extra_newlines;
}

static inline void
   lexer_filetoken32_set_newlines( struct lexer_filetoken32 *t, uint64_t extra_newlines)
{
   t->extra_newlines = (uint32_t) extra_newlines;
}


static inline void
   lexer_filetoken64_set_newlines( struct lexer_filetoken64 *t, uint64_t extra_newlines)
{
   t->extra_newlines = (uint64_t) extra_newlines;
}
#endif

#endif
