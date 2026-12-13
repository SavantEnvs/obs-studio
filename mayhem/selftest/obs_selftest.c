/* Known-answer checks for the parsers the fuzz targets drive (complements upstream's cmocka tests,
 * which cover only serializer/darray/bitstream/os_path). Prints "PASS <name>" / "FAIL <name>". */
#include <stdio.h>
#include <string.h>
#include "obs.h"
#include "obs-data.h"
#include "obs-avc.h"
#include "util/config-file.h"
#include "media-io/video-frame.h"
#include "opts-parser.h"
#include "librtmp/rtmp.h"
#include "librtmp/log.h"
#include "caption/caption.h"
#include "caption/mpeg.h"

static int failed;
static void check(const char *name, int ok)
{
	printf("%s %s\n", ok ? "PASS" : "FAIL", name);
	if (!ok)
		failed++;
}

int main(void)
{
	RTMP_LogSetLevel(RTMP_LOGCRIT);

	config_t *c = NULL;
	int r = config_open_string(&c, "[Video]\nBaseCX=1920\nFPS=29.97\n[General]\nName=Untitled\nOn=true\n");
	check("config_open_string", r == CONFIG_SUCCESS && c && config_num_sections(c) == 2 &&
					     config_get_int(c, "Video", "BaseCX") == 1920 &&
					     config_get_double(c, "Video", "FPS") > 29.9 &&
					     strcmp(config_get_string(c, "General", "Name"), "Untitled") == 0 &&
					     config_get_bool(c, "General", "On"));
	config_close(c);

	obs_data_t *d = obs_data_create_from_json("{\"name\":\"Scene\",\"id\":42,\"sub\":{\"x\":1.5},\"arr\":[{\"a\":1},{\"a\":2}]}");
	int ok = d && strcmp(obs_data_get_string(d, "name"), "Scene") == 0 && obs_data_get_int(d, "id") == 42;
	if (d) {
		obs_data_t *sub = obs_data_get_obj(d, "sub");
		obs_data_array_t *arr = obs_data_get_array(d, "arr");
		ok = ok && sub && obs_data_get_double(sub, "x") == 1.5 && obs_data_array_count(arr) == 2;
		obs_data_release(sub);
		obs_data_array_release(arr);
		obs_data_t *rt = obs_data_create_from_json(obs_data_get_json(d));
		ok = ok && rt && obs_data_get_int(rt, "id") == 42;
		obs_data_release(rt);
		obs_data_release(d);
	}
	check("obs_data_json_roundtrip", ok);

	struct obs_options o = obs_parse_options("preset=fast keyint=60 junk");
	check("obs_parse_options", o.count == 2 && strcmp(o.options[0].name, "preset") == 0 &&
					   strcmp(o.options[0].value, "fast") == 0 &&
					   strcmp(o.options[1].value, "60") == 0 && o.ignored_word_count == 1);
	obs_free_options(o);

	int proto = 0;
	unsigned int port = 0;
	AVal host = {0}, app = {0};
	ok = RTMP_ParseURL("rtmp://live.example.com:1936/app/key", &proto, &host, &port, &app);
	check("RTMP_ParseURL", ok && proto == RTMP_PROTOCOL_RTMP && port == 1936 && host.av_len == 16 &&
				       strncmp(host.av_val, "live.example.com", 16) == 0 && app.av_len == 7 &&
				       strncmp(app.av_val, "app/key", 7) == 0);

	static const uint8_t idr[] = {0, 0, 0, 1, 0x67, 0x42, 0, 0x1f, 0xe9, 0, 0, 0, 1, 0x68, 0xce, 0x38, 0x80,
				      0, 0, 0, 1, 0x65, 0x88, 0x84};
	static const uint8_t pf[] = {0, 0, 0, 1, 0x41, 0x9a, 0x24};
	check("obs_avc_keyframe", obs_avc_keyframe(idr, sizeof(idr)) && !obs_avc_keyframe(pf, sizeof(pf)));
	uint8_t *hdr = NULL;
	size_t hs = obs_parse_avc_header(&hdr, idr, sizeof(idr));
	check("obs_parse_avc_header", hs == 6 + 2 + 5 + 1 + 2 + 4 && hdr && hdr[0] == 1 && hdr[1] == 0x42 && hdr[5] == 0xe1);
	bfree(hdr);

	struct video_frame f;
	video_frame_init(&f, VIDEO_FORMAT_I420, 3, 3);
	check("video_frame_init_i420_odd", f.linesize[0] >= 3 && f.linesize[1] >= 2 && f.linesize[2] >= 2 &&
						   f.data[1] > f.data[0] && f.data[2] > f.data[1]);
	video_frame_free(&f);

	caption_frame_t cf;
	caption_frame_init(&cf);
	caption_frame_from_text(&cf, "HELLO");
	sei_t sei;
	sei_init(&sei, 0.0);
	sei_from_caption_frame(&sei, &cf);
	caption_frame_t back;
	caption_frame_init(&back);
	sei_to_caption_frame(&sei, &back);
	char text[CAPTION_FRAME_TEXT_BYTES];
	caption_frame_to_text(&back, text);
	check("caption_sei_roundtrip", sei_render_size(&sei) > 0 && strstr(text, "HELLO") != NULL);
	sei_free(&sei);

	printf("selftest: %d failed\n", failed);
	return failed ? 1 : 0;
}
