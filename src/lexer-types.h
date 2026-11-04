#ifndef lexer_types_h__
#define lexer_types_h__

#include <stdint.h>
#include <stddef.h>
#include <assert.h>


//
//   0 - 15    : lexer state  FULL NOW!
//  16 - 31    : lexer errors
//
// A stray ' ' can not happen.
//
enum lexer_state
{
   lexer_unknown = 0,

   // comment
   lexer_eol_comment,       // does not contain terminating lexer_newline
   lexer_multiline_comment, //

   // space
   lexer_whitespace,
   lexer_newline,           // lexer_newline is interesting for cpp,so its a separate token
   lexer_eof,               // like a zero sized lexer_whitespace ?

   // "typed" tokens (order is important for queries)
   lexer_identifier,
   lexer_number,           // a cpp number
   lexer_integer,          // a cpp number only containing [0-9]+
   lexer_characters,
   lexer_string,
   lexer_lozenge_string,   // a <foo/x.h> string (must be enabled with a flag)

   // '#'
   lexer_cpp,              // Means a '#' identified as being on a line start
   lexer_ignored           // lexer_ignored text until next 'cpp' (use for #if)
};
#define n_lexer_states  (lexer_ignored - lexer_unknown + 1)


static inline int   lexer_state_has_hash( enum lexer_state state)
{
   return( state == lexer_identifier);
}

static inline int   lexer_state_is_numeric_constant( enum lexer_state state)
{
   return( state >= lexer_number && state <= lexer_characters);
}

static inline int   lexer_state_is_error( enum lexer_state state)
{
   assert( n_lexer_states < 0x10);
   return( state >= 0x10);
}



enum lexer_error
{
   lexer_error_truncated_characters = 0x10,   // a '' constant preempted by <EOL> or <EOF>
   lexer_error_truncated_string,              // a "" constant preempted by <EOL> or <EOF>
   lexer_error_truncated_multiline_comment,   // a /**/  comment preempted by <EOF>
   lexer_error_misplaced_continuation,        // a \<EOL><EOF>
   lexer_error_zero_character                 // a \0 character anywhere
};
#define n_lexer_errors  (lexer_error_truncated_multiline_comment - lexer_error_zero_character + 1)



//
// lexer_code_t is a union. Where state is selected if state < 32
// union
// {
//    enum lexer_state   state;
//    struct
//    {
//       unsigned   extra:17;
//       unsigned   kind:7;
//       unsigned   value:8;
//    } token;
// }
// We don't do the union thing though because it's not really easier.
//
typedef uint32_t    lexer_code_t;


enum lexer_kind    // 7 bits and expected to stay that way
{
   lexer_kind_state           = 0x00,   // state or error
   lexer_kind_normal          = 0x01,   // '('
   lexer_kind_unprintable     = 0x02,   // ascii < 20 w/o lexer_whitespace a >= 127
   lexer_kind_nonascii        = 0x04,   // > 128
   lexer_kind_user            = 0x08,   // has (32 - (5 + 8)) bits space
   lexer_kind_operator        = 0x10,
   lexer_kind_multichar       = 0x20,   // for ... and ++ and stuff
   lexer_kind_multichar_start = 0x40
};


enum lexer_operator_associativity
{
   lexer_operator_associativity_left,
   lexer_operator_associativity_right
};



//
// extra of operators low part
// 12 bits space, 4 used
//
enum lexer_operator_type
{
   lexer_operator_unary                = 0x1,   // ! ~ etc (default)
   lexer_operator_binary               = 0x2,   // % && etc
   lexer_operator_ternary_left         = 0x4,   // ?
   lexer_operator_ternary_right        = 0x8,   // :

   lexer_operator_integer              = 0x10,   // like '+' and '<<' but not '*=' or '&'
   lexer_operator_assignment           = 0x20,  // assignment
   lexer_operator_comparison           = 0x40,  // comparison
   lexer_operator_modifier             = 0x80   // modifier  (++,--)
};

//
// we construct 17 bits here
// 0.0.0.a p.p.p.p o.o.o.o o.o.o.o o.o.o.o
// where a = associativity
//       p = precedence
//       o = operator type (s.a.)
//
static inline int
   lexer_code_get_value( lexer_code_t code)
{
   return( code & 0xFF);
}


