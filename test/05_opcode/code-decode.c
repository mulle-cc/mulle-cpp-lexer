#include <mulle-lexer/mulle-lexer.h>


static void   test( int precedence,
                    enum lexer_operator_associativity lr,
                    enum lexer_operator_type type,
                    int value)
{
   lexer_code_t                        code;
   enum lexer_operator_associativity   o_lr;
   int                                 o_precedence;
   enum lexer_operator_type            o_type;
   int                                 o_value;

   code         = lexer_code_make_operator( precedence, lr, type, value);

   o_lr         = lexer_code_get_operator_associativity( code);
   o_precedence = lexer_code_get_operator_precedence( code);
   o_type       = lexer_code_get_operator_type( code);
   o_value      = lexer_code_get_value( code);

   printf( "%d, %d, %d, %d -> %x -> %d, %d, %d, %d\n",
                     lr, precedence, type, value,
                     code,
                     o_lr, o_precedence, o_type, o_value);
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
