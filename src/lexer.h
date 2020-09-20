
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


struct lexer
{
  // the token as its being parsed (keep in first position)
   struct lexer_token     token;

   uintptr_t              line;
   uintptr_t              hash;  // valid if token.opcode is indentifier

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
};


void   lexer_init( struct lexer *l, mulle_utf8_t *s, uintptr_t length);
int    lexer_loop( struct lexer *l);
void   lexer_done( struct lexer *l);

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

struct lexer_token   *_lexer_next( struct lexer *l);


static inline struct lexer_token   *_lexer_get_token( struct lexer *l)
{
   return( &l->token);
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
   assert( l->token.state != unknown);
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


static inline void
   _lexer_get_token_bytes( struct lexer *l, mulle_utf8_t *dst)
{
   _lexer_token_get_bytes( &l->token, dst);
}


static inline int   _lexer_get_token_byte( struct lexer *l, unsigned int i)
{
   return(  _lexer_token_get_byte( &l->token, i));
}

#endif
