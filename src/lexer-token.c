#include "lexer-token.h"

#include <string.h>
#include <stdio.h>


size_t   lexer_token_c_string_description( struct lexer_token *t,
                                           char *buf,
                                           size_t length)
{
   size_t                              used;
   size_t                              n;
   struct lexer_rangearrayenumerator   rover;
   struct lexer_range                  range;
   // line
   char                                *sep;

   used = lexer_code_c_string_description( t->code, &buf[ 0], length);

   switch( t->code)
   {
   default         :
      if( lexer_code_is_utf8( t->code))
         return( used);

      sep = "\"";
      break;

   case lexer_eof        :
      return( used);

   case lexer_characters :
   case lexer_string     :
   case lexer_error_truncated_string     :
   case lexer_error_truncated_characters :
      sep = "";
      break;
   }

   rover = lexer_rangearray_enumerate( &t->ranges);
   while( _lexer_rangearrayenumerator_next( &rover, &range))
   {
      used += snprintf( &buf[ used], length - used, " %s%.*s%s",
               sep,
               (int) (range.end - range.start), range.start,
               sep);
   }
   lexer_rangearrayenumerator_done( &rover);

   if( _lexer_token_has_extra_newlines( t))
      used += snprintf( &buf[ used], length - used, " nl( %ld)",
                        _lexer_token_get_extra_newlines( t));

   return( used);
}
