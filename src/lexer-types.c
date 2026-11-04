#include "lexer-types.h"

#include <string.h>
#include <stdio.h>


#ifdef U
#undef U
#endif
#define U( x)  LEXER_OPCODE( lexer_kind_unprintable|lexer_kind_nonascii, x)

#ifdef W
#undef W
#endif
#define W   lexer_whitespace

#ifdef E
#undef E
#endif
#define E   lexer_newline

#ifdef I
#undef I
#endif
#define I   lexer_identifier

#ifdef S
#undef S
#endif
#define S   lexer_string

#ifdef C
#undef C
#endif
#define C   lexer_characters

#ifdef N
#undef N
#endif
#define N   lexer_number

lexer_code_t       lexer_ascii_to_code[ 256] =
{
   /* unprintables - sans lexer_whitespace */
   lexer_null, lexer_soh, lexer_stx,  lexer_etx, lexer_eot, lexer_enq, lexer_ack, lexer_bell,
   lexer_backspace, W, E, W,  W, E, lexer_so, lexer_si,
   lexer_dle, lexer_dc1, lexer_dc2, lexer_dc3, lexer_dc4, lexer_nak, lexer_syn, lexer_etb,
   lexer_can, lexer_em,  lexer_sub, lexer_esc, lexer_fs , lexer_gs,  lexer_rs,  lexer_us,

   /* operators sans lexer_whitespace and quotes */
   //  040 sp   041  !   042  "   043  #   044  $   045  %   046  &   047  '
   W,  lexer_exclamation, S, lexer_hash, I, lexer_percent, lexer_ampersand,  C,
   //  050  (   051  )   052  *   053  +   054  ,   055  -   056  .   057  /
   lexer_parenthesis_l, lexer_parenthesis_r, lexer_star, lexer_plus, lexer_comma, lexer_minus, lexer_dot, lexer_slash,
   //  060  0   061  1   062  2   063  3   064  4   065  5   066  6   067  7
   N, N, N, N,  N, N, N, N,
   //  070  8   071  9   072  :   073  ;   074  <   075  =   076  >   077  ?
   N, N, lexer_colon, lexer_semicolon, lexer_lt, lexer_eq, lexer_gt, lexer_questionmark,
   //  100  @   101  A   102  B   103  C   104  D   105  E   106  F   107  G
   lexer_at, I, I, I,  I, I, I, I,
   //  110  H   111  I   112  J   113  K   114  L   115  M   116  N   117  O
   I, I, I, I,  I, I, I, I,
   //  120  P   121  Q   122  R   123  S   124  T   125  U   126  V   127  W
   I, I, I, I,  I, I, I, I,
   //  130  X   131  Y   132  Z   133  [   134  \   135  ]   136  ^   137  _
   I, I, I, lexer_brace_l,  lexer_backslash, lexer_bracket_r, lexer_circonflex, I,
   //  140  `   141  a   142  b   143  c   144  d   145  e   146  f   147  g
   lexer_backtick, I, I, I,  I, I, I, I,
   //  150  h   151  i   152  j   153  k   154  l   155  m   156  n   157  o
   I, I, I, I,  I, I, I, I,
   //  160  p   161  q   162  r   163  s   164  t   165  u   166  v   167  w
   I, I, I, I,  I, I, I, I,
   //  170  x   171  y   172  z   173  {   174  |   175  }   176  ~   177 del
   I, I, I, lexer_brace_l, lexer_bar, lexer_brace_r, lexer_tilde, lexer_delete,

   U( 0x80), U( 0x81), U( 0x82), U( 0x83), U( 0x84), U( 0x85), U( 0x86), U( 0x87),
   U( 0x88), U( 0x89), U( 0x8A), U( 0x8B), U( 0x8C), U( 0x8D), U( 0x8E), U( 0x8F),
   U( 0x90), U( 0x91), U( 0x92), U( 0x93), U( 0x94), U( 0x95), U( 0x96), U( 0x97),
   U( 0x98), U( 0x99), U( 0x9A), U( 0x9B), U( 0x9C), U( 0x9D), U( 0x9E), U( 0x9F),

   U( 0xA0), U( 0xA1), U( 0xA2), U( 0xA3), U( 0xA4), U( 0xA5), U( 0xA6), U( 0xA7),
   U( 0xA8), U( 0xA9), U( 0xAA), U( 0xAB), U( 0xAC), U( 0xAD), U( 0xAE), U( 0xAF),
   U( 0xD0), U( 0xD1), U( 0xD2), U( 0xD3), U( 0xD4), U( 0xD5), U( 0xD6), U( 0xD7),
   U( 0xD8), U( 0xD9), U( 0xDA), U( 0xDB), U( 0xDC), U( 0xDD), U( 0xDE), U( 0xDF),

   U( 0xC0), U( 0xC1), U( 0xC2), U( 0xC3), U( 0xC4), U( 0xC5), U( 0xC6), U( 0xC7),
   U( 0xC8), U( 0xC9), U( 0xCA), U( 0xCB), U( 0xCC), U( 0xCD), U( 0xCE), U( 0xCF),
   U( 0xD0), U( 0xD1), U( 0xD2), U( 0xD3), U( 0xD4), U( 0xD5), U( 0xD6), U( 0xD7),
   U( 0xD8), U( 0xD9), U( 0xDA), U( 0xDB), U( 0xDC), U( 0xDD), U( 0xDE), U( 0xDF),

   U( 0xE0), U( 0xE1), U( 0xE2), U( 0xE3), U( 0xE4), U( 0xE5), U( 0xE6), U( 0xE7),
   U( 0xE8), U( 0xE9), U( 0xEA), U( 0xEB), U( 0xEC), U( 0xED), U( 0xEE), U( 0xEF),
   U( 0xF0), U( 0xF1), U( 0xF2), U( 0xF3), U( 0xF4), U( 0xF5), U( 0xF6), U( 0xF7),
   U( 0xF8), U( 0xF9), U( 0xFA), U( 0xFB), U( 0xFC), U( 0xFD), U( 0xFE), U( 0xFF)
};


