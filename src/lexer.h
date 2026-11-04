#ifndef lexer_h__
#define lexer_h__

#include "lexer-token.h"

#include <stdint.h>
#include <setjmp.h>

//
// can be provided on command line by -Dlexer_sel_t="char *"
//
#ifndef lexer_sel_t
# ifdef __APPLE__
#  define  lexer_sel_t   void *
# else
#  define lexer_sel_t    uint32_t
# endif
#endif

struct lexer;

typedef void   lexer_callback( void *, lexer_sel_t, struct lexer *);

// Dealing with extra_newlines.
//
// An interesting EOL (non-hidden) for cpp(non-continuation) can only
// be part of:
//
//    lexer_newline, lexer_eol_comment
//
// Multiline comment and all other tokens can contain extra_newlines as well.
// These are hidden by continuation handling and are represented by the
// ranges of a token.
//
struct lexer
{
   //
   // The token as its being parsed (keep in first position)
   // The lexer ranges in the token are private memory, which you need to copy,
   // if you want to keep hold of them . The strings being pointed to by the
   // ranges are not managed by the lexer though.
   //
   struct lexer_token     token;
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
   lexer_callback         *output;
   void                   *output_self;
   lexer_sel_t            output_sel;  // different for APPLE/MulleObjC

   // more internal lexer  state
   enum lexer_state       (*functions[ n_lexer_states])( struct lexer *);
   enum lexer_state       next_state;

   // get out of the lexer so
   jmp_buf                env;
   uint32_t               longjmp_on_eof;
   void                   *userinfo;

   char                   debug; // only queried, if defined( DEBUG)
   char                   keeps_string_backslash;   //used for include
   char                   parses_lozenge_string;   //used for include
};


void   lexer_init( struct lexer *l, char *s, size_t length,
                   struct mulle_allocator *allocator);

static inline void   lexer_init_data( struct lexer *l,
                                      struct mulle_utf8data data,
                                      struct mulle_allocator *allocator)
{
   lexer_init( l, data.characters, data.length, allocator);
}


int    lexer_loop( struct lexer *l);
void   lexer_done( struct lexer *l);

struct lexer_token   *_lexer_next( struct lexer *l);


// so undecided what I prefer :)
static inline struct lexer_token   *_lexer_next_token( struct lexer *l)
{
   return( _lexer_next( l));
}


static inline struct lexer_token   *lexer_next_token( struct lexer *l)
{
   if( l)
      return( _lexer_next( l));
   return( NULL);
}


void   _lexer_trace_token( struct lexer *l, FILE *fp);


static inline void   _lexer_set_ignore_until_cpp( struct lexer *l)
{
   l->next_state = lexer_ignored;
}


static inline void   _lexer_unset_ignore_until_cpp( struct lexer *l)
{
   l->next_state = lexer_unknown;
}


static inline int   _lexer_is_logical_line_end( struct lexer *l)
{
   return( lexer_code_is_newline( l->token.code) ||
           lexer_code_is_eof( l->token.code));

}


static inline int   _lexer_is_eof( struct lexer *l)
{
   return( lexer_code_is_eof( l->token.code));
}


static inline int   _lexer_is_space( struct lexer *l)
{
   return( lexer_code_is_space( l->token.code));
}


static inline int   _lexer_is_space_or_comment( struct lexer *l)
{
   return( lexer_code_is_space_or_comment( l->token.code));
}


static inline int   _lexer_is_string( struct lexer *l)
{
   return( lexer_code_is_string( l->token.code));
}


static inline int   _lexer_is_lozenge_string( struct lexer *l)
{
   return( lexer_code_is_lozenge_string( l->token.code));
}


static inline int   _lexer_is_identifier( struct lexer *l)
{
   return( lexer_code_is_identifier( l->token.code));
}


static inline int   _lexer_has_hash( struct lexer *l)
{
   return( _lexer_token_has_hash( &l->token));
}


static inline int   _lexer_has_extra_newlines( struct lexer *l)
{
   return( _lexer_token_has_extra_newlines( &l->token));
}