// not really an enum though, its bits
static inline enum lexer_kind
   lexer_code_get_kind( lexer_code_t code)
{
   return( (enum lexer_kind) ((code >> 8) & 0x7F));
}


static inline int
   lexer_code_get_extra( lexer_code_t code)
{
   return( code >> (7 + 8));
}


static inline enum lexer_operator_associativity
   lexer_code_get_operator_associativity( lexer_code_t code)
{
   return( (code & 0x80000000)
            ? lexer_operator_associativity_right
            : lexer_operator_associativity_left);
}


static inline int   lexer_code_get_operator_precedence( lexer_code_t code)
{
   return( (code >> (8 + 7 + 12)) & 0xF);
}


static inline int   lexer_code_get_operator_type( lexer_code_t code)
{
   return( (code >> (8 + 7)) & 0xFFF);
}




#define _LEXER_OPERATOR_EXTRA_CONSTRUCT( associativity, precedence, op)  \
   (((associativity) ? 0x10000 : 0)    \
     | ((uint32_t) (precedence) << 12) \
     | (op))


#define _LEXER_OPCODE_CONSTRUCT( extra, kind, value)             \
   (lexer_code_t) (((uint32_t) ((kind) & 0x7F) << 8)             \
                   | ((uint32_t) ((extra) & 0x1FFFF) << (8 + 7)) \
                   | ((uint32_t) (unsigned char) (value)))

#define LEXER_OPCODE( kind, value)  \
   _LEXER_OPCODE_CONSTRUCT( 0, kind, value)

//
// this is not used by the lexer, but by the preprocessor (kind 0) and
// the compiler with a value space of 8 bit and a kind space of 19 bit
//
#define LEXER_USER_OPCODE( extra, value) \
   _LEXER_OPCODE_CONSTRUCT( extra, lexer_kind_user, value)


#define _LEXER_OPERATOR_OPCODE( precedence, associativity, op, kind, value) \
   _LEXER_OPCODE_CONSTRUCT( \
         _LEXER_OPERATOR_EXTRA_CONSTRUCT( associativity, precedence, op), \
         lexer_kind_operator | (kind), \
         value)


