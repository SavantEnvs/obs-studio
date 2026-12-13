/* Caption decoding from H.264 SEI / elementary streams (deps/libcaption mpeg.c, cea708.c, eia608.c). */
#include "fuzz_common.h"
#include "caption/mpeg.h"
#include "caption/caption.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 1)
		return 0;
	uint8_t mode = data[0];
	data++;
	size--;
	caption_frame_t frame;
	caption_frame_init(&frame);
	static char text[CAPTION_FRAME_TEXT_BYTES];
	if (mode & 1) {
		sei_t sei;
		sei_init(&sei, 0.0);
		if (sei_parse(&sei, data, size, 0.0) == LIBCAPTION_OK) {
			sei_to_caption_frame(&sei, &frame);
			caption_frame_to_text(&frame, text);
		}
		sei_free(&sei);
	} else {
		mpeg_bitstream_t mpegbs;
		mpeg_bitstream_init(&mpegbs);
		unsigned st = (mode & 2) ? STREAM_TYPE_H262 : STREAM_TYPE_H264;
		size_t off = 0;
		double dts = 0;
		while (off < size) {
			size_t n = mpeg_bitstream_parse(&mpegbs, &frame, data + off, size - off, st, dts, dts);
			if (!n)
				break;
			off += n;
			dts += 1.0 / 30;
			caption_frame_to_text(&frame, text);
		}
		mpeg_bitstream_flush(&mpegbs, &frame);
	}
	return 0;
}
