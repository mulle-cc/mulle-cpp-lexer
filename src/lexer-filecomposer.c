//
//  lexer-filecomposer.c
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

#include "lexer-filecomposer.h"

#include "lexer-filetoken.h"
#include "lexer-filerange.h"
#include "lexer-file.h"
#include "lexer.h"

#include "include-private.h"

#include <errno.h>
#include <string.h>

/*
 *
 */
void  _mulle_cpp_lexer_filecomposer_init( struct mulle_cpp_lexer_filecomposer *file,
                                struct mulle_utf8data source,
                                int type,  // mos
                                struct mulle_allocator *allocator)
{
   if( ! type)
   {
      type = 32;
      if( source.length < 0x10000)
         type = 16;
      else
         if( source.length >= 0x100000000L)
            type = 64;
   }

   switch( type)
   {
   case 16 : _mulle_cpp_lexer_filecomposer_init16( file, source, allocator); break;
   case 32 : _mulle_cpp_lexer_filecomposer_init32( file, source, allocator); break;
   case 64 : _mulle_cpp_lexer_filecomposer_init64( file, source, allocator); break;
   default : abort();
   }
}

//
// this produces a lexer16_file from the lexer
//
static void   _loop16( struct mulle_cpp_lexer_filecomposer *composer, struct mulle_cpp_lexer *l)
{
   enum mulle_cpp_lexer_state                    next_state;
   struct mulle_cpp_lexer_range                  r;
   struct mulle_cpp_lexer_filetoken16            *token16;
   struct mulle_cpp_lexer_filerange16            *range16;
   struct mulle_cpp_lexer_rangearrayenumerator   rover;
   ptrdiff_t                           start;
   ptrdiff_t                           end;
   uintptr_t                           *hash_p;
   uintptr_t                           *newlines_p;

   next_state = mulle_cpp_lexer_unknown;

   for(;;)
   {
      l->token.code = next_state;
      if( next_state == mulle_cpp_lexer_eof)
         return;

      _mulle_cpp_lexer_token_start( &l->token, l->s_curr);
      assert( l->token.code >= mulle_cpp_lexer_unknown && l->token.code < n_mulle_cpp_lexer_states);
      next_state     = (*l->functions[ l->token.code])( l);
      if( ! _mulle_cpp_lexer_token_end( &l->token, l->s_curr))
         continue;

      token16           = _mulle_cpp_lexer_filecomposer_allocate_token( composer);
      memset( token16, 0, sizeof( *token16));
      token16->code   = l->token.code;
      token16->n_ranges = 0;

      rover = mulle_cpp_lexer_rangearray_enumerate( &l->token.ranges);
      while( _mulle_cpp_lexer_rangearrayenumerator_next( &rover, &r))
      {
         range16 = _mulle_cpp_lexer_filecomposer_allocate_range( composer);

         start = r.start - l->file_start;
         end   = r.end   - l->file_start;
         assert( start <= 0x10000);
         assert( end <= 0x10000);

         range16->start = (uint16_t) start;
         range16->end   = (uint16_t) end;

         token16->n_ranges++;
      }
      mulle_cpp_lexer_rangearrayenumerator_done( &rover);

      if( _mulle_cpp_lexer_has_hash( l))
      {
         hash_p  = _mulle_cpp_lexer_filecomposer_allocate_hash( composer);
         *hash_p = _mulle_cpp_lexer_get_hash( l);
      }

      if( _mulle_cpp_lexer_has_extra_newlines( l))
      {
         newlines_p  = _mulle_cpp_lexer_filecomposer_allocate_newlines( composer);
         *newlines_p = _mulle_cpp_lexer_get_extra_newlines( l);
      }
   }
}


//
// this produces a lexer32_file from the lexer
//
static void   _loop32( struct mulle_cpp_lexer_filecomposer *composer, struct mulle_cpp_lexer *l)
{
   enum mulle_cpp_lexer_state                    next_state;
   struct mulle_cpp_lexer_range                  r;
   struct mulle_cpp_lexer_filetoken32            *token32;
   struct mulle_cpp_lexer_filerange32            *range32;
   struct mulle_cpp_lexer_rangearrayenumerator   rover;
   ptrdiff_t                           start;
   ptrdiff_t                           end;
   uintptr_t                           *hash_p;
   uintptr_t                           *newlines_p;

   next_state = mulle_cpp_lexer_unknown;
   for(;;)
   {
      l->token.code = next_state;
      if( next_state == mulle_cpp_lexer_eof)
         return;

      _mulle_cpp_lexer_token_start( &l->token, l->s_curr);
      assert( l->token.code >= mulle_cpp_lexer_unknown && l->token.code < n_mulle_cpp_lexer_states);
      next_state     = (*l->functions[ l->token.code])( l);
      if( ! _mulle_cpp_lexer_token_end( &l->token, l->s_curr))
         continue;

      token32           = _mulle_cpp_lexer_filecomposer_allocate_token( composer);
      memset( token32, 0, sizeof( *token32));
      token32->code   = l->token.code;
      token32->n_ranges = 0;

      rover = mulle_cpp_lexer_rangearray_enumerate( &l->token.ranges);
      while( _mulle_cpp_lexer_rangearrayenumerator_next( &rover, &r))
      {
         range32 = _mulle_cpp_lexer_filecomposer_allocate_range( composer);

         start = r.start - l->file_start;
         end   = r.end   - l->file_start;

         assert( start <= 0x100000000L);
         assert( end <= 0x100000000L);

         range32->start = (uint32_t) start;
         range32->end   = (uint32_t) end;

         token32->n_ranges++;
      }
      mulle_cpp_lexer_rangearrayenumerator_done( &rover);

      if( _mulle_cpp_lexer_has_hash( l))
      {
         hash_p  = _mulle_cpp_lexer_filecomposer_allocate_hash( composer);
         *hash_p = _mulle_cpp_lexer_get_hash( l);
      }

      if( _mulle_cpp_lexer_has_extra_newlines( l))
      {
         newlines_p  = _mulle_cpp_lexer_filecomposer_allocate_newlines( composer);
         *newlines_p = _mulle_cpp_lexer_get_extra_newlines( l);
      }
   }
}


