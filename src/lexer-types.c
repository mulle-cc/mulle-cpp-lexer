//
//  lexer-types.c
//  mulle-cpp-lexer
//
//  Copyright (c) 2026 Nat! - Mulle kybernetiK.
//  All rights reserved.
//
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//
//  Redistributions of source code must retain the above copyright notice, this
//  list of conditions and the following disclaimer.
//
//  Redistributions in binary form must reproduce the above copyright notice,
//  this list of conditions and the following disclaimer in the documentation
//  and/or other materials provided with the distribution.
//
//  Neither the name of Mulle kybernetiK nor the names of its contributors
//  may be used to endorse or promote products derived from this software
//  without specific prior written permission.
//
//  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
//  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
//  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
//  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
//  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
//  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
//  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
//  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
//  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
//  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
//  POSSIBILITY OF SUCH DAMAGE.
//

#include "lexer-types.h"

#include <string.h>
#include <stdio.h>

#include <mulle-buffer/mulle-buffer.h>
#include <mulle-sprintf/mulle-sprintf.h>


#ifdef U
#undef U
#endif
#define U( x)  LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable|mulle_cpp_lexer_kind_nonascii, x)

#ifdef W
#undef W
#endif
#define W   mulle_cpp_lexer_whitespace

#ifdef E
#undef E
#endif
#define E   mulle_cpp_lexer_newline

#ifdef I
#undef I
#endif
#define I   mulle_cpp_lexer_identifier

#ifdef S
#undef S
#endif
#define S   mulle_cpp_lexer_string

#ifdef C
#undef C
#endif
#define C   mulle_cpp_lexer_characters

#ifdef N
#undef N
#endif
#define N   mulle_cpp_lexer_number

