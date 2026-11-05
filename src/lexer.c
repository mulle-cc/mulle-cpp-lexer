#include "lexer.h"

#include "lexer-filecomposer.h"
#include "lexer-file.h"

#include "mulle-bitoperations.h"
#include "lexer-private.h"
#include "mulle-c-escapes.h"


static inline int   lexer_peek_characters_ignoring_continuations( struct lexer *l,
                                                                  int *buf,
                                                                  int n)
{
   char      *s;
   int       *dst;
   int       *sentinel;
   int       c;
   int       used;

   assert( n);

   dst      = buf;
   sentinel = &buf[ n];
   for( s = l->s_curr; s < l->file_end;)
   {
      c = *s++;
      if( c != '\\')
      {
         *dst++ = c;
         if( dst == sentinel)
            break;
         continue;
      }

      if( s >= l->file_end)
         break;
      c = *s++;

      if( c == '\r')
      {
         if( s < l->file_end)
            if( *s == '\n')
               s++;
         continue;
      }

      if( c == '\n')
         continue;

      *dst++ = '\\';
      if( dst == sentinel)
         break;
      *dst++ = c;
      if( dst == sentinel)
         break;
   }

   used = (int) (dst - buf);
   while( dst < sentinel)
      *dst++ = 0;
   return( used);
}



//
// l has parsed `c` and is now past it already
//
static inline void   lexer_cr_lf_slow( struct lexer *l, int c)
{
   assert( l->s_curr[ -1] == c);

   switch( c)
   {
   case '\r' :
      if( lexer_peek_slow( l) == '\n')
         ++l->s_curr;

   case '\n' :
      l->line++;
      break;
   }
}


//
// used by lexer_ignored and multiline
//
static inline void   lexer_cr_lf_slow_extra( struct lexer *l, int c)
{
   assert( l->s_curr[ -1] == c);

   switch( c)
   {
   case '\r' :
      if( lexer_peek_slow( l) == '\n')
         ++l->s_curr;

   case '\n' :
      l->token.extra_newlines++;
      break;
   }
}



#pragma mark - slow grabber support

enum parse_continuation_result
{
   did_parse_continuation = 0,   // \<EOL> "
   just_a_backslash = 1,         // \x or \<EOF>
   eof_continuation = 2          // \<EOL><EOF>
};


static enum parse_continuation_result
   parse_continuation_slow( struct lexer *l)
{
   char      *s;
   int       c;
   char      *s1;

   s1 = &l->s_curr[ -1];
   // assert that we are after a valid continuation character, as we expect
   assert( *s1 == '\\');

   for( s = l->s_curr; s < l->file_end;)
   {
      c = *s++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         l->s_curr = s;
         lexer_cr_lf_slow( l, c);

         if( l->s_curr == l->file_end)
            return( eof_continuation);

         _lexer_token_split( &l->token, s1, l->s_curr);
         return( did_parse_continuation);

      case '\v' :
      case '\t' :
      case '\0' :
      case ' '  :
         // backslash and lexer_newline separated by space
         // ignore space, but could warn
         continue;
      }
      // not a continuation, so dial back to before
      l->s_curr = &s1[ 1];
      return( just_a_backslash);
   }

   //
   // reached EOF after \\ which we count as a single '\'
   //
   l->s_curr = s;
   return( just_a_backslash);
}


/* are they worth it though ? With some research it seems yes */
#pragma mark - fast grabbers

static enum lexer_state   grab_eol_comment( struct lexer *l)
{
   char           *sentinel;
   uint8_t        c;
   char           *s;
   uintptr_t      r;
   unsigned int   i;

   // can contain continuations, so we need to store it along with
   // the text...
   // here we have already parsed // with ot without continuations

   sentinel = l->s_curr;
   for(;;)
   {
slow:
      sentinel = mulle_uintptr_next_aligned_pointer( sentinel);
      if( sentinel > l->file_end)
         sentinel = l->file_end;
      while( l->s_curr < sentinel)
      {
         c = (unsigned char) *l->s_curr++;
         switch( c)
         {
         case '\r' :
         case '\n' :
            if( l->s_curr[ -1] != '\\')  // continuation detection
            {
               --l->s_curr;
               return( lexer_newline);
            }

            lexer_cr_lf_slow_extra( l, c);
            if( l->s_curr == l->file_end)
               return( lexer_eof); // or ?

            _lexer_token_split( &l->token, s, l->s_curr);
            goto slow;
         }
      }

      if( l->s_curr == l->file_end)
         return( lexer_eof);

      lexer_go_fast( l, l->s_curr);

      i = 0;
      for( ; l->f_curr < l->f_sentinel; l->f_curr++)
      {
         r = _mulle_uintptr_contains_ascii_lt( *l->f_curr, '\r' + 1);
         if( r)
         {
            i = mulle_uintptr_firstnozeroindex_shift( r);
            break;
         }
      }

      // parse left over stuff
      l->s_curr  = &((uint8_t *) l->f_curr)[ i];
      sentinel   = l->s_curr + 1;
   }
}


