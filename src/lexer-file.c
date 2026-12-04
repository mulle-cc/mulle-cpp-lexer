//
//  lexer-file.c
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

#include "lexer-file.h"

#include "lexer-filetoken.h"
#include "lexer-filerange.h"
#include "lexer-filecomposer.h"

#include "include-private.h"

#include <errno.h>
#include <stdio.h>

//#pragma clang diagnostic push
#pragma GCC diagnostic ignored "-Wmultichar"
#pragma clang diagnostic ignored "-Wmultichar"

// https://stackoverflow.com/questions/1301402/example-invalid-utf8-string
static char   illegal_utf8[ 6] = { 0x0, 0xf0, 0x28, 0x8c, 0xbc, 0x00 };


void   _mulle_cpp_lexer_fileheader_init( struct mulle_cpp_lexer_fileheader *header,
                               struct mulle_cpp_lexer_filecomposer *composer)
{
   assert( composer->type == 16 || composer->type == 32 || composer->type == 64);

   header->magic           = LEXER_FILEHEADER_MAGIC;
   header->version         = LEXER_FILEHEADER_VERSION;
   header->type            = composer->type;
   memcpy( header->illegal_utf8, illegal_utf8, 6);

   header->allocator       = NULL;

   header->ranges_size     = _mulle_structarray_get_used_as_length( &composer->ranges);
   header->ranges_offset   = sizeof( struct mulle_cpp_lexer_fileheader);

   // at least an mulle_cpp_lexer_eof token must be in there
   assert( header->ranges_size);

   header->tokens_size     = _mulle_structarray_get_used_as_length( &composer->tokens);
   header->tokens_offset   = header->ranges_offset + header->ranges_size;

   header->hashes_size     = _mulle_structarray_get_used_as_length( &composer->hashes);
   header->hashes_offset   = header->tokens_offset + header->tokens_size;

   header->newlines_size   = _mulle_structarray_get_used_as_length( &composer->newlines);
   header->newlines_offset = header->hashes_offset + header->hashes_size;

   header->chars_size      = composer->source.length;
   header->chars_offset    = header->newlines_offset + header->newlines_size;
}


void   _mulle_cpp_lexer_filereader_done( struct mulle_cpp_lexer_fileheader *header)
{
}


int   _mulle_cpp_lexer_fileheader_validate( struct mulle_cpp_lexer_fileheader *header,
                                  uint64_t length)
{
   if( length < sizeof( struct mulle_cpp_lexer_fileheader))
   {
      errno = ENOEXEC;
      return( -1);
   }

   if( header->allocator)
   {
      errno = ENOEXEC;
      return( -1);
   }

   if( header->magic != LEXER_FILEHEADER_MAGIC)
   {
      if( header->magic == LEXER_FILEHEADER_MAGIC_WRONGENDIAN)
      {
         errno = EFAULT;
         return( -1);
      }
      errno = ENOEXEC;
      return( -1);
   }

   if( header->version != LEXER_FILEHEADER_VERSION)
   {
      errno = EPROTO;
      return( -1);
   }

   switch( header->type)
   {
   case 16 :
   case 32 :
   case 64 :
      break;

   default :
      errno = ENOEXEC;
      return( -1);
   }

   if( memcmp( header->illegal_utf8, illegal_utf8, 6))
   {
      errno = ENOEXEC;
      return( -1);
   }

   return( 0);
}


/*
 * The 16 32 64 functions are really just "template" expanded code for the
 * different types.
 */
static inline void    _mulle_cpp_lexer_filereader16_init( struct _mulle_cpp_lexer_filereader16 *ctxt,
                                                struct mulle_data *token_data,
                                                struct mulle_data *range_data,
                                                struct mulle_data *hash_data,
                                                struct mulle_data *newline_data)
{
   ctxt->tokens            = (struct mulle_cpp_lexer_filetoken16 *) token_data->bytes;
   ctxt->tokens_sentinel   = (struct mulle_cpp_lexer_filetoken16 *) &((char *) token_data->bytes)[ token_data->length];

