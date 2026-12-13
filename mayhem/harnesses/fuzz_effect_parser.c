/* .effect file parser behind gs_effect_create (graphics/effect-parser.c): techniques, passes,
 * params, annotations, structs, functions. No GPU here: stubs_graphics.c makes shader creation
 * fail, so ep_parse stops at the compile step after parsing. */
#include "fuzz_common.h"
#include "graphics/effect-parser.h"
#include "graphics/effect.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	char *s = fuzz_strdup(data, size);
	if (!s)
		return 0;
	gs_effect_t *effect = bzalloc(sizeof(gs_effect_t));
	struct effect_parser ep;
	ep_init(&ep);
	ep_parse(&ep, effect, s, "fuzz.effect");
	ep_free(&ep);
	effect_free(effect);
	bfree(effect);
	free(s);
	return 0;
}
