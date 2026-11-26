#include <mulle-cpp-lexer/mulle-cpp-lexer.h>


struct precedence
{
   char                    *name;
   mulle_cpp_lexer_code_t   code;
   int                      stored;
   int                      c;      // 0: no C equivalent
   int                      glsl;
};


// Ordered by the internal (doubled) precedence, loosest binding first. The
// stored value is the C ladder doubled, so a GLSL-only level can sit between
// two C ones. c and glsl are the numbers the specifications print: the lower
// the number, the tighter the operator binds.
//
// '&', '++' and '--' share one code for two syntactic roles (bitwise and vs
// address-of, prefix vs postfix). The code stores only one precedence. For
// '&' that is the unary address-of level in C; GLSL has no address-of, so its
// helper special-cases '&' to the bitwise level.
static struct precedence   precedences[] =
{
   { ",",   mulle_cpp_lexer_comma,                   2, 15, 17 },
   { "=",   mulle_cpp_lexer_eq,                      4, 14, 16 },
   { "+=",  mulle_cpp_lexer_plus_eq,                 4, 14, 16 },
   { "-=",  mulle_cpp_lexer_minus_eq,                4, 14, 16 },
   { "*=",  mulle_cpp_lexer_star_eq,                 4, 14, 16 },
   { "/=",  mulle_cpp_lexer_slash_eq,                4, 14, 16 },
   { "%=",  mulle_cpp_lexer_percent_eq,              4, 14, 16 },
   { "<<=", mulle_cpp_lexer_lt_lt_eq,                4, 14, 16 },
   { ">>=", mulle_cpp_lexer_gt_gt_eq,                4, 14, 16 },
   { "&=",  mulle_cpp_lexer_ampersand_eq,            4, 14, 16 },
   { "^=",  mulle_cpp_lexer_circonflex_eq,           4, 14, 16 },
   { "|=",  mulle_cpp_lexer_bar_eq,                  4, 14, 16 },
   { "?:",  mulle_cpp_lexer_questionmark,            6, 13, 15 },
   { ":",   mulle_cpp_lexer_colon,                   6, 13, 15 },
   { "||",  mulle_cpp_lexer_bar_bar,                 8, 12, 14 },
   { "^^",  mulle_cpp_lexer_circonflex_circonflex,   9,  0, 13 },
   { "&&",  mulle_cpp_lexer_ampersand_ampersand,    10, 11, 12 },
   { "|",   mulle_cpp_lexer_bar,                    12, 10, 11 },
   { "^",   mulle_cpp_lexer_circonflex,             14,  9, 10 },
   { "==",  mulle_cpp_lexer_eq_eq,                  18,  7,  8 },
   { "!=",  mulle_cpp_lexer_exclamation_eq,         18,  7,  8 },
   { "<",   mulle_cpp_lexer_lt,                     20,  6,  7 },
   { ">",   mulle_cpp_lexer_gt,                     20,  6,  7 },
   { "<=",  mulle_cpp_lexer_lt_eq,                  20,  6,  7 },
   { ">=",  mulle_cpp_lexer_gt_eq,                  20,  6,  7 },
   { "<<",  mulle_cpp_lexer_lt_lt,                  22,  5,  6 },
   { ">>",  mulle_cpp_lexer_gt_gt,                  22,  5,  6 },
   { "+",   mulle_cpp_lexer_plus,                   24,  4,  5 },
   { "-",   mulle_cpp_lexer_minus,                  24,  4,  5 },
   { "*",   mulle_cpp_lexer_star,                   26,  3,  4 },
   { "/",   mulle_cpp_lexer_slash,                  26,  3,  4 },
   { "%",   mulle_cpp_lexer_percent,                26,  3,  4 },
   { "!",   mulle_cpp_lexer_exclamation,            28,  2,  3 },
   { "~",   mulle_cpp_lexer_tilde,                  28,  2,  3 },
   { "++",  mulle_cpp_lexer_plus_plus,              28,  2,  3 },
   { "--",  mulle_cpp_lexer_minus_minus,            28,  2,  3 },
   { "&",   mulle_cpp_lexer_ampersand,              28,  2,  9 },
   { ".",   mulle_cpp_lexer_dot,                    30,  1,  2 },
   { "->",  mulle_cpp_lexer_minus_gt,               30,  1,  2 },
};


static int   check( struct precedence *p)
{
   int   stored;
   int   c;
   int   glsl;
   int   ok;

   stored = mulle_cpp_lexer_code_get_operator_precedence( p->code);
   c      = mulle_cpp_lexer_code_get_c_precedence( p->code);
   glsl   = mulle_cpp_lexer_code_get_glsl_precedence( p->code);

   ok = stored == p->stored && c == p->c && glsl == p->glsl;

   printf( "%-4s stored=%2d c=%2d glsl=%2d  %s\n",
           p->name, stored, c, glsl, ok ? "ok" : "FAIL");
   if( ! ok)
      fprintf( stderr,
               "%s: expected stored=%d c=%d glsl=%d,"
               " got stored=%d c=%d glsl=%d\n",
               p->name, p->stored, p->c, p->glsl, stored, c, glsl);
   return( ok ? 0 : 1);
}


static int   check_ladder( int rank)
{
   mulle_cpp_lexer_code_t   code;
   int                      c;
   int                      glsl;
   int                      expected_c;
   int                      expected_glsl;

   code = mulle_cpp_lexer_code_make_operator( 2 * rank,
                                        mulle_cpp_lexer_operator_associativity_left,
                                        mulle_cpp_lexer_operator_binary,
                                        0);
   c             = mulle_cpp_lexer_code_get_c_precedence( code);
   glsl          = mulle_cpp_lexer_code_get_glsl_precedence( code);
   expected_c    = 16 - rank;
   expected_glsl = rank <= 4 ? 18 - rank : 17 - rank;

   if( c != expected_c || glsl != expected_glsl)
   {
      fprintf( stderr,
               "ladder %d: expected c=%d glsl=%d, got c=%d glsl=%d\n",
               rank, expected_c, expected_glsl, c, glsl);
      return( 1);
   }
   return( 0);
}


int   main( void)
{
   int   i;
   int   n;
   int   failures;

   failures = 0;
   n        = sizeof( precedences) / sizeof( precedences[ 0]);
   for( i = 0; i < n; i++)
      failures += check( &precedences[ i]);

   // The whole point of storing a doubled precedence: ^^ has its own slot
   // between || and &&.
   if( mulle_cpp_lexer_code_get_operator_precedence( mulle_cpp_lexer_bar_bar) <
       mulle_cpp_lexer_code_get_operator_precedence( mulle_cpp_lexer_circonflex_circonflex) &&
       mulle_cpp_lexer_code_get_operator_precedence( mulle_cpp_lexer_circonflex_circonflex) <
       mulle_cpp_lexer_code_get_operator_precedence( mulle_cpp_lexer_ampersand_ampersand))
      printf( "^^ sits between || and &&\n");
   else
   {
      fprintf( stderr, "^^ does not sit between || and &&\n");
      ++failures;
   }

   // Exercise the helpers over the full C ladder, independently of the
   // operator table above.
   for( i = 1; i <= 15; i++)
      failures += check_ladder( i);

   if( failures)
   {
      fprintf( stderr, "%d precedence checks failed\n", failures);
      return( 1);
   }
   return( 0);
}
