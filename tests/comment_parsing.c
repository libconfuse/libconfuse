#include "check_confuse.h"
#include <stdio.h>
#include <string.h>

static void ignore_error(cfg_t *cfg, const char *fmt, va_list ap)
{
	(void)cfg;
	(void)fmt;
	(void)ap;
}

/*
 * Regression test for issue #150: a comment must be accepted anywhere
 * between two tokens -- inside a list and inline (C-style) -- not only
 * where an option name is expected.
 */
int main(void)
{
	cfg_opt_t opts[] = {
		CFG_STR_LIST("targets", 0, CFGF_NONE),
		CFG_STR("foo", "default", CFGF_NONE),
		CFG_END()
	};
	cfg_t *cfg;
	int rc;

	/* The exact example from the issue, with all three comment styles */
	cfg = cfg_init(opts, CFGF_NONE);
	fail_unless(cfg);
	rc = cfg_parse_buf(cfg,
			   "targets = {\n"
			   "    \"Life\", # hash comment\n"
			   "    \"Universe\",  // c++ comment\n"
			   "    \"Everything\" /* block comment */\n"
			   "}\n");
	fail_unless(rc == CFG_SUCCESS);
	fail_unless(cfg_size(cfg, "targets") == 3);
	fail_unless(strcmp(cfg_getnstr(cfg, "targets", 0), "Life") == 0);
	fail_unless(strcmp(cfg_getnstr(cfg, "targets", 1), "Universe") == 0);
	fail_unless(strcmp(cfg_getnstr(cfg, "targets", 2), "Everything") == 0);
	cfg_free(cfg);

	/* Inline block comments around the '=' sign and before the value */
	cfg = cfg_init(opts, CFGF_NONE);
	fail_unless(cfg);
	rc = cfg_parse_buf(cfg, "foo /* here */ = /* and here */ \"bar\"\n");
	fail_unless(rc == CFG_SUCCESS);
	fail_unless(strcmp(cfg_getstr(cfg, "foo"), "bar") == 0);
	cfg_free(cfg);

	/* An unterminated comment is an error, and the next parse is unaffected */
	cfg = cfg_init(opts, CFGF_NONE);
	fail_unless(cfg);
	cfg_set_error_function(cfg, ignore_error);
	fail_unless(cfg_parse_buf(cfg, "foo = \"bar\"\n/* no end") == CFG_PARSE_ERROR);
	fail_unless(cfg_parse_buf(cfg, "foo = \"baz\"\n") == CFG_SUCCESS);
	fail_unless(strcmp(cfg_getstr(cfg, "foo"), "baz") == 0);
	cfg_free(cfg);

	/* Comment right after the opening brace and between value and comma */
	cfg = cfg_init(opts, CFGF_NONE);
	fail_unless(cfg);
	rc = cfg_parse_buf(cfg,
			   "targets = { # leading\n"
			   "    \"a\" /* mid */, \"b\"\n"
			   "}\n");
	fail_unless(rc == CFG_SUCCESS);
	fail_unless(cfg_size(cfg, "targets") == 2);
	cfg_free(cfg);

	/* Same list comments still parse with CFGF_COMMENTS enabled */
	cfg = cfg_init(opts, CFGF_COMMENTS);
	fail_unless(cfg);
	rc = cfg_parse_buf(cfg,
			   "targets = {\n"
			   "    \"a\", # c\n"
			   "    \"b\"\n"
			   "}\n");
	fail_unless(rc == CFG_SUCCESS);
	fail_unless(cfg_size(cfg, "targets") == 2);
	cfg_free(cfg);

	/*
	 * Regression test for issue #187: an empty comment -- no bytes
	 * after the introducer -- must not crash with CFGF_COMMENTS
	 * enabled.  The lexer returned CFGT_COMMENT with a NULL value, so
	 * cfg_parse_internal() then called strdup(NULL).
	 */
	{
		const char *empty[] = {
			"#", "//", "/**/", "/* */", "###", "////", NULL
		};
		int i;

		for (i = 0; empty[i]; i++) {
			cfg = cfg_init(opts, CFGF_COMMENTS);
			fail_unless(cfg);
			fail_unless(cfg_parse_buf(cfg, empty[i]) == CFG_SUCCESS);
			cfg_free(cfg);
		}
	}

	/* An empty comment after a completed value must also be fine */
	cfg = cfg_init(opts, CFGF_COMMENTS);
	fail_unless(cfg);
	fail_unless(cfg_parse_buf(cfg, "foo = \"bar\" #\n") == CFG_SUCCESS);
	fail_unless(strcmp(cfg_getstr(cfg, "foo"), "bar") == 0);
	cfg_free(cfg);

	return 0;
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */
