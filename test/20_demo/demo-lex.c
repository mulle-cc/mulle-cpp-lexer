#include <mulle-lexer/mulle-lexer.h>


void   callback( void *self, lexer_sel_t sel, struct lexer *l)
{
   char                 buf[ 128];
   int                  len;
   struct lexer_token   *t;

   t   = _lexer_get_token( l);
   len = lexer_opcode_c_string_description( t->opcode, buf, sizeof( buf));
   assert( len < sizeof( buf));
   printf( "%s\n", buf);
}


int   main( void)
{
   struct lexer        l;
   struct lexer_token  *t;

   lexer_init( &l, (mulle_utf8_t *) "/* comment */\nint main() { return( 0); }\n", -1);
   do
   {
      _lexer_next( &l);
      callback( NULL, 0, &l);

      t = _lexer_get_token( &l);
   }
   while( t->opcode != eof);
   lexer_done( &l);

   return( 0);
}