static lexer_code_t   lexer_code_make_operator( int precedence,
                                                enum lexer_operator_associativity lr,
                                                enum lexer_operator_type type,
                                                int value)
{
   assert( precedence >= 1 && precedence < 16);
   assert( lr == lexer_operator_associativity_left || lr == lexer_operator_associativity_right);
   assert( type <= 0xFFF);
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
#define LEXER_STDC_OPERATOR_OPCODE( precedence, associativity, op, value) \
   _LEXER_OPERATOR_OPCODE( 16 - precedence, associativity, op, 0, value)

#define LEXER_STDC_EXTENDED_OPERATOR_OPCODE( precedence, associativity, op, kind, value) \
   _LEXER_OPERATOR_OPCODE( 16 - precedence, associativity, op, kind, value)

#define LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( precedence, associativity, op, value) \
   _LEXER_OPERATOR_OPCODE( 16 - precedence, associativity, op, lexer_kind_multichar, value)

#define LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE( precedence, associativity, op, value) \
   _LEXER_OPERATOR_OPCODE( 16 - precedence, associativity, op, lexer_kind_multichar_start, value)

//
// enum lexer_character and enum lexer_kind_operator are the exhaustive list of
// ASCII characters that appear in the token stream. A character 'a' can not
// appear on its own as it is parsed as an lexer_identifier (or as a string, comment)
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
enum lexer_unprintable_code
{
   lexer_null          = LEXER_OPCODE( lexer_kind_unprintable, 0x00),
   lexer_soh           = LEXER_OPCODE( lexer_kind_unprintable, 0x01),
   lexer_stx           = LEXER_OPCODE( lexer_kind_unprintable, 0x02),
   lexer_etx           = LEXER_OPCODE( lexer_kind_unprintable, 0x03),
   lexer_eot           = LEXER_OPCODE( lexer_kind_unprintable, 0x04),
   lexer_enq           = LEXER_OPCODE( lexer_kind_unprintable, 0x05),
   lexer_ack           = LEXER_OPCODE( lexer_kind_unprintable, 0x06),
   lexer_bell          = LEXER_OPCODE( lexer_kind_unprintable, 0x07),
   lexer_backspace     = LEXER_OPCODE( lexer_kind_unprintable, 0x08),
   lexer_so            = LEXER_OPCODE( lexer_kind_unprintable, 0x0E),
   lexer_si            = LEXER_OPCODE( lexer_kind_unprintable, 0x0F),
   lexer_dle           = LEXER_OPCODE( lexer_kind_unprintable, 0x10),
   lexer_dc1           = LEXER_OPCODE( lexer_kind_unprintable, 0x11),
   lexer_dc2           = LEXER_OPCODE( lexer_kind_unprintable, 0x12),
   lexer_dc3           = LEXER_OPCODE( lexer_kind_unprintable, 0x13),
   lexer_dc4           = LEXER_OPCODE( lexer_kind_unprintable, 0x14),
   lexer_nak           = LEXER_OPCODE( lexer_kind_unprintable, 0x15),
   lexer_syn           = LEXER_OPCODE( lexer_kind_unprintable, 0x16),
   lexer_etb           = LEXER_OPCODE( lexer_kind_unprintable, 0x17),
   lexer_can           = LEXER_OPCODE( lexer_kind_unprintable, 0x18),
   lexer_em            = LEXER_OPCODE( lexer_kind_unprintable, 0x19),
   lexer_sub           = LEXER_OPCODE( lexer_kind_unprintable, 0x1A),
   lexer_esc           = LEXER_OPCODE( lexer_kind_unprintable, 0x1B),
   lexer_fs            = LEXER_OPCODE( lexer_kind_unprintable, 0x1C),
   lexer_gs            = LEXER_OPCODE( lexer_kind_unprintable, 0x1D),
   lexer_rs            = LEXER_OPCODE( lexer_kind_unprintable, 0x1E),
   lexer_us            = LEXER_OPCODE( lexer_kind_unprintable, 0x1F),
   lexer_delete        = LEXER_OPCODE( lexer_kind_unprintable, 0x7F),
};


enum lexer_normal_code
{
   lexer_at            = LEXER_OPCODE( lexer_kind_normal, '@'),
   lexer_backslash     = LEXER_OPCODE( lexer_kind_normal, '\\'),
   lexer_backtick      = LEXER_OPCODE( lexer_kind_normal, '`'),
   lexer_brace_l       = LEXER_OPCODE( lexer_kind_normal, '{'),
   lexer_brace_r       = LEXER_OPCODE( lexer_kind_normal, '}'),
   lexer_bracket_l     = LEXER_OPCODE( lexer_kind_normal, '['),
   lexer_bracket_r     = LEXER_OPCODE( lexer_kind_normal, ']'),
   lexer_parenthesis_l = LEXER_OPCODE( lexer_kind_normal, '('),
   lexer_parenthesis_r = LEXER_OPCODE( lexer_kind_normal, ')'),
   lexer_semicolon     = LEXER_OPCODE( lexer_kind_normal, ';'),
};


// not really an operator, but what is it ? use the multichar setting
enum lexer_multichar_code
{
   lexer_ellipsis      = LEXER_OPCODE( lexer_kind_multichar|lexer_kind_multichar_start, '.'),  // ...
};

//
// Most operators are parsed into the following enums. Some operators like
// sizeof or '(' are handled by the parser, and gain their precedence there.
//
// Opertator charset: &|^:,.=>#<-!%+?/*~
enum lexer_operator_code
{
   lexer_ampersand    = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  2, lexer_operator_associativity_right,
                                                                     lexer_operator_integer |
                                                                     lexer_operator_unary |
                                                                     lexer_operator_binary,
                                                                     '&'),
   lexer_bar          = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE( 10, lexer_operator_associativity_left,
                                                                     lexer_operator_integer |
                                                                     lexer_operator_binary, '|'),
   lexer_circonflex   = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  9, lexer_operator_associativity_left,
                                                                     lexer_operator_integer |
                                                                     lexer_operator_binary, '^'),
   lexer_colon        = LEXER_STDC_OPERATOR_OPCODE( 13, lexer_operator_associativity_right, lexer_operator_ternary_right |
                                                                     lexer_operator_integer, ':'),
   lexer_comma        = LEXER_STDC_OPERATOR_OPCODE( 15, lexer_operator_associativity_right, lexer_operator_binary |
                                                                     lexer_operator_integer, ','),
   // '.' can start .012e+12 and ... so multichar
   lexer_dot          = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  1, lexer_operator_associativity_left,
                                                                     lexer_operator_binary, '.'),  // assignment
   lexer_eq           = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE( 14, lexer_operator_associativity_right,
                                                                     lexer_operator_integer |
                                                                     lexer_operator_assignment, '='),  // assignment
   lexer_exclamation  = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  2, lexer_operator_associativity_right,
                                                                     lexer_operator_integer |
                                                                     lexer_operator_unary, '!'),
   lexer_gt           = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  6, lexer_operator_associativity_left,
                                                                     lexer_operator_integer |
                                                                     lexer_operator_binary |
                                                                     lexer_operator_comparison, '>'),  // comparison
   lexer_hash         = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  1, lexer_operator_associativity_right,
                                                                     lexer_operator_binary, '#'),
   lexer_lt           = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  6, lexer_operator_associativity_left,
                                                                     lexer_operator_integer |
                                                                     lexer_operator_binary |
                                                                     lexer_operator_comparison, '<'),  // comparison
   lexer_minus        = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  4, lexer_operator_associativity_left,
                                                                     lexer_operator_integer |
                                                                     lexer_operator_unary |
                                                                     lexer_operator_binary,
                                                                     '-'),
   lexer_percent      = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  3, lexer_operator_associativity_left,
                                                                     lexer_operator_integer |
                                                                     lexer_operator_binary,
                                                                     '%'),
   lexer_plus         = LEXER_STDC_OPERATOR_OPCODE(  4, lexer_operator_associativity_left,  lexer_operator_unary |
                                                        lexer_operator_integer |
                                                        lexer_operator_binary, '+'),
   lexer_questionmark = LEXER_STDC_OPERATOR_OPCODE( 13, lexer_operator_associativity_left,
                                                        lexer_operator_ternary_left |
                                                        lexer_operator_integer,
                                                        '?'),
   // '/' can start /* and //
   lexer_slash        = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  3, lexer_operator_associativity_left,
                                                                     lexer_operator_integer |
                                                                     lexer_operator_binary,
                                                                     '/'),
   lexer_star         = LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE(  3, lexer_operator_associativity_left,
                                                                     lexer_operator_integer |
                                                                     lexer_operator_unary |
                                                                     lexer_operator_binary,
                                                                     '*'),
   lexer_tilde        = LEXER_STDC_OPERATOR_OPCODE(  2, lexer_operator_associativity_right, lexer_operator_unary |
                                                        lexer_operator_integer, '~'),


   // the 'a' - 'z' value is random, it doesn't mean anything, it would only
   // clash with an actual 'a'
   lexer_ampersand_ampersand = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 11, lexer_operator_associativity_left,
                                                                         lexer_operator_integer |
                                                                         lexer_operator_binary, 'a'),
   lexer_ampersand_eq        = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, lexer_operator_associativity_right,
                                                                         lexer_operator_assignment,      'b'),  // assignment
   lexer_bar_bar             = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 12, lexer_operator_associativity_left,
                                                                         lexer_operator_integer |
                                                                         lexer_operator_binary, 'c'),
   lexer_bar_eq              = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, lexer_operator_associativity_right,
                                                                         lexer_operator_assignment,      'd'),  // assignment
   lexer_circonflex_eq       = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, lexer_operator_associativity_right,
                                                                         lexer_operator_assignment,      'e'),  // assignment
   lexer_eq_eq               = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  7, lexer_operator_associativity_left,
                                                                         lexer_operator_integer |
                                                                         lexer_operator_binary |
                                                                         lexer_operator_comparison,      'f'),  // comparison
   lexer_exclamation_eq      = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  7, lexer_operator_associativity_left,
                                                                         lexer_operator_integer |
                                                                         lexer_operator_binary |
                                                                         lexer_operator_comparison,      'q'),  // comparison
   lexer_gt_eq               = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  6, lexer_operator_associativity_left,
                                                                         lexer_operator_integer |
                                                                         lexer_operator_binary |
                                                                         lexer_operator_comparison,      'g'),  // comparison
   lexer_gt_gt               = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  5, lexer_operator_associativity_left,
                                                                         lexer_operator_integer |
                                                                         lexer_operator_binary, 'h'),
   lexer_gt_gt_eq            = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, lexer_operator_associativity_right,
                                                                         lexer_operator_assignment,      'i'),  // assignment
   lexer_hash_hash           = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  1, lexer_operator_associativity_left,
                                                                         lexer_operator_binary, 'j'),
   lexer_lt_eq               = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  6, lexer_operator_associativity_left,
                                                                         lexer_operator_integer |
                                                                         lexer_operator_binary |
                                                                         lexer_operator_comparison,      'k'),  // comparison
   lexer_lt_lt               = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  5, lexer_operator_associativity_left,
                                                                         lexer_operator_integer |
                                                                         lexer_operator_binary, 'l'),
   lexer_lt_lt_eq            = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, lexer_operator_associativity_right,
                                                                         lexer_operator_assignment,      'm'),  // assignment
   lexer_minus_eq            = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, lexer_operator_associativity_right,
                                                                         lexer_operator_assignment,      'n'),  // assignment
   lexer_minus_gt            = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  1, lexer_operator_associativity_left,
                                                                         lexer_operator_binary, 'o'),
   lexer_minus_minus         = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  2, lexer_operator_associativity_left,
                                                                         lexer_operator_modifier,        'p'),
   lexer_percent_eq          = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, lexer_operator_associativity_right,
                                                                         lexer_operator_assignment,      'r'),  // assignment
   lexer_plus_eq             = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, lexer_operator_associativity_right,
                                                                         lexer_operator_assignment,      't'),  // assignment
   lexer_plus_plus           = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE(  2, lexer_operator_associativity_left,
                                                                         lexer_operator_modifier,        'u'),
   lexer_slash_eq            = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, lexer_operator_associativity_right,
                                                                         lexer_operator_assignment,      'v'),  // assignment
   lexer_star_eq             = LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( 14, lexer_operator_associativity_right,
                                                                         lexer_operator_assignment,      'w')   // assignment
};


