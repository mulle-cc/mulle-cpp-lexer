//
//  lexer-types.h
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

#ifndef mulle_cpp_lexer_types_h__
#define mulle_cpp_lexer_types_h__

#include <stdint.h>
#include <stddef.h>
#include <assert.h>


struct mulle_buffer;


//
//   0 - 15    : lexer state  FULL NOW!
//  16 - 31    : lexer errors
//
// A stray ' ' can not happen.
//
enum mulle_cpp_lexer_state
{
   mulle_cpp_lexer_unknown = 0,

   // comment
   mulle_cpp_lexer_eol_comment,       // does not contain terminating mulle_cpp_lexer_newline
   mulle_cpp_lexer_multiline_comment, //

   // space
   mulle_cpp_lexer_whitespace,
   mulle_cpp_lexer_newline,           // mulle_cpp_lexer_newline is interesting for cpp,so its a separate token
   mulle_cpp_lexer_eof,               // like a zero sized mulle_cpp_lexer_whitespace ?

   // "typed" tokens (order is important for queries)
   mulle_cpp_lexer_identifier,
   mulle_cpp_lexer_number,           // a cpp number
   mulle_cpp_lexer_integer,          // a cpp number only containing [0-9]+
   mulle_cpp_lexer_characters,
   mulle_cpp_lexer_string,
   mulle_cpp_lexer_lozenge_string,   // a <foo/x.h> string (must be enabled with a flag)

   // '#'
   mulle_cpp_lexer_cpp,              // Means a '#' identified as being on a line start
   mulle_cpp_lexer_ignored           // mulle_cpp_lexer_ignored text until next 'cpp' (use for #if)
};
#define n_mulle_cpp_lexer_states  (mulle_cpp_lexer_ignored - mulle_cpp_lexer_unknown + 1)


static inline int   mulle_cpp_lexer_state_has_hash( enum mulle_cpp_lexer_state state)
{
   return( state == mulle_cpp_lexer_identifier);
}

static inline int   mulle_cpp_lexer_state_is_numeric_constant( enum mulle_cpp_lexer_state state)
{
   return( state >= mulle_cpp_lexer_number && state <= mulle_cpp_lexer_characters);
}

static inline int   mulle_cpp_lexer_state_is_error( enum mulle_cpp_lexer_state state)
{
   assert( n_mulle_cpp_lexer_states < 0x10);
   return( state >= 0x10);
}



enum mulle_cpp_lexer_error
{
   mulle_cpp_lexer_error_truncated_characters = 0x10,   // a '' constant preempted by <EOL> or <EOF>
   mulle_cpp_lexer_error_truncated_string,              // a "" constant preempted by <EOL> or <EOF>
   mulle_cpp_lexer_error_truncated_multiline_comment,   // a /**/  comment preempted by <EOF>
   mulle_cpp_lexer_error_misplaced_continuation,        // a \<EOL><EOF>
   mulle_cpp_lexer_error_zero_character                 // a \0 character anywhere
};
#define n_mulle_cpp_lexer_errors  (mulle_cpp_lexer_error_truncated_multiline_comment - mulle_cpp_lexer_error_zero_character + 1)



//
// mulle_cpp_lexer_code_t is a union. Where state is selected if state < 32
// union
// {
//    enum mulle_cpp_lexer_state   state;
//    struct
//    {
//       unsigned   extra:17;
//       unsigned   kind:7;
//       unsigned   value:8;
//    } token;
// }
// We don't do the union thing though because it's not really easier.
//
typedef uint32_t    mulle_cpp_lexer_code_t;


enum mulle_cpp_lexer_kind    // 7 bits and expected to stay that way
{
   mulle_cpp_lexer_kind_state           = 0x00,   // state or error
   mulle_cpp_lexer_kind_normal          = 0x01,   // '('
   mulle_cpp_lexer_kind_unprintable     = 0x02,   // ascii < 20 w/o mulle_cpp_lexer_whitespace a >= 127
   mulle_cpp_lexer_kind_nonascii        = 0x04,   // > 128
   mulle_cpp_lexer_kind_user            = 0x08,   // has (32 - (5 + 8)) bits space
   mulle_cpp_lexer_kind_operator        = 0x10,
   mulle_cpp_lexer_kind_multichar       = 0x20,   // for ... and ++ and stuff
   mulle_cpp_lexer_kind_multichar_start = 0x40
};


enum mulle_cpp_lexer_operator_associativity
{
   mulle_cpp_lexer_operator_associativity_left,
   mulle_cpp_lexer_operator_associativity_right
};



//
// extra of operators low part
// 11 bits space, 8 used
//
enum mulle_cpp_lexer_operator_type
{
   mulle_cpp_lexer_operator_unary                = 0x1,   // ! ~ etc (default)
   mulle_cpp_lexer_operator_binary               = 0x2,   // % && etc
   mulle_cpp_lexer_operator_ternary_left         = 0x4,   // ?
   mulle_cpp_lexer_operator_ternary_right        = 0x8,   // :

