#include <mulle-cpp-lexer/mulle-cpp-lexer.h>


void   callback( void *self, mulle_cpp_lexer_sel_t sel, struct mulle_cpp_lexer *l)
{
   char   buf[ 4096];
   int    len;

   len = mulle_cpp_lexer_token_c_string_description( &l->token, buf, sizeof( buf));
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
   struct mulle_cpp_lexer   l;

   mulle_cpp_lexer_init( &l, (char *) text_to_parse, -1, NULL);
   _mulle_cpp_lexer_set_callback( &l, callback, NULL, 0);
   do
   {
      _mulle_cpp_lexer_next( &l);
      callback( NULL, 0, &l);
   }
   while( l.token.code != mulle_cpp_lexer_eof);

   mulle_cpp_lexer_done( &l);
   return( 0);
}