static inline int  lexer_is_operator_character( int c)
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





static inline int   lexer_code_is_state( lexer_code_t  code)
{
   return( code < 0x10);
}

static inline int   lexer_code_is_error( lexer_code_t  code)
{
   return( code >= 0x10 && code < 0x20);
}


static inline int   lexer_code_is_state_or_error( lexer_code_t  code)
{
   return( code < 0x20);
}


static inline int   lexer_code_is_newline( lexer_code_t  code)
{
   return( code == lexer_newline);
}


static inline int   lexer_code_is_identifier( lexer_code_t  code)
{
   return( code == lexer_identifier);
}


static inline int   lexer_code_is_string( lexer_code_t  code)
{
   return( code == lexer_string);
}

static inline int   lexer_code_is_number( lexer_code_t  code)
{
   return( code == lexer_number && code == lexer_integer);
}

static inline int   lexer_code_is_numeric_constant( lexer_code_t  code)
{
   return( code >= lexer_number && code <= lexer_characters);
}


static inline int   lexer_code_is_lozenge_string( lexer_code_t  code)
{
   return( code == lexer_lozenge_string);
}

static inline int   lexer_code_is_eof( lexer_code_t  code)
{
   return( code == lexer_eof);
}

static inline int   lexer_code_is_ignored_or_multiline_comment( lexer_code_t code)
{
   return( code == lexer_ignored || code == lexer_multiline_comment);
}