   mulle_cpp_lexer_operator_integer              = 0x10,   // like '+' and '<<' but not '*=' or '&'
   mulle_cpp_lexer_operator_assignment           = 0x20,  // assignment
   mulle_cpp_lexer_operator_comparison           = 0x40,  // comparison
   mulle_cpp_lexer_operator_modifier             = 0x80   // modifier  (++,--)
};

//
// we construct 17 bits here
//
//   bit 16     : associativity
//   bits 11-15 : precedence (1-31)
//   bits 0-10  : operator type (s.a.)
//
// The type needs 8 bits and the precedence 5, so both fit together with the
// associativity bit in the 17 bits. kind, value and the user extra space are
// untouched.
//
static inline int
   mulle_cpp_lexer_code_get_value( mulle_cpp_lexer_code_t code)
{
   return( code & 0xFF);
}


// not really an enum though, its bits
static inline enum mulle_cpp_lexer_kind
   mulle_cpp_lexer_code_get_kind( mulle_cpp_lexer_code_t code)
{
   return( (enum mulle_cpp_lexer_kind) ((code >> 8) & 0x7F));
}


static inline int
   mulle_cpp_lexer_code_get_extra( mulle_cpp_lexer_code_t code)
{
   return( code >> (7 + 8));
}


static inline enum mulle_cpp_lexer_operator_associativity
   mulle_cpp_lexer_code_get_operator_associativity( mulle_cpp_lexer_code_t code)
{
   return( (code & 0x80000000)
            ? mulle_cpp_lexer_operator_associativity_right
            : mulle_cpp_lexer_operator_associativity_left);
}


static inline int   mulle_cpp_lexer_code_get_operator_precedence( mulle_cpp_lexer_code_t code)
{
   return( (code >> (8 + 7 + 11)) & 0x1F);
}


static inline int   mulle_cpp_lexer_code_get_operator_type( mulle_cpp_lexer_code_t code)
{
   return( (code >> (8 + 7)) & 0x7FF);
}




#define _LEXER_OPERATOR_EXTRA_CONSTRUCT( associativity, precedence, op)  \
   (((associativity) ? 0x10000 : 0)     \
     | ((uint32_t) (precedence) << 11)  \
     | ((op) & 0x7FF))


#define _LEXER_OPCODE_CONSTRUCT( extra, kind, value)             \
   (mulle_cpp_lexer_code_t) (((uint32_t) ((kind) & 0x7F) << 8)             \
                   | ((uint32_t) ((extra) & 0x1FFFF) << (8 + 7)) \
                   | ((uint32_t) (unsigned char) (value)))

#define LEXER_OPCODE( kind, value)  \
   _LEXER_OPCODE_CONSTRUCT( 0, kind, value)

//
// this is not used by the lexer, but by the preprocessor (kind 0) and
// the compiler with a value space of 8 bit and a kind space of 19 bit
//
#define LEXER_USER_OPCODE( extra, value) \
   _LEXER_OPCODE_CONSTRUCT( extra, mulle_cpp_lexer_kind_user, value)


#define _LEXER_OPERATOR_OPCODE( precedence, associativity, op, kind, value) \
   _LEXER_OPCODE_CONSTRUCT( \
         _LEXER_OPERATOR_EXTRA_CONSTRUCT( associativity, precedence, op), \
         mulle_cpp_lexer_kind_operator | (kind), \
         value)


static inline mulle_cpp_lexer_code_t   mulle_cpp_lexer_code_make_operator( int precedence,
                                                enum mulle_cpp_lexer_operator_associativity lr,
                                                enum mulle_cpp_lexer_operator_type type,
                                                int value)
{
   assert( precedence >= 1 && precedence < 32);
   assert( lr == mulle_cpp_lexer_operator_associativity_left || lr == mulle_cpp_lexer_operator_associativity_right);
   assert( type <= 0x7FF);
   assert( value >= 0 && value <= 0xFF);
   return( _LEXER_OPERATOR_OPCODE( precedence, lr, type, 0, value));
}


//
// https://en.cppreference.com/w/c/language/operator_precedence
//
// The documentation says they are listed in descending precedence, but their
// documented precedence numbers are really increasing.
// We fix the documentation precedence in our LEXER_STDC_OPERATOR_OPCODE
// statements, for the enums but don't use it anywhere else
//
// The C ladder is doubled on the way in (2 * (16 - precedence)), so that an
// operator without a C equivalent can be slotted between two C ones. GLSL's
// ^^ is such an operator and uses 9, between && (10) and || (8).
//
#define LEXER_STDC_OPERATOR_OPCODE( precedence, associativity, op, value) \
   _LEXER_OPERATOR_OPCODE( 2 * (16 - precedence), associativity, op, 0, value)