static inline int   _lexer_get_extra_newlines( struct lexer *l)
{
   return( _lexer_token_get_extra_newlines( &l->token));

}

static inline lexer_code_t   _lexer_get_code( struct lexer *l)
{
   return( _lexer_token_get_code( &l->token));
}

// this is the token start line
static inline uintptr_t   _lexer_get_start_line( struct lexer *l)
{
   return( l->line - l->token.extra_newlines);
}


static inline uintptr_t   _lexer_get_current_line( struct lexer *l)
{
   return( l->line);
}


static inline void   _lexer_set_current_line( struct lexer *l, uintptr_t line)
{
   l->line = line;
}


static inline int   _lexer_is_debug( struct lexer *l)
{
   return( l->debug);
}


static inline void   _lexer_set_debug( struct lexer *l, int flag)
{
   l->debug = flag;
}


static inline void   _lexer_set_parses_lozenge_string( struct lexer *l, int flag)
{
   l->parses_lozenge_string = flag ? 1 :  0;
}


static inline int   _lexer_parses_lozenge_string( struct lexer *l)
{
   return( l->parses_lozenge_string);
}


static inline void   _lexer_set_keeps_string_backslash( struct lexer *l, int flag)
{
   l->keeps_string_backslash = flag ? 1 : 0;
}


static inline int   _lexer_keeps_string_backslash( struct lexer *l)
{
   return( l->keeps_string_backslash);
}


//
// 0: don't jump
// 1 :jump/set by lexer_loop!
//
static inline void   _lexer_set_longjmp_on_eof( struct lexer *l, int flag)
{
   l->longjmp_on_eof = flag ? 1 : 0;
}


static inline int    _lexer_does_longjmp_on_eof( struct lexer *l)
{
   return( l->longjmp_on_eof);
}


static inline struct lexer_token   *_lexer_get_token( struct lexer *l)
{
   return( &l->token);
}


static inline struct lexer_rangearray  *_lexer_get_ranges( struct lexer *l)
{
   return( &l->token.ranges);
}


static inline int   _lexer_is_single_byte_no_continuations( struct lexer *l)
{
   return( _lexer_token_is_single_byte_no_continuations( &l->token));
}


static inline int   _lexer_has_continuations( struct lexer *l)
{
   struct lexer_rangearray  *ranges;

   ranges = _lexer_get_ranges( l);
   return( _lexer_rangearray_get_count( ranges) > 1);
}


static inline uintptr_t    _lexer_get_hash( struct lexer *l)
{
   // otherwise the hash is invalid and must not be queried
   assert( _lexer_is_identifier( l));
   return( l->hash);
}


static inline void   *_lexer_get_userinfo( struct lexer *l)
{
   return( &l->userinfo);
}


static inline void   _lexer_set_userinfo( struct lexer *l, void *userinfo)
{
   l->userinfo = userinfo;
}


// TODO: since lexer token is always the same, we
static inline void   _lexer_perform_callback( struct lexer *l)
{
   assert( l->token.code != lexer_unknown);
   (*l->output)( l->output_self, l->output_sel, l);
}


static inline void   _lexer_set_callback( struct lexer *l,
                                          lexer_callback *callback,
                                          void *self,
                                          lexer_sel_t sel)
{
   l->output      = callback;
   l->output_self = self;
   l->output_sel  = sel;
}

int   lexer_read( struct lexer *l, char *filename);
int   lexer_write( struct lexer *l, char *filename);


static inline uintptr_t
   _lexer_get_token_bytelength( struct lexer *l)
{
   return( _lexer_token_get_length( &l->token));
}


static inline size_t
   _lexer_get_token_bytes( struct lexer *l, char *dst, size_t max)
{
   return( _lexer_token_get_bytes( &l->token, dst, max));
}


static inline int   _lexer_get_token_byte( struct lexer *l, unsigned int i)
{
   return(  _lexer_token_get_byte( &l->token, i));
}

// not used ciurr
MULLE_C_NO_RETURN
static inline void   lexer_fatal( struct lexer *l)
{
   longjmp( l->env, 1); // -> -1
}

#endif
