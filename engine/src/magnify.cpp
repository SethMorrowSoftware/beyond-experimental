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
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "oxtio.h"

#include "util.h"
#include "sellst.h"
#include "stack.h"
#include "card.h"
#include "image.h"
#include "image-host.h"
#include "magnify.h"

OXTMagnify::OXTMagnify()
{}

OXTMagnify::OXTMagnify(const OXTMagnify &mref) : OXTControl(mref)
{}

OXTMagnify::~OXTMagnify()
{}

static OXTMagnifyHandle s_open_magnifier;

OXTMagnify *OXTMagnify::getopen(void)
{
	return s_open_magnifier;
}

Chunk_term OXTMagnify::gettype() const
{
	return CT_MAGNIFY;
}

bool OXTMagnify::visit_self(OXTObjectVisitor* p_visitor)
{
    return p_visitor -> OnControl(this);
}

void OXTMagnify::open()
{
	OXTObject::open();
	s_open_magnifier = this;
	inside = False;
}

void OXTMagnify::close()
{
	OXTObject::close();
	OXTImage *t_image = OXTImage::getmagnified();
	if (t_image != nil)
		t_image->endmag(False);
	s_open_magnifier = nil;
}

Boolean OXTMagnify::kfocusnext(Boolean top)
{
	return False;
}

Boolean OXTMagnify::kfocusprev(Boolean bottom)
{
	return False;
}

Boolean OXTMagnify::mfocus(int2 x, int2 y)
{
	OXTImage *t_image = OXTImage::getmagnified();
	if (t_image != nil)
	{
		if (!inside)
		{
			OXTImageGetHost()->ShareCursor(getstack(), t_image->getstack());
			inside = True;
		}
		return t_image->magmfocus(x, y);
	}
	return False;
}

void OXTMagnify::munfocus()
{
	inside = False;
}

Boolean OXTMagnify::mdown(uint2 which)
{
	OXTImage *t_image = OXTImage::getmagnified();
	if (t_image != nil)
		return t_image->magmdown(which);
	return False;
}

Boolean OXTMagnify::mup(uint2 which, bool p_release)
{
	OXTImage *t_image = OXTImage::getmagnified();
	if (t_image != nil)
		return t_image->magmup(which);
	return False;
}

Boolean OXTMagnify::doubledown(uint2 which)
{
	OXTImage *t_image = OXTImage::getmagnified();
	if (t_image != nil)
		return t_image->magdoubledown(which);
	return False;
}

Boolean OXTMagnify::doubleup(uint2 which)
{
	OXTImage *t_image = OXTImage::getmagnified();
	if (t_image != nil)
		return t_image->magdoubleup(which);
	return False;
}

OXTControl *OXTMagnify::clone(Boolean attach, Object_pos p, bool invisible)
{
	OXTMagnify *newmagnify = new (nothrow) OXTMagnify(*this);
	if (attach)
		newmagnify->attach(p, invisible);
	return newmagnify;
}

// MW-2011-09-06: [[ Redraw ]] Added 'sprite' option - if true, ink and opacity are not set.
void OXTMagnify::draw(OXTDC *dc, const OXTRectangle &dirty, bool p_isolated, bool p_sprite)
{
	OXTImage *t_image = OXTImage::getmagnified();
	if (t_image != nil)
		t_image->magredrawrect(dc, dirty);
}
