/* C-style lexer + preprocessor (#define/#ifdef/macros) under every effect/shader (util/cf-lexer.c).
 * The file name is a non-existent relative path so an #include cannot read host files. */
#include "fuzz_common.h"
#include "util/cf-lexer.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	char *s = fuzz_strdup(data, size);
	if (!s)
		return 0;
	struct cf_lexer lex;
	struct cf_preprocessor pp;
	struct error_data ed;
	cf_lexer_init(&lex);
	cf_preprocessor_init(&pp);
	error_data_init(&ed);
	if (cf_lexer_lex(&lex, s, "nonexistent-dir/fuzz.effect")) {
		cf_preprocess(&pp, &lex, &ed);
		char *e = error_data_buildstring(&ed);
		bfree(e);
	}
	error_data_free(&ed);
	cf_preprocessor_free(&pp);
	cf_lexer_free(&lex);
	free(s);
	return 0;
}