   ctxt->ranges            = (struct mulle_cpp_lexer_filerange16 *) range_data->bytes;
   ctxt->ranges_sentinel   = (struct mulle_cpp_lexer_filerange16 *) &((char *) range_data->bytes)[ range_data->length];

   ctxt->hashes            = (uintptr_t *) hash_data->bytes;
   ctxt->hashes_sentinel   = (uintptr_t *) &((char *) hash_data->bytes)[ hash_data->length];

   ctxt->newlines          = (uintptr_t *) newline_data->bytes;
   ctxt->newlines_sentinel = (uintptr_t *) &((char *) newline_data->bytes)[ newline_data->length];

   ctxt->t = ctxt->tokens;
   ctxt->r = ctxt->ranges;
   ctxt->h = ctxt->hashes;
   ctxt->n = ctxt->newlines;
};


//
// this runs the lever via a lexer16_file from the lexer
//
static struct mulle_cpp_lexer_token   *_next16( struct mulle_cpp_lexer_filelexer *p)
{
   struct mulle_cpp_lexer_filerange16     *token_ranges_sentinel;
   struct mulle_cpp_lexer_range           *curr;
   struct mulle_cpp_lexer_filetoken16     *t;
   struct mulle_cpp_lexer_filerange16     *r;
   struct mulle_cpp_lexer                 *l;
   struct _mulle_cpp_lexer_filereader16   *ctxt;

   l    = &p->l;
   ctxt = &p->r.ctxt._16;

   t = ctxt->t;
   if( t >= ctxt->tokens_sentinel)
   {
      _mulle_cpp_lexer_rangearray_reset( &l->token.ranges);
      l->token.code         = mulle_cpp_lexer_eof;
      l->token.extra_newlines = 0;
      return( NULL);
   }

   token_ranges_sentinel = &ctxt->r[ t->n_ranges];
   assert( token_ranges_sentinel <= ctxt->ranges_sentinel);

   _mulle_cpp_lexer_rangearray_reset( &l->token.ranges);
   r = ctxt->r;
   while( r < token_ranges_sentinel)
   {
      curr        = _mulle_cpp_lexer_rangearray_reserve( &l->token.ranges);
      curr->start = &l->file_start[ r->start];
      curr->end   = &l->file_start[ r->end];

      ++r;
   }
   ctxt->r = r;

   l->token.code = t->code;
   if( _mulle_cpp_lexer_token_has_hash( &l->token))
   {
      assert( ctxt->h < ctxt->hashes_sentinel);
      l->hash = *ctxt->h++;
   }
   if( _mulle_cpp_lexer_token_has_extra_newlines( &l->token))
   {
      assert( ctxt->n < ctxt->newlines_sentinel);
      l->token.extra_newlines = *ctxt->n++;
   }
   ++ctxt->t;

#if defined( DEBUG) || defined( MULLE_TEST)
   _mulle_cpp_lexer_trace_token( l, stderr);
#endif
   return( &l->token);
}


static inline void    _mulle_cpp_lexer_filereader32_init( struct _mulle_cpp_lexer_filereader32 *ctxt,
                                                struct mulle_data *token_data,
                                                struct mulle_data *range_data,
                                                struct mulle_data *hash_data,
                                                struct mulle_data *newline_data)
{
   ctxt->tokens            = (struct mulle_cpp_lexer_filetoken32 *) token_data->bytes;
   ctxt->tokens_sentinel   = (struct mulle_cpp_lexer_filetoken32 *) &((char *) token_data->bytes)[ token_data->length];

   ctxt->ranges            = (struct mulle_cpp_lexer_filerange32 *) range_data->bytes;
   ctxt->ranges_sentinel   = (struct mulle_cpp_lexer_filerange32 *) &((char *) range_data->bytes)[ range_data->length];

