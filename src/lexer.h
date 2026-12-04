//
//  lexer.h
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

#ifndef mulle_cpp_lexer_h__
#define mulle_cpp_lexer_h__

#include "lexer-token.h"

#include <stdint.h>
#include <setjmp.h>

//
// can be provided on command line by -Dlexer_sel_t="char *"
//
#ifndef mulle_cpp_lexer_sel_t
# ifdef __APPLE__
#  define  mulle_cpp_lexer_sel_t   void *
# else
#  define mulle_cpp_lexer_sel_t    uint32_t
# endif
#endif

struct mulle_cpp_lexer;

typedef void   mulle_cpp_lexer_callback( void *, mulle_cpp_lexer_sel_t, struct mulle_cpp_lexer *);

//
// Lexer modes.
//
// The lexer is a C lexer by default. A mode bit opts in to tokens that C does
// not have, so that C preprocessing never changes underneath a caller:
//
//   mulle_cpp_lexer_mode_caret_caret   `^^` is one token (GLSL logical xor),
//                                      C keeps lexing it as two `^`
//
enum mulle_cpp_lexer_mode
{
   mulle_cpp_lexer_mode_default     = 0x0000,
   mulle_cpp_lexer_mode_caret_caret = 0x0001
};

// Dealing with extra_newlines.
//
// An interesting EOL (non-hidden) for cpp(non-continuation) can only
// be part of:
//
//    mulle_cpp_lexer_newline, mulle_cpp_lexer_eol_comment
//
// Multiline comment and all other tokens can contain extra_newlines as well.
// These are hidden by continuation handling and are represented by the
// ranges of a token.
//
struct mulle_cpp_lexer
{
   //
   // The token as its being parsed (keep in first position)
   // The lexer ranges in the token are private memory, which you need to copy,
   // if you want to keep hold of them . The strings being pointed to by the
   // ranges are not managed by the lexer though.
   //
   struct mulle_cpp_lexer_token     token;
   uintptr_t              hash;  // valid if token.code is indentifier

   uintptr_t              line;

   // the buffer we are fast parsing
   uintptr_t              *f_curr;
   uintptr_t              *f_sentinel;

   // the buffer we are slow parsing
   char           *s_curr;
   // uint8_t              *s_sentinel;  // same as file_end

   // the complete buffer from start to end
   char           *file_start;
   char           *file_end;

   // callback for tokens
   mulle_cpp_lexer_callback         *output;
   void                   *output_self;
   mulle_cpp_lexer_sel_t            output_sel;  // different for APPLE/MulleObjC

   // more internal lexer  state
   enum mulle_cpp_lexer_state       (*functions[ n_mulle_cpp_lexer_states])( struct mulle_cpp_lexer *);
   enum mulle_cpp_lexer_state       next_state;

   // get out of the lexer so
   jmp_buf                env;
   uint32_t               longjmp_on_eof;
   void                   *userinfo;

   char                   debug; // only queried, if defined( DEBUG)
   char                   keeps_string_backslash;   //used for include
   char                   parses_lozenge_string;   //used for include
   enum mulle_cpp_lexer_mode   mode;   // non-C tokens, see mulle_cpp_lexer_mode
};


void   mulle_cpp_lexer_init( struct mulle_cpp_lexer *l, char *s, size_t length,
                   struct mulle_allocator *allocator);

static inline void   mulle_cpp_lexer_init_data( struct mulle_cpp_lexer *l,
                                      struct mulle_utf8data data,
                                      struct mulle_allocator *allocator)
{
   mulle_cpp_lexer_init( l, data.characters, data.length, allocator);
}


int    mulle_cpp_lexer_loop( struct mulle_cpp_lexer *l);
void   mulle_cpp_lexer_done( struct mulle_cpp_lexer *l);

struct mulle_cpp_lexer_token   *_mulle_cpp_lexer_next( struct mulle_cpp_lexer *l);


// so undecided what I prefer :)
static inline struct mulle_cpp_lexer_token   *_mulle_cpp_lexer_next_token( struct mulle_cpp_lexer *l)
{
   return( _mulle_cpp_lexer_next( l));
}


