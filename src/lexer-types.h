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
   lexer_truncated_characters = 0x10,   // a '' constant preempted by <EOL> or <EOF>
   lexer_truncated_string,              // a "" constant preempted by <EOL> or <EOF>
   lexer_truncated_multiline_comment,   // a /**/  comment preempted by <EOF>
   lexer_misplaced_continuation,        // a \<EOL><EOF>
   lexer_zero_character                 // a \0 character anywhere
};
#define n_lexer_errors  (lexer_truncated_multiline_comment - lexer_zero_character + 1)


//
// kind is used by all, operaators extend kind and use precedence and
// associativity
//
//  a b c d  32 bit code
//  d: value (lexer_state, if c is 0)     8 bits
//  c: kind                              19 bits
//  b: precedence                         4 bits
//  a: associativity                      1 bit


typedef uint32_t    lexer_code_t;

enum lexer_operator_associativity
{
   lexer_left,
   lexer_right
};


//
// 15 bits
// Should be separated into lexer_code_kind and lexer_operator_kind
//
// kind is therefore  like c.a c.b
// c.a = 10 bits (lexer_operator_kind) c.b = 5.bits (lexer_code_kind)

enum lexer_code_kind    // 5 bits and expected to stay that way
{
   lexer_state                = 0x00,   // state or error
   lexer_normal               = 0x01,   // '('
   lexer_unprintable          = 0x02,   // ascii < 20 w/o lexer_whitespace a >= 127
   lexer_nonascii             = 0x04,   // > 128
   lexer_user                 = 0x08,   // has (32 - (5 + 8)) bits space
   lexer_operator             = 0x10
};


enum lexer_operator_kind
{
   lexer_unary_operator       = 0x20,   // ! ~ etc
   lexer_binary_operator      = 0x40,   // % && etc
   lexer_ternary_operator     = 0x80,   // ?:
   lexer_multicharacter_start = 0x100,  // + -> ++ +=
   lexer_multicharacter       = 0x200,  // ++ +=
   lexer_integer_operator     = 0x400,  // like '+' and '<<' but not '*=' or '&'

   lexer_assignment           = 0x800  + 0x40,  // assignment + binary operator is implicit
   lexer_comparison           = 0x1000 + 0x40,  // comparison + binary operator is implicit
   lexer_modifier             = 0x2000 + 0x20   // modifier + unary operator is implicit (++,--)
};



#define LEXER_OPCODE( kind, value)                        \
   (lexer_code_t) (((uint32_t) (kind) << 8) |             \
                   ((uint32_t) (unsigned char) (value)))

//
// this is not used by the lexer, but by the preprocessor (kind 0) and
// the compiler with a value space of 8 bit and a kind space of 19 bit
//
#define LEXER_USER_OPCODE( kind, value)                                \
   (lexer_code_t) (((uint32_t) (lexer_user) << 8) |                    \
                    ((uint32_t) (unsigned short) (kind) << (8 + 5)) |  \
                    ((uint32_t) (unsigned char) (value)))


#define LEXER_OPERATOR_OPCODE( precedence, associativity, kind, value) \
   (lexer_code_t) (((associativity) ? 0x80000000U : 0) |               \
                    ((uint32_t) (precedence) << (32 - 5)) |            \
                    ((uint32_t) (kind) << 8) |                         \
                    ((uint32_t) (unsigned char) (value)))

//
// https://en.cppreference.com/w/c/language/operator_precedence
//
// The documentation says they are listed in descending precedence, but their
// docuementd precedence numbers are really increasing.
// We fix the documentation precedence in our LEXER_STDC_OPERATOR_OPCODE
// statements, for the enums but don't use it anywhere else
//
#define LEXER_STDC_OPERATOR_OPCODE( precedence, associativity, kind, value) \
   (lexer_code_t) (((associativity) ? 0x80000000U : 0) |                  \
                     ((uint32_t) (16 - (precedence)) << (32 - 5)) |         \
                     ((uint32_t) (kind) << 8) |                             \
                     ((uint32_t) (unsigned char) (value)))


