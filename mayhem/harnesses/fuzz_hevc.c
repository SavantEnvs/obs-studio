/* HEVC Annex-B parsing (obs-hevc.c) and the RTMP hvcC builder (plugins/obs-outputs/rtmp-hevc.c). */
#include "fuzz_common.h"
#include "obs.h"
#include "obs-hevc.h"

size_t obs_parse_hevc_header(uint8_t **header, const uint8_t *data, size_t size);

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	(void)obs_hevc_keyframe(data, size);

	/* Precondition: callers (rtmp-stream.c, flv-output.c, mp4-mux.c) pass encoder extra data, and
	 * libobs treats a 0-byte bmalloc/bmemdup as a caller bug (bmem.c traps on it), so the header
	 * builder is only driven with a non-empty header. */
	uint8_t *hdr = NULL;
	size_t hsz = size ? obs_parse_hevc_header(&hdr, data, size) : 0;
	if (hsz)
		bfree(hdr);

	uint8_t *np = NULL, *h = NULL, *sei = NULL;
	size_t nps = 0, hs = 0, ss = 0;
	obs_extract_hevc_headers(data, size, &np, &nps, &h, &hs, &sei, &ss);
	bfree(np);
	bfree(h);
	bfree(sei);

	struct encoder_packet src = {0}, out = {0};
	src.data = (uint8_t *)data;
	src.size = size;
	src.type = OBS_ENCODER_VIDEO;
	obs_parse_hevc_packet(&out, &src);
	(void)obs_parse_hevc_packet_priority(&out);
	bfree(out.data - sizeof(long));
	return 0;
}
