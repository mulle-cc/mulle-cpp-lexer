#include <mulle-lexer/mulle-lexer.h>


void   callback( void *self, lexer_sel_t sel, struct lexer *l)
{
   char                 buf[ 128];
   int                  len;
   struct lexer_token   *t;

   t   = _lexer_get_token( l);
   len = lexer_token_c_string_description( t, buf, sizeof( buf));
   assert( len < sizeof( buf));
   printf( "%s\n", buf);
}


int   main( void)
{
   struct lexer        l;
   struct lexer_token  *t;

   lexer_init( &l, (mulle_utf8_t *) "/* comment */\n"
                                    "double foo( char *s)\n"
                                    "{ return( s == \"x\" ? 0.01 : '12' - 1); } // xxx\n",
                                    -1);
   do
   {
      _lexer_next( &l);
      callback( NULL, 0, &l);

      t = _lexer_get_token( &l);
   }
   while( t->opcode != lexer_eof);
   lexer_done( &l);

   return( 0);
}