static inline struct mulle_cpp_lexer_token   *mulle_cpp_lexer_next_token( struct mulle_cpp_lexer *l)
{
   if( l)
      return( _mulle_cpp_lexer_next( l));
   return( NULL);
}


void   _mulle_cpp_lexer_trace_token( struct mulle_cpp_lexer *l, FILE *fp);


static inline void   _mulle_cpp_lexer_set_ignore_until_cpp( struct mulle_cpp_lexer *l)
{
   l->next_state = mulle_cpp_lexer_ignored;
}


static inline void   _mulle_cpp_lexer_unset_ignore_until_cpp( struct mulle_cpp_lexer *l)
{
   l->next_state = mulle_cpp_lexer_unknown;
}


static inline int   _mulle_cpp_lexer_is_logical_line_end( struct mulle_cpp_lexer *l)
{
   return( mulle_cpp_lexer_code_is_newline( l->token.code) ||
           mulle_cpp_lexer_code_is_eof( l->token.code));

}


static inline int   _mulle_cpp_lexer_is_eof( struct mulle_cpp_lexer *l)
{
   return( mulle_cpp_lexer_code_is_eof( l->token.code));
}


static inline int   _mulle_cpp_lexer_is_space( struct mulle_cpp_lexer *l)
{
   return( mulle_cpp_lexer_code_is_space( l->token.code));
}


static inline int   _mulle_cpp_lexer_is_space_or_comment( struct mulle_cpp_lexer *l)
{
   return( mulle_cpp_lexer_code_is_space_or_comment( l->token.code));
}


static inline int   _mulle_cpp_lexer_is_string( struct mulle_cpp_lexer *l)
{
   return( mulle_cpp_lexer_code_is_string( l->token.code));
}


static inline int   _mulle_cpp_lexer_is_lozenge_string( struct mulle_cpp_lexer *l)
{
   return( mulle_cpp_lexer_code_is_lozenge_string( l->token.code));
}


static inline int   _mulle_cpp_lexer_is_identifier( struct mulle_cpp_lexer *l)
{
   return( mulle_cpp_lexer_code_is_identifier( l->token.code));
}


static inline int   _mulle_cpp_lexer_has_hash( struct mulle_cpp_lexer *l)
{
   return( _mulle_cpp_lexer_token_has_hash( &l->token));
}


static inline int   _mulle_cpp_lexer_has_extra_newlines( struct mulle_cpp_lexer *l)
{
   return( _mulle_cpp_lexer_token_has_extra_newlines( &l->token));
}


static inline int   _mulle_cpp_lexer_get_extra_newlines( struct mulle_cpp_lexer *l)
{
   return( _mulle_cpp_lexer_token_get_extra_newlines( &l->token));

}

static inline mulle_cpp_lexer_code_t   _mulle_cpp_lexer_get_code( struct mulle_cpp_lexer *l)
{
   return( _mulle_cpp_lexer_token_get_code( &l->token));
}

// this is the token start line
static inline uintptr_t   _mulle_cpp_lexer_get_start_line( struct mulle_cpp_lexer *l)
{
   return( l->line - l->token.extra_newlines);
}


static inline uintptr_t   _mulle_cpp_lexer_get_current_line( struct mulle_cpp_lexer *l)
{
   return( l->line);
}


static inline void   _mulle_cpp_lexer_set_current_line( struct mulle_cpp_lexer *l, uintptr_t line)
{
   l->line = line;
}


static inline int   _mulle_cpp_lexer_is_debug( struct mulle_cpp_lexer *l)
{
   return( l->debug);
}


static inline void   _mulle_cpp_lexer_set_debug( struct mulle_cpp_lexer *l, int flag)
{
   l->debug = flag;
}


static inline void   _mulle_cpp_lexer_set_parses_lozenge_string( struct mulle_cpp_lexer *l, int flag)
{
   l->parses_lozenge_string = flag ? 1 :  0;
}


static inline int   _mulle_cpp_lexer_parses_lozenge_string( struct mulle_cpp_lexer *l)
{
   return( l->parses_lozenge_string);
}


static inline void   _mulle_cpp_lexer_set_mode( struct mulle_cpp_lexer *l, enum mulle_cpp_lexer_mode mode)
{
   l->mode = mode;
}


