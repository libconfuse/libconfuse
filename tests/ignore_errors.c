/* Test CFGF_IGNORE_ERRORS: an invalid value is reported, the option
 * keeps its default and parsing continues.  Syntax errors remain fatal.
 */

#include <string.h>
#include "check_confuse.h"

static int errors;

static void errfunc(cfg_t *cfg, const char *fmt, va_list ap)
{
	(void)cfg;
	(void)fmt;
	(void)ap;
	errors++;
}

static int parse_color(cfg_t *cfg, cfg_opt_t *opt, const char *value, void *result)
{
	if (!strcmp(value, "red"))
		*(long int *)result = 1;
	else if (!strcmp(value, "blue"))
		*(long int *)result = 2;
	else {
		cfg_error(cfg, "invalid color '%s' for option '%s'", value, cfg_opt_name(opt));
		return -1;
	}

	return 0;
}

static int validate_level(cfg_t *cfg, cfg_opt_t *opt)
{
	if (cfg_opt_getnint(opt, cfg_opt_size(opt) - 1) > 10) {
		cfg_error(cfg, "option '%s' must be 10 or less", cfg_opt_name(opt));
		return -1;
	}

	return 0;
}

static long int simple = 4;

static cfg_t *init(cfg_flag_t flags)
{
	static cfg_opt_t sec_opts[] = {
		CFG_INT("num", 3, CFGF_NONE),
		CFG_STR("str", "none", CFGF_NONE),
		CFG_END()
	};
	static cfg_opt_t opts[] = {
		CFG_INT("count", 5, CFGF_NONE),
		CFG_STR("name", "unset", CFGF_NONE),
		CFG_BOOL("verbose", cfg_false, CFGF_NONE),
		CFG_FLOAT("ratio", 0.5, CFGF_NONE),
		CFG_INT_LIST("ports", "{80, 443}", CFGF_NONE),
		CFG_INT_LIST("empty", NULL, CFGF_NONE),
		CFG_INT_CB("color", 1, CFGF_NONE, parse_color),
		CFG_INT("level", 2, CFGF_NONE),
		CFG_INT("nodef", 0, CFGF_NODEFAULT),
		CFG_INT_LIST("levels", "{99}", CFGF_NONE),
		CFG_SIMPLE_INT("simple", &simple),
		CFG_SEC("sec", sec_opts, CFGF_NONE),
		CFG_INT("last", 0, CFGF_NONE),
		CFG_END()
	};
	cfg_t *cfg;

	cfg = cfg_init(opts, flags);
	fail_unless(cfg != NULL);
	cfg_set_error_function(cfg, errfunc);
	cfg_set_validate_func(cfg, "level", validate_level);
	cfg_set_validate_func(cfg, "levels", validate_level);
	cfg_set_validate_func(cfg, "simple", validate_level);
	simple = 4;
	errors = 0;

	return cfg;
}

static void check_defaults(cfg_t *cfg)
{
	fail_unless(cfg_getint(cfg, "count") == 5);
	fail_unless(cfg_getbool(cfg, "verbose") == cfg_false);
	fail_unless(cfg_getfloat(cfg, "ratio") == 0.5);
	fail_unless(cfg_size(cfg, "ports") == 2);
	fail_unless(cfg_getnint(cfg, "ports", 0) == 80);
	fail_unless(cfg_getnint(cfg, "ports", 1) == 443);
	fail_unless(cfg_size(cfg, "empty") == 0);
	fail_unless(cfg_getint(cfg, "color") == 1);
	fail_unless(cfg_getint(cfg, "level") == 2);
	fail_unless(cfg_size(cfg, "nodef") == 0);
	fail_unless(cfg_getint(cfg, "sec|num") == 3);
}

/* Without the flag the first invalid value ends the parse */
static void test_default_is_fatal(void)
{
	cfg_t *cfg = init(CFGF_NONE);

	fail_unless(cfg_parse_buf(cfg, "verbose = 42\nlast = 1\n") == CFG_PARSE_ERROR);
	fail_unless(errors == 1);
	fail_unless(cfg_getint(cfg, "last") == 0);
	cfg_free(cfg);
}

static void test_skip_invalid(void)
{
	static const char *buf =
		"count = abc\n"
		"name = \"ok\"\n"
		"verbose = 42\n"
		"ratio = high\n"
		"ports = {1, x, 3}\n"
		"empty = {1, 2, y}\n"
		"color = green\n"
		"level = 99\n"
		"nodef = zz\n"
		"sec {\n"
		"  num = 0xZZ\n"
		"  str = \"ok\"\n"
		"}\n"
		"last = 1\n";
	cfg_t *cfg = init(CFGF_IGNORE_ERRORS);

	fail_unless(cfg_parse_buf(cfg, buf) == CFG_PARSE_ERROR);
	fail_unless(errors == 9);

	check_defaults(cfg);
	fail_unless(!strcmp(cfg_getstr(cfg, "name"), "ok"));
	fail_unless(!strcmp(cfg_getstr(cfg, "sec|str"), "ok"));
	fail_unless(cfg_getint(cfg, "last") == 1);

	/* A skipped option does not count as set by the file */
	fail_unless(!(cfg_getopt(cfg, "count")->flags & CFGF_MODIFIED));
	fail_unless(cfg_getopt(cfg, "name")->flags & CFGF_MODIFIED);

	cfg_free(cfg);
}

