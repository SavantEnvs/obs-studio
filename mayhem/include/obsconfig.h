/* Stand-in for the CMake-generated libobs/obsconfig.h (from libobs/obsconfig.h.in), used only by
 * the fuzz build in mayhem/build.sh. Optional features (GIO, PulseAudio, XCB, Wayland) stay off. */
#pragma once
#define OBS_DATA_PATH "/nonexistent/obs-data"
#define OBS_PLUGIN_PATH "/nonexistent/obs-plugins"
#define OBS_PLUGIN_DESTINATION "/nonexistent/obs-plugins"
#define OBS_RELEASE_CANDIDATE 0
#define OBS_BETA 0
