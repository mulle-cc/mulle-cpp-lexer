#include <mulle-cpp-lexer/mulle-cpp-lexer.h>


static void   test( int precedence,
                    enum mulle_cpp_lexer_operator_associativity lr,
                    enum mulle_cpp_lexer_operator_type type,
                    int value)
{
   mulle_cpp_lexer_code_t                        code;
   enum mulle_cpp_lexer_operator_associativity   o_lr;
   int                                 o_precedence;
   enum mulle_cpp_lexer_operator_type            o_type;
   int                                 o_value;

   code         = mulle_cpp_lexer_code_make_operator( precedence, lr, type, value);

   o_lr         = mulle_cpp_lexer_code_get_operator_associativity( code);
   o_precedence = mulle_cpp_lexer_code_get_operator_precedence( code);
   o_type       = mulle_cpp_lexer_code_get_operator_type( code);
   o_value      = mulle_cpp_lexer_code_get_value( code);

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