static inline int   lexer_code_is_comment( lexer_code_t  code)
{
   return( code >= lexer_eol_comment && code <= lexer_multiline_comment);
}

static inline int   lexer_code_is_space( lexer_code_t  code)
{
   return( code >= lexer_whitespace && code < lexer_eof);
}

static inline int   lexer_code_is_space_or_comment( lexer_code_t  code)
{
   return( code >= lexer_eol_comment && code < lexer_eof);
}


static inline int   lexer_code_is_operator( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & lexer_kind_operator) ? 1 : 0);
}


static inline int   lexer_code_is_user( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & lexer_kind_user) ? 1 : 0);
}


static inline int   lexer_code_is_normal( lexer_code_t  code)
{
   return( lexer_code_get_kind( code) & lexer_kind_normal ? 1 : 0);
}


static inline int   lexer_code_is_unprintable( lexer_code_t  code)
{
   return( lexer_code_get_kind( code) & lexer_kind_unprintable ? 1 : 0);
}


static inline int   lexer_code_is_printable( lexer_code_t code)
{
   return( ! lexer_code_is_unprintable( code) &&
           ! lexer_code_is_state_or_error( code));
}



static inline int   lexer_code_is_nonascii( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & lexer_kind_nonascii) ? 1 : 0);
}


static inline int   lexer_code_is_utf8( lexer_code_t  code)
{
   return( lexer_code_get_kind( code) == (lexer_kind_unprintable|lexer_kind_nonascii));
}


