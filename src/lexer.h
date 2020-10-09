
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

// Dealing with newlines.
//
// An interesting EOL (non-hidden) for cpp(non-continuation) can only
// be part of:
//
//    newline, eol_comment
//
// Multiline comment and all other tokens can contain newlines as well.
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
   uintptr_t              hash;  // valid if token.opcode is indentifier

   uintptr_t              line;

   // the buffer we are fast parsing
   uintptr_t              *f_curr;
   uintptr_t              *f_sentinel;

   // the buffer we are slow parsing
   mulle_utf8_t           *s_curr;
   // uint8_t              *s_sentinel;  // same as file_end

   // the complete buffer from start to end
   mulle_utf8_t           *file_start;
   mulle_utf8_t           *file_end;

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

   int                    debug; // only queried, if defined( DEBUG)
};


void   lexer_init( struct lexer *l, mulle_utf8_t *s, size_t length);

static inline void   lexer_init_data( struct lexer *l,
                                      struct mulle_utf8_data data)
{
   lexer_init( l, data.characters, data.length);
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


static inline void   _lexer_ignore_until_cpp( struct lexer *l)
{
   l->next_state = ignored;
}


static inline void   _lexer_unignore_until_cpp( struct lexer *l)
{
   l->next_state = unknown;
}


static inline int   _lexer_is_logical_line_end( struct lexer *l)
{
   return( lexer_opcode_is_newline( l->token.opcode) ||
           lexer_opcode_is_eof( l->token.opcode));

}


static inline int   _lexer_is_eof( struct lexer *l)
{
   return( lexer_opcode_is_eof( l->token.opcode));
}


static inline int   _lexer_is_space( struct lexer *l)
{
   return( lexer_opcode_is_space( l->token.opcode));
}

static inline int   _lexer_is_space_or_eof( struct lexer *l)
{
   return( lexer_opcode_is_space_or_eof( l->token.opcode));
}


static inline int   _lexer_is_string( struct lexer *l)
{
   return( lexer_opcode_is_string( l->token.opcode));
}


static inline int   _lexer_is_identifier( struct lexer *l)
{
   return( lexer_opcode_is_identifier( l->token.opcode));
}


static inline lexer_opcode_t   _lexer_get_opcode( struct lexer *l)
{
   return( _lexer_token_get_opcode( &l->token));
}

// this is the token start line
static inline uintptr_t   _lexer_get_start_line( struct lexer *l)
{
   return( _lexer_token_get_line( &l->token));
}

static inline uintptr_t   _lexer_get_end_line( struct lexer *l)
{
   return( l->line);
}


static inline int   _lexer_is_debug( struct lexer *l)
{
   return( l->debug);
}


static inline void   _lexer_set_debug( struct lexer *l, int flag)
{
   l->debug = flag;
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


static inline uintptr_t    _lexer_get_hash( struct lexer *l)
{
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
   assert( l->token.opcode != unknown);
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
   return( _lexer_token_get_bytelength( &l->token));
}


static inline size_t
   _lexer_get_token_bytes( struct lexer *l, mulle_utf8_t *dst, size_t max)
{
   return( _lexer_token_get_bytes( &l->token, dst, max));
}


static inline int   _lexer_get_token_byte( struct lexer *l, unsigned int i)
{
   return(  _lexer_token_get_byte( &l->token, i));
}

#endif