lexer_code_t    lexer_code_concat( lexer_code_t a, lexer_code_t b)
{
   switch( a)
   {
   case lexer_ampersand :
      switch( b)
      {
      case lexer_ampersand: return( lexer_ampersand_ampersand);
      case lexer_eq       : return( lexer_ampersand_eq);
      }
      break;

   case lexer_bar :
      switch( b)
      {
      case lexer_bar      : return( lexer_bar_bar);
      case lexer_eq       : return( lexer_bar_eq);
      }
      break;

   case lexer_circonflex  : return( b == lexer_eq ? lexer_circonflex_eq : 0);

   case lexer_eq          : return( b == lexer_eq ? lexer_eq_eq : 0);

   case lexer_exclamation : return( b == lexer_eq ? lexer_exclamation_eq : 0);

   case lexer_gt :
      switch( b)
      {
      case lexer_eq    : return( lexer_gt_eq);
      case lexer_gt    : return( lexer_gt_gt);
      case lexer_gt_eq : return( lexer_gt_gt_eq);
      }
      break;

   case lexer_hash     : return( b == lexer_hash ? lexer_hash_hash : 0);

   case lexer_lt :
      switch( b)
      {
      case lexer_eq    : return( lexer_lt_eq);
      case lexer_lt    : return( lexer_lt_lt);
      case lexer_lt_eq : return( lexer_lt_lt_eq);
      }
      break;


   case lexer_minus :
      switch( b)
      {
      case lexer_eq    : return( lexer_minus_eq);
      case lexer_gt    : return( lexer_minus_gt);
      case lexer_minus : return( lexer_minus_minus);
      }
      break;

   case lexer_percent  : return( b == lexer_eq ? lexer_percent_eq : 0);

   case lexer_plus :
      switch( b)
      {
      case lexer_eq   : return( lexer_plus_eq);
      case lexer_plus : return( lexer_plus_plus);
      }
      break;

   case lexer_slash    : return( b == lexer_eq ? lexer_slash_eq : 0);
   case lexer_star     : return( b == lexer_eq ? lexer_star_eq : 0);
   }
   return( 0);
}


