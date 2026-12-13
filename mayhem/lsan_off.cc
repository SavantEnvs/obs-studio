// Process-wide runtime glue linked into every harness (libFuzzer binary and standalone reproducer).
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>

// Leaks are not the bug class this fleet fuzzes for: turn LeakSanitizer off at build time.
extern "C" int __lsan_is_turned_off() { return 1; }

// libobs reports a caller bug (e.g. bmalloc(0), bmem.c:104) through os_breakpoint(), which is
// raise(SIGTRAP). libFuzzer installs no SIGTRAP handler, so the process just died: no crash
// report, no artifact, and Mayhem's libFuzzer task counted 0 execs on text-lookup (runs #1-#3)
// because text-lookup.c reaches bstrdup_n(.., (size_t)-1) -> bmalloc(0) within a few dozen
// mutations. Turn the trap into abort(), which libFuzzer and Mayhem catch and report as a crash
// (with the stack) like any other finding.
static void trap_to_abort(int sig)
{
	(void)sig;
	static const char msg[] = "==obsfuzz== SIGTRAP from os_breakpoint() (libobs caller-bug assert); aborting\n";
	(void)!write(2, msg, sizeof(msg) - 1);
	abort();
}

__attribute__((constructor)) static void install_trap_to_abort(void)
{
	struct sigaction sa = {};
	sa.sa_handler = trap_to_abort;
	sigemptyset(&sa.sa_mask);
	sigaction(SIGTRAP, &sa, nullptr);
}