static enum lexer_state   grab_multiline_comment( struct lexer *l)
{
   char           *sentinel;
   uint8_t        c;
   uintptr_t      r;
   unsigned int   i;
   unsigned int   j;
   int            peeked;

   sentinel = l->s_curr;

   for(;;)
   {
slow:
      sentinel = mulle_uintptr_next_aligned_pointer( sentinel);
      if( sentinel > l->file_end)
         sentinel = l->file_end;

      assert( l->s_curr <= sentinel);

      while( l->s_curr < sentinel)
      {
         c = (unsigned char) *l->s_curr++;
         switch( c)
         {
         case '\r' :
         case '\n' :
            lexer_cr_lf_slow_extra( l, c); // this may advance s_curr past sentinel
            sentinel = l->s_curr;
            goto slow;

         case '*' :
            // continuations!! here we also need to check that some wily
            // coder didn't write *\\n/
            if( lexer_peek_characters_ignoring_continuations( l, &peeked, 1) == 1)
            {
               if( peeked != '/')
                  continue;

               // matched '*/'  now dial up to '/' passing continuations
               do
               {
                  c = (unsigned char) *l->s_curr++; // read continuations up till '/'
                  switch( c)
                  {
                  case '\r' :
                  case '\n' :
                     lexer_cr_lf_slow_extra( l, c); // this may advance s_curr past sentinel
                  }
               }
               while( c != '/');
               return( lexer_unknown);
            }
            // just a regular character it seems
         }
      }

      if( l->s_curr == l->file_end)
      {
         l->token.code = lexer_error_truncated_multiline_comment;
         return( lexer_eof);
      }

      lexer_go_fast( l, l->s_curr);

      i = 0;
      for( ; l->f_curr < l->f_sentinel; l->f_curr++)
      {
         // anything <= '\r' or == '*' we slow parse
         // if we find a '\r' we must check that we don't have a '*'
         // before
         r = _mulle_uintptr_contains_ascii_lt( *l->f_curr, '\r' + 1);
         if( r)
         {
            i = mulle_uintptr_firstnozeroindex_shift( r);
            r = mulle_uintptr_contains_uint8_eq( *l->f_curr, '*');
            if( r)
            {
               j = mulle_uintptr_firstnozeroindex_shift( r);
               if( j < i)
                  i = j;
            }
            break;
         }

         // here we know that there is no lf before '*'
         r = mulle_uintptr_contains_uint8_eq( *l->f_curr, '*');
         if( r)
         {
            i = mulle_uintptr_firstnozeroindex_shift( r);
            break;
         }
      }

      // Continue parse in slow mode for at least one character.
      // (Except if we are at the end)
      l->s_curr  = &((uint8_t *) l->f_curr)[ i];
      sentinel   = l->s_curr + 1;
   }
}


// '#' is at the start of a line, if only spaces and tabs preceed it
static int   lexer_is_at_line_start( struct lexer *l, uint8_t *hash)
{
   uint8_t   *p;

   p = hash - 1;
   while( p >= (uint8_t *) l->file_start)
   {
      switch( *p)
      {
      case ' '  :
      case '\t' :
         --p;
         continue;
      case '\r' :
      case '\n' :
         return( 1);
      default   :
         return( 0);
      }
   }
   return( 1);
}


// untested!!
static enum lexer_state   grab_ignored( struct lexer *l)
{
   char           *sentinel;
   uint8_t        c;
   uintptr_t      r;
   unsigned int   i;
   unsigned int   j;

   sentinel = l->s_curr;
   for(;;)
   {
slow:
      sentinel = mulle_uintptr_next_aligned_pointer( sentinel);
      if( sentinel > l->file_end)
         sentinel = l->file_end;
      while( l->s_curr < sentinel)
      {
         c = (unsigned char) *l->s_curr++;
         switch( c)
         {
         case '#'  :
            if( lexer_is_at_line_start( l, (uint8_t *) &l->s_curr[ -1]))
            {
               /* special line for cpp */
               l->token.code = lexer_cpp;
               return( lexer_ignored);  // cpp will have to reset this
            }

         case '\r' :
         case '\n' :
            lexer_cr_lf_slow( l, c);
         }
      }

      if( l->s_curr == l->file_end)
         return( lexer_eof);

      lexer_go_fast( l, l->s_curr);

      i = 0;
      for( ; l->f_curr < l->f_sentinel; l->f_curr++)
      {
         // anything <= '\r' or == '*' we slow parse
         // if we find a '\r' we must check that we don't have a '*'
         // before
         r = _mulle_uintptr_contains_ascii_lt( *l->f_curr, '\r' + 1);
         if( r)
         {
            i = mulle_uintptr_firstnozeroindex_shift( r);
            r = mulle_uintptr_contains_uint8_eq( *l->f_curr, '#');
            if( r)
            {
               j = mulle_uintptr_firstnozeroindex_shift( r);
               if( j < i)
                  i = j;
            }
            break;
         }
         // here we know that there is no lf before '*'
         r = mulle_uintptr_contains_uint8_eq( *l->f_curr, '#');
         if( r)
         {
            i = mulle_uintptr_firstnozeroindex_shift( r);
            break;
         }
      }

      // parse left over stuff
      l->s_curr  = &((uint8_t *) l->f_curr)[ i];
      sentinel   = l->s_curr + 1;
   }
}