static inline int   lexer_code_is_multichar_start( lexer_code_t  code)
{
   return( lexer_code_get_kind( code) & lexer_kind_multichar_start ? 1 : 0);
}


static inline int   lexer_code_is_multichar( lexer_code_t  code)
{
   return( lexer_code_get_kind( code) & lexer_kind_multichar ? 1 : 0 );
}


// that's <<= += = etc.
static inline int   lexer_code_is_assignment( lexer_code_t  code)
{
   return( lexer_code_is_operator( code) &&
           lexer_code_get_operator_type( code) & lexer_operator_modifier);
}

// that's ++ and --
static inline int   lexer_code_is_modifier( lexer_code_t  code)
{
   return( lexer_code_is_operator( code) &&
           lexer_code_get_operator_type( code) & lexer_operator_modifier);
}


static inline int   lexer_code_is_comparison( lexer_code_t  code)
{
   return( lexer_code_is_operator( code) &&
           lexer_code_get_operator_type( code) & lexer_operator_comparison);
}


static inline int   lexer_code_is_unary_operator( lexer_code_t  code)
{
   return( lexer_code_is_operator( code) &&
           lexer_code_get_operator_type( code) & lexer_operator_unary);
}


static inline int   lexer_code_is_binary_operator( lexer_code_t  code)
{
   return( lexer_code_is_operator( code) &&
           lexer_code_get_operator_type( code) & lexer_operator_binary);
}


static inline int   lexer_code_is_ternary_left_operator( lexer_code_t  code)
{
   return( lexer_code_is_operator( code) &&
           lexer_code_get_operator_type( code) & lexer_operator_ternary_left);
}


static inline int   lexer_code_is_ternary_right_operator( lexer_code_t  code)
{
   return( lexer_code_is_operator( code) &&
           lexer_code_get_operator_type( code) & lexer_operator_ternary_right);
}


static inline int   lexer_code_is_ternary_operator( lexer_code_t  code)
{
   return( lexer_code_is_operator( code) &&
           lexer_code_get_operator_type( code) & (lexer_operator_ternary_left|lexer_operator_ternary_right));
}


static inline int   lexer_code_is_binary_or_ternary_left_operator( lexer_code_t  code)
{
   return( lexer_code_is_operator( code) &&
           lexer_code_get_operator_type( code) & (lexer_operator_binary|lexer_operator_ternary_left));
}


static inline int   lexer_code_is_integer_operator( lexer_code_t  code)
{
   return( lexer_code_is_operator( code) &&
           lexer_code_get_operator_type( code) & lexer_operator_integer);
}


static int   lexer_is_unprintable_character( unsigned char c)
{
   return( c < 0x20 || c >= 127);
}


static int   lexer_is_nonascii_character( unsigned char c)
{
   return( c >= 0x80);
}


static lexer_code_t   lexer_code_for_character( unsigned char c)
{
   extern lexer_code_t   lexer_ascii_to_code[ 256];

   return( lexer_ascii_to_code[ c]);
}


static inline unsigned int   lexer_code_get_user_extra( lexer_code_t code)
{
   assert( lexer_code_is_user( code));
   return( lexer_code_get_extra( code));
}


static inline unsigned int   lexer_code_get_user_value( lexer_code_t code)
{
   assert( lexer_code_is_user( code));
   return( lexer_code_get_value( code));
}





// used by cpp for ## concatenation, 0 means not a possible combinaitons
lexer_code_t    lexer_code_concat( lexer_code_t a, lexer_code_t b);

char     *lexer_state_c_string_description( enum lexer_state state);
char     *lexer_error_c_string_description( enum lexer_error error);
char     *lexer_operator_code_c_string_description( enum lexer_operator_code opcode);
size_t   lexer_code_c_string_description( lexer_code_t code, char *buf, size_t length);

int   lexer_state_for_c_string( uint8_t *s);
int   lexer_error_for_c_string( uint8_t *s);

unsigned int   lexer_code_get_index( lexer_code_t code);
lexer_code_t   lexer_code_with_index( unsigned int index);

#endif
