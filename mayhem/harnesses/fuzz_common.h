/* Shared helpers for the obs-studio fuzz harnesses. */
#pragma once
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/mman.h>

/* Copy the input into a NUL-terminated heap buffer (the text APIs take C strings). */
static inline char *fuzz_strdup(const uint8_t *data, size_t size)
{
	char *s = (char *)malloc(size + 1);
	if (!s)
		return NULL;
	memcpy(s, data, size);
	s[size] = 0;
	return s;
}

/* For the APIs that only take a path: put the input in an anonymous in-memory file (memfd) and hand
 * back its /proc/self/fd path, so nothing is written to $TMPDIR or /tmp (the earlier mkstemps version
 * never ran under Mayhem's libFuzzer task: 0 libFuzzer execs in 3 runs). Caller closes *fd_out and
 * frees the path. */
static inline char *fuzz_memfile(const uint8_t *data, size_t size, int *fd_out)
{
	int fd = memfd_create("obsfuzz", MFD_CLOEXEC);
	if (fd < 0)
		return NULL;
	size_t off = 0;
	while (off < size) {
		ssize_t w = write(fd, data + off, size - off);
		if (w <= 0) {
			close(fd);
			return NULL;
		}
		off += (size_t)w;
	}
	char *path = (char *)malloc(32);
	if (!path) {
		close(fd);
		return NULL;
	}
	snprintf(path, 32, "/proc/self/fd/%d", fd);
	*fd_out = fd;
	return path;
}
