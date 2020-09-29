# mulle-lexer

#### 🏯 mulle-lexer does most of the tokenization for a C preprocessor

The mulle-lexer converts a C sourcefile into preprocessor tokens. These
are

Token value              | Description
-------------------------|--------------------
`multiline_comment`      | A /* */ comment
`eol_comment`            | A // comment
`identifier`             | A type, variable, keyword
`characters`             | A '' constant
`string`                 | A "" string
`number`                 | A number
`whitespace`             | A range of whitespace
`cpp`                    | The '#' character
Multicharacter Operators | Like '<<'
Characters               | Anything else


The tokens aren't checked for keywords yet.

> The lexers operation has been modeled after
> [gcc](https://gcc.gnu.org/onlinedocs/cpp/Tokenization.html#Tokenization)

## Direct mode

You setup a string to lex with `lexer_init`. Ask the lexer repeatedly for the next token with `lexer_next_token`. The token you get is always
the same, but the contents vary. If you want to keep the token information,
you need to copy it.

Then finish things up with `lexer_done`

```
void   lex_demo( void)
{
   struct lexer         l;
   struct lexer_token   *t;

   lexer_init( &l, "/* comment */\nint main() { return( 0); }\n", -1);
   lexer_set_callback( &l, callback, NULL, 0);
   do
   {
      t = lexer_next_token( &l);
      printf( "%d\n", (int) t->opcode);
   }
   while( t->opcode != eof);

   lexer_done( &l);
}
```

## Callback mode

You setup a string to lex with `lexer_init`. Then provide a callback for the
lexer with `lexer_set_output`. Run the lexer with `lexer_loop`, it will
repeately call the callback with a lexed token. The token you get is always
the same, but the contents vary. If you want to keep the token information,
you need to copy it.

Then finish things up with
`lexer_done`

```
void   callback( void *self, lexer_sel_t sel, struct lexer *l)
{
   struct lexer_token  *t;

   t = _lexer_get_token( l);
   printf( "%d\n", (int) t->opcode);
}


void   lex_demo( void)
{
   struct lexer   l;

   lexer_init( &l, "/* comment */\nint main() { return( 0); }\n", -1);
   lexer_set_callback( &l, callback, NULL, 0);
   lexer_loop( &l);
   lexer_done( &l);
}
```

The lexer token looks like this:

```
struct lexer_token
{
   union
   {
      lexer_state_t          state;
      lexer_opcode_t         opcode;
      uintptr_t              spacer;
   };
   uintptr_t                 line;
   struct lexer_rangearray   ranges;
};
```

It contains the **line** number of the source text. The text that was tokenized
is remembered in **ranges**. The token is given in the **opcode**.


## API

### Basic API

```
void   lexer_init( struct lexer *l, mulle_utf8_t *s, uintptr_t length);
void   lexer_set_callback( struct lexer *l,
                           lexer_callback *callback,
                           void *self,
                           lexer_sel_t sel);
int    lexer_loop( struct lexer *l);
void   lexer_done( struct lexer *l);
```

### File API

There are mechanisms to persist lexed tokens to a file and also to read these
persisted tokens back. This assumes that the sourcefile is left unchanged.

```
int   lexer_read( struct lexer *l, char *filename);
int   lexer_write( struct lexer *l, char *filename);
```


## Add

Use [mulle-sde](//github.com/mulle-sde) to add mulle-lexer to your project:

``` console
mulle-sde dependency add --c --github <|GITHUB_USER|> mulle-lexer
```

## Install

### mulle-sde

Use [mulle-sde](//github.com/mulle-sde) to build and install mulle-lexer
and all its dependencies:

```
mulle-sde install --prefix /usr/local \
   https://github.com/<|GITHUB_USER|>/mulle-lexer/archive/latest.tar.gz
```

### Manual Installation


Install the requirements:

Requirements                                            | Description
--------------------------------------------------------|-----------------------
[mulle-buffer](//github.com/mulle-c/mulle-buffer)       | For mulle-data
[mulle-container](//github.com/mulle-c/mulle-container) | C arrays
[mulle-utf](//github.com/mulle-c/mulle-utf)             | Unicode/UTF8 support
[xxhash](//github.com/Cyan4973/xxHash)                  | Hash function

Install into `/usr/local`:

```
mkdir build 2> /dev/null
(
   cd build ;
   cmake -DCMAKE_INSTALL_PREFIX=/usr/local \
         -DCMAKE_PREFIX_PATH=/usr/local \
         -DCMAKE_BUILD_TYPE=Release .. ;
   make install
)
```
