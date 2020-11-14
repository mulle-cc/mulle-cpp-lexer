#include <mulle-lexer/mulle-lexer.h>
#include <ctype.h>


static void   test( lexer_opcode_t opcode)
{
   enum lexer_operator_associativity   o_lr;
   int                                 o_precedence;
   enum lexer_opcode_kind              o_kind;
   int                                 o_value;

   o_lr         = lexer_opcode_get_operator_associativity( opcode);
   o_precedence = lexer_opcode_get_operator_precedence( opcode);
   o_kind       = lexer_opcode_get_opcode_kind( opcode);
   o_value      = lexer_opcode_get_value( opcode);

   printf( "%08x -> %d, %d, %d, %d",
                     opcode,
                     o_lr, o_precedence, o_kind, o_value);
   if( lexer_opcode_is_printable( opcode))
      printf( " '%c'", o_value);

   printf( " (");
   if( lexer_opcode_is_state( opcode))
   {
      printf( " state=%s", lexer_state_c_string_description( opcode));
   }
   if( lexer_opcode_is_error( opcode))
   {
      printf( " error=%s", lexer_error_c_string_description( opcode));
   }
   if( lexer_opcode_is_unprintable( opcode))
      printf( " unprintable");
   if( lexer_opcode_is_nonascii( opcode))
      printf( " nonascii");
   if( lexer_opcode_is_assignment( opcode))
      printf( " assignment");
   if( lexer_opcode_is_comparison( opcode))
      printf( " comparison");
   if( lexer_opcode_is_multicharacter_start( opcode))
      printf( " multicharacter_start");
   if( lexer_opcode_is_multicharacter( opcode))
      printf( " multicharacter");
   if( lexer_opcode_is_unary_operator( opcode))
      printf( " unary");
   if( lexer_opcode_is_binary_operator( opcode))
      printf( " binary");
   if( lexer_opcode_is_ternary_operator( opcode))
      printf( " ternary");
   if( lexer_opcode_is_integer_operator( opcode))
      printf( " lexer_integer");
   if( lexer_opcode_is_operator( opcode))
      printf( " operator");
   printf( ");\n");
}

int   main( void)
{
   lexer_opcode_t   opcode;
   int              i;

   for( i = 0; i < 255; i++)
   {
      if( isprint( i))
         printf( " '%c' :: ", i);
      else
         printf( "% 4d :: ", i);
      opcode = lexer_opcode_for_character( i);
      test( opcode);
   }
   return( 0);
}