#define LEXER_STDC_EXTENDED_OPERATOR_OPCODE( precedence, associativity, op, kind, value) \
   _LEXER_OPERATOR_OPCODE( 2 * (16 - precedence), associativity, op, kind, value)

#define LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( precedence, associativity, op, value) \
   _LEXER_OPERATOR_OPCODE( 2 * (16 - precedence), associativity, op, mulle_cpp_lexer_kind_multichar, value)

#define LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE( precedence, associativity, op, value) \
   _LEXER_OPERATOR_OPCODE( 2 * (16 - precedence), associativity, op, mulle_cpp_lexer_kind_multichar_start, value)

//
// enum mulle_cpp_lexer_character and enum mulle_cpp_lexer_kind_operator are the exhaustive list of
// ASCII characters that appear in the token stream. A character 'a' can not
// appear on its own as it is parsed as an mulle_cpp_lexer_identifier (or as a string, comment)
//
//  00 nul   01 soh   02 stx   03 etx   04 eot   05 enq   06 ack   07 bel
//  08 bs    09 ht    0a nl    0b vt    0c np    0d cr    0e so    0f si
//  10 dle   11 dc1   12 dc2   13 dc3   14 dc4   15 nak   16 syn   17 etb
//  18 can   19 em    1a sub   1b esc   1c fs    1d gs    1e rs    1f us
//  20 sp    21  !    22  "    23  #    24  $    25  %    26  &    27  '
//  28  (    29  )    2a  *    2b  +    2c  ,    2d  -    2e  .    2f  /
//  30  0    31  1    32  2    33  3    34  4    35  5    36  6    37  7
//  38  8    39  9    3a  :    3b  ;    3c  <    3d  =    3e  >    3f  ?
//  40  @    41  A    42  B    43  C    44  D    45  E    46  F    47  G
//  48  H    49  I    4a  J    4b  K    4c  L    4d  M    4e  N    4f  O
//  50  P    51  Q    52  R    53  S    54  T    55  U    56  V    57  W
//  58  X    59  Y    5a  Z    5b  [    5c  \    5d  ]    5e  ^    5f  _
//  60  `    61  a    62  b    63  c    64  d    65  e    66  f    67  g
//  68  h    69  i    6a  j    6b  k    6c  l    6d  m    6e  n    6f  o
//  70  p    71  q    72  r    73  s    74  t    75  u    76  v    77  w
//  78  x    79  y    7a  z    7b  {    7c  |    7d  }    7e  ~    7f del
//
enum mulle_cpp_lexer_unprintable_code
{
   mulle_cpp_lexer_null          = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x00),
   mulle_cpp_lexer_soh           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x01),
   mulle_cpp_lexer_stx           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x02),
   mulle_cpp_lexer_etx           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x03),
   mulle_cpp_lexer_eot           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x04),
   mulle_cpp_lexer_enq           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x05),
   mulle_cpp_lexer_ack           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x06),
   mulle_cpp_lexer_bell          = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x07),
   mulle_cpp_lexer_backspace     = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x08),
   mulle_cpp_lexer_so            = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x0E),
   mulle_cpp_lexer_si            = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x0F),
   mulle_cpp_lexer_dle           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x10),
   mulle_cpp_lexer_dc1           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x11),
   mulle_cpp_lexer_dc2           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x12),
   mulle_cpp_lexer_dc3           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x13),
   mulle_cpp_lexer_dc4           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x14),
   mulle_cpp_lexer_nak           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x15),
   mulle_cpp_lexer_syn           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x16),
   mulle_cpp_lexer_etb           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x17),
   mulle_cpp_lexer_can           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x18),
   mulle_cpp_lexer_em            = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x19),
   mulle_cpp_lexer_sub           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x1A),
   mulle_cpp_lexer_esc           = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x1B),
   mulle_cpp_lexer_fs            = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x1C),
   mulle_cpp_lexer_gs            = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x1D),
   mulle_cpp_lexer_rs            = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x1E),
   mulle_cpp_lexer_us            = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x1F),
   mulle_cpp_lexer_delete        = LEXER_OPCODE( mulle_cpp_lexer_kind_unprintable, 0x7F),
};


