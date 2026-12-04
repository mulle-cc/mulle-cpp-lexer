//
//  mulle-c-escapes.h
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
