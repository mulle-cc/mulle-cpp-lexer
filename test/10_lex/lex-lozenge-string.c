#include <mulle-lexer/mulle-lexer.h>


void   callback( void *self, lexer_sel_t sel, struct lexer *l)
{
   char   buf[ 128];
   int    len;

   len = lexer_opcode_c_string_description( l->token.opcode, buf, sizeof( buf));
   assert( len < sizeof( buf));
   printf( "%s\n", buf);
}


int   main( void)
{
   struct lexer   l;

   lexer_init( &l, (mulle_utf8_t *) "<VfL Bochum>", -1);
   _lexer_set_callback( &l, callback, NULL, 0);
   _lexer_set_parses_lozenge_string( &l, 1);
   do
   {
      _lexer_next( &l);
      callback( NULL, 0, &l);
   }
   while( l.token.opcode != lexer_eof);

   lexer_done( &l);
   return( 0);
}