enum mulle_cpp_lexer_normal_code
{
   mulle_cpp_lexer_at            = LEXER_OPCODE( mulle_cpp_lexer_kind_normal, '@'),
   mulle_cpp_lexer_backslash     = LEXER_OPCODE( mulle_cpp_lexer_kind_normal, '\\'),
   mulle_cpp_lexer_backtick      = LEXER_OPCODE( mulle_cpp_lexer_kind_normal, '`'),
   mulle_cpp_lexer_brace_l       = LEXER_OPCODE( mulle_cpp_lexer_kind_normal, '{'),
   mulle_cpp_lexer_brace_r       = LEXER_OPCODE( mulle_cpp_lexer_kind_normal, '}'),
   mulle_cpp_lexer_bracket_l     = LEXER_OPCODE( mulle_cpp_lexer_kind_normal, '['),
   mulle_cpp_lexer_bracket_r     = LEXER_OPCODE( mulle_cpp_lexer_kind_normal, ']'),
   mulle_cpp_lexer_parenthesis_l = LEXER_OPCODE( mulle_cpp_lexer_kind_normal, '('),
   mulle_cpp_lexer_parenthesis_r = LEXER_OPCODE( mulle_cpp_lexer_kind_normal, ')'),
   mulle_cpp_lexer_semicolon     = LEXER_OPCODE( mulle_cpp_lexer_kind_normal, ';'),
};


// not really an operator, but what is it ? use the multichar setting
enum mulle_cpp_lexer_multichar_code
{
   mulle_cpp_lexer_ellipsis      = LEXER_OPCODE( mulle_cpp_lexer_kind_multichar|mulle_cpp_lexer_kind_multichar_start, '.'),  // ...
};

