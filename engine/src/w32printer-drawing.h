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

// What a card draws, on a printer of Windows: the marks of a drawing (metacontext.h),
// drawn with GDI. What GDI can't do, it gets as a picture.

#ifndef __WINDOWS_PRINTER_DRAWING_H__
#define __WINDOWS_PRINTER_DRAWING_H__

#include "metacontext.h"
#include "printer.h"

class OXTGDIMetaContext: public OXTMetaContext
{
public:
	OXTGDIMetaContext(const OXTRectangle& p_page);
	~OXTGDIMetaContext(void);

	void render(HDC p_dc, const OXTPrinterRectangle& p_src_rect, const OXTPrinterRectangle& p_dst_rect);

protected:
	bool candomark(OXTMark *mark);
	void domark(OXTMark *mark);

	bool begincomposite(const OXTRectangle& p_region, OXTGContextRef &r_context);
	void endcomposite(void);
	bool cancompositeclear(void);

private:
	HDC m_dc;
	OXTRectangle m_composite_rect;
	HBITMAP m_composite_bitmap;
	OXTGContextRef m_composite_context;
};

#endif
