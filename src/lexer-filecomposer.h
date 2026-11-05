#ifndef mulle_cpp_lexer_filecomposer_h__
#define mulle_cpp_lexer_filecomposer_h__

#include "include.h"

#include <stdint.h>

#include "lexer-filetoken.h"
#include "lexer-filerange.h"

struct mulle_cpp_lexer;
struct mulle_cpp_lexer_file;
struct mulle_cpp_lexer_fileheader;

/*
 * This is the struct used to create a lexer file.
 *
 * 1. init the file_composer
 * 2. lex tokens into the file_composer
 * 3. write file_composer to file
 *
 */
struct mulle_cpp_lexer_filecomposer
{
   struct mulle_structarray    ranges;
   struct mulle_structarray    tokens;
   struct mulle_structarray    hashes;
   struct mulle_structarray    newlines;
   struct mulle_utf8data      source;
   int                         type;
};


static inline struct mulle_cpp_lexer_filecomposer *
   mulle_cpp_lexer_filecomposer_alloc( struct mulle_allocator *allocator)
{
   return( mulle_allocator_malloc( allocator, sizeof( struct mulle_cpp_lexer_filecomposer)));
}


static inline void
   _mulle_cpp_lexer_filecomposer_init16( struct mulle_cpp_lexer_filecomposer *file,
                               struct mulle_utf8data source,
                               struct mulle_allocator *allocator)
{
   size_t   large;
   size_t   small;

   large = source.length / 8;
   if( large < 256)
      large = 256;
   small = source.length / 32;
   if( small < 128)
      small = 128;

   _mulle_structarray_init( &file->ranges,
                            sizeof( struct mulle_cpp_lexer_filerange16),
                            alignof( struct mulle_cpp_lexer_filerange16),
                            small,
                            allocator);
   _mulle_structarray_init( &file->tokens,
                            sizeof( struct mulle_cpp_lexer_filetoken16),
                            alignof( struct mulle_cpp_lexer_filetoken16),
                            small,
                            allocator);
   _mulle_structarray_init( &file->hashes,
                            sizeof( uintptr_t),
                            alignof( uintptr_t),
                            small,
                            allocator);
   _mulle_structarray_init( &file->newlines,
                            sizeof( uintptr_t),
                            alignof( uintptr_t),
                            small,
                            allocator);
   file->type   = 16;
   file->source = source;
}


static inline void
   _mulle_cpp_lexer_filecomposer_init32( struct mulle_cpp_lexer_filecomposer *file,
                               struct mulle_utf8data source,
                               struct mulle_allocator *allocator)
{
   size_t   large;
   size_t   small;

   large = source.length / 32;
   small = source.length / 128;

   _mulle_structarray_init( &file->ranges,
                            sizeof( struct mulle_cpp_lexer_filerange32),
                            alignof( struct mulle_cpp_lexer_filerange32),
                            large,
                            allocator);
   _mulle_structarray_init( &file->tokens,
                            sizeof( struct mulle_cpp_lexer_filetoken32),
                            alignof( struct mulle_cpp_lexer_filetoken32),
                            large,
                            allocator);
   _mulle_structarray_init( &file->hashes,
                            sizeof( uintptr_t),
                            alignof( uintptr_t),
                            small,
                            allocator);
   _mulle_structarray_init( &file->newlines,
                            sizeof( uintptr_t),
                            alignof( uintptr_t),
                            small,
                            allocator);
   file->type   = 32;
   file->source = source;
}


static inline void
   _mulle_cpp_lexer_filecomposer_init64( struct mulle_cpp_lexer_filecomposer *file,
                               struct mulle_utf8data source,
                               struct mulle_allocator *allocator)
{
   size_t   large;
   size_t   small;

   large = source.length / 128;
   small = source.length / 512;

   _mulle_structarray_init( &file->ranges,
                            sizeof( struct mulle_cpp_lexer_filerange64),
                            alignof( struct mulle_cpp_lexer_filerange64),
                            (size_t) large,
                            allocator);
   _mulle_structarray_init( &file->tokens,
                            sizeof( struct mulle_cpp_lexer_filetoken64),
                            alignof( struct mulle_cpp_lexer_filetoken64),
                            (size_t) large,
                            allocator);
   _mulle_structarray_init( &file->hashes,
                            sizeof( uintptr_t),
                            alignof( uintptr_t),
                            (size_t) small,
                            allocator);
   _mulle_structarray_init( &file->newlines,
                            sizeof( uintptr_t),
                            alignof( uintptr_t),
                            (size_t) small,
                            allocator);
   file->type   = 64;
   file->source = source;
}


void  _mulle_cpp_lexer_filecomposer_init( struct mulle_cpp_lexer_filecomposer *file,
                                struct mulle_utf8data source,
                                int type,
                                struct mulle_allocator *allocator);


static inline struct mulle_allocator *
   _mulle_cpp_lexer_filecomposer_get_allocator( struct mulle_cpp_lexer_filecomposer *f)
{
   return( _mulle_structarray_get_allocator( &f->tokens));
}


static inline void   *_mulle_cpp_lexer_filecomposer_allocate_token( struct mulle_cpp_lexer_filecomposer *f)
{
   return( _mulle_structarray_reserve( &f->tokens));
}


static inline void   *_mulle_cpp_lexer_filecomposer_allocate_range( struct mulle_cpp_lexer_filecomposer *f)
{
   return( _mulle_structarray_reserve( &f->ranges));
}


static inline void   *_mulle_cpp_lexer_filecomposer_allocate_hash( struct mulle_cpp_lexer_filecomposer *f)
{
   return( _mulle_structarray_reserve( &f->hashes));
}


static inline void   *_mulle_cpp_lexer_filecomposer_allocate_newlines( struct mulle_cpp_lexer_filecomposer *f)
{
   return( _mulle_structarray_reserve( &f->newlines));
}


static inline void   _mulle_cpp_lexer_filecomposer_size_to_fit( struct mulle_cpp_lexer_filecomposer *f)
{
   _mulle_structarray_size_to_fit( &f->ranges);
   _mulle_structarray_size_to_fit( &f->tokens);
   _mulle_structarray_size_to_fit( &f->hashes);
   _mulle_structarray_size_to_fit( &f->newlines);
}


static inline void   mulle_cpp_lexer_filecomposer_done( struct mulle_cpp_lexer_filecomposer *f)
{
   if( f)
   {
      _mulle_structarray_done( &f->newlines);
      _mulle_structarray_done( &f->hashes);
      _mulle_structarray_done( &f->ranges);
      _mulle_structarray_done( &f->tokens);
   }
}


static inline void   mulle_cpp_lexer_filecomposer_destroy( struct mulle_cpp_lexer_filecomposer *f)
{
   struct mulle_allocator *allocator;

   if( ! f)
      return;

   allocator = _mulle_cpp_lexer_filecomposer_get_allocator( f);
   mulle_cpp_lexer_filecomposer_done( f);
   mulle_allocator_free( allocator, f);
}


// build up the internal array of tokens and ranges
int   mulle_cpp_lexer_filecomposer_loop( struct mulle_cpp_lexer_filecomposer *composer, struct mulle_cpp_lexer *l);

// header must be filled out correctly already
int   mulle_cpp_lexer_filecomposer_write( struct mulle_cpp_lexer_filecomposer *composer,
                                char *filename);


#endif

