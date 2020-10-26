#ifndef lexer_file_h__
#define lexer_file_h__

#include "include.h"

#include "lexer-filetoken.h"
#include "lexer-filerange.h"
#include "lexer.h"

#include <stdint.h>
#include <stdio.h>

struct lexer;
struct lexer_filecomposer;

//
// The lexer_filecomposer is used to accumulate tokens for persistence.
//
// There is a 16 bit, a 32 bit and a 64 bit lexer_filecomposer.
// When accumulation is done, a lexer_file can be written. It consists
// of a lexer_fileheader and trailing data. It is usually memorymapped on
// read, so there is no reader code.
//
//
// The idea is, that we have an inexhaustible array of lexer_range
//
// A token can be composed of multiple ranges. The lexer will allocate ranges
// in an inexhaustible array with increasing indexes. So if a token needs 5
// lexer_ranges , and 8 have already been allocated, we can store the
// mulle_range [ 8, 5] in the token.
//
#define LEXER_FILEHEADER_MAGIC_WRONGENDIAN   'PPCM'
#define LEXER_FILEHEADER_MAGIC               'MCPP'
#define LEXER_FILEHEADER_VERSION             ((0 << 20) | (0 << 8) | 3)


// for a .h file to be recognized as a preprocessor .h file the fields
// magic,version,type,illegal_utf8 must be correct. illegal_utf8 protects
// against cases where magic,version,type contains "printable" characters.
//
// We mash everything together into one file, because then we don't need
// to worry about finding the corresponding header file, which may have
// gone misssing + we are incurring a few system calls less.
//
struct lexer_fileheader
{
   uint32_t    magic;             // also endianness 'MCPP' or 'PPCM'
   uint32_t    version;
   uint16_t    type;              // 16=lexer_token16, 32=lexer_token32, 64=...
   uint8_t     illegal_utf8[ 6];  // 0x007FFFFFFF00

   void        *allocator;        // persisted as NULL (space for convenience)

   // the information here is somewhat redundant, but its easier to code

   uint64_t    ranges_size;       // memory to allocate
   uint64_t    ranges_offset;     // seek value from start of file

   uint64_t    tokens_size;       // memory to allocate
   uint64_t    tokens_offset;     // seek value from start of file

   uint64_t    hashes_size;       // memory to allocate
   uint64_t    hashes_offset;     // seek value from start of file

   uint64_t    newlines_size;     // memory to allocate
   uint64_t    newlines_offset;   // seek value from start of file

   // keep original header as a coherent blob at the end of the  file
   uint64_t    chars_size;        // memory to allocate
   uint64_t    chars_offset;      // seek value from start of file
};

void   _lexer_fileheader_init( struct lexer_fileheader *header,
                               struct lexer_filecomposer *composer);

static inline void   lexer_fileheader_done( struct lexer_fileheader *header)
{
}


int   _lexer_fileheader_validate( struct lexer_fileheader *header,
                                  uint64_t length);

//
// A lexer file is written with <stdio.h> and read memory mapped (via NSData)
//
struct lexer_file
{
   struct lexer_fileheader   header;
   char                      data[ 1];  // and more
};



//
// Feed tokens into a lexer, that has been setup with the correct
// sourcefile as input data already. Will call lexer_loop16_read
// or similar
//
struct lexer_file   *lexer_file_open( char *filename,
                                      struct mulle_allocator *allocator);


static inline void   lexer_file_close( struct lexer_file *f)
{
   mulle_allocator_free( f->header.allocator, f);
}

void   _lexer_fileheader_dump( struct lexer_fileheader *header, FILE *fp);
void   _lexer_file_dump( struct lexer_file *f, FILE *fp);



static inline void   *_lexer_file_get_tokens_start( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.tokens_offset]);
}


static inline void   *_lexer_file_get_tokens_end( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.tokens_offset + f->header.tokens_size]);

}

static inline struct mulle_data
   _lexer_file_get_tokens_data( struct lexer_file *f)
{
   void      *start;
   size_t    len;

   start = &((char *) f)[ f->header.tokens_offset];
   len   = f->header.tokens_size;
   return( mulle_data_make( start, len));
}


static inline void   *_lexer_file_get_ranges_start( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.ranges_offset]);
}


static inline void   *_lexer_file_get_ranges_end( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.ranges_offset + f->header.ranges_size]);
}

static inline struct mulle_data
   _lexer_file_get_ranges_data( struct lexer_file *f)
{
   void      *start;
   size_t    len;

   start = &((char *) f)[ f->header.ranges_offset];
   len   = f->header.ranges_size;
   return( mulle_data_make( start, len));
}


static inline void   *_lexer_file_get_hashes_start( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.hashes_offset]);
}


