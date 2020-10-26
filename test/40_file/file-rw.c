#include <mulle-lexer/mulle-lexer.h>


void   callback( void *self, lexer_sel_t sel, struct lexer *l)
{
   char                 buf[ 128];
   int                  len;
   struct lexer_token   *t;

   t   = _lexer_get_token( l);
   len = lexer_token_c_string_description( t, buf, sizeof( buf));
   assert( len < sizeof( buf));
   printf( "%s\n", buf);
}


/*
 * lex some text into a file
 * then read the token file back and output the tokens
 */
int   main( void)
{
   struct lexer             l;
   struct lexer_filelexer   p;
   struct lexer_token       *t;
   struct lexer_file        *f;

   lexer_init( &l, (mulle_utf8_t *) "/* comment */\n"
                                    "double foo( char *s)\n"
                                    "{ return( s == \"x\" ? 0.01 : '12' - 1); } // xxx\n",
                                    -1);

   if( lexer_write( &l, "tmp.tok"))
   {
      fprintf( stderr, "tmp.tok file write failed\n");
      return( 1);
   }
   lexer_done( &l);


   f = lexer_file_open( "tmp.tok", NULL);
   if( ! f)
   {
      fprintf( stderr, "tmp.tok file open failed\n");
      return( 2);
   }

   _lexer_filelexer_init( &p, f);
   do
   {
      t = _lexer_filelexer_next_token( &p);
      callback( NULL, 0, _lexer_filelexer_get_lexer( &p));
   }
   while( t);

   lexer_filelexer_done( &p);
   lexer_file_close( f);

   return( 0);
}
