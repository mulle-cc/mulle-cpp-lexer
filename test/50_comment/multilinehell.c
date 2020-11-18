#include <mulle-lexer/mulle-lexer.h>


void   callback( void *self, lexer_sel_t sel, struct lexer *l)
{
   char   buf[ 4096];
   int    len;

   len = lexer_token_c_string_description( &l->token, buf, sizeof( buf));
   assert( len < sizeof( buf));
   printf( "%s\n", buf);
}


static char  *text_to_parse =
"/*\\\n*/\n"
"/\\\n*\\\n */\n"
"\\\n/*\\\n  */\n"
"\\\n/\\\n*\\\n */\n"
"/*\\\n */\n"
"/\\\n*\\\n */\n"
"\\\n/*\\\n */\n"
"\\\n/\\\n*\\\n */\n"
"/*\\\n *\\\n/\n"
"/\\\n*\\\n *\\\n/\n"
"\\\n/*\\\n *\\\n/\n"
"\\\n/\\\n*\\\n *\\\n/\n"
"/*\\\n *\\\n/\n"
"/\\\n*\\\n *\\\n/\n"
"\\\n/*\\\n *\\\n/\n"
"\\\n/\\\n*\\\n *\\\n/\n";


int   main( void)
{
   struct lexer   l;

   lexer_init( &l, (mulle_utf8_t *) text_to_parse, -1);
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
