/* UTF-8 <-> wide conversion and string-list helpers applied to every loaded text file
 * (util/utf8.c via os_utf8_to_wcs_ptr/os_wcs_to_utf8_ptr in util/platform.c, util/dstr.c). */
#include "fuzz_common.h"
#include "util/platform.h"
#include "util/dstr.h"
#include "util/bmem.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 1)
		return 0;
	/* strlist_split callers always pass a real separator character, never NUL */
	char sep = data[0] ? (char)data[0] : ',';
	const char *str = (const char *)data + 1;
	size_t len = size - 1;

	/* The os_*_ptr helpers treat len == 0 as "NUL-terminated", so always pass a terminated copy. */
	char *z = fuzz_strdup((const uint8_t *)str, len);
	if (!z)
		return 0;
	str = z;

	wchar_t *w = NULL;
	if (os_utf8_to_wcs_ptr(str, len, &w) && w) {
		char *u = NULL;
		os_wcs_to_utf8_ptr(w, 0, &u);
		bfree(u);
		struct dstr d = {0};
		dstr_from_wcs(&d, w);
		dstr_free(&d);
	}
	bfree(w);

	/* os_mbs_to_utf8_ptr is left out: any byte invalid in the C locale (e.g. 0x80) makes
	 * os_mbs_to_wcs_ptr call bmalloc(0) (platform.c:441), which traps, so libFuzzer would stop on its
	 * first few inputs. Reported as a finding instead. */

	struct dstr d = {0};
	dstr_copy(&d, z);
	dstr_replace(&d, "a", "bb");
	dstr_replace(&d, "\\n", "\n");
	dstr_depad(&d);
	dstr_to_upper(&d);
	(void)astrstri(z, "obs");
	char **list = strlist_split(z, sep, true);
	strlist_free(list);
	list = strlist_split(z, sep, false);
	strlist_free(list);
	dstr_free(&d);
	free(z);
	return 0;
}