//
// Most operators are parsed into the following enums. Some operators like
// sizeof or '(' are handled by the parser, and gain their precedence there.
//
// Opertator charset: &|^:,.=>#<-!%+?/*~
enum mulle_cpp_lexer_operator_code
{
   mulle_cpp_lexer_ampersand    = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  2, mulle_cpp_lexer_operator_associativity_right,
                                                                     mulle_cpp_lexer_operator_integer |
                                                                     mulle_cpp_lexer_operator_unary |
                                                                     mulle_cpp_lexer_operator_binary,
                                                                     '&'),
   mulle_cpp_lexer_bar          = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE( 10, mulle_cpp_lexer_operator_associativity_left,
                                                                     mulle_cpp_lexer_operator_integer |
                                                                     mulle_cpp_lexer_operator_binary, '|'),
   mulle_cpp_lexer_circonflex   = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  9, mulle_cpp_lexer_operator_associativity_left,
                                                                     mulle_cpp_lexer_operator_integer |
                                                                     mulle_cpp_lexer_operator_binary, '^'),
   mulle_cpp_lexer_colon        = LEXER_STDC_OPERATOR_OPCODE( 13, mulle_cpp_lexer_operator_associativity_right, mulle_cpp_lexer_operator_ternary_right |
                                                                     mulle_cpp_lexer_operator_integer, ':'),
   mulle_cpp_lexer_comma        = LEXER_STDC_OPERATOR_OPCODE( 15, mulle_cpp_lexer_operator_associativity_right, mulle_cpp_lexer_operator_binary |
                                                                     mulle_cpp_lexer_operator_integer, ','),
   // '.' can start .012e+12 and ... so multichar
   mulle_cpp_lexer_dot          = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  1, mulle_cpp_lexer_operator_associativity_left,
                                                                     mulle_cpp_lexer_operator_binary, '.'),  // assignment
   mulle_cpp_lexer_eq           = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE( 14, mulle_cpp_lexer_operator_associativity_right,
                                                                     mulle_cpp_lexer_operator_integer |
                                                                     mulle_cpp_lexer_operator_assignment, '='),  // assignment
   mulle_cpp_lexer_exclamation  = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  2, mulle_cpp_lexer_operator_associativity_right,
                                                                     mulle_cpp_lexer_operator_integer |
                                                                     mulle_cpp_lexer_operator_unary, '!'),
   mulle_cpp_lexer_gt           = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  6, mulle_cpp_lexer_operator_associativity_left,
                                                                     mulle_cpp_lexer_operator_integer |
                                                                     mulle_cpp_lexer_operator_binary |
                                                                     mulle_cpp_lexer_operator_comparison, '>'),  // comparison
   mulle_cpp_lexer_hash         = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  1, mulle_cpp_lexer_operator_associativity_right,
                                                                     mulle_cpp_lexer_operator_binary, '#'),
   mulle_cpp_lexer_lt           = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  6, mulle_cpp_lexer_operator_associativity_left,
                                                                     mulle_cpp_lexer_operator_integer |
                                                                     mulle_cpp_lexer_operator_binary |
                                                                     mulle_cpp_lexer_operator_comparison, '<'),  // comparison
   mulle_cpp_lexer_minus        = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  4, mulle_cpp_lexer_operator_associativity_left,
                                                                     mulle_cpp_lexer_operator_integer |
                                                                     mulle_cpp_lexer_operator_unary |
                                                                     mulle_cpp_lexer_operator_binary,
                                                                     '-'),
   mulle_cpp_lexer_percent      = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  3, mulle_cpp_lexer_operator_associativity_left,
                                                                     mulle_cpp_lexer_operator_integer |
                                                                     mulle_cpp_lexer_operator_binary,
                                                                     '%'),
   mulle_cpp_lexer_plus         = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  4, mulle_cpp_lexer_operator_associativity_left,  mulle_cpp_lexer_operator_unary |
                                                        mulle_cpp_lexer_operator_integer |
                                                        mulle_cpp_lexer_operator_binary, '+'),
   mulle_cpp_lexer_questionmark = LEXER_STDC_OPERATOR_OPCODE( 13, mulle_cpp_lexer_operator_associativity_left,
                                                        mulle_cpp_lexer_operator_ternary_left |
                                                        mulle_cpp_lexer_operator_integer,
                                                        '?'),
   // '/' can start /* and //
   mulle_cpp_lexer_slash        = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  3, mulle_cpp_lexer_operator_associativity_left,
                                                                     mulle_cpp_lexer_operator_integer |
                                                                     mulle_cpp_lexer_operator_binary,
                                                                     '/'),
   mulle_cpp_lexer_star         = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  3, mulle_cpp_lexer_operator_associativity_left,
                                                                     mulle_cpp_lexer_operator_integer |
                                                                     mulle_cpp_lexer_operator_unary |
                                                                     mulle_cpp_lexer_operator_binary,
                                                                     '*'),
   mulle_cpp_lexer_tilde        = LEXER_STDC_OPERATOR_OPCODE(  2, mulle_cpp_lexer_operator_associativity_right, mulle_cpp_lexer_operator_unary |
                                                        mulle_cpp_lexer_operator_integer, '~'),


   // the 'a' - 'z' value is random, it doesn't mean anything, it would only
   // clash with an actual 'a'
   mulle_cpp_lexer_ampersand_ampersand = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 11, mulle_cpp_lexer_operator_associativity_left,
                                                                         mulle_cpp_lexer_operator_integer |
                                                                         mulle_cpp_lexer_operator_binary, 'a'),
   mulle_cpp_lexer_ampersand_eq        = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, mulle_cpp_lexer_operator_associativity_right,
                                                                         mulle_cpp_lexer_operator_assignment,      'b'),  // assignment
   mulle_cpp_lexer_bar_bar             = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 12, mulle_cpp_lexer_operator_associativity_left,
                                                                         mulle_cpp_lexer_operator_integer |
                                                                         mulle_cpp_lexer_operator_binary, 'c'),
   mulle_cpp_lexer_bar_eq              = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, mulle_cpp_lexer_operator_associativity_right,
                                                                         mulle_cpp_lexer_operator_assignment,      'd'),  // assignment
   mulle_cpp_lexer_circonflex_eq       = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, mulle_cpp_lexer_operator_associativity_right,
                                                                         mulle_cpp_lexer_operator_assignment,      'e'),  // assignment
   // GLSL logical xor sits between && and ||. The C ladder is doubled by the
   // LEXER_STDC macros, so && lands on 10 and || on 8, and 9 is the slot in
   // between. Nothing evaluates ^^ anyway, as preprocessor expressions are
   // integer/C++ style in every GLSL ES version.
   mulle_cpp_lexer_circonflex_circonflex = _LEXER_OPERATOR_OPCODE( 9, mulle_cpp_lexer_operator_associativity_left,
                                                                         mulle_cpp_lexer_operator_integer |
                                                                         mulle_cpp_lexer_operator_binary, mulle_cpp_lexer_kind_multichar, 'x'),  // logical xor (GLSL)
   mulle_cpp_lexer_eq_eq               = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  7, mulle_cpp_lexer_operator_associativity_left,
                                                                         mulle_cpp_lexer_operator_integer |
                                                                         mulle_cpp_lexer_operator_binary |
                                                                         mulle_cpp_lexer_operator_comparison,      'f'),  // comparison
   mulle_cpp_lexer_exclamation_eq      = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  7, mulle_cpp_lexer_operator_associativity_left,
                                                                         mulle_cpp_lexer_operator_integer |
                                                                         mulle_cpp_lexer_operator_binary |
                                                                         mulle_cpp_lexer_operator_comparison,      'q'),  // comparison
   mulle_cpp_lexer_gt_eq               = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  6, mulle_cpp_lexer_operator_associativity_left,
                                                                         mulle_cpp_lexer_operator_integer |
                                                                         mulle_cpp_lexer_operator_binary |
                                                                         mulle_cpp_lexer_operator_comparison,      'g'),  // comparison
   mulle_cpp_lexer_gt_gt               = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  5, mulle_cpp_lexer_operator_associativity_left,
                                                                         mulle_cpp_lexer_operator_integer |
                                                                         mulle_cpp_lexer_operator_binary, 'h'),
   mulle_cpp_lexer_gt_gt_eq            = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, mulle_cpp_lexer_operator_associativity_right,
                                                                         mulle_cpp_lexer_operator_assignment,      'i'),  // assignment
   mulle_cpp_lexer_hash_hash           = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  1, mulle_cpp_lexer_operator_associativity_left,
                                                                         mulle_cpp_lexer_operator_binary, 'j'),
   mulle_cpp_lexer_lt_eq               = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  6, mulle_cpp_lexer_operator_associativity_left,
                                                                         mulle_cpp_lexer_operator_integer |
                                                                         mulle_cpp_lexer_operator_binary |
                                                                         mulle_cpp_lexer_operator_comparison,      'k'),  // comparison
   mulle_cpp_lexer_lt_lt               = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  5, mulle_cpp_lexer_operator_associativity_left,
                                                                         mulle_cpp_lexer_operator_integer |
                                                                         mulle_cpp_lexer_operator_binary, 'l'),
   mulle_cpp_lexer_lt_lt_eq            = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, mulle_cpp_lexer_operator_associativity_right,
                                                                         mulle_cpp_lexer_operator_assignment,      'm'),  // assignment
   mulle_cpp_lexer_minus_eq            = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, mulle_cpp_lexer_operator_associativity_right,
                                                                         mulle_cpp_lexer_operator_assignment,      'n'),  // assignment
   mulle_cpp_lexer_minus_gt            = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  1, mulle_cpp_lexer_operator_associativity_left,
                                                                         mulle_cpp_lexer_operator_binary, 'o'),
   mulle_cpp_lexer_minus_minus         = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  2, mulle_cpp_lexer_operator_associativity_left,
                                                                         mulle_cpp_lexer_operator_modifier,        'p'),
   mulle_cpp_lexer_percent_eq          = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, mulle_cpp_lexer_operator_associativity_right,
                                                                         mulle_cpp_lexer_operator_assignment,      'r'),  // assignment
   mulle_cpp_lexer_plus_eq             = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, mulle_cpp_lexer_operator_associativity_right,
                                                                         mulle_cpp_lexer_operator_assignment,      't'),  // assignment
   mulle_cpp_lexer_plus_plus           = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  2, mulle_cpp_lexer_operator_associativity_left,
                                                                         mulle_cpp_lexer_operator_modifier,        'u'),
   mulle_cpp_lexer_slash_eq            = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, mulle_cpp_lexer_operator_associativity_right,
                                                                         mulle_cpp_lexer_operator_assignment,      'v'),  // assignment
   mulle_cpp_lexer_star_eq             = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, mulle_cpp_lexer_operator_associativity_right,
                                                                         mulle_cpp_lexer_operator_assignment,      'w')   // assignment
};


