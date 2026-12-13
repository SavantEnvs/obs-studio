/* RTMP stream URL parsing (plugins/obs-outputs/librtmp/parseurl.c). */
#include "fuzz_common.h"
#include "librtmp/rtmp.h"
#include "librtmp/log.h"

/* Process-wide, input-independent: keep librtmp's logger quiet (the parse code still runs). */
int LLVMFuzzerInitialize(int *argc, char ***argv)
{
	(void)argc;
	(void)argv;
	RTMP_LogSetLevel(RTMP_LOGCRIT);
	return 0;
}

/* rtmp-stream.c hands librtmp two user/service-supplied strings: the server URL (RTMP_SetupURL ->
 * RTMP_ParseURL) and the stream key (RTMP_AddStream -> RTMP_ParsePlaypath). The input is split at the
 * first newline into URL and key; with no newline the whole input is used for both. */
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	char *s = fuzz_strdup(data, size);
	if (!s)
		return 0;
	char *url = s, *key = s;
	char *nl = memchr(s, '\n', size);
	if (nl) {
		*nl = 0;
		key = nl + 1;
	}
	int protocol = 0;
	AVal host = {0}, app = {0};
	unsigned int port = 0;
	(void)RTMP_ParseURL(url, &protocol, &host, &port, &app);

	AVal in = {key, (int)strlen(key)};
	AVal playpath = {0};
	RTMP_ParsePlaypath(&in, &playpath);
	free(playpath.av_val);
	free(s);
	return 0;
}