   ctxt->hashes            = (uintptr_t *) hash_data->bytes;
   ctxt->hashes_sentinel   = (uintptr_t *) &((char *) hash_data->bytes)[ hash_data->length];

   ctxt->newlines          = (uintptr_t *) newline_data->bytes;
   ctxt->newlines_sentinel = (uintptr_t *) &((char *) newline_data->bytes)[ newline_data->length];

   ctxt->t = ctxt->tokens;
   ctxt->r = ctxt->ranges;
   ctxt->h = ctxt->hashes;
   ctxt->n = ctxt->newlines;
};



static struct mulle_cpp_lexer_token   *_next32( struct mulle_cpp_lexer_filelexer *p)
{
   struct mulle_cpp_lexer_filerange32     *token_ranges_sentinel;
   struct mulle_cpp_lexer_range           *curr;
   struct mulle_cpp_lexer_filetoken32     *t;
   struct mulle_cpp_lexer_filerange32     *r;
   struct mulle_cpp_lexer                 *l;
   struct _mulle_cpp_lexer_filereader32   *ctxt;

   l    = &p->l;
   ctxt = &p->r.ctxt._32;
   t    = ctxt->t;
   if( t >= ctxt->tokens_sentinel)
   {
      _mulle_cpp_lexer_rangearray_reset( &l->token.ranges);
      l->token.code         = mulle_cpp_lexer_eof;
      l->token.extra_newlines = 0;
      return( NULL);
   }

   token_ranges_sentinel = &ctxt->r[ t->n_ranges];
   assert( token_ranges_sentinel <= ctxt->ranges_sentinel);

   _mulle_cpp_lexer_rangearray_reset( &l->token.ranges);
   r = ctxt->r;
   while( r < token_ranges_sentinel)
   {
      curr        = _mulle_cpp_lexer_rangearray_reserve( &l->token.ranges);
      curr->start = &l->file_start[ r->start];
      curr->end   = &l->file_start[ r->end];

      ++r;
   }
   ctxt->r = r;

   l->token.code = t->code;
   if( _mulle_cpp_lexer_token_has_hash( &l->token))
   {
      assert( ctxt->h < ctxt->hashes_sentinel);
      l->hash = *ctxt->h++;
   }
   if( _mulle_cpp_lexer_token_has_extra_newlines( &l->token))
   {
      assert( ctxt->n < ctxt->newlines_sentinel);
      l->token.extra_newlines = *ctxt->n++;
   }
   ++ctxt->t;

#if defined( DEBUG) || defined( MULLE_TEST)
   _mulle_cpp_lexer_trace_token( l, stderr);
#endif

   return( &l->token);
}



static inline void    _mulle_cpp_lexer_filereader64_init( struct _mulle_cpp_lexer_filereader64 *ctxt,
                                                struct mulle_data *token_data,
                                                struct mulle_data *range_data,
                                                struct mulle_data *hash_data,
                                                struct mulle_data *newline_data)
{
   ctxt->tokens            = (struct mulle_cpp_lexer_filetoken64 *) token_data->bytes;
   ctxt->tokens_sentinel   = (struct mulle_cpp_lexer_filetoken64 *) &((char *) token_data->bytes)[ token_data->length];

   ctxt->ranges            = (struct mulle_cpp_lexer_filerange64 *) range_data->bytes;
   ctxt->ranges_sentinel   = (struct mulle_cpp_lexer_filerange64 *) &((char *) range_data->bytes)[ range_data->length];

   ctxt->hashes            = (uintptr_t *) hash_data->bytes;
   ctxt->hashes_sentinel   = (uintptr_t *) &((char *) hash_data->bytes)[ hash_data->length];

   ctxt->newlines          = (uintptr_t *) newline_data->bytes;
   ctxt->newlines_sentinel = (uintptr_t *) &((char *) newline_data->bytes)[ newline_data->length];

