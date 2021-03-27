#include <mulle-lexer/mulle-lexer.h>


void   callback( void *self, lexer_sel_t sel, struct lexer *l)
{
   char       buf[ 128];
   int        len;
   uint32_t   hash;

   // MEMO: identifier have a hash
   len = lexer_code_c_string_description( l->token.code, buf, sizeof( buf));
   assert( len < sizeof( buf));
   if( _lexer_has_hash( l))
   {
      hash = _lexer_get_hash( l);
      printf( "%s (%x)\n", buf, hash);
   }
   else
      printf( "%s\n", buf);
}


int   main( void)
{
   struct lexer   l;

   // known hash is 0xacf38390
   lexer_init( &l, (mulle_utf8_t *) "for", -1);
   _lexer_set_callback( &l, callback, NULL, 0);
   do
   {
      _lexer_next( &l);
      callback( NULL, 0, &l);
   }
   while( l.token.code != lexer_eof);

   lexer_done( &l);

   lexer_init( &l, (mulle_utf8_t *) "abcdefghijklmnopqrstuvwxyz"
                                    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                    "0123456789"
                                    "_$", -1);
   _lexer_set_callback( &l, callback, NULL, 0);
   do
   {
      _lexer_next( &l);
      callback( NULL, 0, &l);
   }
   while( l.token.code != lexer_eof);

   lexer_done( &l);

   return( 0);
}