//
// enum lexer_character and enum lexer_operator are the exhaustive list of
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
enum lexer_unprintable
{
   lexer_null          = LEXER_OPCODE( lexer_unprintable, 0x00),
   lexer_soh           = LEXER_OPCODE( lexer_unprintable, 0x01),
   lexer_stx           = LEXER_OPCODE( lexer_unprintable, 0x02),
   lexer_etx           = LEXER_OPCODE( lexer_unprintable, 0x03),
   lexer_eot           = LEXER_OPCODE( lexer_unprintable, 0x04),
   lexer_enq           = LEXER_OPCODE( lexer_unprintable, 0x05),
   lexer_ack           = LEXER_OPCODE( lexer_unprintable, 0x06),
   lexer_bell          = LEXER_OPCODE( lexer_unprintable, 0x07),
   lexer_backspace     = LEXER_OPCODE( lexer_unprintable, 0x08),
   lexer_so            = LEXER_OPCODE( lexer_unprintable, 0x0E),
   lexer_si            = LEXER_OPCODE( lexer_unprintable, 0x0F),
   lexer_dle           = LEXER_OPCODE( lexer_unprintable, 0x10),
   lexer_dc1           = LEXER_OPCODE( lexer_unprintable, 0x11),
   lexer_dc2           = LEXER_OPCODE( lexer_unprintable, 0x12),
   lexer_dc3           = LEXER_OPCODE( lexer_unprintable, 0x13),
   lexer_dc4           = LEXER_OPCODE( lexer_unprintable, 0x14),
   lexer_nak           = LEXER_OPCODE( lexer_unprintable, 0x15),
   lexer_syn           = LEXER_OPCODE( lexer_unprintable, 0x16),
   lexer_etb           = LEXER_OPCODE( lexer_unprintable, 0x17),
   lexer_can           = LEXER_OPCODE( lexer_unprintable, 0x18),
   lexer_em            = LEXER_OPCODE( lexer_unprintable, 0x19),
   lexer_sub           = LEXER_OPCODE( lexer_unprintable, 0x1A),
   lexer_esc           = LEXER_OPCODE( lexer_unprintable, 0x1B),
   lexer_fs            = LEXER_OPCODE( lexer_unprintable, 0x1C),
   lexer_gs            = LEXER_OPCODE( lexer_unprintable, 0x1D),
   lexer_rs            = LEXER_OPCODE( lexer_unprintable, 0x1E),
   lexer_us            = LEXER_OPCODE( lexer_unprintable, 0x1F),
   lexer_delete        = LEXER_OPCODE( lexer_unprintable, 0x7F),
};


enum lexer_normal
{
   lexer_at            = LEXER_OPCODE( lexer_normal, '@'),
   lexer_backslash     = LEXER_OPCODE( lexer_normal, '\\'),
   lexer_backtick      = LEXER_OPCODE( lexer_normal, '`'),
   lexer_brace_l       = LEXER_OPCODE( lexer_normal, '{'),
   lexer_brace_r       = LEXER_OPCODE( lexer_normal, '}'),
   lexer_bracket_l     = LEXER_OPCODE( lexer_normal, '['),
   lexer_bracket_r     = LEXER_OPCODE( lexer_normal, ']'),
   lexer_parenthesis_l = LEXER_OPCODE( lexer_normal, '('),
   lexer_parenthesis_r = LEXER_OPCODE( lexer_normal, ')'),
   lexer_semicolon     = LEXER_OPCODE( lexer_normal, ';'),
};


enum lexer_multicharacter
{
   lexer_ellipsis      = LEXER_OPCODE( lexer_multicharacter, '.'),  // ...
};