// Informational only, not for real code. These turn the internal, doubled
// precedence ladder into the numbers the two specifications print. Both
// specifications make the tightest binding operators the lowest number.
//
// C (cppreference): 1 postfix, 2 unary, 3 multiplicative, 4 additive,
// 5 shift, 6 relational, 7 equality, 8 bitwise and, 9 bitwise xor,
// 10 bitwise or, 11 logical and, 12 logical or, 13 conditional,
// 14 assignment, 15 comma. '^^' has no C equivalent and reports 0.
//
// GLSL keeps gaps for operators it reserves: 1 grouping, 2 postfix, 3 unary,
// 4 multiplicative (and reserved '%'), 5 additive, 6 reserved shift,
// 7 relational, 8 equality, 9 reserved bitwise and, 10 bitwise xor,
// 11 bitwise or, 12 logical and, 13 logical xor, 14 logical or,
// 15 conditional, 16 assignment, 17 comma.
static inline int   mulle_cpp_lexer_code_get_c_precedence( mulle_cpp_lexer_code_t code)
{
   int   precedence;

   precedence = mulle_cpp_lexer_code_get_operator_precedence( code);
   if( precedence & 1)              // '^^' is the only odd entry and not C
      return( 0);
   return( 16 - (precedence >> 1));
}


static inline int   mulle_cpp_lexer_code_get_glsl_precedence( mulle_cpp_lexer_code_t code)
{
   int   precedence;
   int   rank;

   precedence = mulle_cpp_lexer_code_get_operator_precedence( code);
   if( precedence & 1)              // '^^' is the only odd entry (13)
      return( 13);

   // In GLSL '&' is only the bitwise operator at level 9. Address-of does not
   // exist, so the unary precedence stored in the shared code must not leak.
   if( code == (mulle_cpp_lexer_code_t) mulle_cpp_lexer_ampersand)
      return( 9);

   rank = precedence >> 1;
   // Tighter than '&&' moves up one from the C number. '||' and everything
   // looser moves up two, because '^^' was inserted at level 13.
   return( rank <= 4 ? 18 - rank : 17 - rank);
}