static inline enum mulle_cpp_lexer_mode   _mulle_cpp_lexer_get_mode( struct mulle_cpp_lexer *l)
{
   return( l->mode);
}


static inline void   _mulle_cpp_lexer_set_keeps_string_backslash( struct mulle_cpp_lexer *l, int flag)
{
   l->keeps_string_backslash = flag ? 1 : 0;
}


static inline int   _mulle_cpp_lexer_keeps_string_backslash( struct mulle_cpp_lexer *l)
{
   return( l->keeps_string_backslash);
}


//
// 0: don't jump
// 1 :jump/set by mulle_cpp_lexer_loop!
//
static inline void   _mulle_cpp_lexer_set_longjmp_on_eof( struct mulle_cpp_lexer *l, int flag)
{
   l->longjmp_on_eof = flag ? 1 : 0;
}


static inline int    _mulle_cpp_lexer_does_longjmp_on_eof( struct mulle_cpp_lexer *l)
{
   return( l->longjmp_on_eof);
}


static inline struct mulle_cpp_lexer_token   *_mulle_cpp_lexer_get_token( struct mulle_cpp_lexer *l)
{
   return( &l->token);
}


static inline struct mulle_cpp_lexer_rangearray  *_mulle_cpp_lexer_get_ranges( struct mulle_cpp_lexer *l)
{
   return( &l->token.ranges);
}


static inline int   _mulle_cpp_lexer_is_single_byte_no_continuations( struct mulle_cpp_lexer *l)
{
   return( _mulle_cpp_lexer_token_is_single_byte_no_continuations( &l->token));
}


static inline int   _mulle_cpp_lexer_has_continuations( struct mulle_cpp_lexer *l)
{
   struct mulle_cpp_lexer_rangearray  *ranges;

   ranges = _mulle_cpp_lexer_get_ranges( l);
   return( _mulle_cpp_lexer_rangearray_get_count( ranges) > 1);
}


static inline uintptr_t    _mulle_cpp_lexer_get_hash( struct mulle_cpp_lexer *l)
{
   // otherwise the hash is invalid and must not be queried
   assert( _mulle_cpp_lexer_is_identifier( l));
   return( l->hash);
}


static inline void   *_mulle_cpp_lexer_get_userinfo( struct mulle_cpp_lexer *l)
{
   return( &l->userinfo);
}


static inline void   _mulle_cpp_lexer_set_userinfo( struct mulle_cpp_lexer *l, void *userinfo)
{
   l->userinfo = userinfo;
}


// TODO: since lexer token is always the same, we
static inline void   _mulle_cpp_lexer_perform_callback( struct mulle_cpp_lexer *l)
{
   assert( l->token.code != mulle_cpp_lexer_unknown);
   (*l->output)( l->output_self, l->output_sel, l);
}


static inline void   _mulle_cpp_lexer_set_callback( struct mulle_cpp_lexer *l,
                                          mulle_cpp_lexer_callback *callback,
                                          void *self,
                                          mulle_cpp_lexer_sel_t sel)
{
   l->output      = callback;
   l->output_self = self;
   l->output_sel  = sel;
}

int   mulle_cpp_lexer_read( struct mulle_cpp_lexer *l, char *filename);
int   mulle_cpp_lexer_write( struct mulle_cpp_lexer *l, char *filename);


static inline uintptr_t
   _mulle_cpp_lexer_get_token_bytelength( struct mulle_cpp_lexer *l)
{
   return( _mulle_cpp_lexer_token_get_length( &l->token));
}


static inline size_t
   _mulle_cpp_lexer_get_token_bytes( struct mulle_cpp_lexer *l, char *dst, size_t max)
{
   return( _mulle_cpp_lexer_token_get_bytes( &l->token, dst, max));
}


static inline int   _mulle_cpp_lexer_get_token_byte( struct mulle_cpp_lexer *l, unsigned int i)
{
   return(  _mulle_cpp_lexer_token_get_byte( &l->token, i));
}

// not used ciurr
MULLE_C_NO_RETURN
static inline void   mulle_cpp_lexer_fatal( struct mulle_cpp_lexer *l)
{
   longjmp( l->env, 1); // -> -1
}

#endif
