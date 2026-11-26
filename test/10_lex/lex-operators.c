#include <mulle-cpp-lexer/mulle-cpp-lexer.h>


void   callback( void *self, mulle_cpp_lexer_sel_t sel, struct mulle_cpp_lexer *l)
{
   struct mulle_buffer   buffer;

   mulle_buffer_init_default( &buffer);
   mulle_cpp_lexer_code_c_string_description( l->token.code, &buffer);
   printf( "%s\n", mulle_buffer_get_string( &buffer));
   mulle_buffer_done( &buffer);
}


static char    *operators =

"&\n"
"|\n"
"^\n"
":\n"
",\n"
".\n"
"=\n"
">\n"
"#\n"
"<\n"
"-\n"
"!\n"
"%\n"
"+\n"
"?\n"
"/\n"
"*\n"
"~\n"

"&&\n"
"&=\n"
"||\n"
"|=\n"
"^=\n"
"==\n"
">=\n"
">>\n"
">>=\n"
"##\n"
"<=\n"
"<<\n"
"<<=\n"
"-=\n"
"->\n"
"--\n"
"!=\n"
"%=\n"
"+=\n"
"++\n"
"/=\n"
"*=\n"

"...\n";


int   main( void)
{
   struct mulle_cpp_lexer   l;

   mulle_cpp_lexer_init( &l, (char *) operators, -1, NULL);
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
