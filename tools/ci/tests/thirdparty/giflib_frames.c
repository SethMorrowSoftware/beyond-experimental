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

/* Prints what the engine takes from a GIF (engine/src/igif.cpp): the
   screen, and for every frame its place, colours, pixels and graphics
   control block, read with DGifOpen and DGifSlurp from memory in pieces
   of at most 1000 bytes, or the error when it cannot be read. With
   "encode" instead of a file, writes indexed pictures as the engine's
   OXTImageEncodeGIF writes them (EGifPutScreenDesc, a graphics control
   extension for the transparent colour, EGifPutImageDesc, EGifPutLine)
   and prints a hash of each file's bytes, then reads each one back.
   Built with the giflib of thirdparty/libgif. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gif_lib.h"

typedef struct { const unsigned char *data; size_t size, pos; } reader_t;
typedef struct { unsigned char *data; size_t size, cap; } writer_t;

static unsigned long long fnv(const unsigned char *p, size_t n)
{
	unsigned long long h = 1469598103934665603ULL;
	size_t i;
	for (i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ULL; }
	return h;
}

static unsigned long long map_hash(const ColorMapObject *m)
{
	if (m == NULL)
		return 0;
	return fnv((const unsigned char *) m->Colors, sizeof(GifColorType) * (size_t) m->ColorCount);
}

static unsigned long long extensions_hash(const SavedImage *s)
{
	unsigned long long h = 1469598103934665603ULL;
	int k;
	for (k = 0; k < s->ExtensionBlockCount; k++)
	{
		const ExtensionBlock *e = &s->ExtensionBlocks[k];
		unsigned char head[2] = { (unsigned char) e->Function, (unsigned char) e->ByteCount };
		unsigned long long b = e->Bytes ? fnv(e->Bytes, (size_t) e->ByteCount) : 0ULL;
		h ^= fnv(head, 2) + b * 31u + (unsigned long long) k;
		h *= 1099511628211ULL;
	}
	return h;
}

/* GifMakeSavedImage copying the first frame that has extension blocks:
   the copy must keep its colours, pixels and extensions. The copy is
   taken off the file again and not freed (giflib 5.2.2 shared the
   original's extension bytes with it), so closing the file frees only
   what was read */
static void copy_frame(GifFileType *gif)
{
	int i, count = gif->ImageCount;
	for (i = 0; i < count; i++)
		if (gif->SavedImages[i].ExtensionBlockCount > 0)
			break;
	if (i == count)
		return;
	{
		SavedImage original = gif->SavedImages[i];
		SavedImage *copy = GifMakeSavedImage(gif, &original);
		if (copy == NULL)
		{
			printf("copy %d failed\n", i);
			return;
		}
		printf("copy %d map %016llx pixels %016llx extensions %d %016llx of %d %016llx\n", i,
		       map_hash(copy->ImageDesc.ColorMap),
		       copy->RasterBits ? fnv(copy->RasterBits, (size_t) copy->ImageDesc.Width * (size_t) copy->ImageDesc.Height) : 0ULL,
		       copy->ExtensionBlockCount, extensions_hash(copy),
		       original.ExtensionBlockCount, extensions_hash(&original));
		gif->ImageCount = count;
	}
}

static int read_func(GifFileType *gif, GifByteType *buf, int len)
{
	reader_t *r = (reader_t *) gif->UserData;
	size_t n = (size_t) len;
	if (n > 1000) n = 1000;
	if (n > r->size - r->pos) n = r->size - r->pos;
	memcpy(buf, r->data + r->pos, n);
	r->pos += n;
	return (int) n;
}

static int write_func(GifFileType *gif, const GifByteType *buf, int len)
{
	writer_t *w = (writer_t *) gif->UserData;
	if (w->size + (size_t) len > w->cap)
	{
		w->cap = (w->size + (size_t) len) * 2;
		w->data = (unsigned char *) realloc(w->data, w->cap);
	}
	memcpy(w->data + w->size, buf, (size_t) len);
	w->size += (size_t) len;
	return len;
}

static void print_gif(const unsigned char *data, size_t size)
{
	reader_t r = { data, size, 0 };
	int err = 0, i;
	GifFileType *gif = DGifOpen(&r, read_func, &err);
	if (gif == NULL)
	{
		printf("open error %d\n", err);
		return;
	}
	printf("screen %d %d %d %d map %d %016llx\n", gif->SWidth, gif->SHeight,
	       gif->SColorResolution, gif->SBackGroundColor,
	       gif->SColorMap ? gif->SColorMap->ColorCount : 0, map_hash(gif->SColorMap));
	if (DGifSlurp(gif) != GIF_OK)
		printf("slurp error %d\n", gif->Error);
	else
	{
		printf("frames %d\n", gif->ImageCount);
		for (i = 0; i < gif->ImageCount; i++)
		{
			const SavedImage *s = &gif->SavedImages[i];
			const GifImageDesc *d = &s->ImageDesc;
			GraphicsControlBlock gcb;
			printf("frame %d at %d %d size %d %d interlace %d map %d %016llx pixels %016llx",
			       i, d->Left, d->Top, d->Width, d->Height, d->Interlace,
			       d->ColorMap ? d->ColorMap->ColorCount : 0, map_hash(d->ColorMap),
			       s->RasterBits ? fnv(s->RasterBits, (size_t) d->Width * (size_t) d->Height) : 0ULL);
			if (DGifSavedExtensionToGCB(gif, i, &gcb) == GIF_OK)
				printf(" gcb %d %d %d %d", gcb.DisposalMode, gcb.UserInputFlag,
				       gcb.DelayTime, gcb.TransparentColor);
			printf("\n");
		}
		copy_frame(gif);
	}
	DGifCloseFile(gif, &err);
}

