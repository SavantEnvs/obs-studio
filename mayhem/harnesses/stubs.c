/* Link stubs for the libobs subset the harnesses compile (the full libobs core needs FFmpeg 8,
 * GL and X11). These are only reached by code paths the harnesses never take. */
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include "obs.h"

bool obs_get_video_info(struct obs_video_info *ovi)
{
	(void)ovi;
	return false;
}
