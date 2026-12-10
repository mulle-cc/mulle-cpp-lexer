#ifndef mulle_cpp_lexer_library_h__
#define mulle_cpp_lexer_library_h__

#include "include.h"

#include <stdint.h>

/*
 *  (c) 2020 nat <|ORGANIZATION|>
 *
 *  version:  major, minor, patch
 */
#define MULLE__CPP__LEXER_VERSION  ((0 << 20) | (7 << 8) | 56)


static inline unsigned int   mulle_cpp_lexer_get_version_major( void)
{
   return( MULLE__CPP__LEXER_VERSION >> 20);
}


static inline unsigned int   mulle_cpp_lexer_get_version_minor( void)
{
   return( (MULLE__CPP__LEXER_VERSION >> 8) & 0xFFF);
}


static inline unsigned int   mulle_cpp_lexer_get_version_patch( void)
{
   return( MULLE__CPP__LEXER_VERSION & 0xFF);
}


extern uint32_t   mulle_cpp_lexer_get_version( void);


/*
   Add your library headers here for exposure to library
   consumers.
*/
#include "lexer.h"
#include "lexer-file.h"
#include "lexer-filecomposer.h"
#include "lexer-filerange.h"
#include "lexer-filetoken.h"
#include "lexer-range.h"
#include "lexer-token.h"
#include "lexer-types.h"

#include "mulle-bitoperations.h"
#include "mulle-c-escapes.h"

#endif
