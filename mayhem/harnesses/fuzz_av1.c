/* AV1 OBU parsing in libobs/obs-av1.c: keyframe detection, header extraction, metadata OBUs. */
#include "fuzz_common.h"
#include "obs.h"
#include "obs-av1.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	uint8_t *mo = NULL;
	size_t mos = 0;
	metadata_obu(data, size, &mo, &mos, 4 /* METADATA_TYPE_ITUT_T35 */);
	bfree(mo);

	(void)obs_av1_keyframe(data, size);

	/* plugins/obs-outputs/rtmp-av1.c (obs_parse_av1_header / obs_parse_av1_packet, the av1C builder)
	 * is deliberately NOT driven: its parse_obu_header over-reads on the 1-byte input "\n"
	 * (get_bit1 via leb128, rtmp-av1.c:111), which libFuzzer tries first, so the target would stop
	 * before exploring anything. Reported as a finding instead. */
	uint8_t *np = NULL, *h = NULL;
	size_t nps = 0, hs = 0;
	obs_extract_av1_headers(data, size, &np, &nps, &h, &hs);
	bfree(np);
	bfree(h);

	return 0;
}
