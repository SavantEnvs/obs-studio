/* AMF0 (and embedded AMF3) decoding of RTMP server replies (plugins/obs-outputs/librtmp/amf.c). */
#include "fuzz_common.h"
#include "librtmp/amf.h"
#include "librtmp/log.h"
#include <stdarg.h>

/* Same shape as OBS's own librtmp log callback (plugins/obs-outputs/rtmp-stream.c log_rtmp): levels
 * above WARNING are dropped before the format string is expanded; the rest are formatted (OBS hands
 * them to blogva), so a bad %s argument on an error/warning path is still caught by ASan. librtmp's
 * built-in default logger formats every DEBUG message first, which OBS never does. */
static void log_rtmp(int level, const char *format, va_list args)
{
	if (level > RTMP_LOGWARNING)
		return;
	char buf[4096];
	vsnprintf(buf, sizeof(buf), format, args);
}

/* Process-wide, input-independent setup, as rtmp-stream.c does at module load. */
int LLVMFuzzerInitialize(int *argc, char ***argv)
{
	(void)argc;
	(void)argv;
	RTMP_LogSetCallback(log_rtmp);
	return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 1 || size > 0x7fffffff)
		return 0;
	uint8_t mode = data[0];
	const char *p = (const char *)data + 1;
	int n = (int)size - 1;
	AMFObject obj;
	memset(&obj, 0, sizeof(obj));
	/* rtmp.c decodes every invoke/notify body with AMF_Decode(..., FALSE); nested objects use TRUE.
	 * AMF3 is reached through AMF_Decode's AMF_AVMPLUS (0x11) properties, as on the wire. */
	int r = AMF_Decode(&obj, p, n, mode & 1);
	/* As rtmp.c HandleInvoke does: on a decode error it logs and returns without touching obj; on
	 * success it dumps the object, reads the method name and transaction id, then resets it. OBS never
	 * re-encodes a decoded reply (AMF_Encode only runs on objects librtmp builds itself). */
	if (r < 0)
		return 0;
	AMF_Dump(&obj);
	AVal method = {0};
	AMFProp_GetString(AMF_GetProp(&obj, NULL, 0), &method);
	(void)AMFProp_GetNumber(AMF_GetProp(&obj, NULL, 1));
	AMF_Reset(&obj);
	return 0;
}