// todo: a fast string grabber ?


#pragma mark - slow grabbers



/*
 * Characters can contain continuations. Characters can not contain newlines
 * unescaped.
 */
static enum lexer_state   grab_characters_slow( struct lexer *l)
{
   int                                c;
   int                                d;
   enum mulle_escape_character_type   escape_type;

   assert( l->token.code == lexer_characters);
   assert( l->s_curr[ 0] == '\'');
   l->s_curr += 1;

   while( l->s_curr < l->file_end)
   {
      c = (unsigned char) *l->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         --l->s_curr;
         goto unexpected_nl;

      case '\\' :
         d           = lexer_peek_slow( l);
         escape_type = mulle_get_escape_character_type( d);
         if( escape_type != escape_invalid)
         {
            // skip escaped char
            ++l->s_curr;
            break;
         }

         switch( parse_continuation_slow( l))
         {
         case did_parse_continuation : break;
         default                     : goto missing_closing_quote;
         }
         break;

      case '\'' :
         return( lexer_unknown);
      }
   }

   l->token.code = lexer_error_truncated_characters;
   return( lexer_eof);

missing_closing_quote:
unexpected_nl:
   l->token.code = lexer_error_truncated_characters;
   return( lexer_unknown);
}



/*
   String literals are string constants, character constants, and header
   file names (the argument of ‘#include’). String constants and character
   constants are straightforward: "…" or '…'. In either case embedded quotes
   should be escaped with a backslash: '\'' is the character constant for ‘'’.
   There is no limit on the length of a character constant, but the value of
   a character constant that contains more than one character is
   implementation-defined. See Implementation Details.

   Strings can contain continuations. String can not contain extra_newlines
   unescaped.
*/
static enum lexer_state   grab_string_slow( struct lexer *l)
{
   int   c;
   int   d;

   assert( l->token.code == lexer_string);
   assert( l->s_curr[ 0] == '"');
   l->s_curr += 1;

   while( l->s_curr < l->file_end)
   {
      c = (unsigned char) *l->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         --l->s_curr;
         goto unexpected_nl;

      case '\\' :
         if( l->keeps_string_backslash)
            break;

         d = lexer_peek_slow( l);
         if( mulle_get_escape_character_type( d) != escape_invalid)
         {
            // skip escaped char
            ++l->s_curr;
            break;
         }

         switch( parse_continuation_slow( l))
         {
         case did_parse_continuation : break;
         default                     : goto missing_closing_quote;
         }
         break;

      case '"' :
         return( lexer_unknown);
      }
   }

   l->token.code = lexer_error_truncated_string;
   return( lexer_eof);

missing_closing_quote:
unexpected_nl:
   l->token.code = lexer_error_truncated_string;
   return( lexer_unknown);
}


static enum lexer_state   grab_lozenge_string_slow( struct lexer *l)
{
   int   c;
   int   d;

   assert( l->token.code == lexer_lozenge_string);
   assert( l->s_curr[ 0] == '<');
   l->s_curr += 1;

   while( l->s_curr < l->file_end)
   {
      c = (unsigned char) *l->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         --l->s_curr;
         goto unexpected_nl;

      case '>' :
         return( lexer_unknown);
      }
   }

   l->token.code = lexer_error_truncated_string;
   return( lexer_eof);

missing_closing_quote:
unexpected_nl:
   l->token.code = lexer_error_truncated_string;
   return( lexer_unknown);
}


/*
   An lexer_identifier is the same as an lexer_identifier in C:
   any sequence of letters,
   digits, or underscores, which begins with a letter or underscore. Keywords
   of C have no significance to the preprocessor; they are ordinary
   identifiers. You can define a macro whose name is a keyword, for instance.
   The only lexer_identifier which can be considered a preprocessing keyword is
   "defined".
   In the 1999 C standard, identifiers may contain letters which are not part
   of the “basic source character set”, at the implementation’s discretion
   (such as accented Latin letters, Greek letters, or Chinese ideograms). This
   may be done with an extended character set, or the ‘\u’ and ‘\U’ escape
   sequences.

   As an extension, GCC treats ‘$’ as a letter. This is for compatibility with
   some systems, such as VMS, where ‘$’ is commonly used in system-defined
   function and object names. ‘$’ is not a letter in strictly conforming mode,
   or if you specify the -$ option
*/

#ifdef E
# undef E
#endif
#define E   -2

#ifdef W
# undef W
#endif
#define W   -1

#ifdef C
# undef C
#endif
#define C   1   // continuation

// numbers 0-9
#ifdef N
# undef N
#endif
#define N   2

// a-z A-Z
#ifdef A
# undef A
#endif
#define A   3

// other lexer_identifier starter characters (not a-z A-Z)
#ifdef S
# undef S
#endif
#define S   4



