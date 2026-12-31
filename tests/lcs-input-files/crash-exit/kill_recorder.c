/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

/*
Preloaded into an engine by tests/lcs/core/engine/crashexit.livecodescript
(TestCrashAfterQuitKillsNothing). It does two things:

1. It stands in for kill(): every call the engine makes is written to
   standard error as "KILL <pid> <signal>", and is passed on only when
   <pid> is a child of this process (the processes a script opened). Any
   other is answered with ESRCH and not sent, so that an engine that asks
   for the wrong process to be killed cannot hurt the machine the test
   runs on.

2. Once the engine has quit and exit() runs the destructors (after the
   engine has killed its processes, OXTS_killall), it writes "CRASH NOW"
   and raises SIGSEGV: a crash while the engine quits, which is when
   0.2.8-rc.1's handler sent SIGKILL to thousands of numbers that were
   never process ids of its own. Only a process that has called kill()
   does this, which the engine has by then and the process it opened
   (this library is preloaded into that one too) never does.

With OXT_KILL_RECORDER=term in the environment it does another thing at
that moment instead of 2 (TestTermWhileQuittingEndsQuietly): it writes
"TERM NOW" and raises SIGTERM, a request to end that comes while the
engine is already ending, as a desktop that logs out sends one to a
program that is quitting. The engine's handler used to send
shutDownRequest to the default stack then, which was gone: it crashed,
and that crash is what made 0.2.8-rc.1's crash handler run in the browser
check (the check ends the engine with a TERM once it is done, and the
engine was sometimes still deleting the browser's files).

Only the C library is used; the lines are written with write(), which is
safe in a signal handler and at exit.
*/

#define _GNU_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

static volatile sig_atomic_t s_kill_called = 0;

static int term_mode(void)
{
	const char *mode = getenv("OXT_KILL_RECORDER");
	return mode != NULL && strcmp(mode, "term") == 0;
}

static int is_child(pid_t pid)
{
	char path[64], text[512];
	int fd, ppid = -1;
	ssize_t n;
	char *paren;
	if (pid <= 1)
		return 0;
	snprintf(path, sizeof(path), "/proc/%d/stat", (int)pid);
	fd = open(path, O_RDONLY);
	if (fd < 0)
		return 0;
	n = read(fd, text, sizeof(text) - 1);
	close(fd);
	if (n <= 0)
		return 0;
	text[n] = '\0';
	/* "<pid> (<name>) <state> <ppid> ...": the name may have spaces */
	paren = strrchr(text, ')');
	if (paren == NULL || sscanf(paren + 1, " %*c %d", &ppid) != 1)
		return 0;
	return ppid == (int)getpid();
}

int kill(pid_t pid, int sig)
{
	static int (*real_kill)(pid_t, int) = NULL;
	char line[64];
	int length;

	s_kill_called = 1;
	length = snprintf(line, sizeof(line), "KILL %d %d\n", (int)pid, sig);
	if (write(2, line, (size_t)length) < 0)
	{
	}

	if (!is_child(pid))
	{
		errno = ESRCH;
		return -1;
	}
	if (real_kill == NULL)
		real_kill = (int (*)(pid_t, int))dlsym(RTLD_NEXT, "kill");
	return real_kill(pid, sig);
}

__attribute__((destructor)) static void crash_at_exit(void)
{
	static const char message[] = "CRASH NOW\n";
	static const char term_message[] = "TERM NOW\n";
	if (!s_kill_called)
		return;
	if (term_mode())
	{
		if (write(2, term_message, sizeof(term_message) - 1) < 0)
		{
		}
		raise(SIGTERM);
		return;
	}
	if (write(2, message, sizeof(message) - 1) < 0)
	{
	}
	raise(SIGSEGV);
}