   ctxt->t = ctxt->tokens;
   ctxt->r = ctxt->ranges;
   ctxt->h = ctxt->hashes;
   ctxt->n = ctxt->newlines;
};


static struct mulle_cpp_lexer_token *   _next64( struct mulle_cpp_lexer_filelexer *p)
{
   struct mulle_cpp_lexer_filerange64     *token_ranges_sentinel;
   struct mulle_cpp_lexer_range           *curr;
   struct mulle_cpp_lexer_filetoken64     *t;
   struct mulle_cpp_lexer_filerange64     *r;
   struct mulle_cpp_lexer                 *l;
   struct _mulle_cpp_lexer_filereader64   *ctxt;

   l    = &p->l;
   ctxt = &p->r.ctxt._64;
   t    = ctxt->t;
   if( t >= ctxt->tokens_sentinel)
   {
      _mulle_cpp_lexer_rangearray_reset( &l->token.ranges);
      l->token.code         = mulle_cpp_lexer_eof;
      l->token.extra_newlines = 0;
      return( NULL);
   }

   token_ranges_sentinel = &ctxt->r[ t->n_ranges];
   assert( token_ranges_sentinel <= ctxt->ranges_sentinel);

   _mulle_cpp_lexer_rangearray_reset( &l->token.ranges);
   r = ctxt->r;
   while( r < token_ranges_sentinel)
   {
      curr        = _mulle_cpp_lexer_rangearray_reserve( &l->token.ranges);
      curr->start = &l->file_start[ r->start];
      curr->end   = &l->file_start[ r->end];

      ++r;
   }
   ctxt->r = r;

   l->token.code = t->code;
   if( _mulle_cpp_lexer_token_has_hash( &l->token))
   {
      assert( ctxt->h < ctxt->hashes_sentinel);
      l->hash = *ctxt->h++;
   }
   if( _mulle_cpp_lexer_token_has_extra_newlines( &l->token))
   {
      assert( ctxt->n < ctxt->newlines_sentinel);
      l->token.extra_newlines = *ctxt->n++;
   }
   ++ctxt->t;

#if defined( DEBUG) || defined( MULLE_TEST)
   _mulle_cpp_lexer_trace_token( l, stderr);
#endif

   return( &l->token);
}


//
// this feeds the lexer with tokens, bypassing the usual parsing
// and then calls the callback
//
static void  _mulle_cpp_lexer_filereader_init( struct _mulle_cpp_lexer_filereader *reader,
                                     struct mulle_cpp_lexer_file *f)
{
   struct mulle_data   tokens;
   struct mulle_data   ranges;
   struct mulle_data   hashes;
   struct mulle_data   newlines;

   ranges   = _mulle_cpp_lexer_file_get_ranges_data( f);
   tokens   = _mulle_cpp_lexer_file_get_tokens_data( f);
   hashes   = _mulle_cpp_lexer_file_get_hashes_data( f);
   newlines = _mulle_cpp_lexer_file_get_newlines_data( f);

   reader->type = f->header.type;
   switch( reader->type)
   {
   case 16 :
      _mulle_cpp_lexer_filereader16_init( &reader->ctxt._16,
                                &tokens,
                                &ranges,
                                &hashes,
                                &newlines);
      break;

   case 32 :
      _mulle_cpp_lexer_filereader32_init( &reader->ctxt._32,
                                &tokens,
                                &ranges,
                                &hashes,
                                &newlines);
      break;

   case 64 :
      _mulle_cpp_lexer_filereader64_init( &reader->ctxt._64,
                                &tokens,
                                &ranges,
                                &hashes,
                                &newlines);
      break;
   }
}


void  _mulle_cpp_lexer_filelexer_init( struct mulle_cpp_lexer_filelexer *p,
                             struct mulle_cpp_lexer_file *f)
{
   mulle_cpp_lexer_init_data( &p->l, _mulle_cpp_lexer_file_get_chars_data( f), NULL);
   _mulle_cpp_lexer_filereader_init( &p->r, f);

