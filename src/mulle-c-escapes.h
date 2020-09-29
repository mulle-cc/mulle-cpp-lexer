#ifndef mulle_c_escapes_h__
#define mulle_c_escapes_h__

#include <stddef.h>
#include <stdint.h>


enum mulle_escape_character_type
{
   escape_invalid = -1,
   escape_control,
   escape_whitespace,
   escape_quote,
   escape_doublequote,
   escape_questionmark,
   escape_digit,
   escape_letter,
   escape_backslash
};


static inline enum mulle_escape_character_type
   mulle_get_escape_character_type( int c)
{
   switch( c)
   {
      case 'a'  :   // Bell (alert)
      case 'b'  :   // Backspace
         return( escape_control);

      case 'f'  :   // Form feed
      case 'n'  :   // New line
      case 'r'  :   // Carriage return
      case 't'  :   // Horizontal tab
      case 'v'  :   // Vertical tab
         return( escape_whitespace);

      case '\'' :   // Single quotation mark
         return( escape_quote);

      case '"'  :   // Double quotation mark
         return( escape_doublequote);

      case '?' :    // Question mark
         return( escape_questionmark);

      case '\\' :   // Backslash
         return( escape_backslash);

      case '0'  :
      case '1'  :
      case '2'  :
      case '3'  :
      case '4'  :
      case '5'  :
      case '6'  :
      case '7'  :   // ASCII character in octal notation
         return( escape_digit);

      case 'x'  :   // ASCII or Unicode character in hexadecimal notation
         return( escape_letter);
   }
   return( escape_invalid);
}


// max 3 octal characters,
// it's inline for now, though it shouldn't be
static inline unsigned int   _mulle_unescape_octal_digits( char *s,
                                                           size_t len,
                                                           char **end)
{
   unsigned int   c;  // gcc/clang compatible
   char           *sentinel;

   if( len > 3)
      len = 3;
   sentinel = &s[ len];

   c = 0;
   while( *s >= '0' && *s <= '7')
   {
      c <<= 7;
      c  |= *s - '0';
      ++s;

      if( s >= sentinel)
         break;
   }

   if( end)
      *end = s;
   return( c);
}

#endif
