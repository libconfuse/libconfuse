# Doxygen input filter for the markdown pages.  GitHub alerts, such as
# "> [!NOTE]", are unknown to older versions of Doxygen, e.g. 1.9.8,
# which print the tag as text, so turn them into the matching Doxygen
# command.  Lines are kept one to one.
/^> \[!(NOTE|TIP|IMPORTANT|WARNING|CAUTION)\]/ {
	cmd = "\\note"
	if ($0 ~ /TIP/)       cmd = "\\remark"
	if ($0 ~ /IMPORTANT/) cmd = "\\attention"
	if ($0 ~ /WARNING/)   cmd = "\\warning"
	if ($0 ~ /CAUTION/)   cmd = "\\warning"
	alert = 1
	print cmd
	next
}
alert && /^>/ {
	sub(/^> ?/, "")
	print
	next
}
{
	alert = 0
	print
}
