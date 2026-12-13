/* Locale .ini loader (util/text-lookup.c via os_fread_utf8 BOM/UTF-8 handling). */
#include "fuzz_common.h"
#include "util/text-lookup.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	int fd = -1;
	char *path = fuzz_memfile(data, size, &fd);
	if (!path)
		return 0;
	lookup_t *l = text_lookup_create(path);
	if (l) {
		const char *out = NULL;
		(void)text_lookup_getstr(l, "Key", &out);
		(void)text_lookup_getstr(l, "Basic.Main.Scenes", &out);
		(void)text_lookup_getstr(l, "a", &out);
		text_lookup_destroy(l);
	}
	close(fd);
	free(path);
	return 0;
}
