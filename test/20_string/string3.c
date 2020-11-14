#include <mulle-lexer/mulle-lexer.h>


void   callback( void *self, lexer_sel_t sel, struct lexer *l)
{
   char   buf[ 256];
   int    len;

   len = lexer_token_c_string_description( &l->token, buf, sizeof( buf));
   assert( len < sizeof( buf));
   printf( "%s\n", buf);
}


int   main( void)
{
   struct lexer   l;

   // checks something that went wrong in MulleCPreprocessor
   lexer_init( &l, (mulle_utf8_t *) "\"system/include/header.1.h\"", -1);
   _lexer_set_callback( &l, callback, NULL, 0);
   do
   {
      _lexer_next( &l);
      callback( NULL, 0, &l);
   }
   while( l.token.opcode != lexer_eof);

   lexer_done( &l);
   return( 0);
}
