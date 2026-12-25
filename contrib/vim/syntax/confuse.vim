" Vim syntax file
" Language:    libConfuse configuration file
" Maintainer:  The libConfuse project
" URL:         https://github.com/libconfuse/libconfuse
" License:     ISC

if exists("b:current_syntax")
  finish
endif

let s:cpo_save = &cpo
set cpo&vim

syn case match

syn keyword confuseTodo     contained TODO FIXME XXX NOTE
syn match   confuseComment  "#.*$" contains=confuseTodo,@Spell
syn match   confuseComment  "//.*$" contains=confuseTodo,@Spell
syn region  confuseComment  start="/\*" end="\*/" contains=confuseTodo,@Spell

" Double-quoted strings take escapes and ${VAR}, single-quoted are literal
syn match   confuseEscape   contained "\\\%(x\x\{1,2}\|\o\{1,3}\|.\|$\)"
syn match   confuseEnv      "\${[^}]*}"
syn region  confuseString   start=+"+ skip=+\\.+ end=+"+ contains=confuseEscape,confuseEnv,@Spell
syn region  confuseString   start=+'+ skip=+\\'+ end=+'+ contains=@Spell

syn match   confuseNumber   "\%(^\|[^[:alnum:]_.:/-]\)\@1<=[-+]\=\%(0x\x\+\|0b[01]\+\|\d\+\)\%([[:alnum:]_.:/-]\)\@!"
syn match   confuseFloat    "\%(^\|[^[:alnum:]_.:/-]\)\@1<=[-+]\=\%(\d\+\.\d*\|\.\d\+\)\%([eE][-+]\=\d\+\)\=\%([[:alnum:]_.:/-]\)\@!"
syn match   confuseFloat    "\%(^\|[^[:alnum:]_.:/-]\)\@1<=[-+]\=\d\+[eE][-+]\=\d\+\%([[:alnum:]_.:/-]\)\@!"

syn match   confuseBoolean  "\c\%(^\|[^[:alnum:]_.:/-]\)\@1<=\%(true\|false\|yes\|no\|on\|off\)\%([[:alnum:]_.:/-]\)\@!"

" Option names are set by the application, so go by position instead:
" a word before = or += is an option, before ( a function, and before
" { or a title a section.
syn match   confuseOption   "[^[:space:]"'#={}(),+]\+\ze\s*+\=="
syn match   confuseFunction "[^[:space:]"'#={}(),+]\+\ze\s*("
syn match   confuseSection  "^\s*\zs[^[:space:]"'#={}(),+]\+\ze\s*\%({\|\"[^\"]*\"\s*{\|'[^']*'\s*{\|[^[:space:]"'#={}(),+]\+\s*{\)"

syn match   confuseOperator "+\=="
syn match   confuseDelimiter "[{}()\[\],]"

hi def link confuseTodo      Todo
hi def link confuseComment   Comment
hi def link confuseString    String
hi def link confuseEscape    SpecialChar
hi def link confuseEnv       PreProc
hi def link confuseNumber    Number
hi def link confuseFloat     Float
hi def link confuseBoolean   Boolean
hi def link confuseOption    Identifier
hi def link confuseFunction  Function
hi def link confuseSection   Structure
hi def link confuseOperator  Operator
hi def link confuseDelimiter Delimiter

let b:current_syntax = "confuse"

let &cpo = s:cpo_save
unlet s:cpo_save
