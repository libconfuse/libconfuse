/* A section named "root", like the context cfg_init() returns, must
 * not be taken for it when the section is freed during a parse.
 */

#include "check_confuse.h"

static cfg_opt_t sub_opts[] = {
	CFG_STR_LIST("list", "{default}", CFGF_NONE),
	CFG_INT("num", 0, CFGF_NONE),
	CFG_END()
};

static cfg_opt_t dup_opts[] = {
	CFG_SEC("root", sub_opts, CFGF_MULTI | CFGF_TITLE),
	CFG_INT("after", 0, CFGF_NONE),
	CFG_END()
};

static cfg_opt_t drop_opts[] = {
	CFG_SEC("root", sub_opts, CFGF_DEPRECATED | CFGF_DROP),
	CFG_INT("after", 0, CFGF_NONE),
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
	cfg_t *cfg;

	/* The second section replaces, and frees, the first */
	cfg = cfg_init(dup_opts, CFGF_NONE);
	fail_unless(cfg);
	fail_unless(cfg_parse_buf(cfg, "root \"t\" { num = 1 }\n"
				       "root \"t\" { num = 2 }\n"
				       "after = 3\n") == CFG_SUCCESS);
	fail_unless(cfg_size(cfg, "root") == 1);
	fail_unless(cfg_getint(cfg, "root|num") == 2);
	fail_unless(cfg_getint(cfg, "after") == 3);
	cfg_free(cfg);

	/* A dropped section is freed before the next token is handled */
	cfg = cfg_init(drop_opts, CFGF_NONE);
	fail_unless(cfg);
	cfg_set_error_function(cfg, ignore_error);
	fail_unless(cfg_parse_buf(cfg, "root { num = 1 }\nafter = 3\n") == CFG_SUCCESS);
	fail_unless(cfg_getint(cfg, "after") == 3);
	cfg_free(cfg);

	return 0;
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */
