//
//  lexer-filetoken.h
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
