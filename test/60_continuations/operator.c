#include <mulle-cpp-lexer/mulle-cpp-lexer.h>


void   callback( void *self, mulle_cpp_lexer_sel_t sel, struct mulle_cpp_lexer *l)
{
   char   buf[ 128];
   int    len;

   len = mulle_cpp_lexer_code_c_string_description( l->token.code, buf, sizeof( buf));
   assert( len < sizeof( buf));
   printf( "%s\n", buf);
}


#define C	"\\\n"

static char    *operators[] =
{
   "<" C,
   "<" C " ",
   "<" C "<",

   "<" C C,
   "<" C C " ",
   "<" C C "<",

   "<" C "<" C "=",
   "<" C "<" C " ",
   NULL
};


int   main( void)
{
   struct mulle_cpp_lexer   l;
   char           **s;

   for( s = operators; *s; s++)
   {
      printf( "\"%s\" = {\n", *s);
      mulle_cpp_lexer_init( &l, (char *) *s, -1, NULL);
      _mulle_cpp_lexer_set_callback( &l, callback, NULL, 0);
      do
      {
         _mulle_cpp_lexer_next( &l);
         callback( NULL, 0, &l);
      }
      while( l.token.code != mulle_cpp_lexer_eof);

      mulle_cpp_lexer_done( &l);
      printf( "}\n");
   }
   return( 0);
}
