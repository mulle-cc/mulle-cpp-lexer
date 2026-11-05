#include "lexer-token.h"

#include <string.h>
#include <stdio.h>


size_t   mulle_cpp_lexer_token_c_string_description( struct mulle_cpp_lexer_token *t,
                                           char *buf,
                                           size_t length)
{
   size_t                              used;
   size_t                              n;
   struct mulle_cpp_lexer_rangearrayenumerator   rover;
   struct mulle_cpp_lexer_range                  range;
   // line
   char                                *sep;

   used = mulle_cpp_lexer_code_c_string_description( t->code, &buf[ 0], length);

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
      used += snprintf( &buf[ used], length - used, " %s%.*s%s",
               sep,
               (int) (range.end - range.start), range.start,
               sep);
   }
   mulle_cpp_lexer_rangearrayenumerator_done( &rover);

   if( _mulle_cpp_lexer_token_has_extra_newlines( t))
      used += snprintf( &buf[ used], length - used, " nl( %ld)",
                        _mulle_cpp_lexer_token_get_extra_newlines( t));

   return( used);
}