   switch( f->header.type)
   {
   case 16 :
      p->next_token = _next16;
      break;

   case 32 :
      p->next_token = _next32;
      break;

   case 64 :
      p->next_token = _next64;
      break;
   }
}


//
// probably only useful for tests. Usually cpp will memory map the file
//
struct mulle_cpp_lexer_file   *mulle_cpp_lexer_file_open( char *filename,
                                      struct mulle_allocator *allocator)
{
   struct mulle_cpp_lexer_file   *file;
   FILE                *fp;
   long                length;
   long                ingested;
   long                remaining;
   char                *buf;

   fp = fopen( filename, "r");
   if( ! fp)
      return( NULL);

   if( fseek( fp, 0, SEEK_END))
   {
      fclose( fp);
      return( NULL);
   }

   length = ftell( fp);
   fseek( fp, 0, SEEK_SET);

   file      = mulle_allocator_malloc( allocator, length);
   buf       = (char *) file;
   remaining = length;
   for(;;)
   {
      ingested = fread( buf, 1, remaining, fp);
      if( ingested != length)
      {
         if( ferror( fp))
         {
            fclose( fp);
            mulle_allocator_free( allocator, file);
            return( NULL);
         }
         break;
      }
      remaining -= ingested;
      buf        = &buf[ ingested];
   }
   fclose( fp);

   if( _mulle_cpp_lexer_fileheader_validate( &file->header, length))
   {
      mulle_allocator_free( allocator, file);
      return( NULL);
   }

   file->header.allocator = allocator;

   return( file);
}


static inline void   *pointer_offset( void *p, intptr_t size)
{
   return( &((char *) p)[ size]);
}


#pragma mark - dump support

void   _mulle_cpp_lexer_fileheader_dump( struct mulle_cpp_lexer_fileheader *header, FILE *fp)
{
   fprintf( fp, "magic           : %c%c%c%c\n", (header->magic >> 24) & 0xFF,
                                                (header->magic >> 16) & 0xFF,
                                                (header->magic >> 8)  & 0xFF,
                                                (header->magic >> 0)  & 0xFF);
   fprintf( fp, "version         : %u.%u.%u\n", (header->version >> 20),
                                                (header->version >> 8) & 0xFFF,
                                                header->version & 0xFF);
   fprintf( fp, "type            : %d\n", header->type);

   fprintf( fp, "ranges_size     : %lld\n", (unsigned long long) header->ranges_size);
   fprintf( fp, "ranges_offset   : 0x%llx\n", (unsigned long long) header->ranges_offset);

   fprintf( fp, "tokens_size     : %lld\n", (unsigned long long) header->tokens_size);
   fprintf( fp, "tokens_offset   : 0x%llx\n", (unsigned long long) header->tokens_offset);

   fprintf( fp, "hashes_size     : %lld\n", (unsigned long long) header->hashes_size);
   fprintf( fp, "hashes_offset   : 0x%llx\n", (unsigned long long) header->hashes_offset);

   fprintf( fp, "newlines_size   : %lld\n", (unsigned long long) header->hashes_size);
   fprintf( fp, "newlines_offset : 0x%llx\n", (unsigned long long) header->hashes_offset);

   fprintf( fp, "chars_size      : %lld\n", (unsigned long long) header->hashes_size);
   fprintf( fp, "chars_offset    : 0x%llx\n", (unsigned long long) header->hashes_offset);
}