static char   characterclasses[ 256] =
{// 0  1  2  3  4  5  6  7    8  9  A  B  C  D  E  F
    0, 0, 0, 0, 0, 0, 0, 0,   0, W, E, W, W, E, 0, 0, // 00  \t \n \v \f \r
    0, 0, 0, 0, 0, 0, 0, 0,   0, 0, 0, 0, 0, 0, 0, 0, // 10
    W, 0, 0, 0, S, 0, 0, 0,   0, 0, 0, 0, 0, 0, 0, 0, // 20 ' ' '$'
    N, N, N, N, N, N, N, N,   N, N, 0, 0, 0, 0, 0, 0, // 30 0-9
    0, A, A, A, A, A, A, A,   A, A, A, A, A, A, A, A, // 40 A-Z
    A, A, A, A, A, A, A, A,   A, A, A, 0, C, 0, 0, S, // 50 '_'
    0, A, A, A, A, A, A, A,   A, A, A, A, A, A, A, A, // 60 a-z
    A, A, A, A, A, A, A, A,   A, A, A, 0, 0, 0, 0, 0, // 70
};


static inline int   is_identifier_characterclass( int cclass)
{
   return( cclass >= N);
}

static inline int   is_identifier_character( int c)
{
   return( is_identifier_characterclass( characterclasses[ (unsigned char) c]));
}


static inline int   is_digit_characterclass( int cclass)
{
   return( cclass == N);
}

static inline int   is_digit_character( int c)
{
   return( is_digit_characterclass( characterclasses[ (unsigned char) c]));
}


static inline int   is_letter_characterclass( int cclass)
{
   return( cclass == A);
}

static inline int   is_letter_character( int c)
{
   return( is_letter_characterclass( characterclasses[ (unsigned char) c]));
}


static inline int   is_identifier_starter_characterclass( int cclass)
{
   return( cclass >= A);
}

static inline int   is_identifier_starter_character( int c)
{
   return( is_identifier_starter_characterclass( characterclasses[ (unsigned char) c]));
}


static inline int   is_terminator_characterclass( int cclass)
{
   return( cclass <= 0);
}


static enum lexer_state   grab_identifier_slow( struct lexer *l)
{
   unsigned char   *p;
   unsigned char   *end;
   unsigned char   c;
   uint32_t        hash;
   int             cclass;

   assert( is_identifier_starter_characterclass(
              characterclasses[ (unsigned char) l->s_curr[ 0]]));
   assert( l->token.code == lexer_identifier);

   /* The cursor and the hash live in registers for the length of the run and
    * are written back once, instead of touching `l` on every character. */
   hash = _mulle_fnv1a_init_32();
   p    = (unsigned char *) l->s_curr;
   end  = (unsigned char *) l->file_end;

   /* Four characters per bounds test. The hash chain is serial anyway, so
    * unrolling only amortises the pointer compare and the branch over four
    * characters, which the compiler will not do on its own: the run is too
    * short for it to be worth guessing how far it goes. One table for
    * everything: digits, letters, '_' and '$' are the classes >= N. Testing
    * the class in memory keeps it one instruction per character, and the
    * character that ends the run is classified once, after the loop. */
#define GRAB_IDENTIFIER_CHARACTER                             \
   do                                                         \
   {                                                          \
      c = *p;                                                 \
      if( characterclasses[ c] < N)                           \
         goto done;                                           \
      hash = _mulle_fnv1a_step_32( hash, (uintptr_t) c);      \
      p++;                                                    \
   } while( 0)

   for( ;;)
   {
      while( end - p >= 4)
      {
         GRAB_IDENTIFIER_CHARACTER;
         GRAB_IDENTIFIER_CHARACTER;
         GRAB_IDENTIFIER_CHARACTER;
         GRAB_IDENTIFIER_CHARACTER;
      }
      while( p < end)
         GRAB_IDENTIFIER_CHARACTER;

   done :
      l->hash   = hash;
      l->s_curr = (char *) p;

      if( p >= end)
         return( lexer_eof);

      /* the character that ended the run is not consumed */
      cclass = characterclasses[ *p];
      // in order of likelyhood
      if( is_terminator_characterclass( cclass))
      {
         switch( cclass)
         {
         case 'W' : return( lexer_whitespace);
         case 'E' : return( lexer_newline);
         default  : return( lexer_unknown);
         }
      }

      assert( cclass == C);
      if( parse_continuation_slow( l) != did_parse_continuation)
         return( lexer_unknown);

      /* a backslash-newline inside the identifier: keep scanning after it */
      p = (unsigned char *) l->s_curr;
   }
#undef GRAB_IDENTIFIER_CHARACTER
}


