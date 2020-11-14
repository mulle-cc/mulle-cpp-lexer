#include <mulle-lexer/mulle-lexer.h>


void   callback( void *self, lexer_sel_t sel, struct lexer *l)
{
   char   buf[ 128];
   int    len;

   len = lexer_opcode_c_string_description( l->token.opcode, buf, sizeof( buf));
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
   struct lexer   l;
   char           **s;

   for( s = operators; *s; s++)
   {
      printf( "\"%s\" = {\n", *s);
      lexer_init( &l, (mulle_utf8_t *) *s, -1);
      _lexer_set_callback( &l, callback, NULL, 0);
      do
      {
         _lexer_next( &l);
         callback( NULL, 0, &l);
      }
      while( l.token.opcode != lexer_eof);

      lexer_done( &l);
      printf( "}\n");
   }
   return( 0);
}
