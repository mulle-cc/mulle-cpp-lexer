# mulle-cpp-lexer

#### 🏯 mulle-cpp-lexer does most of the tokenization for a C preprocessor

The mulle-cpp-lexer converts a C sourcefile into preprocessor tokens. These
are

Token value              | Description
-------------------------|--------------------
`mulle_cpp_lexer_multiline_comment`| A /* */ comment
`mulle_cpp_lexer_eol_comment`      | A // comment
`mulle_cpp_lexer_identifier`       | A type, variable, keyword
`mulle_cpp_lexer_utf8_identifier`  | FUTURE: A utf8 type or variable (can't be a keyword)
`characters`             | A '' constant
`string`                 | A "" string
`number`                 | A floating point number
`mulle_cpp_lexer_integer`                | An integral number
`mulle_cpp_lexer_whitespace`             | A range of mulle_cpp_lexer_whitespace
`mulle_cpp_lexer_newline`                | A mulle_cpp_lexer_newline ('\n', '\r', '\r''\n')
`cpp`                    | A '#' in the first column after a mulle_cpp_lexer_newline
`mulle_cpp_lexer_eof`                    | End of file has been reached
Multicharacter Operators | Like '<<'
Characters               | Anything else like ','


The tokens aren't checked for keywords yet.

> The lexers operation has been modeled after
> [gcc](https://gcc.gnu.org/onlinedocs/cpp/Tokenization.html#Tokenization)


## Direct mode

You setup a string to lex with `mulle_cpp_lexer_init`. Ask the lexer repeatedly for the
next token with `_mulle_cpp_lexer_next`. The token you get is always the same, but the
contents vary. If you want to keep the token information between calls to
`_mulle_cpp_lexer_next` you need to copy it.

Then finish things up with `mulle_cpp_lexer_done`

```
void   lex_demo( void)
{
   struct mulle_cpp_lexer        l;
   struct mulle_cpp_lexer_token  *t;

   mulle_cpp_lexer_init( &l, "/* comment */\nint main() { return( 0); }\n", -1);

   do
   {
      _mulle_cpp_lexer_next( &l);
      t = _mulle_cpp_lexer_get_token( l);
      printf( "%d\n", (int) _mulle_cpp_lexer_token_get_code( t));
   }
   while( ! _mulle_cpp_lexer_is_eof( &l));

   mulle_cpp_lexer_done( &l);
}
```

## Callback mode

You setup a string to lex with `mulle_cpp_lexer_init`. Then provide a callback for the
lexer with `mulle_cpp_lexer_set_output`. Run the lexer with `mulle_cpp_lexer_loop`, it will
repeately call the callback with a lexed token. The token you get is always
the same, but the contents vary. If you want to keep the token information,
you need to copy it.

Then finish things up with
`mulle_cpp_lexer_done`

```
void   callback( void *self, mulle_cpp_lexer_sel_t sel, struct mulle_cpp_lexer *l)
{
   struct mulle_cpp_lexer_token  *t;

   t = _mulle_cpp_lexer_get_token( l);
   printf( "%d\n", (int) _mulle_cpp_lexer_token_get_code( t));
}


void   lex_demo( void)
{
   struct mulle_cpp_lexer   l;

   mulle_cpp_lexer_init( &l, "/* comment */\nint main() { return( 0); }\n", -1);
   _mulle_cpp_lexer_set_callback( &l, callback, NULL, 0);
   mulle_cpp_lexer_loop( &l);
   mulle_cpp_lexer_done( &l);
}
```

The lexer token looks like this:

```
struct mulle_cpp_lexer_token
{
   mulle_cpp_lexer_code_t            code;
   struct mulle_cpp_lexer_rangearray   ranges;
   uintptr_t                 extra_newlines;  // only valid for mulle_cpp_lexer_ignored/multiline
};
```

The text that was tokenized is remembered in **ranges**. The token is given in
the **code**.



## Add

Use [mulle-sde](//github.com/mulle-sde) to add mulle-cpp-lexer to your project:

``` console
mulle-sde dependency add --c --github <|GITHUB_USER|> mulle-cpp-lexer
```

## Install

### mulle-sde

Use [mulle-sde](//github.com/mulle-sde) to build and install mulle-cpp-lexer
and all its dependencies:

```
mulle-sde install --prefix /usr/local \
   https://github.com/<|GITHUB_USER|>/mulle-cpp-lexer/archive/latest.tar.gz
```

### Manual Installation


Install the requirements:

Requirements                                            | Description
--------------------------------------------------------|----------------------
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