//
// Most operators are parsed into the following enums. Some operators like
// sizeof or '(' are handled by the parser, and gain their precedence there.
//
// Opertator charset: &|^:,.=>#<-!%+?/*~
enum lexer_operator
{
   lexer_ampersand    = LEXER_STDC_OPERATOR_OPCODE(  2, lexer_right, lexer_multicharacter_start |
                                                                     lexer_integer_operator |
                                                                     lexer_unary_operator |
                                                                     lexer_binary_operator, '&'),
   lexer_bar          = LEXER_STDC_OPERATOR_OPCODE( 10, lexer_left,  lexer_multicharacter_start |
                                                                     lexer_integer_operator |
                                                                     lexer_binary_operator, '|'),
   lexer_circonflex   = LEXER_STDC_OPERATOR_OPCODE(  9, lexer_left,  lexer_multicharacter_start |
                                                                     lexer_integer_operator |
                                                                     lexer_binary_operator, '^'),
   lexer_colon        = LEXER_STDC_OPERATOR_OPCODE( 13, lexer_right, lexer_ternary_operator |
                                                                     lexer_integer_operator, ':'),
   lexer_comma        = LEXER_STDC_OPERATOR_OPCODE( 15, lexer_right, lexer_binary_operator |
                                                                     lexer_integer_operator, ','),
   // '.' can start .012e+12 and ... so multichar
   lexer_dot          = LEXER_STDC_OPERATOR_OPCODE(  1, lexer_left,  lexer_multicharacter_start |
                                                                     lexer_binary_operator, '.'),  // assignment
   lexer_eq           = LEXER_STDC_OPERATOR_OPCODE( 14, lexer_right, lexer_multicharacter_start |
                                                                     lexer_integer_operator |
                                                                     lexer_assignment, '='),  // assignment
   lexer_exclamation  = LEXER_STDC_OPERATOR_OPCODE(  2, lexer_right, lexer_multicharacter_start |
                                                                     lexer_integer_operator |
                                                                     lexer_unary_operator, '!'),
   lexer_gt           = LEXER_STDC_OPERATOR_OPCODE(  6, lexer_left,  lexer_multicharacter_start |
                                                                     lexer_integer_operator |
                                                                     lexer_comparison, '>'),  // comparison
   lexer_hash         = LEXER_STDC_OPERATOR_OPCODE(  1, lexer_right, lexer_multicharacter_start |
                                                                     lexer_binary_operator, '#'),
   lexer_lt           = LEXER_STDC_OPERATOR_OPCODE(  6, lexer_left,  lexer_multicharacter_start |
                                                                     lexer_integer_operator |
                                                                     lexer_comparison, '<'),  // comparison
   lexer_minus        = LEXER_STDC_OPERATOR_OPCODE(  4, lexer_left,  lexer_multicharacter_start |
                                                                     lexer_integer_operator |
                                                                     lexer_unary_operator |
                                                                     lexer_binary_operator, '-'),
   lexer_percent      = LEXER_STDC_OPERATOR_OPCODE(  3, lexer_left,  lexer_multicharacter_start |
                                                                     lexer_integer_operator |
                                                                     lexer_binary_operator, '%'),
   lexer_plus         = LEXER_STDC_OPERATOR_OPCODE(  4, lexer_left,  lexer_unary_operator |
                                                                     lexer_integer_operator |
                                                                     lexer_binary_operator, '+'),
   lexer_questionmark = LEXER_STDC_OPERATOR_OPCODE( 13, lexer_left,  lexer_ternary_operator |
                                                                     lexer_integer_operator , '?'),
   // '/' can start /* and //
   lexer_slash        = LEXER_STDC_OPERATOR_OPCODE(  3, lexer_left,  lexer_multicharacter_start |
                                                                     lexer_integer_operator |
                                                                     lexer_binary_operator, '/'),
   lexer_star         = LEXER_STDC_OPERATOR_OPCODE(  3, lexer_left,  lexer_multicharacter_start |
                                                                     lexer_integer_operator |
                                                                     lexer_unary_operator |
                                                                     lexer_binary_operator, '*'),
   lexer_tilde        = LEXER_STDC_OPERATOR_OPCODE(  2, lexer_right, lexer_unary_operator |
                                                                     lexer_integer_operator, '~'),


   // the 'a' - 'z' value is random, it doesn't mean anything, it would only
   // clash with an actual 'a'
   lexer_ampersand_ampersand = LEXER_STDC_OPERATOR_OPCODE( 11, lexer_left,  lexer_multicharacter |
                                                                            lexer_integer_operator |
                                                                            lexer_binary_operator, 'a'),
   lexer_ampersand_eq        = LEXER_STDC_OPERATOR_OPCODE( 14, lexer_right, lexer_multicharacter |
                                                                            lexer_assignment,      'b'),  // assignment
   lexer_bar_bar             = LEXER_STDC_OPERATOR_OPCODE( 12, lexer_left,  lexer_multicharacter |
                                                                            lexer_integer_operator |
                                                                            lexer_binary_operator, 'c'),
   lexer_bar_eq              = LEXER_STDC_OPERATOR_OPCODE( 14, lexer_right, lexer_multicharacter |
                                                                            lexer_assignment,      'd'),  // assignment
   lexer_circonflex_eq       = LEXER_STDC_OPERATOR_OPCODE( 14, lexer_right, lexer_multicharacter |
                                                                            lexer_assignment,      'e'),  // assignment
   lexer_eq_eq               = LEXER_STDC_OPERATOR_OPCODE(  7, lexer_left,  lexer_multicharacter |
                                                                            lexer_integer_operator |
                                                                            lexer_comparison,      'f'),  // comparison
   lexer_exclamation_eq      = LEXER_STDC_OPERATOR_OPCODE(  7, lexer_left,  lexer_multicharacter |
                                                                            lexer_integer_operator |
                                                                            lexer_comparison,      'q'),  // comparison
   lexer_gt_eq               = LEXER_STDC_OPERATOR_OPCODE(  6, lexer_left,  lexer_multicharacter |
                                                                            lexer_integer_operator |
                                                                            lexer_comparison,      'g'),  // comparison
   lexer_gt_gt               = LEXER_STDC_OPERATOR_OPCODE(  5, lexer_left,  lexer_multicharacter |
                                                                            lexer_integer_operator |
                                                                            lexer_binary_operator, 'h'),
   lexer_gt_gt_eq            = LEXER_STDC_OPERATOR_OPCODE( 14, lexer_right, lexer_multicharacter |
                                                                            lexer_assignment,      'i'),  // assignment
   lexer_hash_hash           = LEXER_STDC_OPERATOR_OPCODE(  1, lexer_left,  lexer_multicharacter |
                                                                            lexer_binary_operator, 'j'),
   lexer_lt_eq               = LEXER_STDC_OPERATOR_OPCODE(  6, lexer_left,  lexer_multicharacter |
                                                                            lexer_integer_operator |
                                                                            lexer_comparison,      'k'),  // comparison
   lexer_lt_lt               = LEXER_STDC_OPERATOR_OPCODE(  5, lexer_left,  lexer_multicharacter |
                                                                            lexer_integer_operator |
                                                                            lexer_binary_operator, 'l'),
   lexer_lt_lt_eq            = LEXER_STDC_OPERATOR_OPCODE( 14, lexer_right, lexer_multicharacter |
                                                                            lexer_assignment,      'm'),  // assignment
   lexer_minus_eq            = LEXER_STDC_OPERATOR_OPCODE( 14, lexer_right, lexer_multicharacter |
                                                                            lexer_assignment,      'n'),  // assignment
   lexer_minus_gt            = LEXER_STDC_OPERATOR_OPCODE(  1, lexer_left,  lexer_multicharacter |
                                                                            lexer_binary_operator, 'o'),
   lexer_minus_minus         = LEXER_STDC_OPERATOR_OPCODE(  2, lexer_left,  lexer_multicharacter |
                                                                            lexer_modifier,        'p'),
   lexer_percent_eq          = LEXER_STDC_OPERATOR_OPCODE( 14, lexer_right, lexer_multicharacter |
                                                                            lexer_assignment,      'r'),  // assignment
   lexer_plus_eq             = LEXER_STDC_OPERATOR_OPCODE( 14, lexer_right, lexer_multicharacter |
                                                                            lexer_assignment,      't'),  // assignment
   lexer_plus_plus           = LEXER_STDC_OPERATOR_OPCODE(  2, lexer_left,  lexer_multicharacter |
                                                                            lexer_modifier,        'u'),
   lexer_slash_eq            = LEXER_STDC_OPERATOR_OPCODE( 14, lexer_right, lexer_multicharacter |
                                                                            lexer_assignment,      'v'),  // assignment
   lexer_star_eq             = LEXER_STDC_OPERATOR_OPCODE( 14, lexer_right, lexer_multicharacter |
                                                                            lexer_assignment,      'w')   // assignment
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


static inline int
   lexer_code_get_operator_precedence( lexer_code_t code)
{
   return( (code >> (32 - 5)) & 0xF);
}


static inline enum lexer_operator_associativity
   lexer_code_get_operator_associativity( lexer_code_t code)
{
   return( (enum lexer_operator_associativity) ((int32_t) code < 0));
}


static inline enum lexer_code_kind
   lexer_code_get_kind( lexer_code_t code)
{
   return( (enum lexer_code_kind) ((code >> 8) & 0x7FFFF)); // 19 bits
}


static inline int
   lexer_code_get_value( lexer_code_t code)
{
   return( code & 0xFF);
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


static inline int   lexer_code_is_user( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & lexer_user) ? 1 : 0);
}