/*
   A preprocessing number has a rather bizarre definition. The category
   includes all the normal lexer_integer and floating point constants one expects
   of C, but also a number of other things one might not initially recognize
   as a number. Formally, preprocessing numbers begin with an optional period,
   a required decimal digit, and then continue with any sequence of letters,
   digits, underscores, periods, and exponents. Exponents are the two-character
   sequences ‘e+’, ‘e-’, ‘E+’, ‘E-’, ‘p+’, ‘p-’, ‘P+’, and ‘P-’. (The
   exponents that begin with ‘p’ or ‘P’ are used for hexadecimal
   floating-point constants.)
*/
static enum lexer_state   grab_number_slow( struct lexer *l)
{
   int              c;
   lexer_code_t   code;
   int              d;
   uint8_t          *end;
   uint8_t          *p;

   assert( l->s_curr[ 0] == '.' || (l->s_curr[ 0]  >= '0' && l->s_curr[ 0] <= '9'));
   assert( l->token.code == lexer_number);

   if( l->s_curr[ 0]  >= '0' && l->s_curr[ 0] <= '9')
      l->token.code = lexer_integer;

   /* Digits are the bulk of a number, so consume the leading run with one
    * compare per character before entering the switch below. */
   p   = (uint8_t *) l->s_curr;
   end = (uint8_t *) l->file_end;
   while( p < end && (uint8_t) (*p - '0') <= 9)
      p++;
   l->s_curr = (char *) p;

   while( l->s_curr < l->file_end)
   {
      c = (unsigned char) *l->s_curr++;
      switch( c)
      {
      case ' '  :
      case '\v' :
      case '\f' :
      case '\t' :
         --l->s_curr;
         return( lexer_whitespace);

      case '\r' :
      case '\n' :
         --l->s_curr;
         return( lexer_newline);

      case 'e' :
      case 'E' :
      case 'p' :
      case 'P' :
         d = lexer_peek_slow( l);
         if( d == '-' || d == '+')
            ++l->s_curr;
         l->token.code = lexer_number;
         break;

      case '.' :
      case '_' :  // ????
         l->token.code = lexer_number;
         break;

      case '\\' :
         if( parse_continuation_slow( l) == did_parse_continuation)
            continue;
         --l->s_curr;
         return( lexer_unknown);

      case '0' :
      case '1' :
      case '2' :
      case '3' :
      case '4' :
      case '5' :
      case '6' :
      case '7' :
      case '8' :
      case '9' :
         break;

      default :
         if( is_letter_character( c))
         {
            // assume that FP is caught by . or eEpP, so this could be the
            // 'x' in 0x f.e. or the trailing LL, so we keep the state
            // l->token.code = number;
            break;
         }

         --l->s_curr;
         code = lexer_code_for_character( c);
         return( lexer_code_is_state( code) ? (enum lexer_state) code : lexer_unknown);
      }
   }
   return( lexer_eof);
}


//
// can grab multiple consecutive extra_newlines
//
static enum lexer_state   grab_newline_slow( struct lexer *l)
{
   int   c;
   int   code;

   while( l->s_curr < l->file_end)
   {
      c = (unsigned char) *l->s_curr++;
      switch( c)
      {
      case '\r' :
         if( lexer_peek_slow( l) == '\n')
            ++l->s_curr;

      case '\n' :
         l->line++;
         continue;
      }

      --l->s_curr;
      code = lexer_code_for_character( c);
      return( lexer_code_is_state( code) ? (enum lexer_state) code : lexer_unknown);
   }
   return( lexer_eof);
}


static enum lexer_state   grab_whitespace_slow( struct lexer *l)
{
   int       c;
   int       code;
   uint8_t   *end;
   uint8_t   *p;

   /* Spaces and tabs make up nearly all whitespace runs. Consume them with a
    * single compare per character instead of the switch and the s_curr
    * reload per character below. */
   p   = (uint8_t *) l->s_curr;
   end = (uint8_t *) l->file_end;
   while( p < end && (*p == ' ' || *p == '\t'))
      p++;
   l->s_curr = (char *) p;

   while( l->s_curr < l->file_end)
   {
      c = (unsigned char) *l->s_curr++;
      switch( c)
      {
      case ' '  :
      case '\f' :
      case '\t' :
      case '\v' :
         continue;

      case '\\' :
         if( parse_continuation_slow( l) == did_parse_continuation)
            continue;
      }

      --l->s_curr;

      // whitespace at the beginning of a line, followed by '#': the
      // whitespace belongs to the cpp directive line and is not a token
      if( c == '#' && lexer_is_at_line_start( l, (uint8_t *) &l->s_curr[ 0]))
      {
         l->token.code = lexer_ignored;
         return( lexer_unknown);
      }

      code = lexer_code_for_character( c);
      return( lexer_code_is_state( code) ? (enum lexer_state) code : lexer_unknown);
   }
   return( lexer_eof);
}


static enum lexer_state   grab_ignored_slow( struct lexer *l)
{
   int        c;

   while( l->s_curr < l->file_end)
   {
      c = (unsigned char) *l->s_curr++;
      switch( c)
      {
      case '\r' :
      case '\n' :
         lexer_cr_lf_slow_extra( l, c);
         continue;

      case '#'  :
         if( lexer_is_at_line_start( l, (uint8_t *) &l->s_curr[ -1]))
         {
            l->s_curr--;
            return( lexer_cpp);  // cpp will have to reset this
         }
         break;
//      case '\\' :
//         if( parse_continuation_slow( l) == did_parse_continuation)
//            continue;
      }
   }
   return( lexer_eof);
}


