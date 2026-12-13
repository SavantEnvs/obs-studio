/* H.264 Annex-B parsing used by every output (obs-avc.c / obs-nal.c). */
#include "fuzz_common.h"
#include "obs.h"
#include "obs-avc.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	(void)obs_avc_keyframe(data, size);

	uint8_t *hdr = NULL;
	size_t hsz = obs_parse_avc_header(&hdr, data, size);
	if (hsz)
		bfree(hdr);

	uint8_t *np = NULL, *h = NULL, *sei = NULL;
	size_t nps = 0, hs = 0, ss = 0;
	obs_extract_avc_headers(data, size, &np, &nps, &h, &hs, &sei, &ss);
	bfree(np);
	bfree(h);
	bfree(sei);

	struct encoder_packet src = {0}, out = {0};
	src.data = (uint8_t *)data;
	src.size = size;
	src.type = OBS_ENCODER_VIDEO;
	obs_parse_avc_packet(&out, &src);
	(void)obs_parse_avc_packet_priority(&out);
	/* out.data points just past the refcount header that obs_parse_avc_packet serialized. */
	bfree(out.data - sizeof(long));
	return 0;
}
