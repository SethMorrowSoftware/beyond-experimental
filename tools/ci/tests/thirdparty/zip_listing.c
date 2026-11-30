/* Copyright (C) 2026 OXT-Beyond contributors.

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

/* Prints what revZip reads from an archive (revzip/src/revzip.cpp): the
   error zip_open gives, or every entry's name, sizes, CRC, method, time,
   external attributes and a hash of its contents read with zip_fread.
   With "write <folder>", makes an archive there as revZip makes one
   (zip_source_buffer, zip_source_file, zip_file_add, zip_file_replace,
   zip_file_rename, zip_delete, zip_set_file_compression,
   zip_file_set_external_attributes, zip_close), with every time set so
   that the bytes do not depend on the clock, changes it again after
   opening it a second time, and prints a hash of its bytes and its
   listing each time. Built with the libzip of thirdparty/libzip and the
   zlib of thirdparty/libz. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "zip.h"

#define FIXED_TIME ((time_t) 1262347200) /* 2010-01-01 12:00:00 UTC */

static unsigned long long fnv(const unsigned char *p, size_t n, unsigned long long h)
{
	size_t i;
	for (i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ULL; }
	return h;
}

static void print_name(const char *name)
{
	const unsigned char *p;
	for (p = (const unsigned char *) name; *p; p++)
		if (*p < 0x20 || *p >= 0x7f || *p == '\\')
			printf("\\x%02x", *p);
		else
			putchar(*p);
}

static void list_archive(const char *path)
{
	int err = 0;
	zip_int64_t count, i;
	zip_t *za = zip_open(path, ZIP_RDONLY, &err);
	if (za == NULL)
	{
		zip_error_t e;
		zip_error_init_with_code(&e, err);
		printf("open error %d: %s\n", err, zip_error_strerror(&e));
		zip_error_fini(&e);
		return;
	}
	count = zip_get_num_entries(za, 0);
	printf("entries %lld\n", (long long) count);
	for (i = 0; i < count; i++)
	{
		zip_stat_t st;
		zip_uint8_t opsys = 0;
		zip_uint32_t attributes = 0;
		zip_file_t *zf;
		zip_stat_init(&st);
		if (zip_stat_index(za, (zip_uint64_t) i, 0, &st) != 0)
		{
			printf("%lld stat error %s\n", (long long) i, zip_strerror(za));
			continue;
		}
		printf("%lld ", (long long) i);
		print_name(st.name);
		printf(" size %llu comp %llu crc %08lx method %d time %lld",
		       (unsigned long long) st.size, (unsigned long long) st.comp_size,
		       (unsigned long) st.crc, (int) st.comp_method, (long long) st.mtime);
		if (zip_file_get_external_attributes(za, (zip_uint64_t) i, 0, &opsys, &attributes) == 0)
			printf(" attributes %d %08lx", opsys, (unsigned long) attributes);
		zf = zip_fopen_index(za, (zip_uint64_t) i, 0);
		if (zf == NULL)
			printf(" fopen error %s\n", zip_strerror(za));
		else
		{
			unsigned char buffer[4096];
			unsigned long long h = 1469598103934665603ULL, total = 0;
			zip_int64_t n;
			while ((n = zip_fread(zf, buffer, sizeof(buffer))) > 0)
			{
				h = fnv(buffer, (size_t) n, h);
				total += (unsigned long long) n;
			}
			if (n < 0)
				printf(" read error %s after %llu\n", zip_file_strerror(zf), total);
			else
				printf(" read %llu %016llx\n", total, h);
			zip_fclose(zf);
		}
	}
	zip_discard(za);
}

static void print_file(const char *path)
{
	FILE *f = fopen(path, "rb");
	unsigned char buffer[4096];
	unsigned long long h = 1469598103934665603ULL, total = 0;
	size_t n;
	if (f == NULL)
	{
		printf("no file\n");
		return;
	}
	while ((n = fread(buffer, 1, sizeof(buffer), f)) > 0)
	{
		h = fnv(buffer, n, h);
		total += n;
	}
	fclose(f);
	printf("file %llu %016llx\n", total, h);
	list_archive(path);
}