#pragma mark - always slow grabbers


// continue to return lexer_eof forever
static enum lexer_state   reached_eof( struct lexer *l)
{
   l->token.code   = lexer_eof;
   l->token.extra_newlines = 1;  // implicit, good thing ??

      // useful for lexer_loop
   if( _lexer_does_longjmp_on_eof( l))
      longjmp( l->env, 2);  // -> 0

   return( lexer_eof);
}



// may return either an code or the following states
// lexer_number, lexer_multiline_comment, lexer_eol_comment
static lexer_code_t   lexer_code_for_multichars( lexer_code_t code,
                                                          int *peeked,
                                                          int n,
                                                          int *used)
{
   int   d;
   int   e;

   assert( n >= 1);

   d = peeked[ 0];
   switch( code)
   {
#ifdef DEBUG
      default :
         abort();
#endif
   case lexer_dot  :
      if( d >= '0' && d <= '9')
      {
         *used = 0;
         return( lexer_number);
      }

      if( n >= 2)
      {
         e = peeked[ 1];
         if( d == '.' && e == '.')
         {
            *used = 2;
            return( lexer_ellipsis);
         }
      }
      break;

   case lexer_slash :  // and for /*   /=
      if( d == '=')
      {
         *used = 1;
         return( lexer_slash_eq);
      }

      if( d == '/')
      {
         *used = 1;
         return( lexer_eol_comment);
      }

      if( d == '*')
      {
         *used = 1;
         return( lexer_multiline_comment);
      }
      break;

   case lexer_minus :  // and for --, -=, ->
      switch( d)
      {
      case '-' :
         *used = 1;
         return( lexer_minus_minus);

      case '=' :
         *used = 1;
         return( lexer_minus_eq);

      case '>' :
         *used = 1;
         return( lexer_minus_gt);
      }
      break;

   case lexer_plus :       // and for ++, +=
      switch( d)
      {
      case '+' :
         *used = 1;
         return( lexer_plus_plus);

      case '=' :
         *used = 1;
         return( lexer_plus_eq);
      }
      break;

   case lexer_ampersand :  // and for &&, &=
      switch( d)
      {
      case '&' :
         *used = 1;
         return( lexer_ampersand_ampersand);

      case '=' :
         *used = 1;
         return( lexer_ampersand_eq);
      }
      break;

   case lexer_bar :        // and for ||, |=
      switch( d)
      {
      case '|' :
         *used = 1;
         return( lexer_bar_bar);

      case '=' :
         *used = 1;
         return( lexer_bar_eq);
      }
      break;

   case lexer_star :        // and for *=
      if( d == '=')
      {
         *used = 1;
         return( lexer_star_eq);
      }
      break;

   case lexer_percent :   // and for %=
      if( d == '=')
      {
         *used = 1;
         return( lexer_percent_eq);
      }
      break;

   case lexer_circonflex :   // and for ^=
      if( d == '=')
      {
         *used = 1;
         return( lexer_circonflex_eq);
      }
      break;

   case lexer_exclamation :   // and for !=
      if( d == '=')
      {
         *used = 1;
         return( lexer_exclamation_eq);
      }
      break;

   case lexer_eq :   // and for ==
      if( d == '=')
      {
         *used = 1;
         return( lexer_eq_eq);
      }
      break;

   case lexer_lt :   // and for >=, >>, >>=
      if( d == '=')
      {  // comparisons with '=' use 'E' instead
         *used = 1;
         return( lexer_lt_eq);
      }

      if( d == '<')
      {
         if( n >= 2)
         {
            e = peeked[ 1];
            if( e == '=')
            {
               *used = 2;
               return( lexer_lt_lt_eq);
            }
         }
         *used = 1;
         return( lexer_lt_lt);
      }
      break;

   case lexer_gt :   // and for >=, >>, >>=
      if( d == '=')
      {
         *used = 1;
         return( lexer_gt_eq);
      }
      if( d == '>')
      {
         if( n >= 2)
         {
            e = peeked[ 1];
            if( e == '=')
            {
               *used = 2;
               return( lexer_gt_gt_eq);
            }
         }
         *used = 1;
         return( lexer_gt_gt);
      }
      break;

   case lexer_hash :  // and for ##
      if( d == '#')
      {
         *used = 1;
         return( lexer_hash_hash);
      }
      break;
   }

   *used = 0;
   return( code);
}


//
//
//
//
// Everything that is not a plain state start: operators and other multichar
// tokens, continuations and '#' at a line start. This is kept out of
// grab_unknown so the inlined identifier/whitespace/number entry does not
// have to set up the peeked[] array on every single token.
//
static enum lexer_state   grab_unknown_slow( struct lexer *l, lexer_code_t code)
{
   int            c;
   int            peeked[ 3];
   int            i;
   int            n;
   int            used;

