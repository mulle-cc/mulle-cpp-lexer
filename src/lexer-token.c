//
//  lexer-token.c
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

#include "lexer-token.h"

#include <string.h>

#include <mulle-buffer/mulle-buffer.h>
#include <mulle-sprintf/mulle-sprintf.h>


size_t   mulle_cpp_lexer_token_c_string_description( struct mulle_cpp_lexer_token *t,
                                           struct mulle_buffer *buf)
{
   size_t                              used;
   struct mulle_cpp_lexer_rangearrayenumerator   rover;
   struct mulle_cpp_lexer_range                  range;
   // line
   char                                *sep;

   used = mulle_cpp_lexer_code_c_string_description( t->code, buf);

   switch( t->code)
   {
   default         :
      if( mulle_cpp_lexer_code_is_utf8( t->code))
         return( used);

      sep = "\"";
      break;

   case mulle_cpp_lexer_eof        :
      return( used);

   case mulle_cpp_lexer_characters :
   case mulle_cpp_lexer_string     :
   case mulle_cpp_lexer_error_truncated_string     :
   case mulle_cpp_lexer_error_truncated_characters :
      sep = "";
      break;
   }

   rover = mulle_cpp_lexer_rangearray_enumerate( &t->ranges);
   while( _mulle_cpp_lexer_rangearrayenumerator_next( &rover, &range))
   {
      used += mulle_buffer_sprintf( buf, " %s%.*s%s",
               sep,
               (int) (range.end - range.start), range.start,
               sep);
   }
   mulle_cpp_lexer_rangearrayenumerator_done( &rover);

   if( _mulle_cpp_lexer_token_has_extra_newlines( t))
      used += mulle_buffer_sprintf( buf, " nl( %tu)",
                        _mulle_cpp_lexer_token_get_extra_newlines( t));

   return( used);
}