static inline void   *_lexer_file_get_hashes_end( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.hashes_offset + f->header.hashes_size]);
}


static inline struct mulle_data
   _lexer_file_get_hashes_data( struct lexer_file *f)
{
   void      *start;
   size_t    len;

   start = &((char *) f)[ f->header.hashes_offset];
   len   = f->header.hashes_size;
   return( mulle_data_make( start, len));
}


static inline void   *_lexer_file_get_newlines_start( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.newlines_offset]);
}


static inline void   *_lexer_file_get_newlines_end( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.newlines_offset + f->header.newlines_size]);
}

static inline struct mulle_data
   _lexer_file_get_newlines_data( struct lexer_file *f)
{
   void      *start;
   size_t    len;

   start = &((char *) f)[ f->header.newlines_offset];
   len   = f->header.newlines_size;
   return( mulle_data_make( start, len));
}


static inline void   *_lexer_file_get_chars_start( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.chars_offset]);
}


static inline void   *_lexer_file_get_chars_end( struct lexer_file *f)
{
   return( &((char *) f)[ f->header.chars_offset + f->header.chars_size]);
}


static inline struct mulle_utf8_data
   _lexer_file_get_chars_data( struct lexer_file *f)
{
   void      *start;
   size_t    len;

   start = &((char *) f)[ f->header.chars_offset];
   len   = f->header.chars_size;
   return( mulle_utf8_data_make( start, len));
}


/*
 * lexer file parsing without a loop
 */


/*
 * filereader is more or less an internal struct, that's just exposed
 * because it's a member in the lexer_filelexer struct
 */
struct _lexer_filereader16
{
   struct lexer_filetoken16   *tokens;
   struct lexer_filetoken16   *tokens_sentinel;
   struct lexer_filetoken16   *t;
   struct lexer_filerange16   *ranges;
   struct lexer_filerange16   *ranges_sentinel;
   struct lexer_filerange16   *r;
   uintptr_t                  *hashes;
   uintptr_t                  *hashes_sentinel;
   uintptr_t                  *h;
   uintptr_t                  *newlines;
   uintptr_t                  *newlines_sentinel;
   uintptr_t                  *n;
};


struct _lexer_filereader32
{
   struct lexer_filetoken32   *tokens;
   struct lexer_filetoken32   *tokens_sentinel;
   struct lexer_filetoken32   *t;
   struct lexer_filerange32   *ranges;
   struct lexer_filerange32   *ranges_sentinel;
   struct lexer_filerange32   *r;
   uintptr_t                  *hashes;
   uintptr_t                  *hashes_sentinel;
   uintptr_t                  *h;
   uintptr_t                  *newlines;
   uintptr_t                  *newlines_sentinel;
   uintptr_t                  *n;
};


struct _lexer_filereader64
{
   struct lexer_filetoken64   *tokens;
   struct lexer_filetoken64   *tokens_sentinel;
   struct lexer_filetoken64   *t;
   struct lexer_filerange64   *ranges;
   struct lexer_filerange64   *ranges_sentinel;
   struct lexer_filerange64   *r;
   uintptr_t                  *hashes;
   uintptr_t                  *hashes_sentinel;
   uintptr_t                  *h;
   uintptr_t                  *newlines;
   uintptr_t                  *newlines_sentinel;
   uintptr_t                  *n;
};



struct _lexer_filereader
{
   union
   {
      struct _lexer_filereader16   _16;
      struct _lexer_filereader32   _32;
      struct _lexer_filereader64   _64;
   } ctxt;
   int   type;
};


struct lexer_filelexer
{
   struct lexer               l;  // lexer must be first (!)
   struct lexer_token         *(*next_token)( struct lexer_filelexer *l);
   struct _lexer_filereader   r;
};


void  _lexer_filelexer_init( struct lexer_filelexer *p,
                             struct lexer_file *f);


static inline void   lexer_filelexer_done( struct lexer_filelexer *p)
{
   lexer_done( &p->l);
}



// so undecided what I prefer :)
static inline struct lexer_token   *_lexer_filelexer_next_token( struct lexer_filelexer *p)
{
   return( (*p->next_token)( p));
}


static inline struct lexer_token   *lexer_filelexer_next_token( struct lexer_filelexer *p)
{
   if( p)
      return( _lexer_filelexer_next_token( p));
   return( NULL);
}


static void   _lexer_filelexer_loop( struct lexer_filelexer *p)
{
   while( _lexer_filelexer_next_token( p))
      _lexer_perform_callback( &p->l);
}


static inline struct lexer   *_lexer_filelexer_get_lexer( struct lexer_filelexer *p)
{
   return( &p->l);
}



#endif
