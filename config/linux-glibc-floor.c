/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

/* OXT-Beyond Server on an older Linux.

glibc 2.29 gave exp, exp2, log, log2 and pow a second version each (one
that leaves out the old SVID error handling; the arithmetic is the same
code). A program linked on glibc 2.29 or newer asks for those versions by
default, and then does not start on glibc 2.28: CloudLinux 8, AlmaLinux 8
and RHEL 8, which is what most shared web hosts run. Nothing else the
server engine, its externals and its database drivers use is newer than
glibc 2.28.

The targets that include config/linux-glibc-floor.gypi are linked with
-Wl,--wrap for these five names, so every call of them in the link, from
this build's own code and from the prebuilt libraries alike, comes here,
and from here goes to the version every glibc has had since the
architecture's first. The results are those of the same functions; an
error is still reported through errno, as before glibc 2.29.

tools/ci/check_elf_floor.py holds the files to glibc 2.28 in
.github/workflows/build-linux.yml. */

#if defined(__linux__)
#include <features.h>
#endif

#if defined(__linux__) && defined(__GLIBC__)

/* The version each name had first on the architecture: glibc 2.2.5 was
x86-64's first release, 2.17 arm64's and 2.4 today's 32-bit ARM's; on
32-bit x86 exp, log and pow are of glibc 2.0, and exp2 and log2 came with
2.1. */
#if defined(__x86_64__)
#define OXT_GLIBC_FIRST "GLIBC_2.2.5"
#define OXT_GLIBC_FIRST_2 "GLIBC_2.2.5"
#elif defined(__aarch64__)
#define OXT_GLIBC_FIRST "GLIBC_2.17"
#define OXT_GLIBC_FIRST_2 "GLIBC_2.17"
#elif defined(__i386__)
#define OXT_GLIBC_FIRST "GLIBC_2.0"
#define OXT_GLIBC_FIRST_2 "GLIBC_2.1"
#elif defined(__arm__)
#define OXT_GLIBC_FIRST "GLIBC_2.4"
#define OXT_GLIBC_FIRST_2 "GLIBC_2.4"
#endif

#ifdef OXT_GLIBC_FIRST

#define OXT_FIRST_1(name, version) \
	extern double oxt_glibc_first_##name(double); \
	__asm__(".symver oxt_glibc_first_" #name "," #name "@" version); \
	__attribute__((visibility("hidden"))) double __wrap_##name(double x); \
	double __wrap_##name(double x) { return oxt_glibc_first_##name(x); }

OXT_FIRST_1(exp, OXT_GLIBC_FIRST)
OXT_FIRST_1(exp2, OXT_GLIBC_FIRST_2)
OXT_FIRST_1(log, OXT_GLIBC_FIRST)
OXT_FIRST_1(log2, OXT_GLIBC_FIRST_2)

extern double oxt_glibc_first_pow(double, double);
__asm__(".symver oxt_glibc_first_pow,pow@" OXT_GLIBC_FIRST);
__attribute__((visibility("hidden"))) double __wrap_pow(double x, double y);
double __wrap_pow(double x, double y) { return oxt_glibc_first_pow(x, y); }

#endif
#endif