void   _mulle_cpp_lexer_file_dump( struct mulle_cpp_lexer_file *f, FILE *fp)
{
   long long                  i;
   void                       *tokens_start;
   void                       *tokens_end;
   void                       *ranges_start;
   //void                       *ranges_end;
   void                       *hashes_start;
   //void                       *hashes_end;
   void                       *newlines_start;
   int                        code;
   long long                  n_ranges;
   struct mulle_cpp_lexer_filerange16   *range16;
   struct mulle_cpp_lexer_filerange32   *range32;
   struct mulle_cpp_lexer_filerange64   *range64;
   struct mulle_cpp_lexer_filetoken16   *token16;
   struct mulle_cpp_lexer_filetoken32   *token32;
   struct mulle_cpp_lexer_filetoken64   *token64;
   char                       *s;

   _mulle_cpp_lexer_fileheader_dump( &f->header, fp);

   fprintf( fp, "tokens        :\n");

   tokens_start = _mulle_cpp_lexer_file_get_tokens_start( f);
   tokens_end   = _mulle_cpp_lexer_file_get_tokens_end( f);
   ranges_start = _mulle_cpp_lexer_file_get_ranges_start( f);
   //ranges_end   = _mulle_cpp_lexer_file_get_ranges_end( f);
   hashes_start = _mulle_cpp_lexer_file_get_hashes_start( f);
   //hashes_end   = _mulle_cpp_lexer_file_get_hashes_end( f);
   newlines_start = _mulle_cpp_lexer_file_get_newlines_start( f);

   i = 0;
   while( (char *) tokens_start < (char *) tokens_end)
   {
      fprintf( fp, "% 13lld : ", i++);
      switch( f->header.type)
      {
      case 16 :  token16      = tokens_start;
                 tokens_start = pointer_offset( tokens_start, sizeof( struct mulle_cpp_lexer_filetoken16));

                 code       = token16->code;
                 n_ranges     = token16->n_ranges;
                 break;

      case 32 :  token32      = tokens_start;
                 tokens_start = pointer_offset( tokens_start, sizeof( struct mulle_cpp_lexer_filetoken32));
                 code       = token32->code;
                 n_ranges     = token32->n_ranges;
                 break;

      case 64 :  token64      = tokens_start;
                 tokens_start = pointer_offset( tokens_start, sizeof( struct mulle_cpp_lexer_filetoken64));
                 code       = token64->code;
                 n_ranges     = token64->n_ranges;
                 break;

      default :  fprintf( stderr, "INVALID TYPE\n"); return;
      }



      s = mulle_cpp_lexer_state_c_string_description( (int) code);
      if( ! s)
         s = mulle_cpp_lexer_error_c_string_description( (int) code);
      if( s)
         fprintf( fp, " code=%s", s);

      if( mulle_cpp_lexer_code_has_hash( code))
      {
         fprintf( fp, " hash=0x%llx", (unsigned long long) *(uintptr_t *) hashes_start);
         hashes_start = pointer_offset( hashes_start, sizeof( uintptr_t));
      }

      if( n_ranges)
      {
         fprintf( fp, " ranges=[");
         do
         {
            switch( f->header.type)
            {
            case 16 : range16      = ranges_start;
                      ranges_start = pointer_offset( ranges_start, sizeof( struct mulle_cpp_lexer_filerange16));
                      fprintf( fp, "%x-%x", range16->start, range16->end);
                      break;

            case 32 : range32      = ranges_start;
                      ranges_start = pointer_offset( ranges_start, sizeof( struct mulle_cpp_lexer_filerange32));
                      fprintf( fp, "%lx-%lx", (unsigned long) range32->start, (unsigned long) range32->end);
                      break;

            case 64 : range64      = ranges_start;
                      ranges_start = pointer_offset( ranges_start, sizeof( struct mulle_cpp_lexer_filerange64));
                      fprintf( fp, "%llx-%llx", (unsigned long long) range64->start, (unsigned long long) range64->end);
                      break;
            }

            if( --n_ranges)
               fprintf( fp, ", ");

         }
         while( n_ranges);
         fprintf( fp, "]");
      }

      if( mulle_cpp_lexer_code_has_extra_newlines( code))
      {
         fprintf( fp, " extra_newlines=%llx",
                           (unsigned long long) *(uintptr_t *) newlines_start);
         newlines_start = pointer_offset( newlines_start, sizeof( uintptr_t));
      }

      fprintf( fp, "\n");
   }
}
