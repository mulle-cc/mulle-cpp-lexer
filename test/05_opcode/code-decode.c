#include <mulle-lexer/mulle-lexer.h>


static void   test( int precedence, enum lexer_operator_associativity lr, enum lexer_opcode_kind kind, int value)
{
   lexer_opcode_t                      opcode;
   enum lexer_operator_associativity   o_lr;
   int                                 o_precedence;
   enum lexer_opcode_kind               o_kind;
   int                                 o_value;

   opcode       = lexer_opcode_make( precedence, lr, kind, value);

   o_lr         = lexer_opcode_get_operator_associativity( opcode);
   o_precedence = lexer_opcode_get_operator_precedence( opcode);
   o_kind       = lexer_opcode_get_opcode_kind( opcode);
   o_value      = lexer_opcode_get_value( opcode);

   printf( "%d, %d, %d, %d -> %x -> %d, %d, %d, %d\n",
                     lr, precedence, kind, value,
                     opcode,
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
