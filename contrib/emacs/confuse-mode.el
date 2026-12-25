;;; confuse-mode.el --- Major mode for libConfuse configuration files -*- lexical-binding: t -*-

;; URL: https://github.com/libconfuse/libconfuse
;; Keywords: languages
;; Version: 1.0
;; Package-Requires: ((emacs "24.3"))
;; SPDX-License-Identifier: ISC

;;; Commentary:

;; Syntax highlighting, comment handling and indentation for files read
;; with libConfuse.  Option names are set by each application, so they
;; are recognized by position: a word before = or += is an option, a
;; word before ( is a function, and a word before { is a section.
;;
;; libConfuse files have no extension of their own.  This mode claims
;; .cfg and .conf, see the end of the file.  To use it for one file
;; only, put this on its first line instead:
;;
;;     # -*- mode: confuse -*-

;;; Code:

(defgroup confuse nil
  "Major mode for libConfuse configuration files."
  :group 'languages)

(defcustom confuse-indent-offset 4
  "Indentation of the contents of a section or a list."
  :type 'integer
  :safe #'integerp)

(defvar confuse-mode-syntax-table
  (let ((table (make-syntax-table)))
    ;; # and // run to the end of the line, /* */ may span lines
    (modify-syntax-entry ?#  "< b" table)
    (modify-syntax-entry ?/  ". 124b" table)
    (modify-syntax-entry ?*  ". 23" table)
    (modify-syntax-entry ?\n "> b" table)
    (modify-syntax-entry ?\" "\"" table)
    (modify-syntax-entry ?'  "\"" table)
    (modify-syntax-entry ?\\ "\\" table)
    ;; Unquoted values are often paths, addresses and host names
    (dolist (c '(?_ ?- ?. ?: ?$ ?@ ?~))
      (modify-syntax-entry c "_" table))
    table)
  "Syntax table for `confuse-mode'.")

(defconst confuse--word "[^][:space:]\n\"'#={}(),+[]+"
  "Regexp matching an unquoted libConfuse word.")

(defvar confuse-font-lock-keywords
  `(;; ${VAR} and ${VAR:-default}, also inside double-quoted strings
    ("\\${[^}\n]*}" 0 font-lock-preprocessor-face t)
    ;; function(...)
    (,(concat "\\(" confuse--word "\\)[ \t]*(") 1 font-lock-function-name-face)
    ;; option = value, option += value
    (,(concat "\\(" confuse--word "\\)[ \t]*\\+?=") 1 font-lock-variable-name-face)
    ;; section {, section title {, section "title" {
    (,(concat "^[ \t]*\\(" confuse--word "\\)[ \t]*"
              "\\(?:\"[^\"\n]*\"[ \t]*\\|'[^'\n]*'[ \t]*\\|" confuse--word "[ \t]*\\)?{")
     1 font-lock-type-face)
    (,(concat "\\_<" (regexp-opt '("true" "false" "yes" "no" "on" "off")) "\\_>")
     0 font-lock-constant-face)
    ("\\_<[-+]?\\(?:0x[[:xdigit:]]+\\|0b[01]+\\|[0-9]+\\(?:\\.[0-9]*\\)?\\(?:[eE][-+]?[0-9]+\\)?\\|\\.[0-9]+\\(?:[eE][-+]?[0-9]+\\)?\\)\\_>"
     0 font-lock-constant-face))
  "Font lock keywords for `confuse-mode'.")

(defun confuse-indent-line ()
  "Indent the current line by its nesting in braces and brackets."
  (interactive)
  (let* ((ppss (save-excursion (syntax-ppss (line-beginning-position))))
         (depth (car ppss))
         (indent (cond
                  ;; leave multi-line strings alone
                  ((nth 3 ppss) nil)
                  ;; line up the stars of a block comment
                  ((nth 4 ppss)
                   (save-excursion
                     (goto-char (nth 8 ppss))
                     (1+ (current-column))))
                  (t
                   (save-excursion
                     (back-to-indentation)
                     (when (looking-at "[]})]")
                       (setq depth (1- depth))))
                   (* confuse-indent-offset (max depth 0))))))
    (when indent
      (if (<= (current-column) (current-indentation))
          (indent-line-to indent)
        (save-excursion (indent-line-to indent))))))

;;;###autoload
(define-derived-mode confuse-mode prog-mode "Confuse"
  "Major mode for editing libConfuse configuration files."
  (setq-local comment-start "# ")
  (setq-local comment-end "")
  (setq-local comment-start-skip "\\(?:#+\\|//+\\|/\\*+\\)[ \t]*")
  (setq-local indent-line-function #'confuse-indent-line)
  (setq-local font-lock-defaults '(confuse-font-lock-keywords nil t)))

;;;###autoload
(add-to-list 'auto-mode-alist '("\\.\\(?:cfg\\|conf\\)\\'" . confuse-mode))

(provide 'confuse-mode)

;;; confuse-mode.el ends here
