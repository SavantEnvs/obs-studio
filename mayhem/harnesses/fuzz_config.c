/* INI parser for global.ini / basic.ini / profiles (config-file.c). */
#include "fuzz_common.h"
#include "util/config-file.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	char *s = fuzz_strdup(data, size);
	if (!s)
		return 0;
	config_t *c = NULL;
	if (config_open_string(&c, s) == CONFIG_SUCCESS && c) {
		size_t n = config_num_sections(c);
		for (size_t i = 0; i < n; i++) {
			const char *sec = config_get_section(c, i);
			if (!sec)
				continue;
			(void)config_get_string(c, sec, "Name");
			(void)config_get_int(c, sec, "Width");
			(void)config_get_uint(c, sec, "Height");
			(void)config_get_bool(c, sec, "Enabled");
			(void)config_get_double(c, sec, "FPS");
		}
		config_set_string(c, "General", "Name", "x");
		(void)config_get_string(c, "General", "Name");
		config_close(c);
	}
	free(s);
	return 0;
}