static zip_int64_t add_buffer(zip_t *za, const char *name, const void *data, size_t size, zip_int32_t method)
{
	zip_source_t *s = zip_source_buffer(za, data, size, 0);
	zip_int64_t index;
	if (s == NULL)
		return -1;
	index = zip_file_add(za, name, s, ZIP_FL_ENC_UTF_8);
	if (index < 0)
	{
		zip_source_free(s);
		return -1;
	}
	zip_set_file_compression(za, (zip_uint64_t) index, method, 0);
	zip_file_set_mtime(za, (zip_uint64_t) index, FIXED_TIME, 0);
	return index;
}

static void write_archives(const char *folder)
{
	char path[4096], source[4096];
	static unsigned char text[70000], noise[30000];
	unsigned seed = 7;
	size_t i;
	int err = 0;
	zip_t *za;
	zip_source_t *s;
	zip_int64_t index;
	FILE *f;

	for (i = 0; i < sizeof(text); i++)
		text[i] = (unsigned char) "The quick brown fox jumps over the lazy dog.\n"[i % 45];
	for (i = 0; i < sizeof(noise); i++)
	{
		seed = seed * 1103515245u + 12345u;
		noise[i] = (unsigned char) (seed >> 16);
	}
	snprintf(path, sizeof(path), "%s/made.zip", folder);
	snprintf(source, sizeof(source), "%s/source.bin", folder);
	f = fopen(source, "wb");
	fwrite(noise, 1, 1234, f);
	fwrite(text, 1, 5000, f);
	fclose(f);
	remove(path);

	za = zip_open(path, ZIP_CREATE | ZIP_EXCL, &err);
	if (za == NULL)
	{
		printf("create error %d\n", err);
		return;
	}
	printf("add %lld\n", (long long) add_buffer(za, "text.txt", text, sizeof(text), ZIP_CM_DEFLATE));
	printf("add %lld\n", (long long) add_buffer(za, "stored/noise.bin", noise, sizeof(noise), ZIP_CM_STORE));
	printf("add %lld\n", (long long) add_buffer(za, "empty", "", 0, ZIP_CM_DEFAULT));
	printf("add %lld\n", (long long) add_buffer(za, "caf\xc3\xa9/na\xc3\xafve.txt", text, 999, ZIP_CM_DEFLATE));
	printf("add %lld\n", (long long) add_buffer(za, "text.txt", text, 10, ZIP_CM_DEFLATE));
	s = zip_source_file(za, source, 0, -1);
	index = s ? zip_file_add(za, "from file.bin", s, ZIP_FL_ENC_UTF_8) : -1;
	if (index >= 0)
		zip_file_set_mtime(za, (zip_uint64_t) index, FIXED_TIME, 0);
	else if (s)
		zip_source_free(s);
	printf("add file %lld\n", (long long) index);
	printf("attributes %d\n", zip_file_set_external_attributes(za, 0, 0, ZIP_OPSYS_UNIX, 0100644u << 16));
	printf("attributes %d\n", zip_file_set_external_attributes(za, 1, 0, ZIP_OPSYS_DOS, 0x21));
	printf("close %d\n", zip_close(za));
	print_file(path);

	za = zip_open(path, 0, &err);
	if (za == NULL)
	{
		printf("reopen error %d\n", err);
		return;
	}
	s = zip_source_buffer(za, noise, 777, 0);
	printf("replace %d\n", zip_file_replace(za, 0, s, 0));
	zip_file_set_mtime(za, 0, FIXED_TIME + 60, 0);
	printf("rename %d\n", zip_file_rename(za, 1, "renamed.bin", ZIP_FL_ENC_UTF_8));
	/* (the rename first: C leaves the order of a call's arguments open) */
	err = zip_file_rename(za, 2, "renamed.bin", 0);
	printf("rename onto %d %d\n", err, zip_error_code_zip(zip_get_error(za)));
	printf("delete %d\n", zip_delete(za, 2));
	printf("locate %lld %lld\n", (long long) zip_name_locate(za, "renamed.bin", 0),
	       (long long) zip_name_locate(za, "empty", 0));
	printf("add %lld\n", (long long) add_buffer(za, "later.txt", text, 40000, ZIP_CM_DEFLATE));
	printf("close %d\n", zip_close(za));
	print_file(path);
	remove(source);
}

int main(int argc, char **argv)
{
	if (argc == 3 && strcmp(argv[1], "write") == 0)
		write_archives(argv[2]);
	else if (argc == 2)
		list_archive(argv[1]);
	else
	{
		fprintf(stderr, "usage: zip_listing <archive> | write <folder>\n");
		return 2;
	}
	return 0;
}