//
// All of these functions are only used for dumping and debugging
//
char  *lexer_state_c_string_description( enum lexer_state state)
{
   switch( state)
   {
   case lexer_unknown           : return( "UNKNOWN");

   case lexer_whitespace        : return( "WHITESPACE");
   case lexer_newline           : return( "NEWLINE");
   case lexer_multiline_comment : return( "C_COMMENT");
   case lexer_eol_comment       : return( "CPP_COMMENT");
   case lexer_eof               : return( "EOF");

   case lexer_identifier        : return( "IDENTIFIER");
   case lexer_characters        : return( "CHARACTERS");
   case lexer_string            : return( "STRING");
   case lexer_lozenge_string    : return( "LOZENGE_STRING");
   case lexer_number            : return( "NUMBER");
   case lexer_integer           : return( "INTEGER");

   case lexer_cpp               : return( "PREPROCESS");
   case lexer_ignored           : return( "IGNORED");
   }
   return( 0);
}


char  *lexer_error_c_string_description( enum lexer_error state)
{
   switch( state)
   {
   case lexer_error_truncated_characters         : return( "TRUNCATED_CHARACTERS");
   case lexer_error_truncated_string             : return( "TRUNCATED_STRING");
   case lexer_error_truncated_multiline_comment  : return( "TRUNCATED_C_COMMENT");
   case lexer_error_misplaced_continuation       : return( "MISPLACED_CONTINUATION");
   case lexer_error_zero_character               : return( "ZERO_CHARACTER");
   }
   return( 0);
}


char  *lexer_operator_code_c_string_description( enum lexer_operator_code op)
{
   switch( op)
   {
   case lexer_ampersand            : return( "&");
   case lexer_bar                  : return( "|");
   case lexer_circonflex           : return( "^");
   case lexer_colon                : return( ":");
   case lexer_comma                : return( ",");
   case lexer_dot                  : return( ".");
   case lexer_eq                   : return( "=");
   case lexer_gt                   : return( ">");
   case lexer_hash                 : return( "#");
   case lexer_lt                   : return( "<");
   case lexer_minus                : return( "-");
   case lexer_exclamation          : return( "!");
   case lexer_percent              : return( "%");
   case lexer_plus                 : return( "+");
   case lexer_questionmark         : return( "?");
   case lexer_slash                : return( "/");
   case lexer_star                 : return( "*");
   case lexer_tilde                : return( "~");

   case lexer_ampersand_ampersand  : return( "&&");
   case lexer_ampersand_eq         : return( "&=");
   case lexer_bar_bar              : return( "||");
   case lexer_bar_eq               : return( "|=");
   case lexer_circonflex_eq        : return( "^=");
   case lexer_eq_eq                : return( "==");
   case lexer_gt_eq                : return( ">=");
   case lexer_gt_gt                : return( ">>");
   case lexer_gt_gt_eq             : return( ">>=");
   case lexer_hash_hash            : return( "##");
   case lexer_lt_eq                : return( "<=");
   case lexer_lt_lt                : return( "<<");
   case lexer_lt_lt_eq             : return( "<<=");
   case lexer_minus_eq             : return( "-=");
   case lexer_minus_gt             : return( "->");
   case lexer_minus_minus          : return( "--");
   case lexer_exclamation_eq       : return( "!=");
   case lexer_percent_eq           : return( "%=");
   case lexer_plus_eq              : return( "+=");
   case lexer_plus_plus            : return( "++");
   case lexer_slash_eq             : return( "/=");
   case lexer_star_eq              : return( "*=");
   }
   return( NULL);
}



char  *lexer_normal_c_string_description( enum lexer_normal_code c)
{
   switch( c)
   {
   case lexer_at            : return(  "@");
   case lexer_backslash     : return(  "\\");
   case lexer_backtick      : return(  "`");
   case lexer_brace_l       : return(  "{");
   case lexer_brace_r       : return(  "}");
   case lexer_bracket_l     : return(  "[");
   case lexer_bracket_r     : return(  "]");
   case lexer_parenthesis_l : return(  "(");
   case lexer_parenthesis_r : return(  ")");
   case lexer_semicolon     : return(  ";");
   }
   return( 0);
}


char  *lexer_multichar_c_string_description( enum lexer_multichar_code c)
{
   switch( c)
   {
   case lexer_ellipsis      : return(  "...");
   }
   return( 0);
}


