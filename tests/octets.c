#include "check_confuse.h"
#include <string.h>

/*
 * CFG_OCTETS: quoted values are the bytes written, NUL included, and
 * unquoted values are hex.  Also covers defaults, lists, the API
 * setters, rejected input, and a print -> reparse round-trip.
 */

static cfg_opt_t opts[] = {
	CFG_OCTETS("text", "\"port1\"", CFGF_NONE),
	CFG_OCTETS("hex", "01:02", CFGF_NONE),
	CFG_OCTETS("none", NULL, CFGF_NONE),
	CFG_OCTETS("one", NULL, CFGF_NONE),
	CFG_OCTETS("empty", NULL, CFGF_NONE),
	CFG_OCTETS_LIST("list", NULL, CFGF_NONE),
	CFG_END()
};

static int is(cfg_t *cfg, const char *name, unsigned int index, const void *data, size_t len)
{
	const unsigned char *val;
	size_t n;

	val = cfg_getnoctets(cfg, name, index, &n);
	return val && n == len && !memcmp(val, data, len) && val[len] == 0;
}

int main(void)
{
	cfg_t *cfg, *cfg2;
	size_t len;
	FILE *fp;

	/* Defaults */
	cfg = cfg_init(opts, CFGF_NONE);
	fail_unless(cfg);
	fail_unless(is(cfg, "text", 0, "port1", 5));
	fail_unless(is(cfg, "hex", 0, "\x01\x02", 2));
	len = 42;
	fail_unless(cfg_getoctets(cfg, "none", &len) == NULL && len == 0);

	/* Quoted is text with escapes, NUL included; unquoted is hex */
	fail_unless(cfg_parse_buf(cfg,
				  "text = \"a\\x00b\"\n"
				  "hex = 0x0A0b00ff\n"
				  "none = 1:2:ab\n"
				  "one = 0x00\n"
				  "empty = \"\"\n"
				  "list = {\"x\", 00:01, 'y\\'z'}\n") == CFG_SUCCESS);
	fail_unless(is(cfg, "text", 0, "a\0b", 3));
	fail_unless(is(cfg, "hex", 0, "\x0a\x0b\x00\xff", 4));
	fail_unless(is(cfg, "none", 0, "\x01\x02\xab", 3));
	fail_unless(is(cfg, "one", 0, "\0", 1));
	fail_unless(is(cfg, "empty", 0, "", 0));
	fail_unless(cfg_size(cfg, "list") == 3);
	fail_unless(is(cfg, "list", 0, "x", 1));
	fail_unless(is(cfg, "list", 1, "\0\1", 2));
	fail_unless(is(cfg, "list", 2, "y'z", 3));

	/* One digit per byte needs more room than half the text length */
	cfg2 = cfg_init(opts, CFGF_NONE);
	fail_unless(cfg_parse_buf(cfg2, "none = 1:2:3\n"
					"one = 1:2:3:4:5\n") == CFG_SUCCESS);
	fail_unless(is(cfg2, "none", 0, "\x01\x02\x03", 3));
	fail_unless(is(cfg2, "one", 0, "\x01\x02\x03\x04\x05", 5));
	cfg_free(cfg2);

	/* API setters and the getter on a non-octets type */
	fail_unless(cfg_setoctets(cfg, "text", "\0\0", 2) == CFG_SUCCESS);
	fail_unless(is(cfg, "text", 0, "\0\0", 2));
	fail_unless(cfg_setnoctets(cfg, "list", "w", 1, 3) == CFG_SUCCESS);
	fail_unless(is(cfg, "list", 3, "w", 1));
	fail_unless(cfg_setoctets(cfg, "text", NULL, 1) == CFG_FAIL);
	fail_unless(cfg_addlist(cfg, "list", 1, "v") == CFG_FAIL);
	cfg_free(cfg);

	/* Unquoted values that are not hex are rejected */
	{
		static const char *bad[] = {
			"hex = port1\n", "hex = 0x\n", "hex = 0x123\n",
			"hex = 0xzz\n", "hex = ab\n", "hex = 01:\n",
			"hex = :01\n", "hex = 01::02\n", "hex = 123:4\n",
		};
		size_t k;

		for (k = 0; k < sizeof(bad) / sizeof(bad[0]); k++) {
			cfg = cfg_init(opts, CFGF_NONE);
			fail_unless(cfg_parse_buf(cfg, bad[k]) != CFG_SUCCESS);
			cfg_free(cfg);
		}
	}

	/* Print -> reparse round-trip, printable values stay text */
	cfg = cfg_init(opts, CFGF_NONE);
	fail_unless(cfg_parse_buf(cfg,
				  "text = \"q\\\"b\\\\s${HOME}\"\n"
				  "hex = \"a\\x00b\"\n"
				  "one = 0x00\n"
				  "empty = \"\"\n") == CFG_SUCCESS);
	fail_unless(cfg_setoctets(cfg, "text", "q\"b\\s${HOME}", 12) == CFG_SUCCESS);
	fp = tmpfile();
	fail_unless(fp);
	fail_unless(cfg_print(cfg, fp) == CFG_SUCCESS);
	rewind(fp);

	cfg2 = cfg_init(opts, CFGF_NONE);
	fail_unless(cfg_parse_fp(cfg2, fp) == CFG_SUCCESS);
	fail_unless(is(cfg2, "text", 0, "q\"b\\s${HOME}", 12));
	fail_unless(is(cfg2, "hex", 0, "a\0b", 3));
	fail_unless(is(cfg2, "one", 0, "\0", 1));
	fail_unless(is(cfg2, "empty", 0, "", 0));
	fail_unless(cfg_getoctets(cfg2, "none", NULL) == NULL);
	cfg_free(cfg2);
	fclose(fp);
	cfg_free(cfg);

	return 0;
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */
