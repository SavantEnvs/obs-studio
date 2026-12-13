/* Per-format plane layout math in libobs/media-io/video-frame.c (video_frame_init/copy). Frame
 * format and size come from sources/encoders; odd sizes exercise chroma rounding. */
#include "fuzz_common.h"
#include "media-io/video-frame.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 5)
		return 0;
	/* A real pixel format: VIDEO_FORMAT_NONE has no planes, so video_frame_init would bmalloc(0),
	 * which libobs treats as a caller bug and traps on by design (util/bmem.c). */
	enum video_format fmt = (enum video_format)(1 + data[0] % VIDEO_FORMAT_R10L);
	uint32_t w = 1 + ((uint32_t)data[1] | ((uint32_t)(data[2] & 1) << 8)); /* 1..512 */
	uint32_t h = 1 + ((uint32_t)data[3] | ((uint32_t)(data[4] & 1) << 8));
	data += 5;
	size -= 5;
	struct video_frame src, dst;
	memset(&src, 0, sizeof(src));
	memset(&dst, 0, sizeof(dst));
	video_frame_init(&src, fmt, w, h);
	video_frame_init(&dst, fmt, w, h);
	if (src.data[0]) {
		/* fill the first plane with the payload (bounded by plane 0's own stride*height) */
		size_t cap = (size_t)src.linesize[0] * h;
		memcpy(src.data[0], data, size < cap ? size : cap);
		video_frame_copy(&dst, &src, fmt, h);
	}
	video_frame_free(&src);
	video_frame_free(&dst);
	return 0;
}
