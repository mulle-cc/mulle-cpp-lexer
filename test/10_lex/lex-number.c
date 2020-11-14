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

   lexer_init( &l, (mulle_utf8_t *) ".0123456789"
                                    "e+e-E+E-p+p-P+P-"
                                    "abcdefghijklmnopqrstuvwxyz"
                                    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                    "_", -1);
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
