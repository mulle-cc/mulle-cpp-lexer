#include <mulle-lexer/mulle-lexer.h>


static void   test( int precedence, enum lexer_operator_associativity lr, enum lexer_code_kind kind, int value)
{
   lexer_code_t                      code;
   enum lexer_operator_associativity   o_lr;
   int                                 o_precedence;
   enum lexer_code_kind               o_kind;
   int                                 o_value;

   code       = lexer_code_make( precedence, lr, kind, value);

   o_lr         = lexer_code_get_operator_associativity( code);
   o_precedence = lexer_code_get_operator_precedence( code);
   o_kind       = lexer_code_get_code_kind( code);
   o_value      = lexer_code_get_value( code);

   printf( "%d, %d, %d, %d -> %x -> %d, %d, %d, %d\n",
                     lr, precedence, kind, value,
                     code,
                     o_lr, o_precedence, o_kind, o_value);
}

int   main( void)
{
   test( 1, 1, 1, 1);
   test( 1, 0, 2, 255);
   test( 1, 0, 0, 128);
   test( 15, 0, 511, 255);
   test( 15, 1, 511, 255);
   return( 0);
}