   for(;;)
   {
      l->s_curr++;
      // otherwise just pass through, unless it could be a multichar code
      if( ! lexer_code_is_multichar_start( code))
      {
         if( code != lexer_backslash)
         {
            // don't know what the next is, so don't bother
            l->token.code = code;
            return( lexer_unknown);
         }

         // continuations are pesky but rare
         switch( parse_continuation_slow( l))
         {
         case eof_continuation :
            l->token.code = lexer_error_misplaced_continuation;
            return( lexer_eof);

         case just_a_backslash :
            l->token.code = code;
            return( lexer_unknown);

         default :
         case did_parse_continuation :
            // whoa there, so we are parsing a continuation at the start
            goto next_character;
         }
      }

      // this is used for #include <foo.h>, where the '<' is a string
      // opener. In the long run, it might be better to kill this and
      // make lozenge parsing part of cpp..
      if( code == lexer_lt && l->parses_lozenge_string)
      {
         l->token.code = lexer_lozenge_string;
         --l->s_curr;
         return( (*l->functions[ l->token.code])( l));
      }


      // multichar
      // these can have continuations, we peek two characters ahead but
      // don't do continuations as of yet
      n  = lexer_peek_characters_ignoring_continuations( l, peeked, 2);

      //
      // with our "up to" 2 peeked characters (can be 0), we figure out
      // what code we got. Used are the peeked character being used.
      //
      if( ! n)
      {
         l->token.code = code;
         return( lexer_unknown);  // isn't eof for sure ?
      }

      l->token.code = lexer_code_for_multichars( code, peeked, n, &used);

      /* starting line with '#' is special line for cpp */
      switch( l->token.code)
      {
      // early exit for number is probably smart
      case lexer_number :
         --l->s_curr;   // number needs to parse from the start
         return( (*l->functions[ lexer_number])( l));

      case lexer_hash :
         if( lexer_is_at_line_start( l, (uint8_t *) &l->s_curr[ -1]))
            l->token.code = lexer_cpp;
         return( lexer_unknown);
      }

      //
      // actually consume the peeked characters to build up the lexer_ranges
      // for the token
      //
      for( i = 0; i < used;)
      {
         c = (unsigned char) *l->s_curr++;
         if( c == '\\')
         {
            switch( parse_continuation_slow( l))
            {
            case eof_continuation :
               l->token.code = lexer_error_misplaced_continuation;
               return( lexer_eof);
            case just_a_backslash :
               l->token.code = code;
               return( lexer_unknown);
            case did_parse_continuation :
               continue;
            }
         }
         i++;
      }

      //
      // if the operator is a // or a /* we call the respective
      // grabber routine, continuations being parsed already for us
      //
      if( lexer_code_is_state( l->token.code))
         return( (*l->functions[ l->token.code])( l));

      //
      // Exploit a peeked ahead character if present
      //
      if( used >= n)
         return( lexer_unknown);

      code = lexer_code_for_character( peeked[ used]);
      return( lexer_code_is_state( code) ? (enum lexer_state) code : lexer_unknown);

   next_character :
      if( l->s_curr >= l->file_end)
         return( reached_eof( l));

      code = lexer_code_for_character( *l->s_curr);
      if( lexer_code_is_state( code))
      {
         l->token.code = (enum lexer_state) code;
         return( (*l->functions[ l->token.code])( l));
      }
   }
}


//
// The hot entry. A token starting with a state character (identifier,
// whitespace, newline, number, string, ...) is dispatched and everything else
// goes off to grab_unknown_slow.
//
MULLE_C_STATIC_ALWAYS_INLINE
enum lexer_state   grab_unknown( struct lexer *l)
{
   lexer_code_t   code;

   if( l->s_curr >= l->file_end)
      return( reached_eof( l));

   code = lexer_code_for_character( *l->s_curr);
   if( lexer_code_is_state( code))
   {
      l->token.code = (enum lexer_state) code;
      return( (*l->functions[ l->token.code])( l));
   }
   return( grab_unknown_slow( l, code));
}


void   _lexer_trace_token( struct lexer *l, FILE *fp)
{
   if( l->debug)
   {
      auto char  buf[ 2048];
      size_t     len;

      len = lexer_token_c_string_description( &l->token, buf, sizeof( buf));
      if( len > sizeof( buf))
         fprintf( fp, "token: %.*s...\n", (int) sizeof( buf) - 1, buf);
      else
         fprintf( fp, "token: %.*s\n", (int) len, buf);
   }
}


struct lexer_token   *_lexer_next( struct lexer *l)
{
   lexer_code_t   code;

   code = l->next_state;
   _lexer_token_start( &l->token, l->s_curr);
   assert( code >= lexer_unknown && code < n_lexer_states);
   /* lexer_unknown is the common entry state; call its grabber directly so
    * the compiler can inline it and skip the indirect call through the table.
    * It stores token.code itself, so only the table dispatch stores it here
    * and the store stays off the unknown path. */
   if( code == lexer_unknown)
      l->next_state = grab_unknown( l);
   else
   {
      l->token.code = code;
      l->next_state = (*l->functions[ code])( l);
   }
   _lexer_token_end_unchecked( &l->token, l->s_curr);
   l->line += l->token.extra_newlines;
#if defined( DEBUG) || defined( MULLE_TEST)
   _lexer_trace_token( l, stderr);
#endif
   return( &l->token);
}


