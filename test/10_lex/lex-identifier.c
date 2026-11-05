#include <mulle-cpp-lexer/mulle-cpp-lexer.h>


void   callback( void *self, mulle_cpp_lexer_sel_t sel, struct mulle_cpp_lexer *l)
{
   char       buf[ 128];
   int        len;
   uint32_t   hash;

   // MEMO: identifier have a hash
   len = mulle_cpp_lexer_code_c_string_description( l->token.code, buf, sizeof( buf));
   assert( len < sizeof( buf));
   if( _mulle_cpp_lexer_has_hash( l))
   {
      hash = _mulle_cpp_lexer_get_hash( l);
      printf( "%s (%x)\n", buf, hash);
   }
   else
      printf( "%s\n", buf);
}


int   main( void)
{
   struct mulle_cpp_lexer   l;

   // known hash is 0xacf38390
   mulle_cpp_lexer_init( &l, (char *) "for", -1, NULL);
   _mulle_cpp_lexer_set_callback( &l, callback, NULL, 0);
   do
   {
      _mulle_cpp_lexer_next( &l);
      callback( NULL, 0, &l);
   }
   while( l.token.code != mulle_cpp_lexer_eof);

   mulle_cpp_lexer_done( &l);

   mulle_cpp_lexer_init( &l, (char *) "abcdefghijklmnopqrstuvwxyz"
                                    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                    "0123456789"
                                    "_$", -1, NULL);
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
