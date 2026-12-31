/* Copyright (C) 2003-2015 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026),
   Emily-Elizabeth Howard (2026) and Stam Kapetanakis (2026); its Git
   history and CHANGELOG.md say what changed. */

#ifndef __OXT_EXEC_GRAPHICS__
#define __OXT_EXEC_GRAPHICS__

// Colours, and drawing into an image.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

void OXTGraphicsExecFlipSelection(OXTExecContext& ctxt, bool horizontal);
void OXTGraphicsExecFlipImage(OXTExecContext& ctxt, OXTImage *image, bool horizontal);

void OXTGraphicsExecResetPaint(OXTExecContext& ctxt);

void OXTGraphicsExecCropImage(OXTExecContext& ctxt, OXTImage *image, OXTRectangle bounds);

void OXTGraphicsExecRotateSelection(OXTExecContext& ctxt, integer_t angle);
void OXTGraphicsExecRotateImage(OXTExecContext& ctxt, OXTImage *image, integer_t angle);

void OXTGraphicsExecPrepareImage(OXTExecContext& ctxt, OXTImage *image);
void OXTGraphicsExecPrepareImageFile(OXTExecContext& ctxt, OXTStringRef filename);

void OXTGraphicsGetImageCacheLimit(OXTExecContext &ctxt, uinteger_t &r_value);
void OXTGraphicsSetImageCacheLimit(OXTExecContext &ctxt, uinteger_t p_value);
void OXTGraphicsGetImageCacheUsage(OXTExecContext &ctxt, uinteger_t &r_value);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_GRAPHICS__