mulle_cpp_lexer_code_t       mulle_cpp_lexer_ascii_to_code[ 256] =
{
   /* unprintables - sans mulle_cpp_lexer_whitespace */
   mulle_cpp_lexer_null, mulle_cpp_lexer_soh, mulle_cpp_lexer_stx,  mulle_cpp_lexer_etx, mulle_cpp_lexer_eot, mulle_cpp_lexer_enq, mulle_cpp_lexer_ack, mulle_cpp_lexer_bell,
   mulle_cpp_lexer_backspace, W, E, W,  W, E, mulle_cpp_lexer_so, mulle_cpp_lexer_si,
   mulle_cpp_lexer_dle, mulle_cpp_lexer_dc1, mulle_cpp_lexer_dc2, mulle_cpp_lexer_dc3, mulle_cpp_lexer_dc4, mulle_cpp_lexer_nak, mulle_cpp_lexer_syn, mulle_cpp_lexer_etb,
   mulle_cpp_lexer_can, mulle_cpp_lexer_em,  mulle_cpp_lexer_sub, mulle_cpp_lexer_esc, mulle_cpp_lexer_fs , mulle_cpp_lexer_gs,  mulle_cpp_lexer_rs,  mulle_cpp_lexer_us,

   /* operators sans mulle_cpp_lexer_whitespace and quotes */
   //  040 sp   041  !   042  "   043  #   044  $   045  %   046  &   047  '
   W,  mulle_cpp_lexer_exclamation, S, mulle_cpp_lexer_hash, I, mulle_cpp_lexer_percent, mulle_cpp_lexer_ampersand,  C,
   //  050  (   051  )   052  *   053  +   054  ,   055  -   056  .   057  /
   mulle_cpp_lexer_parenthesis_l, mulle_cpp_lexer_parenthesis_r, mulle_cpp_lexer_star, mulle_cpp_lexer_plus, mulle_cpp_lexer_comma, mulle_cpp_lexer_minus, mulle_cpp_lexer_dot, mulle_cpp_lexer_slash,
   //  060  0   061  1   062  2   063  3   064  4   065  5   066  6   067  7
   N, N, N, N,  N, N, N, N,
   //  070  8   071  9   072  :   073  ;   074  <   075  =   076  >   077  ?
   N, N, mulle_cpp_lexer_colon, mulle_cpp_lexer_semicolon, mulle_cpp_lexer_lt, mulle_cpp_lexer_eq, mulle_cpp_lexer_gt, mulle_cpp_lexer_questionmark,
   //  100  @   101  A   102  B   103  C   104  D   105  E   106  F   107  G
   mulle_cpp_lexer_at, I, I, I,  I, I, I, I,
   //  110  H   111  I   112  J   113  K   114  L   115  M   116  N   117  O
   I, I, I, I,  I, I, I, I,
   //  120  P   121  Q   122  R   123  S   124  T   125  U   126  V   127  W
   I, I, I, I,  I, I, I, I,
   //  130  X   131  Y   132  Z   133  [   134  \   135  ]   136  ^   137  _
   I, I, I, mulle_cpp_lexer_brace_l,  mulle_cpp_lexer_backslash, mulle_cpp_lexer_bracket_r, mulle_cpp_lexer_circonflex, I,
   //  140  `   141  a   142  b   143  c   144  d   145  e   146  f   147  g
   mulle_cpp_lexer_backtick, I, I, I,  I, I, I, I,
   //  150  h   151  i   152  j   153  k   154  l   155  m   156  n   157  o
   I, I, I, I,  I, I, I, I,
   //  160  p   161  q   162  r   163  s   164  t   165  u   166  v   167  w
   I, I, I, I,  I, I, I, I,
   //  170  x   171  y   172  z   173  {   174  |   175  }   176  ~   177 del
   I, I, I, mulle_cpp_lexer_brace_l, mulle_cpp_lexer_bar, mulle_cpp_lexer_brace_r, mulle_cpp_lexer_tilde, mulle_cpp_lexer_delete,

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


mulle_cpp_lexer_code_t    mulle_cpp_lexer_code_concat( mulle_cpp_lexer_code_t a, mulle_cpp_lexer_code_t b)
{
   switch( a)
   {
   case mulle_cpp_lexer_ampersand :
      switch( b)
      {
      case mulle_cpp_lexer_ampersand: return( mulle_cpp_lexer_ampersand_ampersand);
      case mulle_cpp_lexer_eq       : return( mulle_cpp_lexer_ampersand_eq);
      }
      break;

   case mulle_cpp_lexer_bar :
      switch( b)
      {
      case mulle_cpp_lexer_bar      : return( mulle_cpp_lexer_bar_bar);
      case mulle_cpp_lexer_eq       : return( mulle_cpp_lexer_bar_eq);
      }
      break;

   case mulle_cpp_lexer_circonflex :
      switch( b)
      {
      case mulle_cpp_lexer_eq       : return( mulle_cpp_lexer_circonflex_eq);
      }
      break;

   case mulle_cpp_lexer_eq          : return( b == mulle_cpp_lexer_eq ? mulle_cpp_lexer_eq_eq : 0);

   case mulle_cpp_lexer_exclamation : return( b == mulle_cpp_lexer_eq ? mulle_cpp_lexer_exclamation_eq : 0);

   case mulle_cpp_lexer_gt :
      switch( b)
      {
      case mulle_cpp_lexer_eq    : return( mulle_cpp_lexer_gt_eq);
      case mulle_cpp_lexer_gt    : return( mulle_cpp_lexer_gt_gt);
      case mulle_cpp_lexer_gt_eq : return( mulle_cpp_lexer_gt_gt_eq);
      }
      break;

   case mulle_cpp_lexer_hash     : return( b == mulle_cpp_lexer_hash ? mulle_cpp_lexer_hash_hash : 0);

   case mulle_cpp_lexer_lt :
      switch( b)
      {
      case mulle_cpp_lexer_eq    : return( mulle_cpp_lexer_lt_eq);
      case mulle_cpp_lexer_lt    : return( mulle_cpp_lexer_lt_lt);
      case mulle_cpp_lexer_lt_eq : return( mulle_cpp_lexer_lt_lt_eq);
      }
      break;


   case mulle_cpp_lexer_minus :
      switch( b)
      {
      case mulle_cpp_lexer_eq    : return( mulle_cpp_lexer_minus_eq);
      case mulle_cpp_lexer_gt    : return( mulle_cpp_lexer_minus_gt);
      case mulle_cpp_lexer_minus : return( mulle_cpp_lexer_minus_minus);
      }
      break;

   case mulle_cpp_lexer_percent  : return( b == mulle_cpp_lexer_eq ? mulle_cpp_lexer_percent_eq : 0);

   case mulle_cpp_lexer_plus :
      switch( b)
      {
      case mulle_cpp_lexer_eq   : return( mulle_cpp_lexer_plus_eq);
      case mulle_cpp_lexer_plus : return( mulle_cpp_lexer_plus_plus);
      }
      break;

   case mulle_cpp_lexer_slash    : return( b == mulle_cpp_lexer_eq ? mulle_cpp_lexer_slash_eq : 0);
   case mulle_cpp_lexer_star     : return( b == mulle_cpp_lexer_eq ? mulle_cpp_lexer_star_eq : 0);
   }
   return( 0);
}


//
// All of these functions are only used for dumping and debugging
//
char  *mulle_cpp_lexer_state_c_string_description( enum mulle_cpp_lexer_state state)
{
   switch( state)
   {
   case mulle_cpp_lexer_unknown           : return( "UNKNOWN");

   case mulle_cpp_lexer_whitespace        : return( "WHITESPACE");
   case mulle_cpp_lexer_newline           : return( "NEWLINE");
   case mulle_cpp_lexer_multiline_comment : return( "C_COMMENT");
   case mulle_cpp_lexer_eol_comment       : return( "CPP_COMMENT");
   case mulle_cpp_lexer_eof               : return( "EOF");

   case mulle_cpp_lexer_identifier        : return( "IDENTIFIER");
   case mulle_cpp_lexer_characters        : return( "CHARACTERS");
   case mulle_cpp_lexer_string            : return( "STRING");
   case mulle_cpp_lexer_lozenge_string    : return( "LOZENGE_STRING");
   case mulle_cpp_lexer_number            : return( "NUMBER");
   case mulle_cpp_lexer_integer           : return( "INTEGER");

   case mulle_cpp_lexer_cpp               : return( "PREPROCESS");
   case mulle_cpp_lexer_ignored           : return( "IGNORED");
   }
   return( 0);
}


char  *mulle_cpp_lexer_error_c_string_description( enum mulle_cpp_lexer_error state)
{
   switch( state)
   {
   case mulle_cpp_lexer_error_truncated_characters         : return( "TRUNCATED_CHARACTERS");
   case mulle_cpp_lexer_error_truncated_string             : return( "TRUNCATED_STRING");
   case mulle_cpp_lexer_error_truncated_multiline_comment  : return( "TRUNCATED_C_COMMENT");
   case mulle_cpp_lexer_error_misplaced_continuation       : return( "MISPLACED_CONTINUATION");
   case mulle_cpp_lexer_error_zero_character               : return( "ZERO_CHARACTER");
   }
   return( 0);
}


char  *mulle_cpp_lexer_operator_code_c_string_description( enum mulle_cpp_lexer_operator_code op)
{
   switch( op)
   {
   case mulle_cpp_lexer_ampersand            : return( "&");
   case mulle_cpp_lexer_bar                  : return( "|");
   case mulle_cpp_lexer_circonflex           : return( "^");
   case mulle_cpp_lexer_colon                : return( ":");
   case mulle_cpp_lexer_comma                : return( ",");
   case mulle_cpp_lexer_dot                  : return( ".");
   case mulle_cpp_lexer_eq                   : return( "=");
   case mulle_cpp_lexer_gt                   : return( ">");
   case mulle_cpp_lexer_hash                 : return( "#");
   case mulle_cpp_lexer_lt                   : return( "<");
   case mulle_cpp_lexer_minus                : return( "-");
   case mulle_cpp_lexer_exclamation          : return( "!");
   case mulle_cpp_lexer_percent              : return( "%");
   case mulle_cpp_lexer_plus                 : return( "+");
   case mulle_cpp_lexer_questionmark         : return( "?");
   case mulle_cpp_lexer_slash                : return( "/");
   case mulle_cpp_lexer_star                 : return( "*");
   case mulle_cpp_lexer_tilde                : return( "~");

   case mulle_cpp_lexer_ampersand_ampersand  : return( "&&");
   case mulle_cpp_lexer_ampersand_eq         : return( "&=");
   case mulle_cpp_lexer_bar_bar              : return( "||");
   case mulle_cpp_lexer_bar_eq               : return( "|=");
   case mulle_cpp_lexer_circonflex_eq        : return( "^=");
   case mulle_cpp_lexer_circonflex_circonflex: return( "^^");
   case mulle_cpp_lexer_eq_eq                : return( "==");
   case mulle_cpp_lexer_gt_eq                : return( ">=");
   case mulle_cpp_lexer_gt_gt                : return( ">>");
   case mulle_cpp_lexer_gt_gt_eq             : return( ">>=");
   case mulle_cpp_lexer_hash_hash            : return( "##");
   case mulle_cpp_lexer_lt_eq                : return( "<=");
   case mulle_cpp_lexer_lt_lt                : return( "<<");
   case mulle_cpp_lexer_lt_lt_eq             : return( "<<=");
   case mulle_cpp_lexer_minus_eq             : return( "-=");
   case mulle_cpp_lexer_minus_gt             : return( "->");
   case mulle_cpp_lexer_minus_minus          : return( "--");
   case mulle_cpp_lexer_exclamation_eq       : return( "!=");
   case mulle_cpp_lexer_percent_eq           : return( "%=");
   case mulle_cpp_lexer_plus_eq              : return( "+=");
   case mulle_cpp_lexer_plus_plus            : return( "++");
   case mulle_cpp_lexer_slash_eq             : return( "/=");
   case mulle_cpp_lexer_star_eq              : return( "*=");
   }
   return( NULL);
}



char  *mulle_cpp_lexer_normal_c_string_description( enum mulle_cpp_lexer_normal_code c)
{
   switch( c)
   {
   case mulle_cpp_lexer_at            : return(  "@");
   case mulle_cpp_lexer_backslash     : return(  "\\");
   case mulle_cpp_lexer_backtick      : return(  "`");
   case mulle_cpp_lexer_brace_l       : return(  "{");
   case mulle_cpp_lexer_brace_r       : return(  "}");
   case mulle_cpp_lexer_bracket_l     : return(  "[");
   case mulle_cpp_lexer_bracket_r     : return(  "]");
   case mulle_cpp_lexer_parenthesis_l : return(  "(");
   case mulle_cpp_lexer_parenthesis_r : return(  ")");
   case mulle_cpp_lexer_semicolon     : return(  ";");
   }
   return( 0);
}


char  *mulle_cpp_lexer_multichar_c_string_description( enum mulle_cpp_lexer_multichar_code c)
{
   switch( c)
   {
   case mulle_cpp_lexer_ellipsis      : return(  "...");
   }
   return( 0);
}


//
// Each code has a number associated (cardinal number is probably the terminus)
// with it, which can be useful for lookup tables. You must not pass in a
// state or error though. Operators have their own special code, which is
// basically random. The main thing is that it is distinct.
//
unsigned int   mulle_cpp_lexer_code_get_index( mulle_cpp_lexer_code_t code)
{
   assert( ! mulle_cpp_lexer_code_is_state_or_error( code));

   // If the compiler doesn't binary search this, we are in trouble...
   // As we know that "normal" values can't be in the ranges
   // occupied by the A-Z a-z 0-9 and the used operators, we use those
   // ranges for numbers

   switch( code)
   {
   // syntax
   case mulle_cpp_lexer_at                   : return( '@');
   case mulle_cpp_lexer_backslash            : return( '\\');
   case mulle_cpp_lexer_backtick             : return( '`');
   case mulle_cpp_lexer_brace_l              : return( '{');
   case mulle_cpp_lexer_brace_r              : return( '}');
   case mulle_cpp_lexer_bracket_l            : return( '[');
   case mulle_cpp_lexer_bracket_r            : return( ']');
   case mulle_cpp_lexer_parenthesis_l        : return( '(');
   case mulle_cpp_lexer_parenthesis_r        : return( ')');
   case mulle_cpp_lexer_semicolon            : return( ';');

   // operators
   case mulle_cpp_lexer_ampersand            : return( '&');
   case mulle_cpp_lexer_bar                  : return( '|');
   case mulle_cpp_lexer_circonflex           : return( '^');
   case mulle_cpp_lexer_colon                : return( ':');
   case mulle_cpp_lexer_comma                : return( ',');
   case mulle_cpp_lexer_dot                  : return( '.');
   case mulle_cpp_lexer_eq                   : return( '=');
   case mulle_cpp_lexer_gt                   : return( '>');
   case mulle_cpp_lexer_hash                 : return( '#');
   case mulle_cpp_lexer_lt                   : return( '<');
   case mulle_cpp_lexer_minus                : return( '-');
   case mulle_cpp_lexer_exclamation          : return( '!');
   case mulle_cpp_lexer_percent              : return( '%');
   case mulle_cpp_lexer_plus                 : return( '+');
   case mulle_cpp_lexer_questionmark         : return( '?');
   case mulle_cpp_lexer_slash                : return( '/');
   case mulle_cpp_lexer_star                 : return( '*');
   case mulle_cpp_lexer_tilde                : return( '~');

   // multichar operators
   case mulle_cpp_lexer_ampersand_ampersand  : return( 'A');
   case mulle_cpp_lexer_ampersand_eq         : return( 'B');
   case mulle_cpp_lexer_bar_bar              : return( 'C');
   case mulle_cpp_lexer_bar_eq               : return( 'D');
   case mulle_cpp_lexer_circonflex_eq        : return( 'E');
   case mulle_cpp_lexer_circonflex_circonflex: return( 'X');
   case mulle_cpp_lexer_eq_eq                : return( 'F');
   case mulle_cpp_lexer_gt_eq                : return( 'G');
   case mulle_cpp_lexer_gt_gt                : return( 'H');
   case mulle_cpp_lexer_gt_gt_eq             : return( 'I');
   case mulle_cpp_lexer_hash_hash            : return( 'J');
   case mulle_cpp_lexer_lt_eq                : return( 'K');
   case mulle_cpp_lexer_lt_lt                : return( 'L');
   case mulle_cpp_lexer_lt_lt_eq             : return( 'M');
   case mulle_cpp_lexer_minus_eq             : return( 'N');
   case mulle_cpp_lexer_minus_gt             : return( 'O');
   case mulle_cpp_lexer_minus_minus          : return( 'P');
   case mulle_cpp_lexer_exclamation_eq       : return( 'Q');
   case mulle_cpp_lexer_percent_eq           : return( 'R');
   case mulle_cpp_lexer_plus_eq              : return( 'S');
   case mulle_cpp_lexer_plus_plus            : return( 'T');
   case mulle_cpp_lexer_slash_eq             : return( 'U');
   case mulle_cpp_lexer_star_eq              : return( 'V');

   case mulle_cpp_lexer_ellipsis             : return( 'W');
   }

   return( mulle_cpp_lexer_code_get_value( code));
}


mulle_cpp_lexer_code_t   mulle_cpp_lexer_code_with_index( unsigned int index)
{
   mulle_cpp_lexer_code_t   code;

   // If the compiler doesn't binary search this, we are in trouble...
   // As we know that "normal" values can't be in the ranges
   // occupied by the A-Z a-z 0-9 and the used operators, we use those
   // ranges for numbers

   switch( index)
   {
   // syntax
   case '@' : return( mulle_cpp_lexer_at);
   case '\\': return( mulle_cpp_lexer_backslash);
   case '`' : return( mulle_cpp_lexer_backtick);
   case '{' : return( mulle_cpp_lexer_brace_l);
   case '}' : return( mulle_cpp_lexer_brace_r);
   case '[' : return( mulle_cpp_lexer_bracket_l);
   case ']' : return( mulle_cpp_lexer_bracket_r);
   case '(' : return( mulle_cpp_lexer_parenthesis_l);
   case ')' : return( mulle_cpp_lexer_parenthesis_r);
   case ';' : return( mulle_cpp_lexer_semicolon);

   // operators
   case '&' : return( mulle_cpp_lexer_ampersand);
   case '|' : return( mulle_cpp_lexer_bar);
   case '^' : return( mulle_cpp_lexer_circonflex);
   case ':' : return( mulle_cpp_lexer_colon);
   case ',' : return( mulle_cpp_lexer_comma);
   case '.' : return( mulle_cpp_lexer_dot);
   case '=' : return( mulle_cpp_lexer_eq);
   case '>' : return( mulle_cpp_lexer_gt);
   case '#' : return( mulle_cpp_lexer_hash);
   case '<' : return( mulle_cpp_lexer_lt);
   case '-' : return( mulle_cpp_lexer_minus);
   case '!' : return( mulle_cpp_lexer_exclamation);
   case '%' : return( mulle_cpp_lexer_percent);
   case '+' : return( mulle_cpp_lexer_plus);
   case '?' : return( mulle_cpp_lexer_questionmark);
   case '/' : return( mulle_cpp_lexer_slash);
   case '*' : return( mulle_cpp_lexer_star);
   case '~' : return( mulle_cpp_lexer_tilde);

   // multichar operators
   case 'A' : return( mulle_cpp_lexer_ampersand_ampersand);
   case 'B' : return( mulle_cpp_lexer_ampersand_eq);
   case 'C' : return( mulle_cpp_lexer_bar_bar);
   case 'D' : return( mulle_cpp_lexer_bar_eq);
   case 'E' : return( mulle_cpp_lexer_circonflex_eq);
   case 'X' : return( mulle_cpp_lexer_circonflex_circonflex);
   case 'F' : return( mulle_cpp_lexer_eq_eq);
   case 'G' : return( mulle_cpp_lexer_gt_eq);
   case 'H' : return( mulle_cpp_lexer_gt_gt);
   case 'I' : return( mulle_cpp_lexer_gt_gt_eq);
   case 'J' : return( mulle_cpp_lexer_hash_hash);
   case 'K' : return( mulle_cpp_lexer_lt_eq);
   case 'L' : return( mulle_cpp_lexer_lt_lt);
   case 'M' : return( mulle_cpp_lexer_lt_lt_eq);
   case 'N' : return( mulle_cpp_lexer_minus_eq);
   case 'O' : return( mulle_cpp_lexer_minus_gt);
   case 'P' : return( mulle_cpp_lexer_minus_minus);
   case 'Q' : return( mulle_cpp_lexer_exclamation_eq);
   case 'R' : return( mulle_cpp_lexer_percent_eq);
   case 'S' : return( mulle_cpp_lexer_plus_eq);
   case 'T' : return( mulle_cpp_lexer_plus_plus);
   case 'U' : return( mulle_cpp_lexer_slash_eq);
   case 'V' : return( mulle_cpp_lexer_star_eq);

   case 'W' : return( mulle_cpp_lexer_ellipsis);
   }

   code = mulle_cpp_lexer_ascii_to_code[ index];

   assert( ! mulle_cpp_lexer_code_is_state( code));
   return( code);
}


int   mulle_cpp_lexer_state_for_c_string( uint8_t *s)
{
   if( ! *s || ! s[1])
      return( -1);

   switch( s[ 1])
   {
   case '_' : return( ! strncmp( (char *) s, "C_COMMENT", 9)    ? mulle_cpp_lexer_multiline_comment : -1);
   case 'D' : return( ! strncmp( (char *) s, "IDENTIFIER", 10)  ? mulle_cpp_lexer_identifier : -1);
   case 'H' :
      switch( s[ 0])
      {
      case 'C' :
         return( ! strncmp( (char *) s, "CHARACTERS", 10)  ? mulle_cpp_lexer_characters : -1);
      case 'W' :
         return( ! strncmp( (char *) s, "WHITESPACE", 10)  ? mulle_cpp_lexer_whitespace : -1);
      }
      break;
   case 'N' : return( ! strncmp( (char *) s, "UNKNOWN", 7)      ? mulle_cpp_lexer_unknown : -1);
   case 'O' : return( ! strncmp( (char *) s, "EOF", 3)          ? mulle_cpp_lexer_eof     : -1);
   case 'R' : return( ! strncmp( (char *) s, "PREPROCESS", 10)  ? mulle_cpp_lexer_cpp     : -1);
   case 'P' : return( ! strncmp( (char *) s, "CPP_COMMENT", 11) ? mulle_cpp_lexer_eol_comment : -1);
   case 'T' : return( ! strncmp( (char *) s, "STRING", 6)       ? mulle_cpp_lexer_string  : -1);
   case 'U' : return( ! strncmp( (char *) s, "NUMBER", 6)       ? mulle_cpp_lexer_number  : -1);
   }
   return( -1);
}


int   mulle_cpp_lexer_error_for_c_string( uint8_t *s)
{
   if( strlen( (char *) s) < 14)
      return( -1);

   switch( s[ 12])
   {
   case 'N' : return( ! strncmp( (char *) s, "MISPLACED_CONTINUATION", 22)
                        ? mulle_cpp_lexer_error_misplaced_continuation : -1);
   case 'A' : return( ! strncmp( (char *) s, "TRUNCATED_CHARACTERS", 20)
                        ? mulle_cpp_lexer_error_truncated_characters : -1);
   case 'R' : return( ! strncmp( (char *) s, "TRUNCATED_STRING", 16)
                        ? mulle_cpp_lexer_error_truncated_string     : -1);
   case 'C' : return( ! strncmp( (char *) s, "TRUNCATED_C_COMMENT", 19)
                        ? mulle_cpp_lexer_error_truncated_multiline_comment : -1);
   case 'E' : return( ! strncmp( (char *) s, "ZERO_CHARACTER", 14)
                        ? mulle_cpp_lexer_error_zero_character : -1);
   }
   return( -1);
}


int   mulle_cpp_lexer_operator_for_c_string( uint8_t *s)
{
   if( ! *s || ! s[1])
      return( -1);

   switch( *s)
   {
   case '!' :
      switch( s[ 1])
      {
      case '=' : return( mulle_cpp_lexer_exclamation_eq);
      }
      return( mulle_cpp_lexer_exclamation);

   case '#' :
      switch( s[ 1])
      {
      case '#' : return( mulle_cpp_lexer_hash_hash);
      }
      return( mulle_cpp_lexer_hash);

   case '%' :
      switch( s[ 1])
      {
      case '=' : return( mulle_cpp_lexer_percent_eq);
      }
      return( mulle_cpp_lexer_percent);

   case '&':
      switch( s[ 1])
      {
      case '&' : return( mulle_cpp_lexer_ampersand_ampersand);
      case '=' : return( mulle_cpp_lexer_ampersand_eq);
      }
      return( mulle_cpp_lexer_ampersand);

   case '*' :
      switch( s[ 1])
      {
      case '=' : return( mulle_cpp_lexer_star_eq);
      }
      return( mulle_cpp_lexer_star);


   case '+' :
      switch( s[ 1])
      {
      case '=' : return( mulle_cpp_lexer_plus_eq);
      case '+' : return( mulle_cpp_lexer_plus_plus);
      }
      return( mulle_cpp_lexer_plus);

   case ',' :
      return( mulle_cpp_lexer_comma);

   case '-' :
      switch( s[ 1])
      {
      case '=' : return( mulle_cpp_lexer_minus_eq);
      case '>' : return( mulle_cpp_lexer_minus_gt);
      case '-' : return( mulle_cpp_lexer_minus_minus);
      }
      return( mulle_cpp_lexer_minus);

   case '.' :
      return( mulle_cpp_lexer_dot);

   case '/' :
      switch( s[ 1])
      {
      case '=' : return( mulle_cpp_lexer_slash_eq);
      }
      return( mulle_cpp_lexer_slash);

   case ':' :
      return( mulle_cpp_lexer_colon);

   case '<' :
      switch( s[ 1])
      {
      case '<' :
         switch( s[ 2])
         {
            case '=' : return( mulle_cpp_lexer_lt_lt_eq);
            default  : return( mulle_cpp_lexer_lt_lt);
         }
         case '=' : return( mulle_cpp_lexer_lt_eq);
      }
      return( mulle_cpp_lexer_lt);

   case '=' :
      switch( s[ 1])
      {
      case '=' : return( mulle_cpp_lexer_eq_eq);
      }
      return( mulle_cpp_lexer_eq);

   case '>' :
      switch( s[ 1])
      {
      case '>' :
         switch( s[ 2])
         {
            case '=' : return( mulle_cpp_lexer_gt_gt_eq);
            default  : return( mulle_cpp_lexer_gt_gt);
         }
         break;

      case '=' : return( mulle_cpp_lexer_gt_eq);
      }
      return( mulle_cpp_lexer_gt);

   case '?' :
      return( mulle_cpp_lexer_questionmark);

   case '^' :
      // no mode here, like all the other entries: this maps syntax to opcode,
      // and the lexer decides if ^^ ever reaches a caller (only in GLSL mode)
      switch( s[ 1])
      {
      case '=' : return( mulle_cpp_lexer_circonflex_eq);
      case '^' : return( mulle_cpp_lexer_circonflex_circonflex);
      }
      return( mulle_cpp_lexer_circonflex);

   case '|' :
      switch( s[ 1])
      {
      case '&' : return( mulle_cpp_lexer_bar_bar);
      case '=' : return( mulle_cpp_lexer_bar_eq);
      }
      return( mulle_cpp_lexer_bar);

   case '~' :
      return( mulle_cpp_lexer_tilde);

   }

   assert( ! mulle_cpp_lexer_is_operator_character( *s));

   return( -1);
}


size_t   mulle_cpp_lexer_code_c_string_description( mulle_cpp_lexer_code_t code, struct mulle_buffer *buf)
{
   char   *s;
   int    value;
   char   *info;

   if( mulle_cpp_lexer_code_is_state( code))
   {
      s = mulle_cpp_lexer_state_c_string_description( (enum mulle_cpp_lexer_state) code);
      info = "";
   }
   else
      if( mulle_cpp_lexer_code_is_error( code))
      {
         s = mulle_cpp_lexer_error_c_string_description( (enum mulle_cpp_lexer_error) code);
         info = "ERROR ";
      }
      else
         if( mulle_cpp_lexer_code_is_operator( code))
         {
            s    = mulle_cpp_lexer_operator_code_c_string_description( (enum mulle_cpp_lexer_operator_code) code);
            info = "OPERATOR ";
         }
         else
            if( mulle_cpp_lexer_code_is_multichar( code))
            {
               s = mulle_cpp_lexer_multichar_c_string_description( (enum mulle_cpp_lexer_multichar_code) code);
               info = "";
            }
            else
            {
               value = mulle_cpp_lexer_code_get_value( code);
               if( mulle_cpp_lexer_code_is_utf8( code))
                  return( mulle_buffer_sprintf( buf, "UTF8 %0x", value));
               else
                  if( mulle_cpp_lexer_code_is_unprintable( code))
                     return( mulle_buffer_sprintf( buf, "ASCII %d", value));
                  else
                     return( mulle_buffer_sprintf( buf, "ASCII '%c'", value));
            }

   assert( s);
   return( mulle_buffer_sprintf( buf, "%s%s", info, s));
}
