/* Encoder "custom options" string parser (shared/opts-parser/opts-parser.c). */
#include "fuzz_common.h"
#include "opts-parser.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	char *s = fuzz_strdup(data, size);
	if (!s)
		return 0;
	struct obs_options o = obs_parse_options(s);
	for (size_t i = 0; i < o.count; i++) {
		volatile size_t a = strlen(o.options[i].name);
		volatile size_t b = strlen(o.options[i].value);
		(void)a;
		(void)b;
	}
	for (size_t i = 0; i < o.ignored_word_count; i++) {
		volatile size_t c = strlen(o.ignored_words[i]);
		(void)c;
	}
	obs_free_options(o);
	free(s);
	return 0;
}
