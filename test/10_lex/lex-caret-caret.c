#include <mulle-cpp-lexer/mulle-cpp-lexer.h>


static void   trace( struct mulle_cpp_lexer *l)
{
   struct mulle_buffer   buffer;

   mulle_buffer_init_default( &buffer);
   mulle_cpp_lexer_code_c_string_description( l->token.code, &buffer);
   printf( "%s\n", mulle_buffer_get_string( &buffer));
   mulle_buffer_done( &buffer);
}


static void   run( char *s, enum mulle_cpp_lexer_mode mode)
{
   struct mulle_cpp_lexer   l;

   mulle_cpp_lexer_init( &l, s, -1, NULL);
   _mulle_cpp_lexer_set_mode( &l, mode);
   do
   {
      _mulle_cpp_lexer_next( &l);
      trace( &l);
   }
   while( l.token.code != mulle_cpp_lexer_eof);

   mulle_cpp_lexer_done( &l);
}


int   main( void)
{
   printf( "C\n");
   run( "^^\n", mulle_cpp_lexer_mode_default);
   run( "^ ^\n", mulle_cpp_lexer_mode_default);

   printf( "GLSL\n");
   run( "^^\n", mulle_cpp_lexer_mode_caret_caret);
   run( "^ ^\n", mulle_cpp_lexer_mode_caret_caret);

   return( 0);
}
