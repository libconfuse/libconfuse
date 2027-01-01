/* Test cfg_include when called from a buffer
 */

#include <string.h>
#include "check_confuse.h"

/* reuse suite_dup.c profile so that a.conf could be used for testing */
cfg_opt_t sec_opts[] = {
	CFG_INT("a", 1, CFGF_NONE),
	CFG_INT("b", 2, CFGF_NONE),
	CFG_STR_LIST("list", "{}", CFGF_NONE),
	CFG_END()
};

cfg_opt_t opts[] = {
	CFG_SEC("sec", sec_opts, CFGF_MULTI | CFGF_TITLE),
	CFG_FUNC("include", &cfg_include),
	CFG_END()
};

/* a section that can hold an include() */
cfg_opt_t inc_opts[] = {
	CFG_FUNC("include", &cfg_include),
	CFG_INT("a", 1, CFGF_NONE),
	CFG_END()
};

cfg_opt_t reopen_opts[] = {
	CFG_SEC("sec", inc_opts, CFGF_MULTI | CFGF_TITLE),
	CFG_END()
};

static void ignore_error(cfg_t *cfg, const char *fmt, va_list ap)
{
	(void)cfg;
	(void)fmt;
	(void)ap;
}

int main(void)
{
	char *buf = "include (\"" SRC_DIR "/a.conf\")\n";
	int i;
	cfg_t *cfg = cfg_init(opts, CFGF_NONE);

	fail_unless(cfg);
	fail_unless(cfg_parse_buf(cfg, buf) == CFG_SUCCESS);
	fail_unless(cfg_size(cfg, "sec") == 1);
	fail_unless(cfg_getint(cfg, "sec|a") == 5);
	fail_unless(cfg_getint(cfg, "sec|b") == 2);
	cfg_free(cfg);

	/* A directory is not a configuration file */
	cfg = cfg_init(opts, CFGF_NONE);
	fail_unless(cfg);
	cfg_set_error_function(cfg, ignore_error);
	fail_unless(cfg_parse_buf(cfg, "include (\"" SRC_DIR "\")\n") == CFG_PARSE_ERROR);
	fail_unless(cfg_parse(cfg, SRC_DIR) == CFG_FILE_ERROR);
	cfg_free(cfg);

	/* An error in an included file must not wear out include(), PR #193 */
	for (i = 0; i < 20; i++) {
		cfg = cfg_init(opts, CFGF_NONE);
		fail_unless(cfg);
		cfg_set_error_function(cfg, ignore_error);
		fail_unless(cfg_parse_buf(cfg, "include (\"" SRC_DIR "/bad.conf\")\n") == CFG_PARSE_ERROR);
		fail_unless(strcmp(cfg->filename, "[buf]") == 0);
		cfg_free(cfg);
	}
	cfg = cfg_init(opts, CFGF_NONE);
	fail_unless(cfg);
	fail_unless(cfg_parse_buf(cfg, buf) == CFG_SUCCESS);
	cfg_free(cfg);

	/* An included file may replace the section that includes it, an error
	 * after that must not touch the freed section */
	cfg = cfg_init(reopen_opts, CFGF_NONE);
	fail_unless(cfg);
	cfg_set_error_function(cfg, ignore_error);
	fail_unless(cfg_parse_buf(cfg, "sec \"a\" { include (\"" SRC_DIR "/reopen.conf\")\n") == CFG_PARSE_ERROR);
	fail_unless(strcmp(cfg->filename, "[buf]") == 0);
	fail_unless(cfg_size(cfg, "sec") == 1);
	cfg_free(cfg);

	/* Syntax error in the argument list */
	cfg = cfg_init(opts, CFGF_NONE);
	fail_unless(cfg);
	cfg_set_error_function(cfg, ignore_error);
	fail_unless(cfg_parse_buf(cfg, "include (\"a\" \"b\")\n") == CFG_PARSE_ERROR);
	cfg_free(cfg);

	return 0;
}
