#!/bin/sh
#
# Extract the latest release entry from ChangeLog.md and unwrap lines
# for GitHub's release page, which keeps the line breaks of the source.
#
# Usage: doc/mkrel.sh < ChangeLog.md > release.md
#
# Kept as is: headings, tables, fenced and indented code blocks, lines
# ending in two spaces.  Joined: wrapped lines of a paragraph, list
# item, at any level, or blockquote.  Link definitions the entry uses,
# e.g., [v3.4], are appended from the end of the file.
#

awk '
function flush()
{
	if (buf != "")
		out(buf)
	buf = ""
}

# Blank lines are held back, so none trail the entry
function out(line)
{
	if (pend && printed)
		print ""
	pend = 0
	printed = 1
	print line
	text = text line "\n"
}

/^\[[^]]+\]:[ \t]/ {
	label = $0
	sub(/\]:.*/, "]", label)
	defs[++ndefs] = $0
	labels[ndefs] = label
	next
}

/^-----*$/ {
	section++
	next
}

section != 1 {
	prev = $0
	next
}

# The title of the next entry sits on the line before its underline
{
	line = prev
	prev = $0
	if (!started++)
		next
	$0 = line
	entry()
}

function entry(    quote, body)
{
	if (/^ *```/) {
		flush()
		out($0)
		fence = !fence
		return
	}
	if (fence) {
		out($0)
		return
	}

	if (/^[ \t]*$/) {
		flush()
		pend = 1
		blanks = 1
		code = 0
		return
	}

	if (code) {
		out($0)
		return
	}
	if (blanks && !list && /^    /) {
		flush()
		out($0)
		code = 1
		blanks = 0
		return
	}

	quote = ""
	body = $0
	if (match(body, /^>+ ?/)) {
		quote = substr(body, 1, RLENGTH)
		body = substr(body, RLENGTH + 1)
	}

	# An empty quote line, or an alert like [!NOTE], stands alone
	if (quote != "" && (body == "" || body ~ /^\[!/)) {
		flush()
		out($0)
		alone = 1
		blanks = 0
		return
	}

	if (body ~ /^#/ || body ~ /^ *\|/) {
		flush()
		out($0)
		alone = 1
		list = 0
		blanks = 0
		return
	}

	if (body ~ /^ *([-*+]|[0-9]+[.)]) /) {
		flush()
		buf = $0
		list = 1
	} else if (buf == "" || blanks || alone || brk || quote != bufquote) {
		flush()
		buf = $0
		if (body !~ /^ /)
			list = 0
	} else {
		sub(/^[ \t]+/, "", body)
		buf = buf " " body
	}

	bufquote = quote
	blanks = 0
	alone = 0
	brk = /  $/
}

END {
	if (section == 1 && started) {
		$0 = prev
		entry()
	}
	flush()
	pend = 1
	for (i = 1; i <= ndefs; i++) {
		if (index(text, labels[i]))
			out(defs[i])
	}
}
'
