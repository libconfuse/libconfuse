" libConfuse files have no extension of their own, .cfg and .conf are
" the common ones.  Both belong to other file types in Vim, so this
" takes them over.  Narrow the pattern if that is too much, e.g. to
" /etc/myapp/*.conf, or drop this file and use a modeline instead:
"
"     # vim: ft=confuse
au BufNewFile,BufRead *.cfg,*.conf set filetype=confuse
