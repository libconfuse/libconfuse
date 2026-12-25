Editor support
==============

Syntax highlighting for libConfuse configuration files.  The files are
not installed, copy the ones for your editor into place.

Option names are defined by each application, so the editors cannot know
them.  They go by position instead: a word before `=` or `+=` is an
option, a word before `(` is a function, and a word before `{` is a
section.  Comments, strings, `${VAR}`, numbers, and booleans are
highlighted as such.

libConfuse files have no file extension of their own.  All three claim
`*.cfg` and `*.conf`, which other formats use as well.  Each section
below says how to narrow that down.


Vim and Neovim
--------------

Copy the contents of `vim/` to `~/.vim/`, or to `~/.config/nvim/` for
Neovim:

    cp -r contrib/vim/* ~/.vim/

To use it for some files only, skip `ftdetect/confuse.vim` and add your
own pattern to `~/.vimrc`:

    au BufNewFile,BufRead /etc/myapp/*.conf set filetype=confuse

Or add a modeline to the file itself:

    # vim: ft=confuse


Emacs
-----

Put `emacs/confuse-mode.el` in a directory on your `load-path` and add
to your init file:

    (require 'confuse-mode)

To use it for some files only, replace the `auto-mode-alist` entry at
the end of `confuse-mode.el` with your own, or put this on the first
line of the file:

    # -*- mode: confuse -*-

The indentation step is set with `confuse-indent-offset`, default 4.


Visual Studio Code
------------------

Copy `vscode/` to your extensions directory and restart the editor:

    cp -r contrib/vscode ~/.vscode/extensions/libconfuse

To use it for some files only, remove the `extensions` list from
`package.json` and set the association in `settings.json`:

    "files.associations": { "myapp.conf": "confuse" }

`vscode/syntaxes/confuse.tmLanguage.json` is a TextMate grammar and can
be used on its own with other editors that read that format.