//
// Each code has a number associated (cardinal number is probably the terminus)
// with it, which can be useful for lookup tables. You must not pass in a
// state or error though. Operators have their own special code, which is
// basically random. The main thing is that it is distinct.
//
unsigned int   lexer_code_get_index( lexer_code_t code)
{
   assert( ! lexer_code_is_state_or_error( code));

   // If the compiler doesn't binary search this, we are in trouble...
   // As we know that "normal" values can't be in the ranges
   // occupied by the A-Z a-z 0-9 and the used operators, we use those
   // ranges for numbers

   switch( code)
   {
   // syntax
   case lexer_at                   : return( '@');
   case lexer_backslash            : return( '\\');
   case lexer_backtick             : return( '`');
   case lexer_brace_l              : return( '{');
   case lexer_brace_r              : return( '}');
   case lexer_bracket_l            : return( '[');
   case lexer_bracket_r            : return( ']');
   case lexer_parenthesis_l        : return( '(');
   case lexer_parenthesis_r        : return( ')');
   case lexer_semicolon            : return( ';');

   // operators
   case lexer_ampersand            : return( '&');
   case lexer_bar                  : return( '|');
   case lexer_circonflex           : return( '^');
   case lexer_colon                : return( ':');
   case lexer_comma                : return( ',');
   case lexer_dot                  : return( '.');
   case lexer_eq                   : return( '=');
   case lexer_gt                   : return( '>');
   case lexer_hash                 : return( '#');
   case lexer_lt                   : return( '<');
   case lexer_minus                : return( '-');
   case lexer_exclamation          : return( '!');
   case lexer_percent              : return( '%');
   case lexer_plus                 : return( '+');
   case lexer_questionmark         : return( '?');
   case lexer_slash                : return( '/');
   case lexer_star                 : return( '*');
   case lexer_tilde                : return( '~');

   // multichar operators
   case lexer_ampersand_ampersand  : return( 'A');
   case lexer_ampersand_eq         : return( 'B');
   case lexer_bar_bar              : return( 'C');
   case lexer_bar_eq               : return( 'D');
   case lexer_circonflex_eq        : return( 'E');
   case lexer_eq_eq                : return( 'F');
   case lexer_gt_eq                : return( 'G');
   case lexer_gt_gt                : return( 'H');
   case lexer_gt_gt_eq             : return( 'I');
   case lexer_hash_hash            : return( 'J');
   case lexer_lt_eq                : return( 'K');
   case lexer_lt_lt                : return( 'L');
   case lexer_lt_lt_eq             : return( 'M');
   case lexer_minus_eq             : return( 'N');
   case lexer_minus_gt             : return( 'O');
   case lexer_minus_minus          : return( 'P');
   case lexer_exclamation_eq       : return( 'Q');
   case lexer_percent_eq           : return( 'R');
   case lexer_plus_eq              : return( 'S');
   case lexer_plus_plus            : return( 'T');
   case lexer_slash_eq             : return( 'U');
   case lexer_star_eq              : return( 'V');

   case lexer_ellipsis             : return( 'W');
   }

   return( lexer_code_get_value( code));
}