static inline int  mulle_cpp_lexer_is_operator_character( int c)
{
   switch( c)
   {
   case '!' :
   case '#' :
   case '%' :
   case '&' :
   case '*' :
   case '+' :
   case ',' :
   case '-' :
   case '.' :
   case '/' :
   case ':' :
   case '<' :
   case '=' :
   case '>' :
   case '?' :
   case '^' :
   case '|' :
   case '~' :
      return( 1);
   }
   return( 0);
}





static inline int   mulle_cpp_lexer_code_is_state( mulle_cpp_lexer_code_t  code)
{
   return( code < 0x10);
}

static inline int   mulle_cpp_lexer_code_is_error( mulle_cpp_lexer_code_t  code)
{
   return( code >= 0x10 && code < 0x20);
}


static inline int   mulle_cpp_lexer_code_is_state_or_error( mulle_cpp_lexer_code_t  code)
{
   return( code < 0x20);
}


static inline int   mulle_cpp_lexer_code_is_newline( mulle_cpp_lexer_code_t  code)
{
   return( code == mulle_cpp_lexer_newline);
}


static inline int   mulle_cpp_lexer_code_is_identifier( mulle_cpp_lexer_code_t  code)
{
   return( code == mulle_cpp_lexer_identifier);
}


static inline int   mulle_cpp_lexer_code_is_string( mulle_cpp_lexer_code_t  code)
{
   return( code == mulle_cpp_lexer_string);
}

static inline int   mulle_cpp_lexer_code_is_number( mulle_cpp_lexer_code_t  code)
{
   return( code == mulle_cpp_lexer_number && code == mulle_cpp_lexer_integer);
}

static inline int   mulle_cpp_lexer_code_is_numeric_constant( mulle_cpp_lexer_code_t  code)
{
   return( code >= mulle_cpp_lexer_number && code <= mulle_cpp_lexer_characters);
}


static inline int   mulle_cpp_lexer_code_is_lozenge_string( mulle_cpp_lexer_code_t  code)
{
   return( code == mulle_cpp_lexer_lozenge_string);
}

static inline int   mulle_cpp_lexer_code_is_eof( mulle_cpp_lexer_code_t  code)
{
   return( code == mulle_cpp_lexer_eof);
}

static inline int   mulle_cpp_lexer_code_is_ignored_or_multiline_comment( mulle_cpp_lexer_code_t code)
{
   return( code == mulle_cpp_lexer_ignored || code == mulle_cpp_lexer_multiline_comment);
}

static inline int   mulle_cpp_lexer_code_is_comment( mulle_cpp_lexer_code_t  code)
{
   return( code >= mulle_cpp_lexer_eol_comment && code <= mulle_cpp_lexer_multiline_comment);
}

static inline int   mulle_cpp_lexer_code_is_space( mulle_cpp_lexer_code_t  code)
{
   return( code >= mulle_cpp_lexer_whitespace && code < mulle_cpp_lexer_eof);
}

static inline int   mulle_cpp_lexer_code_is_space_or_comment( mulle_cpp_lexer_code_t  code)
{
   return( code >= mulle_cpp_lexer_eol_comment && code < mulle_cpp_lexer_eof);
}


static inline int   mulle_cpp_lexer_code_is_operator( mulle_cpp_lexer_code_t  code)
{
   return( (mulle_cpp_lexer_code_get_kind( code) & mulle_cpp_lexer_kind_operator) ? 1 : 0);
}


static inline int   mulle_cpp_lexer_code_is_user( mulle_cpp_lexer_code_t  code)
{
   return( (mulle_cpp_lexer_code_get_kind( code) & mulle_cpp_lexer_kind_user) ? 1 : 0);
}


static inline int   mulle_cpp_lexer_code_is_normal( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_get_kind( code) & mulle_cpp_lexer_kind_normal ? 1 : 0);
}


static inline int   mulle_cpp_lexer_code_is_unprintable( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_get_kind( code) & mulle_cpp_lexer_kind_unprintable ? 1 : 0);
}


static inline int   mulle_cpp_lexer_code_is_printable( mulle_cpp_lexer_code_t code)
{
   return( ! mulle_cpp_lexer_code_is_unprintable( code) &&
           ! mulle_cpp_lexer_code_is_state_or_error( code));
}



static inline int   mulle_cpp_lexer_code_is_nonascii( mulle_cpp_lexer_code_t  code)
{
   return( (mulle_cpp_lexer_code_get_kind( code) & mulle_cpp_lexer_kind_nonascii) ? 1 : 0);
}


static inline int   mulle_cpp_lexer_code_is_utf8( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_get_kind( code) == (mulle_cpp_lexer_kind_unprintable|mulle_cpp_lexer_kind_nonascii));
}


static inline int   mulle_cpp_lexer_code_is_multichar_start( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_get_kind( code) & mulle_cpp_lexer_kind_multichar_start ? 1 : 0);
}