//
// this produces a lexer64_file from the lexer
//
static void   _loop64( struct mulle_cpp_lexer_filecomposer *composer, struct mulle_cpp_lexer *l)
{
   enum mulle_cpp_lexer_state                    next_state;
   struct mulle_cpp_lexer_range                  r;
   struct mulle_cpp_lexer_filetoken64            *token64;
   struct mulle_cpp_lexer_filerange64            *range64;
   struct mulle_cpp_lexer_rangearrayenumerator   rover;
   ptrdiff_t                           start;
   ptrdiff_t                           end;
   uintptr_t                           *hash_p;
   uintptr_t                           *newlines_p;

   next_state = mulle_cpp_lexer_unknown;
   for(;;)
   {
      l->token.code = next_state;
      if( next_state == mulle_cpp_lexer_eof)
         return;

      _mulle_cpp_lexer_token_start( &l->token, l->s_curr);
      assert( l->token.code >= mulle_cpp_lexer_unknown && l->token.code < n_mulle_cpp_lexer_states);
      next_state     = (*l->functions[ l->token.code])( l);
      if( ! _mulle_cpp_lexer_token_end( &l->token, l->s_curr))
         continue;

      token64           = _mulle_cpp_lexer_filecomposer_allocate_token( composer);
      memset( token64, 0, sizeof( *token64));
      token64->code   = l->token.code;
      token64->n_ranges = 0;

      rover = mulle_cpp_lexer_rangearray_enumerate( &l->token.ranges);
      while( _mulle_cpp_lexer_rangearrayenumerator_next( &rover, &r))
      {
         range64 = _mulle_cpp_lexer_filecomposer_allocate_range( composer);

         start = r.start - l->file_start;
         end   = r.end   - l->file_start;

         assert( start <= end);

         range64->start = (uint64_t) start;
         range64->end   = (uint64_t) end;

         token64->n_ranges++;
      }
      mulle_cpp_lexer_rangearrayenumerator_done( &rover);


      if( _mulle_cpp_lexer_has_hash( l))
      {
         hash_p  = _mulle_cpp_lexer_filecomposer_allocate_hash( composer);
         *hash_p = _mulle_cpp_lexer_get_hash( l);
      }

      if( _mulle_cpp_lexer_has_extra_newlines( l))
      {
         newlines_p  = _mulle_cpp_lexer_filecomposer_allocate_newlines( composer);
         *newlines_p = _mulle_cpp_lexer_get_extra_newlines( l);
      }
   }
}


int   mulle_cpp_lexer_filecomposer_loop( struct mulle_cpp_lexer_filecomposer *composer, struct mulle_cpp_lexer *l)
{
   int         rval;
   ptrdiff_t   source_size;

   if( ! composer || ! l)
   {
      errno = EINVAL;
      return( -1);
   }

   // run until we hit mulle_cpp_lexer_eof or fatal
   rval = setjmp( l->env);
   if( rval)
      return( rval - 2);

   source_size = l->file_end - l->file_start;
   if( source_size < 0x10000)
      _loop16( composer, l);
   else
      if( source_size >= 0x100000000L)
         _loop64( composer, l);
      else
         _loop32( composer, l);

   return( 0);
}


int   mulle_cpp_lexer_filecomposer_write( struct mulle_cpp_lexer_filecomposer *composer,
                                char *filename)
{
   FILE                      *fp;
   size_t                    total;
   size_t                    written;
   size_t                    length;
   struct mulle_cpp_lexer_fileheader   header;

   if( ! composer || ! filename || ! filename[ 0])
   {
      errno = EINVAL;
      return( -1);
   }

   fp = fopen( filename, "w");
   if( ! fp)
      return( -1);

   _mulle_cpp_lexer_fileheader_init( &header, composer);

   length   = sizeof( struct mulle_cpp_lexer_fileheader);
   total    = length;
   written  = fwrite( &header, 1, length, fp);

   mulle_cpp_lexer_fileheader_done( &header);

   length   = _mulle_structarray_get_used_as_length( &composer->ranges);
   total   += length;
   written += fwrite( _mulle_structarray_get( &composer->ranges, 0), 1, length, fp);

   length   = _mulle_structarray_get_used_as_length( &composer->tokens);
   total   += length;
   written += fwrite( _mulle_structarray_get( &composer->tokens, 0), 1, length, fp);

   length   = _mulle_structarray_get_used_as_length( &composer->hashes);
   total   += length;
   written += fwrite( _mulle_structarray_get( &composer->hashes, 0), 1, length, fp);

   length   = _mulle_structarray_get_used_as_length( &composer->newlines);
   total   += length;
   written += fwrite( _mulle_structarray_get( &composer->newlines, 0), 1, length, fp);

   total   += composer->source.length;
   written += fwrite( composer->source.characters, 1, composer->source.length, fp);

   if( fclose( fp))
      return( -1);

   return( written == total ? 0 : -1);
}
