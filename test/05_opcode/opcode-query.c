#include <mulle-cpp-lexer/mulle-cpp-lexer.h>
#include <ctype.h>


static void   test( mulle_cpp_lexer_code_t code)
{
   enum mulle_cpp_lexer_operator_associativity   o_lr;
   int                                 o_precedence;
   enum mulle_cpp_lexer_kind                     o_kind;
   int                                 o_value;

   o_lr         = mulle_cpp_lexer_code_get_operator_associativity( code);
   o_precedence = mulle_cpp_lexer_code_get_operator_precedence( code);
   o_kind       = mulle_cpp_lexer_code_get_kind( code);
   o_value      = mulle_cpp_lexer_code_get_value( code);

   printf( "%08x -> %d, %d, %d, %d",
                     code,
                     o_lr, o_precedence, o_kind, o_value);
   if( mulle_cpp_lexer_code_is_printable( code))
      printf( " '%c'", o_value);

   printf( " (");
   if( mulle_cpp_lexer_code_is_state( code))
   {
      printf( " state=%s", mulle_cpp_lexer_state_c_string_description( code));
   }
   if( mulle_cpp_lexer_code_is_error( code))
   {
      printf( " error=%s", mulle_cpp_lexer_error_c_string_description( code));
   }
   if( mulle_cpp_lexer_code_is_unprintable( code))
      printf( " unprintable");
   if( mulle_cpp_lexer_code_is_nonascii( code))
      printf( " nonascii");
   if( mulle_cpp_lexer_code_is_assignment( code))
      printf( " assignment");
   if( mulle_cpp_lexer_code_is_modifier( code))
      printf( " modifier");
   if( mulle_cpp_lexer_code_is_comparison( code))
      printf( " comparison");
   if( mulle_cpp_lexer_code_is_multichar_start( code))
      printf( " multichar_start");
   if( mulle_cpp_lexer_code_is_multichar( code))
      printf( " multichar");
   if( mulle_cpp_lexer_code_is_unary_operator( code))
      printf( " unary");
   if( mulle_cpp_lexer_code_is_binary_operator( code))
      printf( " binary");
   if( mulle_cpp_lexer_code_is_ternary_operator( code))
      printf( " ternary");
   if( mulle_cpp_lexer_code_is_integer_operator( code))
      printf( " mulle_cpp_lexer_integer");
   if( mulle_cpp_lexer_code_is_operator( code))
      printf( " operator");
   if( mulle_cpp_lexer_code_is_user( code))
      printf( " user");
   printf( ");\n");
}

int   main( void)
{
   mulle_cpp_lexer_code_t   code;
   int              i;

   for( i = 0; i < 255; i++)
   {
      if( isprint( i))
         printf( " '%c' :: ", i);
      else
         printf( "% 4d :: ", i);
      code = mulle_cpp_lexer_code_for_character( i);
      test( code);
   }
   return( 0);
}
