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

#ifndef __OXT_IMAGE_HOST__
#define __OXT_IMAGE_HOST__

// What an image asks of the rest of the engine, besides what all controls do (control-host.h) and
// all objects (object-host.h). It is all for the stack called Magnify, in which each pixel of an
// image can be painted (the magnify of the image). The engine's own is in image-host.cpp, and a
// test can have another.
class OXTImageHost
{
public:
	// The stack can be made as large as this, and no larger
	virtual void SetLargestSize(OXTExecContext& ctxt, OXTStack *p_stack, uinteger_t p_width, uinteger_t p_height) = 0;

	// The stack opens as a palette, where such windows come up by the stack with the image
	virtual void OpenPalette(OXTStack *p_stack, OXTStack *p_beside) = 0;

	// The card draws the part of it that is asked for, with all that is on it
	virtual void DrawCard(OXTCard *p_card, OXTContext *p_context, const OXTRectangle& p_part) = 0;

	// The pointer looks in one stack as it does in another
	virtual void ShareCursor(OXTStack *p_stack, OXTStack *p_other) = 0;

protected:
	// (nobody deletes one)
	~OXTImageHost(void) = default;
};

void OXTImageSetHost(OXTImageHost *p_host);
OXTImageHost *OXTImageGetHost(void);

// The engine puts its own there. X_clear_globals calls this
void OXTEngineConnectImages(void);

#endif