lexer_code_t   lexer_code_with_index( unsigned int index)
{
   lexer_code_t   code;

   // If the compiler doesn't binary search this, we are in trouble...
   // As we know that "normal" values can't be in the ranges
   // occupied by the A-Z a-z 0-9 and the used operators, we use those
   // ranges for numbers

   switch( index)
   {
   // syntax
   case '@' : return( lexer_at);
   case '\\': return( lexer_backslash);
   case '`' : return( lexer_backtick);
   case '{' : return( lexer_brace_l);
   case '}' : return( lexer_brace_r);
   case '[' : return( lexer_bracket_l);
   case ']' : return( lexer_bracket_r);
   case '(' : return( lexer_parenthesis_l);
   case ')' : return( lexer_parenthesis_r);
   case ';' : return( lexer_semicolon);

   // operators
   case '&' : return( lexer_ampersand);
   case '|' : return( lexer_bar);
   case '^' : return( lexer_circonflex);
   case ':' : return( lexer_colon);
   case ',' : return( lexer_comma);
   case '.' : return( lexer_dot);
   case '=' : return( lexer_eq);
   case '>' : return( lexer_gt);
   case '#' : return( lexer_hash);
   case '<' : return( lexer_lt);
   case '-' : return( lexer_minus);
   case '!' : return( lexer_exclamation);
   case '%' : return( lexer_percent);
   case '+' : return( lexer_plus);
   case '?' : return( lexer_questionmark);
   case '/' : return( lexer_slash);
   case '*' : return( lexer_star);
   case '~' : return( lexer_tilde);

   // multichar operators
   case 'A' : return( lexer_ampersand_ampersand);
   case 'B' : return( lexer_ampersand_eq);
   case 'C' : return( lexer_bar_bar);
   case 'D' : return( lexer_bar_eq);
   case 'E' : return( lexer_circonflex_eq);
   case 'F' : return( lexer_eq_eq);
   case 'G' : return( lexer_gt_eq);
   case 'H' : return( lexer_gt_gt);
   case 'I' : return( lexer_gt_gt_eq);
   case 'J' : return( lexer_hash_hash);
   case 'K' : return( lexer_lt_eq);
   case 'L' : return( lexer_lt_lt);
   case 'M' : return( lexer_lt_lt_eq);
   case 'N' : return( lexer_minus_eq);
   case 'O' : return( lexer_minus_gt);
   case 'P' : return( lexer_minus_minus);
   case 'Q' : return( lexer_exclamation_eq);
   case 'R' : return( lexer_percent_eq);
   case 'S' : return( lexer_plus_eq);
   case 'T' : return( lexer_plus_plus);
   case 'U' : return( lexer_slash_eq);
   case 'V' : return( lexer_star_eq);

   case 'W' : return( lexer_ellipsis);
   }

   code = lexer_ascii_to_code[ index];

   assert( ! lexer_code_is_state( code));
   return( code);
}


int   lexer_state_for_c_string( uint8_t *s)
{
   if( ! *s || ! s[1])
      return( -1);

   switch( s[ 1])
   {
   case '_' : return( ! strncmp( (char *) s, "C_COMMENT", 9)    ? lexer_multiline_comment : -1);
   case 'D' : return( ! strncmp( (char *) s, "IDENTIFIER", 10)  ? lexer_identifier : -1);
   case 'H' :
      switch( s[ 0])
      {
      case 'C' :
         return( ! strncmp( (char *) s, "CHARACTERS", 10)  ? lexer_characters : -1);
      case 'W' :
         return( ! strncmp( (char *) s, "WHITESPACE", 10)  ? lexer_whitespace : -1);
      }
      break;
   case 'N' : return( ! strncmp( (char *) s, "UNKNOWN", 7)      ? lexer_unknown : -1);
   case 'O' : return( ! strncmp( (char *) s, "EOF", 3)          ? lexer_eof     : -1);
   case 'R' : return( ! strncmp( (char *) s, "PREPROCESS", 10)  ? lexer_cpp     : -1);
   case 'P' : return( ! strncmp( (char *) s, "CPP_COMMENT", 11) ? lexer_eol_comment : -1);
   case 'T' : return( ! strncmp( (char *) s, "STRING", 6)       ? lexer_string  : -1);
   case 'U' : return( ! strncmp( (char *) s, "NUMBER", 6)       ? lexer_number  : -1);
   }
   return( -1);
}


int   lexer_error_for_c_string( uint8_t *s)
{
   if( strlen( (char *) s) < 14)
      return( -1);

   switch( s[ 12])
   {
   case 'N' : return( ! strncmp( (char *) s, "MISPLACED_CONTINUATION", 22)
                        ? lexer_error_misplaced_continuation : -1);
   case 'A' : return( ! strncmp( (char *) s, "TRUNCATED_CHARACTERS", 20)
                        ? lexer_error_truncated_characters : -1);
   case 'R' : return( ! strncmp( (char *) s, "TRUNCATED_STRING", 16)
                        ? lexer_error_truncated_string     : -1);
   case 'C' : return( ! strncmp( (char *) s, "TRUNCATED_C_COMMENT", 19)
                        ? lexer_error_truncated_multiline_comment : -1);
   case 'E' : return( ! strncmp( (char *) s, "ZERO_CHARACTER", 14)
                        ? lexer_error_zero_character : -1);
   }
   return( -1);
}


