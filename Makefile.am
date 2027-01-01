## Process this file with automake to produce Makefile.in

CLEANFILES       = *~ '\#*\#'
pkgconfigdir     = $(libdir)/pkgconfig
pkgconfig_DATA   = libconfuse.pc
doc_DATA         = README.md AUTHORS LICENSE ChangeLog.md
EXTRA_DIST       = README.md LICENSE ChangeLog.md libconfuse.spec.in libconfuse.spec
EXTRA_DIST      += contrib/README.md
EXTRA_DIST      += contrib/emacs/confuse-mode.el
EXTRA_DIST      += contrib/vim/ftdetect/confuse.vim
EXTRA_DIST      += contrib/vim/ftplugin/confuse.vim
EXTRA_DIST      += contrib/vim/syntax/confuse.vim
EXTRA_DIST      += contrib/vscode/package.json
EXTRA_DIST      += contrib/vscode/language-configuration.json
EXTRA_DIST      += contrib/vscode/syntaxes/confuse.tmLanguage.json
EXTRA_DIST      += windows/mingw/README.TXT

EXAMPLES         =
if ENABLE_EXAMPLES
  EXAMPLES      += examples
endif
SUBDIRS          = m4 po src $(EXAMPLES) tests doc

rpm: Makefile
	@$(MAKE) dist
	@rpmbuild -ta --clean $(distdir).tar.gz
