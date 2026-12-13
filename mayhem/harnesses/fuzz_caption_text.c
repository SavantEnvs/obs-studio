/* Caption encoding path used by libobs outputs (caption_frame_from_text -> sei_render) and the
 * (deps/libcaption caption.c, eia608_from_utf8.c, utf8.c, mpeg.c). */
#include "fuzz_common.h"
#include "caption/mpeg.h"
#include "caption/caption.h"

#define CAPTION_LINE_CHARS (32)
#define CAPTION_LINE_BYTES (4 * CAPTION_LINE_CHARS)

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	char *s = fuzz_strdup(data, size);
	if (!s)
		return 0;
	/* libobs/obs-output.c: obs_output_output_caption_text2 copies the text into the fixed
	 * text[CAPTION_LINE_BYTES + 1] of a zeroed struct caption_text (caption_text_new, snprintf
	 * "%.*s"), and the encoder thread calls caption_frame_from_text on that buffer. Mirror it
	 * (struct layout from libobs/obs-internal.h). */
	struct caption_text_like {
		char text[CAPTION_LINE_BYTES + 1];
		double display_duration;
		void *next;
	} *ct = calloc(1, sizeof(*ct));
	if (!ct) {
		free(s);
		return 0;
	}
	snprintf(&ct->text[0], CAPTION_LINE_BYTES + 1, "%.*s", (int)size, s);
	ct->display_duration = 2.0;
	caption_frame_t frame;
	caption_frame_init(&frame);
	caption_frame_from_text(&frame, &ct->text[0]);
	free(ct);
	sei_t sei;
	sei_init(&sei, 0.0);
	sei_from_caption_frame(&sei, &frame);
	size_t n = sei_render_size(&sei);
	uint8_t *buf = malloc(n ? n : 1);
	if (buf) {
		sei_render(&sei, buf);
		free(buf);
	}
	sei_free(&sei);

	/* scc_to_608 (deps/libcaption/src/scc.c) is not driven: nothing in OBS calls it. */
	free(s);
	return 0;
}