static inline int   lexer_code_is_normal( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & lexer_normal) ? 1 : 0);
}


static inline int   lexer_code_is_unprintable( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & lexer_unprintable) ? 1 : 0);
}

static inline int   lexer_code_is_printable( lexer_code_t  code)
{
   return( ! lexer_code_is_unprintable( code) && ! lexer_code_is_state_or_error( code));
}



static inline int   lexer_code_is_nonascii( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & lexer_nonascii) ? 1 : 0);
}


static inline int   lexer_code_is_utf8( lexer_code_t  code)
{
   return( lexer_code_get_kind( code) == (lexer_unprintable|lexer_nonascii));
}


// that's <<= += = etc.
static inline int   lexer_code_is_assignment( lexer_code_t  code)
{
   return( lexer_code_get_kind( code) == lexer_assignment);
}

// that's ++ and --
static inline int   lexer_code_is_modifier( lexer_code_t  code)
{
   return( lexer_code_get_kind( code) == lexer_modifier);
}


static inline int   lexer_code_is_comparison( lexer_code_t  code)
{
   return( lexer_code_get_kind( code) == lexer_comparison);
}


static inline int   lexer_code_is_multicharacter_start( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & lexer_multicharacter_start) ? 1 : 0);
}


static inline int   lexer_code_is_multicharacter( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & lexer_multicharacter) ? 1 : 0);
}


static inline int   lexer_code_is_unary_operator( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & lexer_unary_operator) ? 1 : 0);
}


static inline int   lexer_code_is_binary_operator( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & lexer_binary_operator) ? 1 : 0);
}


static inline int   lexer_code_is_ternary_operator( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & lexer_ternary_operator) ? 1 : 0);
}

static inline int   lexer_code_is_binary_or_ternary_operator( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & (lexer_binary_operator|lexer_ternary_operator)) ? 1 : 0);
}


static inline int   lexer_code_is_integer_operator( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) & lexer_integer_operator) ? 1 : 0);
}



static inline int   lexer_code_is_operator( lexer_code_t  code)
{
   return( (lexer_code_get_kind( code) &
            (lexer_unary_operator|lexer_binary_operator|lexer_ternary_operator))
               ? 1 : 0);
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


static inline unsigned int   lexer_code_get_user_kind( lexer_code_t code)
{
   assert( lexer_code_is_user( code));
   return( code >> 16);
}


static inline unsigned int   lexer_code_get_user_value( lexer_code_t code)
{
   assert( lexer_code_is_user( code));
   return( code & 0xFF);
}


static lexer_code_t   lexer_code_make( int precedence,
                                           enum lexer_operator_associativity lr,
                                           enum lexer_code_kind kind,
                                           int value)
{
   assert( precedence >= 1 && precedence < 16);
   assert( lr == lexer_left || lr == lexer_right);
   assert( kind <= 0x2FF);
   assert( value >= 0 && value <= 0xFF);
   return( LEXER_OPERATOR_OPCODE( precedence, lr, kind, value));
}


// used by cpp for ## concatenation, 0 means not a possible combinaitons
lexer_code_t    lexer_code_concat( lexer_code_t a, lexer_code_t b);

char     *lexer_state_c_string_description( enum lexer_state state);
char     *lexer_error_c_string_description( enum lexer_error error);
char     *lexer_operator_c_string_description( enum lexer_operator error);
size_t   lexer_code_c_string_description( lexer_code_t code, char *buf, size_t length);

int   lexer_state_for_c_string( uint8_t *s);
int   lexer_error_for_c_string( uint8_t *s);

unsigned int   lexer_code_get_index( lexer_code_t code);
lexer_code_t   lexer_code_with_index( unsigned int index);

#endif