#pragma mark - loop

// alternative ideas:
// 1) Create a fast "grab line" parser returning a range
//    it would just need to look for '\r' '\n'. Then operate on this, which
//    simplifies the scanning code. Read data should be in cache.
//
// 2)
//    Always scan "fast" but use masks to snip of non-required parts
//     -> (*l & mask) >> shift
//
int   lexer_loop( struct lexer *l)
{
   int   rval;

   if( ! l)
      return( 0);

   _lexer_set_longjmp_on_eof( l, 1);
   // run until we hit lexer_eof or fatal
   rval = setjmp( l->env);
   if( rval)
   {
      rval -= 2;
      // EOF, send final token and call it quits
      if( ! rval)
         _lexer_perform_callback( l);
      return( rval);
   }

   // we parse:
   //
   // 0123456789abc
   // ----------------
   // "foo" // x\n
   // ---
   // like this:
   //
   // lexer_unknown -> string
   // 0-0 (lexer_ignored) (as its empty)
   // string -> lexer_unknown
   // 0-4
   // lexer_unknown -> lexer_eol_comment
   // 5-6
   // lexer_eol_comment -> lexer_unknown
   // 6-9
   //

   for(;;)
   {
      l->token.code = l->next_state;
      _lexer_token_start( &l->token, l->s_curr);
      assert( l->token.code >= lexer_unknown && l->token.code < n_lexer_states);
      if( l->token.code == lexer_unknown)
         l->next_state = grab_unknown( l);
      else
         l->next_state = (*l->functions[ l->token.code])( l);
      _lexer_token_end( &l->token, l->s_curr);
      l->line += l->token.extra_newlines;

#if defined( DEBUG) || defined( MULLE_TEST)
      _lexer_trace_token( l, stderr);
#endif
      _lexer_perform_callback( l);
   }
}


#pragma mark - setup
/*
 *
 */
void   lexer_init( struct lexer *l, char *s, uintptr_t length,
                   struct mulle_allocator *allocator)
{
   if( ! l)
      return;

   _lexer_token_init( &l->token, allocator);

   if( ! s)
      s = (char *) "";
   if( length == -1)
      length = mulle_utf8_strlen( s);

   l->file_start = s;
   l->file_end   = &((char *) s)[ length];
   l->f_sentinel = (uintptr_t *) ((uintptr_t) l->file_end & ~(alignof( uintptr_t) - 1));
   l->s_curr     = s;

   if( length)
      l->line = 1;

   l->next_state                          = lexer_unknown;

   l->functions[ lexer_unknown]           = grab_unknown;
   l->functions[ lexer_multiline_comment] = grab_multiline_comment;
   l->functions[ lexer_eol_comment]       = grab_eol_comment;
   l->functions[ lexer_ignored]           = grab_ignored;
   l->functions[ lexer_identifier]        = grab_identifier_slow;
   l->functions[ lexer_characters]        = grab_characters_slow;
   l->functions[ lexer_string]            = grab_string_slow;
   l->functions[ lexer_lozenge_string]    = grab_lozenge_string_slow;
   l->functions[ lexer_number]            = grab_number_slow;
   l->functions[ lexer_integer]           = grab_number_slow;  // sic, not really used
   l->functions[ lexer_whitespace]        = grab_whitespace_slow;
   l->functions[ lexer_newline]           = grab_newline_slow;
   l->functions[ lexer_cpp]               = grab_unknown;
   l->functions[ lexer_eof]               = reached_eof;

   l->longjmp_on_eof                = 0;

   l->debug                         = 0;
   l->keeps_string_backslash        = 0;
   l->parses_lozenge_string         = 0;
}


void   lexer_done( struct lexer *l)
{
   if( l)
      _lexer_token_done( &l->token);
}


#pragma mark - persistance

int   lexer_write( struct lexer *l, char *filename)
{
   struct lexer_filecomposer   composer;
   int                         type;
   int                         rval;
   struct mulle_utf8data      source;

   if( ! l)
      return( -1);

   source = mulle_utf8data_make( l->file_start, l->file_end - l->file_start);
   _lexer_filecomposer_init( &composer, source, 0, NULL);
   rval = lexer_filecomposer_loop( &composer, l);
   if( ! rval)
      rval = lexer_filecomposer_write( &composer, filename);

   lexer_filecomposer_done( &composer);

   return( rval);
}


/*
int   lexer_read( struct lexer *l, char *filename)
{
   struct lexer_file   *file;
   int                 rval;

   if( ! l)
      return( -1);

   file = lexer_file_read( filename, NULL);
   if( ! file)
      return( -1);

   // run until we hit lexer_eof or fatal
   // fatal doesn't happen anymore though.
   rval = setjmp( l->env);
   if( rval)
      return( rval - 2);

   return( lexer_file_readloop( file, l));
}
*/
