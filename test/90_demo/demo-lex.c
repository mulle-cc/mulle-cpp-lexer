#include <mulle-cpp-lexer/mulle-cpp-lexer.h>


void   callback( void *self, mulle_cpp_lexer_sel_t sel, struct mulle_cpp_lexer *l)
{
   struct mulle_buffer   buffer;
   struct mulle_cpp_lexer_token   *t;

   t   = _mulle_cpp_lexer_get_token( l);
   mulle_buffer_init_default( &buffer);
   mulle_cpp_lexer_token_c_string_description( t, &buffer);
   printf( "%s\n", mulle_buffer_get_string( &buffer));
   mulle_buffer_done( &buffer);
}


int   main( void)
{
   struct mulle_cpp_lexer        l;
   struct mulle_cpp_lexer_token  *t;

   mulle_cpp_lexer_init( &l, (char *) "/* comment */\n"
                                    "double foo( char *s)\n"
                                    "{ return( s == \"x\" ? 0.01 : '12' - 1); } // xxx\n",
                                    -1, NULL);
   do
   {
      _mulle_cpp_lexer_next( &l);
      callback( NULL, 0, &l);

      t = _mulle_cpp_lexer_get_token( &l);
   }
   while( t->code != mulle_cpp_lexer_eof);
   mulle_cpp_lexer_done( &l);

   return( 0);
}