/* All the ways a list can go wrong */
static void test_lists(void)
{
	static const char *buf =
		"ports = x\n"
		"last = 1\n"
		"ports = {x, 2}\n"
		"last = 2\n"
		"ports = {1, x,}\n"
		"last = 3\n"
		"ports += {8080, x}\n"
		"last = 4\n";
	cfg_t *cfg = init(CFGF_IGNORE_ERRORS);

	fail_unless(cfg_parse_buf(cfg, buf) == CFG_PARSE_ERROR);
	fail_unless(errors == 4);
	check_defaults(cfg);
	fail_unless(cfg_getint(cfg, "last") == 4);
	cfg_free(cfg);

	cfg = init(CFGF_IGNORE_ERRORS | CFGF_JSON_LISTS);
	fail_unless(cfg_parse_buf(cfg, "ports = [1, x, 3]\nlast = 1\n") == CFG_PARSE_ERROR);
	fail_unless(errors == 1);
	check_defaults(cfg);
	fail_unless(cfg_getint(cfg, "last") == 1);
	cfg_free(cfg);
}

/* A later valid value replaces the default as usual */
static void test_set_after_skip(void)
{
	cfg_t *cfg = init(CFGF_IGNORE_ERRORS);

	fail_unless(cfg_parse_buf(cfg, "count = abc\ncount = 7\nports = {x}\nports = {22}\n") == CFG_PARSE_ERROR);
	fail_unless(errors == 2);
	fail_unless(cfg_getint(cfg, "count") == 7);
	fail_unless(cfg_size(cfg, "ports") == 1);
	fail_unless(cfg_getnint(cfg, "ports", 0) == 22);
	cfg_free(cfg);
}

/* The reset must not trip over a default its own validcb rejects */
static void test_default_not_validated(void)
{
	cfg_t *cfg = init(CFGF_IGNORE_ERRORS);

	fail_unless(cfg_parse_buf(cfg, "levels = {1, x}\nlevels += {50}\nlast = 1\n") == CFG_PARSE_ERROR);
	fail_unless(errors == 2);
	fail_unless(cfg_size(cfg, "levels") == 1);
	fail_unless(cfg_getnint(cfg, "levels", 0) == 99);
	fail_unless(cfg_getint(cfg, "last") == 1);
	cfg_free(cfg);
}

/* A simple option is written before it is validated, so a rejected
 * value cannot be skipped.  A value that fails to convert can. */
static void test_simple(void)
{
	cfg_t *cfg = init(CFGF_IGNORE_ERRORS);

	fail_unless(cfg_parse_buf(cfg, "simple = abc\nlast = 1\n") == CFG_PARSE_ERROR);
	fail_unless(errors == 1);
	fail_unless(simple == 4);
	fail_unless(cfg_getint(cfg, "last") == 1);

	fail_unless(cfg_parse_buf(cfg, "simple = 99\nlast = 2\n") == CFG_PARSE_ERROR);
	fail_unless(cfg_getint(cfg, "last") == 1);
	cfg_free(cfg);
}

static void test_syntax_error_is_fatal(void)
{
	cfg_t *cfg = init(CFGF_IGNORE_ERRORS);

	fail_unless(cfg_parse_buf(cfg, "count = 1\nname \"x\"\nlast = 1\n") == CFG_PARSE_ERROR);
	fail_unless(errors == 1);
	fail_unless(cfg_getint(cfg, "count") == 1);
	fail_unless(cfg_getint(cfg, "last") == 0);
	cfg_free(cfg);
}

/* A clean file is a success, also right after a file with errors */
static void test_clean(void)
{
	cfg_t *cfg = init(CFGF_IGNORE_ERRORS);

	fail_unless(cfg_parse_buf(cfg, "count = abc\n") == CFG_PARSE_ERROR);
	fail_unless(cfg_parse_buf(cfg, "count = 9\nports = {1, 2, 3}\n") == CFG_SUCCESS);
	fail_unless(errors == 1);
	fail_unless(cfg_getint(cfg, "count") == 9);
	fail_unless(cfg_size(cfg, "ports") == 3);
	cfg_free(cfg);
}

int main(void)
{
	test_default_is_fatal();
	test_skip_invalid();
	test_lists();
	test_set_after_skip();
	test_default_not_validated();
	test_simple();
	test_syntax_error_is_fatal();
	test_clean();

	return 0;
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */
