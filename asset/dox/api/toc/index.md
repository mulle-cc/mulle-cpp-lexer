# mulle-cpp-lexer Library Documentation for AI
<!-- Keywords: preprocessor, lexer, tokenizer, tokens, C, C++, persistence -->

## 1. Introduction & Purpose

`mulle-cpp-lexer` converts C/C++ source text into C-preprocessor tokens. It
does not evaluate macros or check keywords; it only recognizes token classes
and their byte ranges. Its operation is modeled after GCC's preprocessor
tokenization.

It solves the problem of repeatedly tokenizing source files by providing:

- A streaming lexer over an in-memory string (`struct mulle_cpp_lexer`).
- A callback-driven loop or a pull-based `_next` API.
- A persistent, memory-mappable token file format (`.tok`) so a file can be
  tokenized once and replayed later.
- Token metadata for C preprocessing: newlines, line continuations (`\`),
  preprocessor `#` at line start, comments, and identifier hashes.
- Rich 32-bit token codes that encode operator precedence, associativity,
  and operator type.

The lexer is the tokenizing front-end of the `mulle-c` toolchain and is
intended to feed a C preprocessor. It depends on `mulle-core` for containers,
allocators, and UTF-8 data types.

## 2. Key Concepts & Design Philosophy

### Tokens are states or packed codes

`mulle_cpp_lexer_code_t` is a `uint32_t`. Values `0..0xF` are lexer states
(`enum mulle_cpp_lexer_state`), `0x10..0x1F` are lexer errors
(`enum mulle_cpp_lexer_error`). All larger values are packed token codes:

```
bits  0..7    value       (character / operator value)
bits  8..14   kind        (normal, operator, multichar, user, ...)
bits 15..31   extra       (operator precedence, associativity, type)
```

Use `mulle_cpp_lexer_code_get_value`, `mulle_cpp_lexer_code_get_kind`, and
`mulle_cpp_lexer_code_get_extra` to decode. Operator codes additionally have
`mulle_cpp_lexer_code_get_operator_precedence`,
`mulle_cpp_lexer_code_get_operator_type`, and
`mulle_cpp_lexer_code_get_operator_associativity`.

### Tokens are ranges, not copies

A token carries a `struct mulle_cpp_lexer_rangearray`. The ranges point into
the original source buffer; the lexer does not copy token text. When a token
spans line continuations (`\` followed by newline), it has multiple ranges.
The source buffer must outlive the token and any ranges derived from it.

### The token object is reused

`_mulle_cpp_lexer_next` returns a pointer to the lexer's single embedded
`struct mulle_cpp_lexer_token`. Each call overwrites that token. Copy the
token with `_mulle_cpp_lexer_token_copy` if it must be retained.

### Callback mode versus pull mode

- Pull mode: call `_mulle_cpp_lexer_next` until `_mulle_cpp_lexer_is_eof`.
- Callback mode: register a `mulle_cpp_lexer_callback` with
  `_mulle_cpp_lexer_set_callback` and call `mulle_cpp_lexer_loop`. The loop
  invokes the callback for every token, including the final `eof` token.

### Continuations and hidden newlines

A backslash-newline continuation is removed from the logical token stream,
but the physical line count is preserved. Tokens store an `extra_newlines`
count only for `mulle_cpp_lexer_ignored` and `mulle_cpp_lexer_multiline_comment`;
for other multi-line tokens the number of hidden newlines is
`range count - 1`. Use `_mulle_cpp_lexer_get_start_line` for the token's
starting line.

### Preprocessor mode

A `#` that is the first non-whitespace character on a line is reported as
`mulle_cpp_lexer_cpp`. The caller may then call
`_mulle_cpp_lexer_set_ignore_until_cpp` so subsequent text is emitted as a
single `mulle_cpp_lexer_ignored` token until the next `#` at line start.

### Persistence and file formats

Tokens can be composed into a file with `mulle_cpp_lexer_filecomposer` and
replayed with `mulle_cpp_lexer_file`. The format stores ranges, tokens,
hashes, newlines, and the original source characters in one blob. Ranges and
tokens are stored as 16-, 32-, or 64-bit offsets depending on source size.

## 3. Core API & Data Structures

The umbrella header `<mulle-cpp-lexer/mulle-cpp-lexer.h>` defines the version
macro and its accessors, then includes every header documented below:

```c
#define MULLE__CPP__LEXER_VERSION  ((0 << 20) | (7 << 8) | 56)

static inline unsigned int   mulle_cpp_lexer_get_version_major( void)
static inline unsigned int   mulle_cpp_lexer_get_version_minor( void)
static inline unsigned int   mulle_cpp_lexer_get_version_patch( void)

extern uint32_t   mulle_cpp_lexer_get_version( void);
```

`MULLE__CPP__LEXER_VERSION` packs major, minor and patch as
`(major << 20) | (minor << 8) | patch`; the current value is 0.7.56. The
`_major`/`_minor`/`_patch` variants decode individual components, and
`mulle_cpp_lexer_get_version` returns the packed value.

### 3.1. `lexer.h`

#### `mulle_cpp_lexer_sel_t` and callback type

`mulle_cpp_lexer_sel_t` is a macro-selected type: `void *` on Apple platforms,
otherwise `uint32_t`.

```c
typedef void   mulle_cpp_lexer_callback( void *, mulle_cpp_lexer_sel_t, struct mulle_cpp_lexer *);
```

#### `struct mulle_cpp_lexer`

The lexer state. Public fields that may be useful for advanced use are the
embedded token, line counter, source bounds, callback, and flags. Treat
internal cursor fields as read-only.

```c
struct mulle_cpp_lexer
{
   struct mulle_cpp_lexer_token     token;
   uintptr_t              hash;  // valid if token.code is indentifier

   uintptr_t              line;

   // the buffer we are fast parsing
   uintptr_t              *f_curr;
   uintptr_t              *f_sentinel;

   // the buffer we are slow parsing
   char           *s_curr;

   // the complete buffer from start to end
   char           *file_start;
   char           *file_end;

   // callback for tokens
   mulle_cpp_lexer_callback         *output;
   void                   *output_self;
   mulle_cpp_lexer_sel_t            output_sel;

   // more internal lexer  state
   enum mulle_cpp_lexer_state       (*functions[ n_mulle_cpp_lexer_states])( struct mulle_cpp_lexer *);
   enum mulle_cpp_lexer_state       next_state;

   // get out of the lexer so
   jmp_buf                env;
   uint32_t               longjmp_on_eof;
   void                   *userinfo;

   char                   debug;
   char                   keeps_string_backslash;
   char                   parses_lozenge_string;
};
```

**Lifecycle**

```c
void   mulle_cpp_lexer_init( struct mulle_cpp_lexer *l, char *s, size_t length,
                   struct mulle_allocator *allocator);

static inline void   mulle_cpp_lexer_init_data( struct mulle_cpp_lexer *l,
                                      struct mulle_utf8data data,
                                      struct mulle_allocator *allocator)

void   mulle_cpp_lexer_done( struct mulle_cpp_lexer *l);
```

- `mulle_cpp_lexer_init`: initialize over `s` with `length`; if `length == -1`
  the length is computed with `mulle_utf8_strlen`. `allocator` may be `NULL`
  for the default allocator. The source is not copied. Call `mulle_cpp_lexer_done`
  to release the token's range storage.
- `mulle_cpp_lexer_init_data`: convenience wrapper for `mulle_utf8data`.
- `mulle_cpp_lexer_done`: destroys the internal range array. The source is not
  freed.

**Pull iteration**

```c
struct mulle_cpp_lexer_token   *_mulle_cpp_lexer_next( struct mulle_cpp_lexer *l);

static inline struct mulle_cpp_lexer_token   *_mulle_cpp_lexer_next_token( struct mulle_cpp_lexer *l)
static inline struct mulle_cpp_lexer_token   *mulle_cpp_lexer_next_token( struct mulle_cpp_lexer *l)
```

- `_mulle_cpp_lexer_next`: produce the next token and return the reused token
  pointer. Never returns `NULL`.
- `_mulle_cpp_lexer_next_token`: synonym for `_mulle_cpp_lexer_next`.
- `mulle_cpp_lexer_next_token`: returns `NULL` if `l` is `NULL`, otherwise
  calls `_mulle_cpp_lexer_next`.

**Callback iteration**

```c
int    mulle_cpp_lexer_loop( struct mulle_cpp_lexer *l);

static inline void   _mulle_cpp_lexer_set_callback( struct mulle_cpp_lexer *l,
                                          mulle_cpp_lexer_callback *callback,
                                          void *self,
                                          mulle_cpp_lexer_sel_t sel)

static inline void   _mulle_cpp_lexer_perform_callback( struct mulle_cpp_lexer *l)
```

- `_mulle_cpp_lexer_set_callback`: install the callback, its `self` pointer,
  and the Apple/selector value.
- `_mulle_cpp_lexer_perform_callback`: invoke the installed callback with the
  current token. Asserts the code is not `mulle_cpp_lexer_unknown`.
- `mulle_cpp_lexer_loop`: run until EOF, calling the callback for every token
  including the final `eof` token. Returns `0` normally, or a negative value
  if the callback calls `mulle_cpp_lexer_fatal`. Returns `0` if `l` is `NULL`.

**Token inspection (lexer level)**

```c
static inline mulle_cpp_lexer_code_t   _mulle_cpp_lexer_get_code( struct mulle_cpp_lexer *l)
static inline struct mulle_cpp_lexer_token   *_mulle_cpp_lexer_get_token( struct mulle_cpp_lexer *l)
static inline struct mulle_cpp_lexer_rangearray  *_mulle_cpp_lexer_get_ranges( struct mulle_cpp_lexer *l)

static inline int   _mulle_cpp_lexer_is_logical_line_end( struct mulle_cpp_lexer *l)
static inline int   _mulle_cpp_lexer_is_eof( struct mulle_cpp_lexer *l)
static inline int   _mulle_cpp_lexer_is_space( struct mulle_cpp_lexer *l)
static inline int   _mulle_cpp_lexer_is_space_or_comment( struct mulle_cpp_lexer *l)
static inline int   _mulle_cpp_lexer_is_string( struct mulle_cpp_lexer *l)
static inline int   _mulle_cpp_lexer_is_lozenge_string( struct mulle_cpp_lexer *l)
static inline int   _mulle_cpp_lexer_is_identifier( struct mulle_cpp_lexer *l)

static inline int   _mulle_cpp_lexer_has_hash( struct mulle_cpp_lexer *l)
static inline int   _mulle_cpp_lexer_has_extra_newlines( struct mulle_cpp_lexer *l)
static inline int   _mulle_cpp_lexer_get_extra_newlines( struct mulle_cpp_lexer *l)
static inline uintptr_t    _mulle_cpp_lexer_get_hash( struct mulle_cpp_lexer *l)

static inline int   _mulle_cpp_lexer_is_single_byte_no_continuations( struct mulle_cpp_lexer *l)
static inline int   _mulle_cpp_lexer_has_continuations( struct mulle_cpp_lexer *l)

static inline uintptr_t
   _mulle_cpp_lexer_get_token_bytelength( struct mulle_cpp_lexer *l)

static inline size_t
   _mulle_cpp_lexer_get_token_bytes( struct mulle_cpp_lexer *l, char *dst, size_t max)

static inline int   _mulle_cpp_lexer_get_token_byte( struct mulle_cpp_lexer *l, unsigned int i)
```

- `_mulle_cpp_lexer_get_token` returns a borrowed pointer to the embedded token.
- `_mulle_cpp_lexer_get_ranges` returns a borrowed pointer to the token's range array.
- `_mulle_cpp_lexer_get_hash` is valid only when `_mulle_cpp_lexer_has_hash`
  is true (identifiers).
- `_mulle_cpp_lexer_get_token_bytes` copies the token text without adding a
  NUL terminator; ensure `dst` has room for `max` bytes.
- `_mulle_cpp_lexer_get_token_byte` returns the `i`-th byte across all ranges.

**Line and state accessors**

```c
static inline uintptr_t   _mulle_cpp_lexer_get_start_line( struct mulle_cpp_lexer *l)
static inline uintptr_t   _mulle_cpp_lexer_get_current_line( struct mulle_cpp_lexer *l)
static inline void   _mulle_cpp_lexer_set_current_line( struct mulle_cpp_lexer *l, uintptr_t line)
```

- `_mulle_cpp_lexer_get_start_line`: `line - token.extra_newlines`.
- `_mulle_cpp_lexer_get_current_line`: current physical line (1-based after
  non-empty init).
- `_mulle_cpp_lexer_set_current_line`: override the current line counter.

**Preprocessor ignore control**

```c
static inline void   _mulle_cpp_lexer_set_ignore_until_cpp( struct mulle_cpp_lexer *l)
static inline void   _mulle_cpp_lexer_unset_ignore_until_cpp( struct mulle_cpp_lexer *l)
```

- `_mulle_cpp_lexer_set_ignore_until_cpp`: set the next state to
  `mulle_cpp_lexer_ignored`; text is consumed until the next `#` at line start.
- `_mulle_cpp_lexer_unset_ignore_until_cpp`: reset the next state to
  `mulle_cpp_lexer_unknown`.

**Options and debug**

```c
static inline int   _mulle_cpp_lexer_is_debug( struct mulle_cpp_lexer *l)
static inline void   _mulle_cpp_lexer_set_debug( struct mulle_cpp_lexer *l, int flag)
static inline void   _mulle_cpp_lexer_set_parses_lozenge_string( struct mulle_cpp_lexer *l, int flag)
static inline int   _mulle_cpp_lexer_parses_lozenge_string( struct mulle_cpp_lexer *l)
static inline void   _mulle_cpp_lexer_set_keeps_string_backslash( struct mulle_cpp_lexer *l, int flag)
static inline int   _mulle_cpp_lexer_keeps_string_backslash( struct mulle_cpp_lexer *l)
```

- `debug`: token traces to `stderr` when built with `DEBUG` or `MULLE_TEST`.
- `parses_lozenge_string`: recognize `<foo/bar.h>` as
  `mulle_cpp_lexer_lozenge_string` (default off).
- `keeps_string_backslash`: used for `#include` handling so string escapes can
  be preserved (default off).

**EOF and userinfo**

```c
static inline void   _mulle_cpp_lexer_set_longjmp_on_eof( struct mulle_cpp_lexer *l, int flag)
static inline int    _mulle_cpp_lexer_does_longjmp_on_eof( struct mulle_cpp_lexer *l)
static inline void   *_mulle_cpp_lexer_get_userinfo( struct mulle_cpp_lexer *l)
static inline void   _mulle_cpp_lexer_set_userinfo( struct mulle_cpp_lexer *l, void *userinfo)

void   _mulle_cpp_lexer_trace_token( struct mulle_cpp_lexer *l, FILE *fp);
```

- `_mulle_cpp_lexer_set_longjmp_on_eof`: make EOF `longjmp` out of the loop.
  `mulle_cpp_lexer_loop` sets this internally.
- `_mulle_cpp_lexer_get_userinfo` returns the address of the `userinfo` field
  (`void **`), not the stored pointer. Access `l->userinfo` directly if you
  need the value.
- `_mulle_cpp_lexer_trace_token`: print the current token to `fp` when debug
  is enabled.

**Persistence wrappers**

```c
int   mulle_cpp_lexer_read( struct mulle_cpp_lexer *l, char *filename);
int   mulle_cpp_lexer_write( struct mulle_cpp_lexer *l, char *filename);
```

- `mulle_cpp_lexer_write`: lex the initialized source into `filename`. Builds
  a composer, runs it, writes the file, destroys the composer. Returns `0` on
  success, nonzero on failure.
- `mulle_cpp_lexer_read`: declared in the header, but its implementation is
  commented out in this version. Do not rely on it; use
  `mulle_cpp_lexer_file_open` plus `_mulle_cpp_lexer_filelexer_init`.

**Fatal escape**

```c
MULLE_C_NO_RETURN
static inline void   mulle_cpp_lexer_fatal( struct mulle_cpp_lexer *l)
```

Longjmps to the loop environment. `mulle_cpp_lexer_loop` returns a negative
value in that case.

### 3.2. `lexer-token.h`

#### `struct mulle_cpp_lexer_multiline`

```c
struct mulle_cpp_lexer_multiline
{
   struct mulle_cpp_lexer_range        range;
};
```

#### `struct mulle_cpp_lexer_token`

```c
struct mulle_cpp_lexer_token
{
   mulle_cpp_lexer_code_t              code;
   struct mulle_cpp_lexer_rangearray   ranges;
   uintptr_t                 extra_newlines;
};
```

- `code`: state, error, or packed token code.
- `ranges`: one or more source ranges that make up the token text.
- `extra_newlines`: only meaningful for `mulle_cpp_lexer_ignored` and
  `mulle_cpp_lexer_multiline_comment`.

**Lifecycle**

```c
static inline void   _mulle_cpp_lexer_token_init( struct mulle_cpp_lexer_token *t,
                                        struct mulle_allocator *allocator)
static inline void   _mulle_cpp_lexer_token_done( struct mulle_cpp_lexer_token *t)
```

- `_mulle_cpp_lexer_token_init`: initialize an empty token with capacity 256
  and code `mulle_cpp_lexer_unknown`.
- `_mulle_cpp_lexer_token_done`: release the range array.

**Code and state accessors**

```c
static inline enum mulle_cpp_lexer_state   _mulle_cpp_lexer_token_get_state( struct mulle_cpp_lexer_token *t)
static inline mulle_cpp_lexer_code_t   _mulle_cpp_lexer_token_get_code( struct mulle_cpp_lexer_token *t)
static inline mulle_cpp_lexer_code_t   mulle_cpp_lexer_token_get_code( struct mulle_cpp_lexer_token *t)
```

- `_mulle_cpp_lexer_token_get_state`: assert `code < 32`, then cast to state.
- `mulle_cpp_lexer_token_get_code`: NULL-safe; returns `mulle_cpp_lexer_eof`
  for `NULL`.

**Newline accessors**

```c
static inline int   mulle_cpp_lexer_code_has_hash( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_has_extra_newlines( mulle_cpp_lexer_code_t  code)
static inline int   _mulle_cpp_lexer_token_has_extra_newlines( struct mulle_cpp_lexer_token *t)
static inline uintptr_t   _mulle_cpp_lexer_token_get_extra_newlines( struct mulle_cpp_lexer_token *t)
static inline uintptr_t   _mulle_cpp_lexer_token_get_newlines( struct mulle_cpp_lexer_token *t)
```

- `_mulle_cpp_lexer_token_has_extra_newlines`: true for `ignored` and
  multiline comments.
- `_mulle_cpp_lexer_token_get_newlines`: returns `extra_newlines` for those
  token kinds, otherwise `range count - 1`.

**Predicates**

```c
static inline int   _mulle_cpp_lexer_token_is_space_or_comment( struct mulle_cpp_lexer_token *t)
static inline int   _mulle_cpp_lexer_token_is_space( struct mulle_cpp_lexer_token *t)
static inline int   mulle_cpp_lexer_token_is_space( struct mulle_cpp_lexer_token *t)
static inline int   _mulle_cpp_lexer_token_is_identifier( struct mulle_cpp_lexer_token *t)
static inline int   mulle_cpp_lexer_token_is_identifier( struct mulle_cpp_lexer_token *t)
static inline int   _mulle_cpp_lexer_token_has_hash( struct mulle_cpp_lexer_token *t)
static inline  int  _mulle_cpp_lexer_token_is_eof( struct mulle_cpp_lexer_token *t)
static inline  int  mulle_cpp_lexer_token_is_eof( struct mulle_cpp_lexer_token *t)
```

The non-underscore variants accept `NULL` (`is_eof(NULL)` returns `1`).

**Range manipulation**

```c
static inline struct mulle_cpp_lexer_rangearray   *
   _mulle_cpp_lexer_token_get_rangearray( struct mulle_cpp_lexer_token *t)

static inline void   _mulle_cpp_lexer_token_add( struct mulle_cpp_lexer_token *t,
                                       struct mulle_cpp_lexer_range range)
static inline void   _mulle_cpp_lexer_token_reset( struct mulle_cpp_lexer_token *t)
static inline size_t   _mulle_cpp_lexer_token_get_rangearray_count( struct mulle_cpp_lexer_token *t)
static inline int
   _mulle_cpp_lexer_token_rangearray_memeq( struct mulle_cpp_lexer_token *t,
                                  void *other,
                                  size_t other_len)

static inline struct mulle_cpp_lexer_range *
   _mulle_cpp_lexer_token_start( struct mulle_cpp_lexer_token *t, char *s)
static inline struct mulle_cpp_lexer_range *
   _mulle_cpp_lexer_token_split( struct mulle_cpp_lexer_token *t, char *s1, char *s2)
static inline struct mulle_cpp_lexer_range *
   _mulle_cpp_lexer_token_end_unchecked( struct mulle_cpp_lexer_token *t, char *s)
static inline struct mulle_cpp_lexer_range *
   _mulle_cpp_lexer_token_end( struct mulle_cpp_lexer_token *t, char *s)
```

These are primarily lexer internals; user code normally consumes ranges
rather than building them.

**Length, bytes, and copying**

```c
static inline size_t   _mulle_cpp_lexer_token_get_length( struct mulle_cpp_lexer_token *t)
static inline size_t   _mulle_cpp_lexer_token_get_bytes( struct mulle_cpp_lexer_token *t,
                                               char *dst,
                                               size_t max)
static inline int  _mulle_cpp_lexer_token_get_byte( struct mulle_cpp_lexer_token *t, unsigned int i)
static inline int  _mulle_cpp_lexer_token_is_single_byte_no_continuations( struct mulle_cpp_lexer_token *t)

static inline void  _mulle_cpp_lexer_token_copy( struct mulle_cpp_lexer_token *dst,
                                       struct mulle_cpp_lexer_token *src,
                                       struct mulle_allocator *allocator)

size_t   mulle_cpp_lexer_token_c_string_description( struct mulle_cpp_lexer_token *t,
                                           char *buf,
                                           size_t length);
```

- `_mulle_cpp_lexer_token_get_bytes`: concatenates all ranges into `dst`, no
  NUL terminator.
- `_mulle_cpp_lexer_token_copy`: deep-copies ranges using `allocator`.
- `mulle_cpp_lexer_token_c_string_description`: human-readable description
  including the token class and quoted text; writes at most `length` bytes.
  Returns the number of bytes that would be used (like `snprintf`).

### 3.3. `lexer-types.h`

#### `enum mulle_cpp_lexer_state`

```c
enum mulle_cpp_lexer_state
{
   mulle_cpp_lexer_unknown = 0,

   // comment
   mulle_cpp_lexer_eol_comment,       // does not contain terminating mulle_cpp_lexer_newline
   mulle_cpp_lexer_multiline_comment, //

   // space
   mulle_cpp_lexer_whitespace,
   mulle_cpp_lexer_newline,
   mulle_cpp_lexer_eof,

   // "typed" tokens (order is important for queries)
   mulle_cpp_lexer_identifier,
   mulle_cpp_lexer_number,
   mulle_cpp_lexer_integer,
   mulle_cpp_lexer_characters,
   mulle_cpp_lexer_string,
   mulle_cpp_lexer_lozenge_string,

   // '#'
   mulle_cpp_lexer_cpp,
   mulle_cpp_lexer_ignored
};
#define n_mulle_cpp_lexer_states  (mulle_cpp_lexer_ignored - mulle_cpp_lexer_unknown + 1)
```

Associated helpers:

```c
static inline int   mulle_cpp_lexer_state_has_hash( enum mulle_cpp_lexer_state state)
static inline int   mulle_cpp_lexer_state_is_numeric_constant( enum mulle_cpp_lexer_state state)
static inline int   mulle_cpp_lexer_state_is_error( enum mulle_cpp_lexer_state state)
```

`mulle_cpp_lexer_eol_comment` does not include the terminating newline;
`mulle_cpp_lexer_newline` is a separate token. `mulle_cpp_lexer_eof` behaves
like a zero-sized whitespace token and reports `extra_newlines == 1`.

Number scanning follows the C preprocessor `pp-number` rule and accepts C23
digit separators: a single quote (`'`) that is followed by a digit or letter is
part of the number, so `0xFFFF'FFFF` is one `mulle_cpp_lexer_number` token. A
quote that is not followed by a digit or letter still ends the number.

#### `enum mulle_cpp_lexer_error`

```c
enum mulle_cpp_lexer_error
{
   mulle_cpp_lexer_error_truncated_characters = 0x10,
   mulle_cpp_lexer_error_truncated_string,
   mulle_cpp_lexer_error_truncated_multiline_comment,
   mulle_cpp_lexer_error_misplaced_continuation,
   mulle_cpp_lexer_error_zero_character
};
#define n_mulle_cpp_lexer_errors  (mulle_cpp_lexer_error_truncated_multiline_comment - mulle_cpp_lexer_error_zero_character + 1)
```

Error codes occupy `0x10..0x1F`, separate from state codes.

#### `mulle_cpp_lexer_code_t`

```c
typedef uint32_t    mulle_cpp_lexer_code_t;
```

#### Kind, associativity, and operator type enums

```c
enum mulle_cpp_lexer_kind
{
   mulle_cpp_lexer_kind_state           = 0x00,
   mulle_cpp_lexer_kind_normal          = 0x01,
   mulle_cpp_lexer_kind_unprintable     = 0x02,
   mulle_cpp_lexer_kind_nonascii        = 0x04,
   mulle_cpp_lexer_kind_user            = 0x08,
   mulle_cpp_lexer_kind_operator        = 0x10,
   mulle_cpp_lexer_kind_multichar       = 0x20,
   mulle_cpp_lexer_kind_multichar_start = 0x40
};

enum mulle_cpp_lexer_operator_associativity
{
   mulle_cpp_lexer_operator_associativity_left,
   mulle_cpp_lexer_operator_associativity_right
};

enum mulle_cpp_lexer_operator_type
{
   mulle_cpp_lexer_operator_unary                = 0x1,
   mulle_cpp_lexer_operator_binary               = 0x2,
   mulle_cpp_lexer_operator_ternary_left         = 0x4,
   mulle_cpp_lexer_operator_ternary_right        = 0x8,
   mulle_cpp_lexer_operator_integer              = 0x10,
   mulle_cpp_lexer_operator_assignment           = 0x20,
   mulle_cpp_lexer_operator_comparison           = 0x40,
   mulle_cpp_lexer_operator_modifier             = 0x80
};
```

#### Code construction macros

```c
#define LEXER_OPCODE( kind, value)  \
   _LEXER_OPCODE_CONSTRUCT( 0, kind, value)

#define LEXER_USER_OPCODE( extra, value) \
   _LEXER_OPCODE_CONSTRUCT( extra, mulle_cpp_lexer_kind_user, value)

#define LEXER_STDC_OPERATOR_OPCODE( precedence, associativity, op, value) \
   _LEXER_OPERATOR_OPCODE( 16 - precedence, associativity, op, 0, value)

#define LEXER_STDC_EXTENDED_OPERATOR_OPCODE( precedence, associativity, op, kind, value) \
   _LEXER_OPERATOR_OPCODE( 16 - precedence, associativity, op, kind, value)

#define LEXER_STDC_MULTICHAR_OPERATOR_OPCODE( precedence, associativity, op, value) \
   _LEXER_OPERATOR_OPCODE( 16 - precedence, associativity, op, mulle_cpp_lexer_kind_multichar, value)

#define LEXER_STDC_MULTICHAR_START_OPERATOR_OPCODE( precedence, associativity, op, value) \
   _LEXER_OPERATOR_OPCODE( 16 - precedence, associativity, op, mulle_cpp_lexer_kind_multichar_start, value)
```

These expand through `_LEXER_OPCODE_CONSTRUCT` and `_LEXER_OPERATOR_OPCODE`,
which pack `kind`, `extra`, and an 8-bit `value` into a
`mulle_cpp_lexer_code_t`.

`mulle_cpp_lexer_code_make_operator` builds an operator code at runtime:

```c
static mulle_cpp_lexer_code_t   mulle_cpp_lexer_code_make_operator( int precedence,
                                                enum mulle_cpp_lexer_operator_associativity lr,
                                                enum mulle_cpp_lexer_operator_type type,
                                                int value)
```

Precedence must be `1..15`; value must be `0..0xFF`. `LEXER_STDC_*` macros take
the C standard's 1-based precedence and invert it internally.

#### Code field accessors

```c
static inline int
   mulle_cpp_lexer_code_get_value( mulle_cpp_lexer_code_t code)
static inline enum mulle_cpp_lexer_kind
   mulle_cpp_lexer_code_get_kind( mulle_cpp_lexer_code_t code)
static inline int
   mulle_cpp_lexer_code_get_extra( mulle_cpp_lexer_code_t code)
static inline enum mulle_cpp_lexer_operator_associativity
   mulle_cpp_lexer_code_get_operator_associativity( mulle_cpp_lexer_code_t code)
static inline int   mulle_cpp_lexer_code_get_operator_precedence( mulle_cpp_lexer_code_t code)
static inline int   mulle_cpp_lexer_code_get_operator_type( mulle_cpp_lexer_code_t code)
static inline unsigned int   mulle_cpp_lexer_code_get_user_extra( mulle_cpp_lexer_code_t code)
static inline unsigned int   mulle_cpp_lexer_code_get_user_value( mulle_cpp_lexer_code_t code)
```

#### Code predicates

```c
static inline int   mulle_cpp_lexer_code_is_state( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_error( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_state_or_error( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_newline( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_identifier( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_string( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_number( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_numeric_constant( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_lozenge_string( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_eof( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_ignored_or_multiline_comment( mulle_cpp_lexer_code_t code)
static inline int   mulle_cpp_lexer_code_is_comment( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_space( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_space_or_comment( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_operator( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_user( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_normal( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_unprintable( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_printable( mulle_cpp_lexer_code_t code)
static inline int   mulle_cpp_lexer_code_is_nonascii( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_utf8( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_multichar_start( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_multichar( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_assignment( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_modifier( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_comparison( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_unary_operator( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_binary_operator( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_ternary_left_operator( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_ternary_right_operator( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_ternary_operator( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_binary_or_ternary_left_operator( mulle_cpp_lexer_code_t  code)
static inline int   mulle_cpp_lexer_code_is_integer_operator( mulle_cpp_lexer_code_t  code)
```

Note: `mulle_cpp_lexer_code_is_number` is implemented as
`code == mulle_cpp_lexer_number && code == mulle_cpp_lexer_integer`, which is
always false. Compare against `mulle_cpp_lexer_number` /
`mulle_cpp_lexer_integer` directly, or use
`mulle_cpp_lexer_code_is_numeric_constant`.

Note: `mulle_cpp_lexer_code_is_assignment` tests the `modifier` bit rather than
the `assignment` bit in this version, so it identifies `++`/`--`-style
operators. Do not use it to detect `=`/`+=`.

#### Character helpers

```c
static inline int  mulle_cpp_lexer_is_operator_character( int c)
static int   mulle_cpp_lexer_is_unprintable_character( unsigned char c)
static int   mulle_cpp_lexer_is_nonascii_character( unsigned char c)
static mulle_cpp_lexer_code_t   mulle_cpp_lexer_code_for_character( unsigned char c)
```

- `mulle_cpp_lexer_is_operator_character`: true for `! # % & * + , - . / : < = > ? ^ | ~`.
- `mulle_cpp_lexer_code_for_character`: maps an ASCII byte through the
  `mulle_cpp_lexer_ascii_to_code[ 256]` table.
- Unprintable (`< 0x20` or `>= 127`) and non-ASCII (`>= 0x80`) tests.

#### Named token-code enums

`enum mulle_cpp_lexer_unprintable_code`: control-character codes
(`mulle_cpp_lexer_null`, `mulle_cpp_lexer_soh`, ..., `mulle_cpp_lexer_delete`).

`enum mulle_cpp_lexer_normal_code`:

```c
mulle_cpp_lexer_at            = '@'
mulle_cpp_lexer_backslash     = '\\'
mulle_cpp_lexer_backtick      = '`'
mulle_cpp_lexer_brace_l       = '{'
mulle_cpp_lexer_brace_r       = '}'
mulle_cpp_lexer_bracket_l     = '['
mulle_cpp_lexer_bracket_r     = ']'
mulle_cpp_lexer_parenthesis_l = '('
mulle_cpp_lexer_parenthesis_r = ')'
mulle_cpp_lexer_semicolon     = ';'
```

`enum mulle_cpp_lexer_multichar_code`: `mulle_cpp_lexer_ellipsis` (`...`).

`enum mulle_cpp_lexer_operator_code`: single- and multi-character operators:
`mulle_cpp_lexer_ampersand`, `mulle_cpp_lexer_bar`,
`mulle_cpp_lexer_circonflex`, `mulle_cpp_lexer_colon`,
`mulle_cpp_lexer_comma`, `mulle_cpp_lexer_dot`, `mulle_cpp_lexer_eq`,
`mulle_cpp_lexer_exclamation`, `mulle_cpp_lexer_gt`, `mulle_cpp_lexer_hash`,
`mulle_cpp_lexer_lt`, `mulle_cpp_lexer_minus`, `mulle_cpp_lexer_percent`,
`mulle_cpp_lexer_plus`, `mulle_cpp_lexer_questionmark`,
`mulle_cpp_lexer_slash`, `mulle_cpp_lexer_star`, `mulle_cpp_lexer_tilde`,
`mulle_cpp_lexer_ampersand_ampersand`, `mulle_cpp_lexer_ampersand_eq`,
`mulle_cpp_lexer_bar_bar`, `mulle_cpp_lexer_bar_eq`,
`mulle_cpp_lexer_circonflex_eq`, `mulle_cpp_lexer_eq_eq`,
`mulle_cpp_lexer_exclamation_eq`, `mulle_cpp_lexer_gt_eq`,
`mulle_cpp_lexer_gt_gt`, `mulle_cpp_lexer_gt_gt_eq`,
`mulle_cpp_lexer_hash_hash`, `mulle_cpp_lexer_lt_eq`,
`mulle_cpp_lexer_lt_lt`, `mulle_cpp_lexer_lt_lt_eq`,
`mulle_cpp_lexer_minus_eq`, `mulle_cpp_lexer_minus_gt`,
`mulle_cpp_lexer_minus_minus`, `mulle_cpp_lexer_percent_eq`,
`mulle_cpp_lexer_plus_eq`, `mulle_cpp_lexer_plus_plus`,
`mulle_cpp_lexer_slash_eq`, `mulle_cpp_lexer_star_eq`.

#### Conversion and description functions

```c
mulle_cpp_lexer_code_t    mulle_cpp_lexer_code_concat( mulle_cpp_lexer_code_t a, mulle_cpp_lexer_code_t b);

char     *mulle_cpp_lexer_state_c_string_description( enum mulle_cpp_lexer_state state);
char     *mulle_cpp_lexer_error_c_string_description( enum mulle_cpp_lexer_error error);
char     *mulle_cpp_lexer_operator_code_c_string_description( enum mulle_cpp_lexer_operator_code opcode);
size_t   mulle_cpp_lexer_code_c_string_description( mulle_cpp_lexer_code_t code, char *buf, size_t length);

int   mulle_cpp_lexer_state_for_c_string( uint8_t *s);
int   mulle_cpp_lexer_error_for_c_string( uint8_t *s);

unsigned int   mulle_cpp_lexer_code_get_index( mulle_cpp_lexer_code_t code);
mulle_cpp_lexer_code_t   mulle_cpp_lexer_code_with_index( unsigned int index);
```

- `mulle_cpp_lexer_code_concat`: used by the preprocessor for `##`; returns
  `0` for invalid combinations.
- `mulle_cpp_lexer_code_c_string_description`: write a description of any code
  into `buf`; returns the number of bytes that would be written.
- `mulle_cpp_lexer_state_for_c_string` / `mulle_cpp_lexer_error_for_c_string`:
  reverse-lookup from names such as `"IDENTIFIER"`; return `-1` on failure.
- `mulle_cpp_lexer_code_get_index` / `mulle_cpp_lexer_code_with_index`:
  map codes to/from a compact index for lookup tables; must not be called with
  state or error codes.

### 3.4. `lexer-range.h`

#### `struct mulle_cpp_lexer_range`

```c
struct mulle_cpp_lexer_range
{
   char   *start;
   char   *end;       // end is exclusive: end - start == length
};
```

Constructors and accessors:

```c
static inline struct mulle_cpp_lexer_range
   mulle_cpp_lexer_range_make( char *start, size_t length)
static inline struct mulle_cpp_lexer_range
   _mulle_cpp_lexer_range_make_cstring( char *s)
static inline size_t   _mulle_cpp_lexer_range_get_length( struct mulle_cpp_lexer_range *range)
static inline size_t   _mulle_cpp_lexer_range_get_bytes( struct mulle_cpp_lexer_range *range,
                                               char *dst,
                                               size_t max)
```

`end` is exclusive. `_mulle_cpp_lexer_range_get_bytes` copies at most `max`
bytes and returns the copied length.

#### `struct mulle_cpp_lexer_rangearray`

```c
struct mulle_cpp_lexer_rangearray
{
   struct mulle_structarray   _array;
};
```

A growable array of ranges backed by `mulle_structarray`.

**Lifecycle and capacity**

```c
static inline void   _mulle_cpp_lexer_rangearray_init( struct mulle_cpp_lexer_rangearray *array,
                                             uintptr_t capacity,
                                             struct mulle_allocator *allocator)
static inline struct mulle_allocator *
   _mulle_cpp_lexer_rangearray_get_allocator( struct mulle_cpp_lexer_rangearray *array)
static inline void  _mulle_cpp_lexer_rangearray_done( struct mulle_cpp_lexer_rangearray *array)
static inline void   _mulle_cpp_lexer_rangearray_reset( struct mulle_cpp_lexer_rangearray *array)
```

`reset` keeps the allocated storage for reuse.

**Count and element access**

```c
static inline unsigned int
   _mulle_cpp_lexer_rangearray_get_count( struct mulle_cpp_lexer_rangearray *array)
static inline unsigned int
   mulle_cpp_lexer_rangearray_get_count( struct mulle_cpp_lexer_rangearray *array)
static inline struct mulle_cpp_lexer_range *
   _mulle_cpp_lexer_rangearray_get( struct mulle_cpp_lexer_rangearray *array, unsigned int i)
static inline struct mulle_cpp_lexer_range *
   mulle_cpp_lexer_rangearray_get_last( struct mulle_cpp_lexer_rangearray *array)
static inline struct mulle_cpp_lexer_range *
   _mulle_cpp_lexer_rangearray_get_last( struct mulle_cpp_lexer_rangearray *array)
static inline void
   _mulle_cpp_lexer_rangearray_remove_last( struct mulle_cpp_lexer_rangearray *array)
static inline size_t
   _mulle_cpp_lexer_rangearray_get_used_as_length( struct mulle_cpp_lexer_rangearray *array)
```

The non-underscore count/last functions accept `NULL` and return `0`/`NULL`.

**Mutation**

```c
static inline void
   _mulle_cpp_lexer_rangearray_add( struct mulle_cpp_lexer_rangearray *array,
                          struct mulle_cpp_lexer_range range)
static inline struct mulle_cpp_lexer_range *
   _mulle_cpp_lexer_rangearray_reserve( struct mulle_cpp_lexer_rangearray *array)
static inline struct mulle_cpp_lexer_range *
   _mulle_cpp_lexer_rangearray_reset_and_reserve( struct mulle_cpp_lexer_rangearray *array)
static inline void  _mulle_cpp_lexer_rangearray_add_rangearray( struct mulle_cpp_lexer_rangearray *dst,
                                                      struct mulle_cpp_lexer_rangearray *src)
```

`reserve` returns an uninitialized slot; `reset_and_reserve` resets first and
returns the first slot.

**Whole-array operations**

```c
static inline uintptr_t
   _mulle_cpp_lexer_rangearray_get_length( struct mulle_cpp_lexer_rangearray *array)
static inline uintptr_t
   mulle_cpp_lexer_rangearray_get_length( struct mulle_cpp_lexer_rangearray *array)
static inline int
   _mulle_cpp_lexer_rangearray_is_single_byte_no_continuations( struct mulle_cpp_lexer_rangearray *array)
static inline size_t
   _mulle_cpp_lexer_rangearray_get_bytes( struct mulle_cpp_lexer_rangearray *array,
                                char *dst,
                                size_t max)
static inline size_t
   mulle_cpp_lexer_rangearray_get_bytes( struct mulle_cpp_lexer_rangearray *array,
                               char *dst,
                               size_t max)
static inline int
   _mulle_cpp_lexer_rangearray_memeq( struct mulle_cpp_lexer_rangearray *array,
                            void *other,
                            size_t other_len)
static inline int
   _mulle_cpp_lexer_rangearray_get_byte( struct mulle_cpp_lexer_rangearray *array, unsigned int i)
```

- `_mulle_cpp_lexer_rangearray_get_byte`: aborts if `i` is out of range.
- `_mulle_cpp_lexer_rangearray_memeq`: compares the concatenated ranges with a
  contiguous buffer.

**Enumerator**

```c
struct mulle_cpp_lexer_rangearrayenumerator
{
   struct mulle_structarrayenumerator   r;
};

static inline struct mulle_cpp_lexer_rangearrayenumerator
   mulle_cpp_lexer_rangearray_enumerate( struct mulle_cpp_lexer_rangearray *array)

static inline int
   _mulle_cpp_lexer_rangearrayenumerator_next( struct mulle_cpp_lexer_rangearrayenumerator *rover,
                                     struct mulle_cpp_lexer_range *range)

static inline void
   mulle_cpp_lexer_rangearrayenumerator_done( struct mulle_cpp_lexer_rangearrayenumerator *rover)
```

Always call `mulle_cpp_lexer_rangearrayenumerator_done` after enumeration.

### 3.5. `lexer-file.h`

This header also defines the persistent token-file format and replay lexer.

#### `struct mulle_cpp_lexer_fileheader`

```c
struct mulle_cpp_lexer_fileheader
{
   uint32_t    magic;             // also endianness 'MCPP' or 'PPCM'
   uint32_t    version;
   uint16_t    type;              // 16=mulle_cpp_lexer_token16, 32=mulle_cpp_lexer_token32, 64=...
   uint8_t     illegal_utf8[ 6];  // 0x007FFFFFFF00

   void        *allocator;        // persisted as NULL (space for convenience)

   uint64_t    ranges_size;
   uint64_t    ranges_offset;

   uint64_t    tokens_size;
   uint64_t    tokens_offset;

   uint64_t    hashes_size;
   uint64_t    hashes_offset;

   uint64_t    newlines_size;
   uint64_t    newlines_offset;

   uint64_t    chars_size;
   uint64_t    chars_offset;
};
```

Constants:

```c
#define LEXER_FILEHEADER_MAGIC_WRONGENDIAN   'PPCM'
#define LEXER_FILEHEADER_MAGIC               'MCPP'
#define LEXER_FILEHEADER_VERSION             ((0 << 20) | (0 << 8) | 3)
```

Functions:

```c
void   _mulle_cpp_lexer_fileheader_init( struct mulle_cpp_lexer_fileheader *header,
                               struct mulle_cpp_lexer_filecomposer *composer)
static inline void   mulle_cpp_lexer_fileheader_done( struct mulle_cpp_lexer_fileheader *header)
int   _mulle_cpp_lexer_fileheader_validate( struct mulle_cpp_lexer_fileheader *header,
                                  uint64_t length);
void   _mulle_cpp_lexer_fileheader_dump( struct mulle_cpp_lexer_fileheader *header, FILE *fp);
```

`_mulle_cpp_lexer_fileheader_validate` checks magic, version, type, and the
`illegal_utf8` guard. It returns `0` on success and nonzero with `errno` set
otherwise.

#### `struct mulle_cpp_lexer_file`

```c
struct mulle_cpp_lexer_file
{
   struct mulle_cpp_lexer_fileheader   header;
   char                      data[ 1];  // and more
};
```

**Lifecycle**

```c
struct mulle_cpp_lexer_file   *mulle_cpp_lexer_file_open( char *filename,
                                      struct mulle_allocator *allocator);

static inline void   mulle_cpp_lexer_file_close( struct mulle_cpp_lexer_file *f)

void   _mulle_cpp_lexer_file_dump( struct mulle_cpp_lexer_file *f, FILE *fp);
```

- `mulle_cpp_lexer_file_open`: read and validate a `.tok` file into memory.
  Returns `NULL` on failure. The result is validated and its `allocator`
  field is set to the supplied allocator (or the default when `NULL`).
- `mulle_cpp_lexer_file_close`: free the loaded file with its recorded
  allocator.
- `_mulle_cpp_lexer_file_dump`: print a human-readable dump.

**Section accessors**

```c
static inline void   *_mulle_cpp_lexer_file_get_tokens_start( struct mulle_cpp_lexer_file *f)
static inline void   *_mulle_cpp_lexer_file_get_tokens_end( struct mulle_cpp_lexer_file *f)
static inline struct mulle_data
   _mulle_cpp_lexer_file_get_tokens_data( struct mulle_cpp_lexer_file *f)

static inline void   *_mulle_cpp_lexer_file_get_ranges_start( struct mulle_cpp_lexer_file *f)
static inline void   *_mulle_cpp_lexer_file_get_ranges_end( struct mulle_cpp_lexer_file *f)
static inline struct mulle_data
   _mulle_cpp_lexer_file_get_ranges_data( struct mulle_cpp_lexer_file *f)

static inline void   *_mulle_cpp_lexer_file_get_hashes_start( struct mulle_cpp_lexer_file *f)
static inline void   *_mulle_cpp_lexer_file_get_hashes_end( struct mulle_cpp_lexer_file *f)
static inline struct mulle_data
   _mulle_cpp_lexer_file_get_hashes_data( struct mulle_cpp_lexer_file *f)

static inline void   *_mulle_cpp_lexer_file_get_newlines_start( struct mulle_cpp_lexer_file *f)
static inline void   *_mulle_cpp_lexer_file_get_newlines_end( struct mulle_cpp_lexer_file *f)
static inline struct mulle_data
   _mulle_cpp_lexer_file_get_newlines_data( struct mulle_cpp_lexer_file *f)

static inline void   *_mulle_cpp_lexer_file_get_chars_start( struct mulle_cpp_lexer_file *f)
static inline void   *_mulle_cpp_lexer_file_get_chars_end( struct mulle_cpp_lexer_file *f)
static inline struct mulle_utf8data
   _mulle_cpp_lexer_file_get_chars_data( struct mulle_cpp_lexer_file *f)
```

The `chars` section holds the original source; `ranges` and `tokens` hold the
persisted tokenization.

#### File replay lexer

```c
struct mulle_cpp_lexer_filelexer
{
   struct mulle_cpp_lexer               l;  // lexer must be first (!)
   struct mulle_cpp_lexer_token         *(*next_token)( struct mulle_cpp_lexer_filelexer *l);
   struct _mulle_cpp_lexer_filereader   r;
};
```

The `struct _mulle_cpp_lexer_filereader` union and its `_16`, `_32`, `_64`
variants are internal cursor state exposed only because they are fields.

```c
void  _mulle_cpp_lexer_filelexer_init( struct mulle_cpp_lexer_filelexer *p,
                             struct mulle_cpp_lexer_file *f);

static inline void   mulle_cpp_lexer_filelexer_done( struct mulle_cpp_lexer_filelexer *p)

static inline struct mulle_cpp_lexer_token   *_mulle_cpp_lexer_filelexer_next_token( struct mulle_cpp_lexer_filelexer *p)
static inline struct mulle_cpp_lexer_token   *mulle_cpp_lexer_filelexer_next_token( struct mulle_cpp_lexer_filelexer *p)
static void   _mulle_cpp_lexer_filelexer_loop( struct mulle_cpp_lexer_filelexer *p)
static inline struct mulle_cpp_lexer   *_mulle_cpp_lexer_filelexer_get_lexer( struct mulle_cpp_lexer_filelexer *p)
```

- `_mulle_cpp_lexer_filelexer_init`: initialize a replay lexer from a loaded
  file. The file must remain valid while the filelexer is used.
- `mulle_cpp_lexer_filelexer_next_token`: returns the next token or `NULL`
  when exhausted (also returns `NULL` for a `NULL` argument).
- `_mulle_cpp_lexer_filelexer_loop`: replay all tokens through the embedded
  lexer's callback.
- `mulle_cpp_lexer_filelexer_done`: destroy the embedded lexer (not the file).

### 3.6. `lexer-filecomposer.h`

#### `struct mulle_cpp_lexer_filecomposer`

```c
struct mulle_cpp_lexer_filecomposer
{
   struct mulle_structarray    ranges;
   struct mulle_structarray    tokens;
   struct mulle_structarray    hashes;
   struct mulle_structarray    newlines;
   struct mulle_utf8data      source;
   int                         type;
};
```

**Lifecycle**

```c
static inline struct mulle_cpp_lexer_filecomposer *
   mulle_cpp_lexer_filecomposer_alloc( struct mulle_allocator *allocator)

void  _mulle_cpp_lexer_filecomposer_init( struct mulle_cpp_lexer_filecomposer *file,
                                struct mulle_utf8data source,
                                int type,
                                struct mulle_allocator *allocator);

static inline void
   _mulle_cpp_lexer_filecomposer_init16( struct mulle_cpp_lexer_filecomposer *file,
                               struct mulle_utf8data source,
                               struct mulle_allocator *allocator)
static inline void
   _mulle_cpp_lexer_filecomposer_init32( struct mulle_cpp_lexer_filecomposer *file,
                               struct mulle_utf8data source,
                               struct mulle_allocator *allocator)
static inline void
   _mulle_cpp_lexer_filecomposer_init64( struct mulle_cpp_lexer_filecomposer *file,
                               struct mulle_utf8data source,
                               struct mulle_allocator *allocator)

static inline void   mulle_cpp_lexer_filecomposer_done( struct mulle_cpp_lexer_filecomposer *f)
static inline void   mulle_cpp_lexer_filecomposer_destroy( struct mulle_cpp_lexer_filecomposer *f)
```

- `_mulle_cpp_lexer_filecomposer_init` with `type == 0` selects 16 when
  `source.length < 0x10000`, 64 when `source.length >= 0x100000000L`,
  otherwise 32.
- `mulle_cpp_lexer_filecomposer_done`: release the four struct arrays.
- `mulle_cpp_lexer_filecomposer_destroy`: `done` plus free the composer itself.
- `mulle_cpp_lexer_filecomposer_alloc`: allocate an uninitialized composer.

**Allocation helpers (low level)**

```c
static inline struct mulle_allocator *
   _mulle_cpp_lexer_filecomposer_get_allocator( struct mulle_cpp_lexer_filecomposer *f)
static inline void   *_mulle_cpp_lexer_filecomposer_allocate_token( struct mulle_cpp_lexer_filecomposer *f)
static inline void   *_mulle_cpp_lexer_filecomposer_allocate_range( struct mulle_cpp_lexer_filecomposer *f)
static inline void   *_mulle_cpp_lexer_filecomposer_allocate_hash( struct mulle_cpp_lexer_filecomposer *f)
static inline void   *_mulle_cpp_lexer_filecomposer_allocate_newlines( struct mulle_cpp_lexer_filecomposer *f)
static inline void   _mulle_cpp_lexer_filecomposer_size_to_fit( struct mulle_cpp_lexer_filecomposer *f)
```

**Lexing and writing**

```c
int   mulle_cpp_lexer_filecomposer_loop( struct mulle_cpp_lexer_filecomposer *composer, struct mulle_cpp_lexer *l);
int   mulle_cpp_lexer_filecomposer_write( struct mulle_cpp_lexer_filecomposer *composer,
                                char *filename);
```

- `mulle_cpp_lexer_filecomposer_loop`: lex `l` into the composer's arrays.
  Returns `0` on success, `-1` for invalid arguments, or a negative longjmp
  code. It uses the source size to pick the 16/32/64 storage automatically.
  Each reserved token record is zeroed before its fields are written, so the
  persisted token section is deterministic.
- `mulle_cpp_lexer_filecomposer_write`: write the header and all sections to
  `filename`. Returns `0` on success, `-1` on I/O or argument error.

### 3.7. `lexer-filerange.h` and `lexer-filetoken.h`

Persisted ranges use fixed-width offsets into the source character blob:

```c
struct mulle_cpp_lexer_filerange64
{
   uint64_t   start;
   uint64_t   end;
};

struct mulle_cpp_lexer_filerange32
{
   uint32_t   start;
   uint32_t   end;
};

struct mulle_cpp_lexer_filerange16
{
   uint16_t   start;
   uint16_t   end;
};
```

Constructors:

```c
static inline struct mulle_cpp_lexer_filerange64
   mulle_cpp_lexer_filerange64_make( uint64_t start, uint64_t end)
static inline struct mulle_cpp_lexer_filerange32
   mulle_cpp_lexer_filerange32_make( uint32_t start, uint32_t end)
static inline struct mulle_cpp_lexer_filerange16
   mulle_cpp_lexer_filerange16_make( uint16_t start, uint16_t end)
```

Persisted tokens store a range count and a code:

```c
struct mulle_cpp_lexer_filetoken64
{
   uint64_t         n_ranges;
   mulle_cpp_lexer_code_t   code;
};

struct mulle_cpp_lexer_filetoken32
{
   uint32_t         n_ranges;
   mulle_cpp_lexer_code_t   code;
};

struct mulle_cpp_lexer_filetoken16
{
   uint16_t         n_ranges;
   mulle_cpp_lexer_code_t   code;
};
```

A persisted token's ranges are the next `n_ranges` entries in the file's
ranges section.

### 3.8. `mulle-bitoperations.h`

Word-at-a-time bit tricks used by the lexer's fast path. These are generic
inline helpers over 32-bit, 64-bit, and pointer-sized words.

Zero detection:

```c
static inline uint32_t   _mulle_uint32_contains_uint8_zero( uint32_t v)
static inline int   mulle_uint32_contains_uint8_zero( uint32_t v)
static inline uint64_t   _mulle_uint64_contains_uint8_zero( uint64_t v)
static inline int   mulle_uint64_contains_uint8_zero( uint64_t v)
static inline uintptr_t   _mulle_uintptr_contains_uint8_zero( uintptr_t v)
static inline int   mulle_uintptr_contains_uint8_zero( uintptr_t v)
```

Byte equality:

```c
static inline uint32_t  _mulle_uint32_contains_uint8_eq( uint32_t v, uint8_t byte)
static inline int    mulle_uint32_contains_uint8_eq( uint32_t v, uint8_t byte)
static inline uint64_t  _mulle_uint64_contains_uint8_eq( uint64_t v, uint8_t byte)
static inline int   mulle_uint64_contains_uint8_eq( uint64_t v, uint8_t byte)
static inline uintptr_t   _mulle_uintptr_contains_uint8_eq( uintptr_t v, uint8_t byte)
static inline int   mulle_uintptr_contains_uint8_eq( uintptr_t v, uint8_t byte)
```

ASCII comparisons (`byte <= 127`):

```c
static inline uint32_t  _mulle_uint32_contains_ascii_lt( uint32_t v, uint8_t byte)
static inline int   mulle_uint32_contains_ascii_lt( uint32_t v, uint8_t byte)
static inline uint64_t  _mulle_uint64_contains_ascii_lt( uint64_t v, uint8_t byte)
static inline int   mulle_uint64_contains_ascii_lt( uint64_t v, uint8_t byte)
static inline uintptr_t   _mulle_uintptr_contains_ascii_lt( uintptr_t v, uint8_t byte)
static inline int   mulle_uintptr_contains_ascii_lt( uintptr_t v, uint8_t byte)

static inline uint32_t  _mulle_uint32_contains_ascii_gt( uint32_t v, uint8_t byte)
static inline int   mulle_uint32_contains_ascii_gt( uint32_t v, uint8_t byte)
static inline uint64_t  _mulle_uint64_contains_ascii_gt( uint64_t v, uint8_t byte)
static inline int   mulle_uint64_contains_ascii_gt( uint64_t v, uint8_t byte)
static inline uintptr_t   _mulle_uintptr_contains_ascii_gt( uintptr_t v, uint8_t byte)
static inline int   mulle_uintptr_contains_ascii_gt( uintptr_t v, uint8_t byte)
```

Bit index helpers:

```c
static inline int  mulle_uint32_index80nozero_branch( uint32_t v)
static inline int  mulle_uint64_index80nozero_branch( uint64_t v)
static inline uintptr_t   mulle_uintptr_index80nozero_branch( uintptr_t v)

static inline int  mulle_uint32_lastnozeroindex_shift( uint32_t v)
static inline int  mulle_uint64_lastnozeroindex_shift( uint64_t v)
static inline uintptr_t   mulle_uintptr_lastnozeroindex_shift( uintptr_t v)

static inline int   mulle_uint32_firstnozeroindex_shift( uint32_t v)
static inline int   mulle_uint64_firstnozeroindex_shift( uint64_t v)
static inline int   mulle_uintptr_firstnozeroindex_shift( uintptr_t v)
```

These index helpers select a byte index within a word, respecting endianness.

### 3.9. `mulle-c-escapes.h`

#### `enum mulle_escape_character_type`

```c
enum mulle_escape_character_type
{
   escape_invalid = -1,
   escape_control,
   escape_whitespace,
   escape_quote,
   escape_doublequote,
   escape_questionmark,
   escape_digit,
   escape_letter,
   escape_backslash
};
```

#### Functions

```c
static inline enum mulle_escape_character_type
   mulle_get_escape_character_type( int c)

static inline unsigned int   _mulle_unescape_octal_digits( char *s,
                                                           size_t len,
                                                           char **end)
```

- `mulle_get_escape_character_type`: classify the character following a
  backslash (`a`, `b`, `f`, `n`, `r`, `t`, `v`, `'`, `"`, `?`, `\\`, `0`-`7`, `x`).
- `_mulle_unescape_octal_digits`: decode up to three octal digits; optionally
  return the end pointer.

## 4. Performance Characteristics

- **Linear time.** The lexer makes a single pass over the source; overall
  tokenization is O(n) in the number of source bytes.
- **Word-at-a-time fast path.** Identifier, whitespace, comment, and ignored
  scanning use `uintptr_t`-sized loads plus `mulle-bitoperations.h` tricks to
  skip runs of ordinary characters. Expect several bytes per branch on
  typical source.
- **Range storage.** Ranges are stored in a growable `mulle_structarray`.
  Amortized append is O(1). The token range array retains its allocation
  across tokens, so steady-state tokenization does not reallocate.
- **Token copy is O(number of ranges).** Copying is only needed if the token
  must outlive the next `_mulle_cpp_lexer_next` call.
- **Hash computation.** Identifier hashing happens during identifier scanning;
  retrieving it later is O(1). Hashes are not computed for non-identifiers.
- **Persistence.** Writing is O(tokens + ranges + source); reading a `.tok`
  file is O(file size) for the single read, then replay is O(tokens). The
  format is designed for memory mapping, though `mulle_cpp_lexer_file_open`
  uses a plain read.
- **Memory trade-off.** The persistent format uses 16-bit offsets when the
  source is below 64 KiB, 32-bit below 4 GiB, and 64-bit otherwise. This
  reduces file size substantially for typical headers.
- **No thread safety.** A `struct mulle_cpp_lexer` is mutable state. Do not
  share one instance across threads. Separate instances over the same
  immutable source are safe. No locking is performed anywhere.
- **No recursion in tokenization.** Continuations and comments are handled
  iteratively, so pathological input does not blow the C stack.

## 5. AI Usage Recommendations & Patterns

### Best practices

- Always bracket the lexer with `mulle_cpp_lexer_init` and
  `mulle_cpp_lexer_done`.
- Match the API to the task:
  - Simple streaming: `_mulle_cpp_lexer_next` until `_mulle_cpp_lexer_is_eof`.
  - Visitor style: `_mulle_cpp_lexer_set_callback` + `mulle_cpp_lexer_loop`.
  - Persisted tokens: `mulle_cpp_lexer_write` / `mulle_cpp_lexer_file_open`.
- Copy a token with `_mulle_cpp_lexer_token_copy` before calling
  `_mulle_cpp_lexer_next` again. Never retain the pointer returned by
  `_mulle_cpp_lexer_get_token` across calls.
- Copy token text with `_mulle_cpp_lexer_get_token_bytes` or
  `_mulle_cpp_lexer_token_get_bytes`; both return a length and do not add a
  NUL byte.
- Enable `_mulle_cpp_lexer_set_parses_lozenge_string` only when parsing
  `#include <...>` headers, otherwise `<` and `>` should remain operators.
- Use `_mulle_cpp_lexer_get_start_line` (not `line`) for diagnostics tied to
  a token's first physical line.
- After a `mulle_cpp_lexer_cpp` token, decide whether to call
  `_mulle_cpp_lexer_set_ignore_until_cpp` to skip the directive body.

### Common pitfalls

- The returned token pointer is owned by the lexer and overwritten on every
  step.
- Ranges point into the caller-owned source buffer. Freeing or mutating the
  source invalidates all token text.
- `_mulle_cpp_lexer_get_userinfo` returns `&l->userinfo`, not `l->userinfo`.
- `mulle_cpp_lexer_code_is_number` and `mulle_cpp_lexer_code_is_assignment`
  have bugs in this version (see Section 3.3).
- `mulle_cpp_lexer_read` is declared but unimplemented; use the file API.
- The README mentions `mulle_cpp_lexer_set_output`; the actual header exposes
  `_mulle_cpp_lexer_set_callback`.
- `mulle_cpp_lexer_loop` sends an `eof` token to the callback. Do not assume
  the callback only sees non-EOF tokens.
- `mulle_cpp_lexer_filelexer_next_token` returns `NULL` at the end, unlike
  `_mulle_cpp_lexer_next`, which keeps returning an `eof` token.
- Do not call `mulle_cpp_lexer_code_get_index` with a state or error code;
  it asserts.
- The `extra_newlines` field is only valid for `ignored` and
  `multiline_comment` tokens. Use `_mulle_cpp_lexer_token_get_newlines` for
  a uniform answer.

### Idiomatic usage

The library uses 3-space indentation, Allman braces, aligned declarations,
`return( expr );` with parentheses, and C89 declaration rules. Public
functions are frequently `static inline`; include
`<mulle-cpp-lexer/mulle-cpp-lexer.h>` and use them as normal functions. The
leading underscore on many names marks lexer internals that are nonetheless
exported; prefer the non-underscore variant when one exists.

## 6. Integration Examples

### Example 1: Direct (pull) tokenization with text output

```c
#include <mulle-cpp-lexer/mulle-cpp-lexer.h>


int   main( void)
{
   struct mulle_cpp_lexer        l;
   char                          buf[ 256];
   char                          desc[ 128];
   size_t                        len;

   mulle_cpp_lexer_init( &l,
                         (char *) "int x = 1; // note\n",
                         -1,
                         NULL);

   do
   {
      _mulle_cpp_lexer_next( &l);
      len = _mulle_cpp_lexer_get_token_bytes( &l, buf, sizeof( buf) - 1);
      buf[ len] = 0;
      mulle_cpp_lexer_code_c_string_description( _mulle_cpp_lexer_get_code( &l),
                                                 desc,
                                                 sizeof( desc));

      printf( "%08lx %s \"%s\"\n",
              (unsigned long) _mulle_cpp_lexer_get_code( &l),
              desc,
              buf);
   }
   while( ! _mulle_cpp_lexer_is_eof( &l));

   mulle_cpp_lexer_done( &l);
   return( 0);
}
```

`mulle_cpp_lexer_state_c_string_description` only handles state codes and
returns `NULL` for operator or other packed token codes; use
`mulle_cpp_lexer_code_c_string_description` when the code may be any token.

### Example 2: Callback mode and token descriptions

```c
#include <mulle-cpp-lexer/mulle-cpp-lexer.h>


static void   collect( void *self, mulle_cpp_lexer_sel_t sel, struct mulle_cpp_lexer *l)
{
   struct mulle_cpp_lexer_token   *t;
   char                           buf[ 256];
   size_t                         len;

   t   = _mulle_cpp_lexer_get_token( l);
   len = mulle_cpp_lexer_token_c_string_description( t, buf, sizeof( buf));
   assert( len < sizeof( buf));
   printf( "%s\n", buf);

   if( _mulle_cpp_lexer_has_hash( l))
      printf( "  hash: %lx\n", (unsigned long) _mulle_cpp_lexer_get_hash( l));
}


int   main( void)
{
   struct mulle_cpp_lexer   l;

   mulle_cpp_lexer_init( &l,
                         (char *) "/* c */\n"
                                  "double foo( char *s)\n"
                                  "{ return( s == \"x\" ? 0.01 : '12' - 1); } // eol\n",
                         -1,
                         NULL);
   _mulle_cpp_lexer_set_callback( &l, collect, NULL, 0);
   mulle_cpp_lexer_loop( &l);
   mulle_cpp_lexer_done( &l);
   return( 0);
}
```

### Example 3: Persist tokenization and replay it

```c
#include <mulle-cpp-lexer/mulle-cpp-lexer.h>


int   main( void)
{
   struct mulle_cpp_lexer             l;
   struct mulle_cpp_lexer_filelexer   p;
   struct mulle_cpp_lexer_token       *t;
   struct mulle_cpp_lexer_file        *f;
   char                               buf[ 256];
   size_t                             len;

   mulle_cpp_lexer_init( &l,
                         (char *) "int x = 1;\n",
                         -1,
                         NULL);

   if( mulle_cpp_lexer_write( &l, "source.tok"))
   {
      fprintf( stderr, "write failed\n");
      mulle_cpp_lexer_done( &l);
      return( 1);
   }
   mulle_cpp_lexer_done( &l);

   f = mulle_cpp_lexer_file_open( "source.tok", NULL);
   if( ! f)
   {
      fprintf( stderr, "open failed\n");
      return( 2);
   }

   _mulle_cpp_lexer_filelexer_init( &p, f);
   while( (t = mulle_cpp_lexer_filelexer_next_token( &p)))
   {
      len = _mulle_cpp_lexer_token_get_bytes( t, buf, sizeof( buf) - 1);
      buf[ len] = 0;
      printf( "%s\n", buf);
   }
   mulle_cpp_lexer_filelexer_done( &p);
   mulle_cpp_lexer_file_close( f);

   return( 0);
}
```

### Example 4: Include-style parsing with lozenge strings and ignored directives

```c
#include <mulle-cpp-lexer/mulle-cpp-lexer.h>


static void   collect( void *self, mulle_cpp_lexer_sel_t sel, struct mulle_cpp_lexer *l)
{
   char   buf[ 256];
   size_t len;

   len = _mulle_cpp_lexer_get_token_bytes( l, buf, sizeof( buf) - 1);
   buf[ len] = 0;
   printf( "%s\n", buf);

   if( _mulle_cpp_lexer_is_lozenge_string( l))
      printf( "  include header: %s\n", buf);

   if( _mulle_cpp_lexer_get_code( l) == mulle_cpp_lexer_cpp)
      _mulle_cpp_lexer_set_ignore_until_cpp( l);
}


int   main( void)
{
   struct mulle_cpp_lexer   l;

   mulle_cpp_lexer_init( &l,
                         (char *) "#include <stdio.h>\n"
                                  "#if 0\n"
                                  "not tokenized\n"
                                  "#endif\n"
                                  "int main( void) { return( 0); }\n",
                         -1,
                         NULL);

   _mulle_cpp_lexer_set_parses_lozenge_string( &l, 1);
   _mulle_cpp_lexer_set_callback( &l, collect, NULL, 0);
   mulle_cpp_lexer_loop( &l);
   mulle_cpp_lexer_done( &l);
   return( 0);
}
```

When using the ignore mode, the next token after a directive may be
`mulle_cpp_lexer_ignored` containing everything up to the next `#` at line
start, followed by a `mulle_cpp_lexer_cpp` token.

## 7. Dependencies

Direct `mulle-sde` dependency from `.mulle/etc/sourcetree/config`:

- `mulle-core` — provides the allocator, containers (`mulle_structarray`),
  `mulle_data`, and `mulle_utf8data` types used throughout the public API.

The `mulle-core` amalgamation in turn provides the lower-level components
listed in the README: `mulle-buffer`, `mulle-container`, `mulle-utf`, and
`xxhash`. `mulle-c11` is a build/source-tree dependency rather than a library
API dependency.