int   lexer_operator_for_c_string( uint8_t *s)
{
   if( ! *s || ! s[1])
      return( -1);

   switch( *s)
   {
   case '!' :
      switch( s[ 1])
      {
      case '=' : return( lexer_exclamation_eq);
      }
      return( lexer_exclamation);

   case '#' :
      switch( s[ 1])
      {
      case '#' : return( lexer_hash_hash);
      }
      return( lexer_hash);

   case '%' :
      switch( s[ 1])
      {
      case '=' : return( lexer_percent_eq);
      }
      return( lexer_percent);

   case '&':
      switch( s[ 1])
      {
      case '&' : return( lexer_ampersand_ampersand);
      case '=' : return( lexer_ampersand_eq);
      }
      return( lexer_ampersand);

   case '*' :
      switch( s[ 1])
      {
      case '=' : return( lexer_star_eq);
      }
      return( lexer_star);


   case '+' :
      switch( s[ 1])
      {
      case '=' : return( lexer_plus_eq);
      case '+' : return( lexer_plus_plus);
      }
      return( lexer_plus);

   case ',' :
      return( lexer_comma);

   case '-' :
      switch( s[ 1])
      {
      case '=' : return( lexer_minus_eq);
      case '>' : return( lexer_minus_gt);
      case '-' : return( lexer_minus_minus);
      }
      return( lexer_minus);

   case '.' :
      return( lexer_dot);

   case '/' :
      switch( s[ 1])
      {
      case '=' : return( lexer_slash_eq);
      }
      return( lexer_slash);

   case ':' :
      return( lexer_colon);

   case '<' :
      switch( s[ 1])
      {
      case '<' :
         switch( s[ 2])
         {
            case '=' : return( lexer_lt_lt_eq);
            default  : return( lexer_lt_lt);
         }
         case '=' : return( lexer_lt_eq);
      }
      return( lexer_lt);

   case '=' :
      switch( s[ 1])
      {
      case '=' : return( lexer_eq_eq);
      }
      return( lexer_eq);

   case '>' :
      switch( s[ 1])
      {
      case '>' :
         switch( s[ 2])
         {
            case '=' : return( lexer_gt_gt_eq);
            default  : return( lexer_gt_gt);
         }
         break;

      case '=' : return( lexer_gt_eq);
      }
      return( lexer_gt);

   case '?' :
      return( lexer_questionmark);

   case '^' :
      switch( s[ 1])
      {
      case '=' : return( lexer_circonflex_eq);
      }
      return( lexer_circonflex);

   case '|' :
      switch( s[ 1])
      {
      case '&' : return( lexer_bar_bar);
      case '=' : return( lexer_bar_eq);
      }
      return( lexer_bar);

   case '~' :
      return( lexer_tilde);

   }

   assert( ! lexer_is_operator_character( *s));

   return( -1);
}


size_t   lexer_code_c_string_description( lexer_code_t code, char *buf, size_t length)
{
   char   *s;
   int    value;
   char   *info;

   if( lexer_code_is_state( code))
   {
      s = lexer_state_c_string_description( (enum lexer_state) code);
      info = "";
   }
   else
      if( lexer_code_is_error( code))
      {
         s = lexer_error_c_string_description( (enum lexer_error) code);
         info = "ERROR ";
      }
      else
         if( lexer_code_is_operator( code))
         {
            s    = lexer_operator_code_c_string_description( (enum lexer_operator_code) code);
            info = "OPERATOR ";
         }
         else
            if( lexer_code_is_multichar( code))
            {
               s = lexer_multichar_c_string_description( (enum lexer_multichar_code) code);
               info = "";
            }
            else
            {
               value = lexer_code_get_value( code);
               if( lexer_code_is_utf8( code))
                  return( snprintf( buf, length, "UTF8 %0x", value));
               else
                  if( lexer_code_is_unprintable( code))
                     return( snprintf( buf, length, "ASCII %d", value));
                  else
                     return( snprintf( buf, length, "ASCII '%c'", value));
            }

   assert( s);
   return( snprintf( buf, length, "%s%s", info, s));
}