static inline int   mulle_cpp_lexer_code_is_multichar( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_get_kind( code) & mulle_cpp_lexer_kind_multichar ? 1 : 0 );
}


// that's <<= += = etc.
static inline int   mulle_cpp_lexer_code_is_assignment( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_is_operator( code) &&
           mulle_cpp_lexer_code_get_operator_type( code) & mulle_cpp_lexer_operator_modifier);
}

// that's ++ and --
static inline int   mulle_cpp_lexer_code_is_modifier( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_is_operator( code) &&
           mulle_cpp_lexer_code_get_operator_type( code) & mulle_cpp_lexer_operator_modifier);
}


static inline int   mulle_cpp_lexer_code_is_comparison( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_is_operator( code) &&
           mulle_cpp_lexer_code_get_operator_type( code) & mulle_cpp_lexer_operator_comparison);
}


static inline int   mulle_cpp_lexer_code_is_unary_operator( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_is_operator( code) &&
           mulle_cpp_lexer_code_get_operator_type( code) & mulle_cpp_lexer_operator_unary);
}


static inline int   mulle_cpp_lexer_code_is_binary_operator( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_is_operator( code) &&
           mulle_cpp_lexer_code_get_operator_type( code) & mulle_cpp_lexer_operator_binary);
}


static inline int   mulle_cpp_lexer_code_is_ternary_left_operator( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_is_operator( code) &&
           mulle_cpp_lexer_code_get_operator_type( code) & mulle_cpp_lexer_operator_ternary_left);
}


static inline int   mulle_cpp_lexer_code_is_ternary_right_operator( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_is_operator( code) &&
           mulle_cpp_lexer_code_get_operator_type( code) & mulle_cpp_lexer_operator_ternary_right);
}


static inline int   mulle_cpp_lexer_code_is_ternary_operator( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_is_operator( code) &&
           mulle_cpp_lexer_code_get_operator_type( code) & (mulle_cpp_lexer_operator_ternary_left|mulle_cpp_lexer_operator_ternary_right));
}


static inline int   mulle_cpp_lexer_code_is_binary_or_ternary_left_operator( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_is_operator( code) &&
           mulle_cpp_lexer_code_get_operator_type( code) & (mulle_cpp_lexer_operator_binary|mulle_cpp_lexer_operator_ternary_left));
}


static inline int   mulle_cpp_lexer_code_is_integer_operator( mulle_cpp_lexer_code_t  code)
{
   return( mulle_cpp_lexer_code_is_operator( code) &&
           mulle_cpp_lexer_code_get_operator_type( code) & mulle_cpp_lexer_operator_integer);
}


static inline int   mulle_cpp_lexer_is_unprintable_character( unsigned char c)
{
   return( c < 0x20 || c >= 127);
}


static inline int   mulle_cpp_lexer_is_nonascii_character( unsigned char c)
{
   return( c >= 0x80);
}


static inline mulle_cpp_lexer_code_t   mulle_cpp_lexer_code_for_character( unsigned char c)
{
   extern mulle_cpp_lexer_code_t   mulle_cpp_lexer_ascii_to_code[ 256];

   return( mulle_cpp_lexer_ascii_to_code[ c]);
}


static inline unsigned int   mulle_cpp_lexer_code_get_user_extra( mulle_cpp_lexer_code_t code)
{
   assert( mulle_cpp_lexer_code_is_user( code));
   return( mulle_cpp_lexer_code_get_extra( code));
}


static inline unsigned int   mulle_cpp_lexer_code_get_user_value( mulle_cpp_lexer_code_t code)
{
   assert( mulle_cpp_lexer_code_is_user( code));
   return( mulle_cpp_lexer_code_get_value( code));
}





// used by cpp for ## concatenation, 0 means not a possible combinaitons
mulle_cpp_lexer_code_t    mulle_cpp_lexer_code_concat( mulle_cpp_lexer_code_t a, mulle_cpp_lexer_code_t b);

char     *mulle_cpp_lexer_state_c_string_description( enum mulle_cpp_lexer_state state);
char     *mulle_cpp_lexer_error_c_string_description( enum mulle_cpp_lexer_error error);
char     *mulle_cpp_lexer_operator_code_c_string_description( enum mulle_cpp_lexer_operator_code opcode);
size_t   mulle_cpp_lexer_code_c_string_description( mulle_cpp_lexer_code_t code, struct mulle_buffer *buf);

int   mulle_cpp_lexer_state_for_c_string( uint8_t *s);
int   mulle_cpp_lexer_error_for_c_string( uint8_t *s);

unsigned int   mulle_cpp_lexer_code_get_index( mulle_cpp_lexer_code_t code);
mulle_cpp_lexer_code_t   mulle_cpp_lexer_code_with_index( unsigned int index);

#endif
