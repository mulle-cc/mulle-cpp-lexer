#include <mulle-lexer/mulle-lexer.h>
#include <ctype.h>


static void   test( lexer_code_t code)
{
   enum lexer_operator_associativity   o_lr;
   int                                 o_precedence;
   enum lexer_code_kind              o_kind;
   int                                 o_value;

   o_lr         = lexer_code_get_operator_associativity( code);
   o_precedence = lexer_code_get_operator_precedence( code);
   o_kind       = lexer_code_get_code_kind( code);
   o_value      = lexer_code_get_value( code);

   printf( "%08x -> %d, %d, %d, %d",
                     code,
                     o_lr, o_precedence, o_kind, o_value);
   if( lexer_code_is_printable( code))
      printf( " '%c'", o_value);

   printf( " (");
   if( lexer_code_is_state( code))
   {
      printf( " state=%s", lexer_state_c_string_description( code));
   }
   if( lexer_code_is_error( code))
   {
      printf( " error=%s", lexer_error_c_string_description( code));
   }
   if( lexer_code_is_unprintable( code))
      printf( " unprintable");
   if( lexer_code_is_nonascii( code))
      printf( " nonascii");
   if( lexer_code_is_assignment( code))
      printf( " assignment");
   if( lexer_code_is_modifier( code))
      printf( " modifier");
   if( lexer_code_is_comparison( code))
      printf( " comparison");
   if( lexer_code_is_multicharacter_start( code))
      printf( " multicharacter_start");
   if( lexer_code_is_multicharacter( code))
      printf( " multicharacter");
   if( lexer_code_is_unary_operator( code))
      printf( " unary");
   if( lexer_code_is_binary_operator( code))
      printf( " binary");
   if( lexer_code_is_ternary_operator( code))
      printf( " ternary");
   if( lexer_code_is_integer_operator( code))
      printf( " lexer_integer");
   if( lexer_code_is_operator( code))
      printf( " operator");
   if( lexer_code_is_user( code))
      printf( " user");
   printf( ");\n");
}

int   main( void)
{
   lexer_code_t   code;
   int              i;

   for( i = 0; i < 255; i++)
   {
      if( isprint( i))
         printf( " '%c' :: ", i);
      else
         printf( "% 4d :: ", i);
      code = lexer_code_for_character( i);
      test( code);
   }
   return( 0);
}
