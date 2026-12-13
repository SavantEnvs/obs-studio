/* HLSL-like shader text parser used for .effect/.shader files (graphics/shader-parser.c). */
#include "fuzz_common.h"
#include "graphics/shader-parser.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	char *s = fuzz_strdup(data, size);
	if (!s)
		return 0;
	struct shader_parser sp;
	shader_parser_init(&sp);
	shader_parse(&sp, s, "fuzz.shader");
	char *err = shader_parser_geterrors(&sp);
	bfree(err);
	shader_parser_free(&sp);
	free(s);
	return 0;
}
