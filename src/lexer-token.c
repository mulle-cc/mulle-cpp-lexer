#include "lexer-token.h"

#include <string.h>
#include <stdio.h>


size_t   lexer_token_c_string_description( struct lexer_token *t, char *buf, size_t length)
{
   size_t                              used;
   size_t                              n;
   struct lexer_rangearrayenumerator   rover;
   struct lexer_range                  *range;
   // line
   char                                *sep;

   used  = snprintf( buf, length, "#%ld ", t->line);
   used += lexer_opcode_c_string_description( t->opcode, &buf[ used], length - used);

   switch( t->opcode)
   {
   default         :
      sep = "\"";
      break;

   case eof        :
      return( used);

   case characters :
   case string     :
      sep = "";
      break;
   }

   rover = lexer_rangearray_enumerate( &t->ranges);
   while( _lexer_rangearrayenumerator_next( &rover, &range))
   {
      used += snprintf( &buf[ used], length - used, " %s%.*s%s",
               sep,
               (int) (range->end - range->start), range->start,
               sep);
   }
   lexer_rangearrayenumerator_done( &rover);

   return( used);
}