/* OXTImageEncodeGIF's sequence (engine/src/igif.cpp), for a picture of
   width x height whose pixels are made from seed, with palette_size
   colours and, unless it is -1, a transparent index */
static void encode(int width, int height, int palette_size, int transparent, unsigned seed)
{
	writer_t w = { NULL, 0, 0 };
	int err = 0, ok = 1, depth = GifBitSize(palette_size), size = 1 << depth, i, y;
	unsigned char *pixels = (unsigned char *) malloc((size_t) width * (size_t) height);
	GifFileType *gif;
	ColorMapObject *map = NULL;

	for (i = 0; i < width * height; i++)
	{
		seed = seed * 1103515245u + 12345u;
		pixels[i] = (unsigned char) (((seed >> 16) % 7 == 0 ? (seed >> 8) : (i / 5 + i / width)) % (unsigned) palette_size);
	}

	gif = EGifOpen(&w, write_func, &err);
	ok = gif != NULL && (map = GifMakeMapObject(size, NULL)) != NULL;
	if (ok)
	{
		for (i = 0; i < size; i++)
		{
			map->Colors[i].Red = (GifByteType) (i < palette_size ? i * 37 : 0);
			map->Colors[i].Green = (GifByteType) (i < palette_size ? 255 - i * 11 : 0);
			map->Colors[i].Blue = (GifByteType) (i < palette_size ? i * 73 : 0);
		}
		if (transparent != -1)
			map->Colors[transparent].Red = map->Colors[transparent].Green =
				map->Colors[transparent].Blue = 0xFF;
		ok = EGifPutScreenDesc(gif, width, height, depth, 0, map) == GIF_OK;
	}
	if (ok && transparent != -1)
	{
		GraphicsControlBlock gcb;
		GifByteType ext[4];
		memset(&gcb, 0, sizeof(gcb));
		gcb.TransparentColor = transparent;
		ok = EGifGCBToExtension(&gcb, ext) == 4
			&& EGifPutExtension(gif, GRAPHICS_EXT_FUNC_CODE, 4, ext) == GIF_OK;
	}
	if (ok)
		ok = EGifPutImageDesc(gif, 0, 0, width, height, false, NULL) == GIF_OK;
	for (y = 0; ok && y < height; y++)
		ok = EGifPutLine(gif, pixels + y * width, width) == GIF_OK;
	if (gif != NULL && EGifCloseFile(gif, &err) == GIF_ERROR)
		ok = 0;
	GifFreeMapObject(map);

	printf("encode %d %d %d %d: %s %lu %016llx\n", width, height, palette_size, transparent,
	       ok ? "ok" : "failed", (unsigned long) w.size, ok ? fnv(w.data, w.size) : 0ULL);
	if (ok)
		print_gif(w.data, w.size);
	free(w.data);
	free(pixels);
}

int main(int argc, char **argv)
{
	if (argc == 2 && strcmp(argv[1], "encode") == 0)
	{
		encode(1, 1, 2, -1, 1);
		encode(16, 16, 2, 1, 2);
		encode(33, 7, 5, -1, 3);
		encode(64, 48, 16, 3, 4);
		encode(200, 3, 129, -1, 5);
		encode(127, 129, 256, 255, 6);
		encode(640, 480, 256, -1, 7);
		return 0;
	}
	if (argc == 2 || argc == 3)
	{
		FILE *f = fopen(argv[1], "rb");
		unsigned char *data;
		long size;
		if (f == NULL)
			return 2;
		fseek(f, 0, SEEK_END);
		size = ftell(f);
		fseek(f, 0, SEEK_SET);
		data = (unsigned char *) malloc((size_t) size + 1);
		if (fread(data, 1, (size_t) size, f) != (size_t) size)
			return 2;
		fclose(f);
		/* a second argument: the first that many bytes alone (a GIF cut off) */
		if (argc == 3 && atol(argv[2]) < size)
			size = atol(argv[2]);
		print_gif(data, (size_t) size);
		free(data);
		return 0;
	}
	fprintf(stderr, "usage: giflib_frames <file> [bytes] | encode\n");
	return 2;
}
