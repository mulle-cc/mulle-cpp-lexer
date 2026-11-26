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


/*
 * lex some text into a file
 * then read the token file back and output the tokens
 */
int   main( void)
{
   struct mulle_cpp_lexer             l;
   struct mulle_cpp_lexer_filelexer   p;
   struct mulle_cpp_lexer_token       *t;
   struct mulle_cpp_lexer_file        *f;

   mulle_cpp_lexer_init( &l, (char *) "/* comment */\n"
                                    "double foo( char *s)\n"
                                    "{ return( s == \"x\" ? 0.01 : '12' - 1); } // xxx\n",
                                    -1, NULL);

   if( mulle_cpp_lexer_write( &l, "tmp.tok"))
   {
      fprintf( stderr, "tmp.tok file write failed\n");
      return( 1);
   }
   mulle_cpp_lexer_done( &l);


   f = mulle_cpp_lexer_file_open( "tmp.tok", NULL);
   if( ! f)
   {
      fprintf( stderr, "tmp.tok file open failed\n");
      return( 2);
   }

   _mulle_cpp_lexer_filelexer_init( &p, f);
   do
   {
      t = _mulle_cpp_lexer_filelexer_next_token( &p);
      callback( NULL, 0, _mulle_cpp_lexer_filelexer_get_lexer( &p));
   }
   while( t);

   mulle_cpp_lexer_filelexer_done( &p);
   mulle_cpp_lexer_file_close( f);

   return( 0);
}
