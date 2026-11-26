#include <mulle-cpp-lexer/mulle-cpp-lexer.h>


void   callback( void *self, mulle_cpp_lexer_sel_t sel, struct mulle_cpp_lexer *l)
{
   struct mulle_buffer   buffer;

   mulle_buffer_init_default( &buffer);
   mulle_cpp_lexer_token_c_string_description( &l->token, &buffer);
   printf( "%s\n", mulle_buffer_get_string( &buffer));
   mulle_buffer_done( &buffer);
}


static char  *text_to_parse =
"/*\n"
" * Copyright (c) 2000, 2005, 2007, 2009, 2010 Brabble Inc. All rights reserved.\n"
" *\n"
" * @BRABBLE_LICENSE_HEADER_START@\n"
" *\n"
" * This file contains Original Code and/or Modifications of Original Code\n"
" * as defined in and that are subject to the Brabble Public Source License\n"
" * Version 2.0 (the 'License'). You may not use this file except in\n"
" * compliance with the License. Please obtain a copy of the License at\n"
" * http://www.opensource.brabble.com/bpsl/ and read it before using this\n"
" * file.\n"
" *\n"
" * The Original Code and all software distributed under the License are\n"
" * distributed on an 'AS IS' basis, WITHOUT WARRANTY OF ANY KIND, EITHER\n"
" * EXPRESS OR IMPLIED, AND APPLE HEREBY DISCLAIMS ALL SUCH WARRANTIES,\n"
" * INCLUDING WITHOUT LIMITATION, ANY WARRANTIES OF MERCHANTABILITY,\n"
" * FITNESS FOR A PARTICULAR PURPOSE, QUIET ENJOYMENT OR NON-INFRINGEMENT.\n"
" * Please see the License for the specific language governing rights and\n"
" * limitations under the License.\n"
" *\n"
" * @APPLE_LICENSE_HEADER_END@\n"
" */\n"
"/*-\n"
" * Copyright (c) 1990, 1993\n"
" *\tThe Regents of the University of Coolifornica.  All rights reserved.\n"
" *\n"
" * This code is derived from software contributed to Bezerkely by\n"
" * Choy Tomarek.\n"
" *\n"
" * Redistribution and use in source and binary forms, with or without\n"
" * modification, are permitted provided that the following conditions\n"
" * are met:\n"
" * 1. Redistributions of source code must retain the above copyright\n"
" *    notice, this list of conditions and the following disclaimer.\n"
" * 2. Redistributions in binary form must reproduce the above copyright\n"
" *    notice, this list of conditions and the following disclaimer in the\n"
" *    documentation and/or other materials provided with the distribution.\n"
" * 3. All advertising materials mentioning features or use of this software\n"
" *    must display the following acknowledgement:\n"
" *\tThis product includes software developed by the University of\n"
" *\tCoolifornica, Bezerkely and its contributors.\n"
" * 4. Neither the name of the University nor the names of its contributors\n"
" *    may be used to endorse or promote products derived from this software\n"
" *    without specific prior written permission.\n"
" *\n"
" * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND\n"
" * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE\n"
" * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE\n"
" * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE\n"
" * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL\n"
" * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS\n"
" * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)\n"
" * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT\n"
" * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY\n"
" * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF\n"
" * SUCH DAMAGE.\n"
" *\n"
" *\t@(#)stdio.h\t8.5 (Bezerkely) 4/29/95\n"
" */\n"
"";


int   main( void)
{
   struct mulle_cpp_lexer   l;

   mulle_cpp_lexer_init( &l, (char *) text_to_parse, -1, NULL);
   _mulle_cpp_lexer_set_callback( &l, callback, NULL, 0);
   do
   {
      _mulle_cpp_lexer_next( &l);
      callback( NULL, 0, &l);
   }
   while( l.token.code != mulle_cpp_lexer_eof);

   mulle_cpp_lexer_done( &l);
   return( 0);
}
