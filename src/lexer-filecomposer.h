#ifndef lexer_filecomposer_h__
#define lexer_filecomposer_h__

#include "include.h"

#include <stdint.h>

#include "lexer-filetoken.h"
#include "lexer-filerange.h"

struct lexer;
struct lexer_file;
struct lexer_fileheader;

/*
 * This is the struct used to create a lexer file.
 * Idea: lexer file could contain also pre-computed hashes!
 */
struct lexer_filecomposer
{
   struct mulle_structarray    ranges;
   struct mulle_structarray    tokens;
   struct mulle_structarray    hashes;
   struct mulle_structarray    newlines;
   uint64_t                    source_length;
   int                         type;
};


static inline struct lexer_filecomposer *
   lexer_filecomposer_create( struct mulle_allocator *allocator)
{
   return( mulle_allocator_malloc( allocator, sizeof( struct lexer_filecomposer)));
}

static inline void
   _lexer_filecomposer_init16( struct lexer_filecomposer *file,
                               uint64_t source_length,
                               struct mulle_allocator *allocator)
{
   _mulle_structarray_init( &file->ranges,
                            sizeof( struct lexer_filerange16),
                            alignof( struct lexer_filerange16),
                            (size_t) (source_length / 8),
                            allocator);
   _mulle_structarray_init( &file->tokens,
                            sizeof( struct lexer_filetoken16),
                            alignof( struct lexer_filetoken16),
                            (size_t) (source_length / 8),
                            allocator);
   _mulle_structarray_init( &file->hashes,
                            sizeof( uintptr_t),
                            alignof( uintptr_t),
                            (size_t) (source_length / 4096),
                            allocator);
   _mulle_structarray_init( &file->newlines,
                            sizeof( uintptr_t),
                            alignof( uintptr_t),
                            (size_t) (source_length / 4096),
                            allocator);
   file->type          = 16;
   file->source_length = source_length;
}

static inline void
   _lexer_filecomposer_init32( struct lexer_filecomposer *file,
                               uint64_t source_length,
                               struct mulle_allocator *allocator)
{
   _mulle_structarray_init( &file->ranges,
                            sizeof( struct lexer_filerange32),
                            alignof( struct lexer_filerange32),
                            (size_t) (source_length / 8),
                            allocator);
   _mulle_structarray_init( &file->tokens,
                            sizeof( struct lexer_filetoken32),
                            alignof( struct lexer_filetoken32),
                            (size_t) (source_length / 8),
                            allocator);
   _mulle_structarray_init( &file->hashes,
                            sizeof( uintptr_t),
                            alignof( uintptr_t),
                            (size_t) (source_length / 4096),
                            allocator);
   _mulle_structarray_init( &file->newlines,
                            sizeof( uintptr_t),
                            alignof( uintptr_t),
                            (size_t) (source_length / 4096),
                            allocator);
   file->type          = 32;
   file->source_length = source_length;
}


static inline void
   _lexer_filecomposer_init64( struct lexer_filecomposer *file,
                               uint64_t source_length,
                               struct mulle_allocator *allocator)
{
   _mulle_structarray_init( &file->ranges,
                            sizeof( struct lexer_filerange64),
                            alignof( struct lexer_filerange64),
                            (size_t) (source_length / 8),
                            allocator);
   _mulle_structarray_init( &file->tokens,
                            sizeof( struct lexer_filetoken64),
                            alignof( struct lexer_filetoken64),
                            (size_t) (source_length / 8),
                            allocator);
   _mulle_structarray_init( &file->hashes,
                            sizeof( uintptr_t),
                            alignof( uintptr_t),
                            (size_t) (source_length / 4096),
                            allocator);
   _mulle_structarray_init( &file->newlines,
                            sizeof( uintptr_t),
                            alignof( uintptr_t),
                            (size_t) (source_length / 4096),
                            allocator);
   file->type          = 64;
   file->source_length = source_length;
}

void  _lexer_filecomposer_init( struct lexer_filecomposer *file,
                                uint64_t source_length,
                                int type,
                                struct mulle_allocator *allocator);

static inline struct mulle_allocator *
   _lexer_filecomposer_get_allocator( struct lexer_filecomposer *f)
{
   return( _mulle_structarray_get_allocator( &f->tokens));
}


static inline void   *_lexer_filecomposer_allocate_token( struct lexer_filecomposer *f)
{
   return( _mulle_structarray_reserve( &f->tokens));
}


static inline void   *_lexer_filecomposer_allocate_range( struct lexer_filecomposer *f)
{
   return( _mulle_structarray_reserve( &f->ranges));
}

static inline void   *_lexer_filecomposer_allocate_hash( struct lexer_filecomposer *f)
{
   return( _mulle_structarray_reserve( &f->hashes));
}

static inline void   *_lexer_filecomposer_allocate_newlines( struct lexer_filecomposer *f)
{
   return( _mulle_structarray_reserve( &f->newlines));
}


static inline void   _lexer_filecomposer_size_to_fit( struct lexer_filecomposer *f)
{
   _mulle_structarray_size_to_fit( &f->ranges);
   _mulle_structarray_size_to_fit( &f->tokens);
   _mulle_structarray_size_to_fit( &f->hashes);
   _mulle_structarray_size_to_fit( &f->newlines);
}


static inline void   lexer_filecomposer_done( struct lexer_filecomposer *f)
{
   if( f)
   {
      _mulle_structarray_done( &f->newlines);
      _mulle_structarray_done( &f->hashes);
      _mulle_structarray_done( &f->ranges);
      _mulle_structarray_done( &f->tokens);
   }
}


static inline void   lexer_filecomposer_destroy( struct lexer_filecomposer *f)
{
   struct mulle_allocator *allocator;

   if( ! f)
      return;

   allocator = _lexer_filecomposer_get_allocator( f);
   lexer_filecomposer_done( f);
   mulle_allocator_free( allocator, f);
}


// build up the internal array of tokens and ranges
int   lexer_filecomposer_loop( struct lexer_filecomposer *composer, struct lexer *l);

// header must be filled out correctly already
int   lexer_filecomposer_write( struct lexer_filecomposer *composer,
                                char *filename);


#endif

