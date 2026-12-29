/* Check that double quotes gets escaped when printing the config with
 * cfg_print. Also backslashes and dollar signs need to be escaped.
 */

#include <stdio.h>
#include <string.h>

#include "check_confuse.h"

cfg_opt_t opts[] = {
	CFG_STR("parameter", NULL, CFGF_NONE),
	CFG_END()
};

cfg_opt_t title_opts[] = {
	CFG_SEC("section", opts, CFGF_MULTI | CFGF_TITLE),
	CFG_RAWSEC("raw", CFGF_MULTI | CFGF_TITLE),
	CFG_END()
};

/* section titles are printed as strings too
 */
static void check_title(const char *title)
{
	FILE *fp;
	char buf[128];
	cfg_t *cfg = cfg_init(title_opts, CFGF_NONE);

	fail_unless(cfg);
	snprintf(buf, sizeof(buf), "section '%s' { parameter = a }\nraw '%s' { b }\n", title, title);
	fail_unless(cfg_parse_buf(cfg, buf) == CFG_SUCCESS);
	fail_unless(strcmp(cfg_title(cfg_getnsec(cfg, "section", 0)), title) == 0);

	fp = tmpfile();
	fail_unless(fp);
	cfg_print(cfg, fp);
	cfg_free(cfg);

	rewind(fp);
	cfg = cfg_init(title_opts, CFGF_NONE);
	fail_unless(cfg);
	fail_unless(cfg_parse_fp(cfg, fp) == CFG_SUCCESS);
	fail_unless(fclose(fp) == 0);

	fail_unless(cfg_size(cfg, "section") == 1);
	fail_unless(strcmp(cfg_title(cfg_getnsec(cfg, "section", 0)), title) == 0);
	fail_unless(cfg_size(cfg, "raw") == 1);
	fail_unless(strcmp(cfg_title(cfg_getnsec(cfg, "raw", 0)), title) == 0);
	cfg_free(cfg);
}

int main(void)
{
	FILE *fp;
	char *param;
	cfg_t *cfg = cfg_init(opts, CFGF_NONE);

	fail_unless(cfg);

	/* set a string parameter to a string including a quote character
	 */
	cfg_setstr(cfg, "parameter", "text \" with quotes and \\ and ${HOME}");

	/* print the config to a temporary file
	 */
	fp = tmpfile();
	fail_unless(fp);
	cfg_print(cfg, fp);
	cfg_free(cfg);

	/* read it back, we expect 'parameter' to include a quote character
	 */
	rewind(fp);
	cfg = cfg_init(opts, CFGF_NONE);
	fail_unless(cfg);
	fail_unless(cfg_parse_fp(cfg, fp) == CFG_SUCCESS);
	fail_unless(fclose(fp) == 0);

	param = cfg_getstr(cfg, "parameter");
	fail_unless(param);

	fail_unless(strcmp(param, "text \" with quotes and \\ and ${HOME}") == 0);
	cfg_free(cfg);

	check_title("plain");
	check_title("a \" quote");
	check_title("C:\\new");
	check_title("${HOME}");

	return 0;
}
