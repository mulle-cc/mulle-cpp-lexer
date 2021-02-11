# mulle-lexer

#### 🏯 mulle-lexer does most of the tokenization for a C preprocessor

The mulle-lexer converts a C sourcefile into preprocessor tokens. These
are

Token value              | Description
-------------------------|--------------------
`lexer_multiline_comment`| A /* */ comment
`lexer_eol_comment`      | A // comment
`lexer_identifier`       | A type, variable, keyword
`lexer_utf8_identifier`  | FUTURE: A utf8 type or variable (can't be a keyword)
`characters`             | A '' constant
`string`                 | A "" string
`number`                 | A floating point number
`lexer_integer`                | An integral number
`lexer_whitespace`             | A range of lexer_whitespace
`lexer_newline`                | A lexer_newline ('\n', '\r', '\r''\n')
`cpp`                    | A '#' in the first column after a lexer_newline
`lexer_eof`                    | End of file has been reached
Multicharacter Operators | Like '<<'
Characters               | Anything else like ','


The tokens aren't checked for keywords yet.

> The lexers operation has been modeled after
> [gcc](https://gcc.gnu.org/onlinedocs/cpp/Tokenization.html#Tokenization)


## Direct mode

You setup a string to lex with `lexer_init`. Ask the lexer repeatedly for the
next token with `_lexer_next`. The token you get is always the same, but the
contents vary. If you want to keep the token information between calls to
`_lexer_next` you need to copy it.

Then finish things up with `lexer_done`

```
void   lex_demo( void)
{
   struct lexer        l;
   struct lexer_token  *t;

   lexer_init( &l, "/* comment */\nint main() { return( 0); }\n", -1);

   do
   {
      _lexer_next( &l);
      t = _lexer_get_token( l);
      printf( "%d\n", (int) _lexer_token_get_code( t));
   }
   while( ! _lexer_is_eof( &l));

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
   printf( "%d\n", (int) _lexer_token_get_code( t));
}


void   lex_demo( void)
{
   struct lexer   l;

   lexer_init( &l, "/* comment */\nint main() { return( 0); }\n", -1);
   _lexer_set_callback( &l, callback, NULL, 0);
   lexer_loop( &l);
   lexer_done( &l);
}
```

The lexer token looks like this:

```
struct lexer_token
{
   lexer_code_t            code;
   struct lexer_rangearray   ranges;
   uintptr_t                 extra_newlines;  // only valid for lexer_ignored/multiline
};
```

The text that was tokenized is remembered in **ranges**. The token is given in
the **code**.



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
