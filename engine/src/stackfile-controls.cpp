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

// Graphics in a stack file, and the old controls: EPS, the palette of colors and the magnifier.
// The other controls have files of their own: stackfile-button.cpp, stackfile-field.cpp,
// stackfile-media.cpp, stackfile-scrollbar.cpp and stackfile-widget.cpp.

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"

#include "util.h"
#include "cdata.h"
#include "mccontrol.h"
#include "graphic.h"
#include "eps.h"
#include "cpalette.h"
#include "magnify.h"
#include "image.h"
#include "gradient.h"
#include "objectstream.h"
#include "globals.h"
#include "stackfileformat.h"

////////////////////////////////////////////////////////////////////////////////

#define GRAPHIC_EXTRA_MITERLIMIT		(1UL << 0)
#define GRAPHIC_EXTRA_FILLGRADIENT		(1UL << 1)
#define GRAPHIC_EXTRA_STROKEGRADIENT	(1UL << 2)
#define GRAPHIC_EXTRA_MARGINS			(1UL << 3)

IO_stat MCGraphic::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	// Extended data area for a graphic consists of:
	//   tag graphic_extensions
	//   if (tag & GRAPHIC_EXTRA_MITERLIMIT)
	//	   float miter_limit	
	//   if (tag & GRAPHIC_EXTRA_STROKEGRADIENT)
	//     gradient stroke_gradient
	//   if (tag & GRAPHIC_EXTRA_FILLGRADIENT)
	//     gradient fill_gradient
	//	 if (tag & GRAPHIC_EXTRA_MARGINS)
	//	   int16 leftmargin
	//     int16 topmargin
	//     int16 rightmargin
	//     int16 bottommargin
	//
	//   MCObject::extensions

	uint4 t_flags;
	t_flags = 0;

	uint4 t_length;
	t_length = 0;

	if (m_stroke_miter_limit != 10.0)
	{
		t_flags |= GRAPHIC_EXTRA_MITERLIMIT;
		t_length += sizeof(float);
	}

	if (m_fill_gradient != NULL)
	{
		t_flags |= GRAPHIC_EXTRA_FILLGRADIENT;
		t_length += MCGradientFillMeasure(m_fill_gradient);
	}

	if (m_stroke_gradient != NULL)
	{
		t_flags |= GRAPHIC_EXTRA_STROKEGRADIENT;
		t_length += MCGradientFillMeasure(m_stroke_gradient);
	}
	
	// MW-2008-08-12: [[ Bug 2849 ]] Margins should be saved in the stackfile
	if (leftmargin != defaultmargin || topmargin != defaultmargin ||
		rightmargin != defaultmargin || bottommargin != defaultmargin)
	{
		t_flags |= GRAPHIC_EXTRA_MARGINS;
		t_length += 8;
	}

	IO_stat t_stat;
	t_stat = p_stream . WriteTag(t_flags, t_length);
	
	if (t_stat == IO_NORMAL && m_stroke_miter_limit != 10.0)
		t_stat = p_stream . WriteFloat32(m_stroke_miter_limit);
		
	if (t_stat == IO_NORMAL && m_fill_gradient != NULL)
		t_stat = MCGradientFillSerialize(m_fill_gradient, p_stream);
		
	if (t_stat == IO_NORMAL && m_stroke_gradient != NULL)
		t_stat = MCGradientFillSerialize(m_stroke_gradient, p_stream);
		
	// MW-2008-08-12: [[ Bug 2849 ]] Margins should be saved in the stackfile
	if (t_stat == IO_NORMAL && (t_flags & GRAPHIC_EXTRA_MARGINS) != 0)
	{
		t_stat = p_stream . WriteS16(leftmargin);
		if (t_stat == IO_NORMAL)
			t_stat = p_stream . WriteS16(topmargin);
		if (t_stat == IO_NORMAL)
			t_stat = p_stream . WriteS16(rightmargin);
		if (t_stat == IO_NORMAL)
			t_stat = p_stream . WriteS16(bottommargin);
	}

	if (t_stat == IO_NORMAL)
		t_stat = MCObject::extendedsave(p_stream, p_part, p_version);

	return t_stat;
}

IO_stat MCGraphic::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_remaining)
{
	IO_stat t_stat;
	t_stat = IO_NORMAL;

	if (p_remaining > 0)
	{
		uint4 t_flags, t_length, t_header_size;
		t_stat = checkloadstat(p_stream . ReadTag(t_flags, t_length, t_header_size));
		if (t_stat == IO_NORMAL)
			t_stat = checkloadstat(p_stream . Mark());

		uint4 t_corrected_length;
		t_corrected_length = 0;

		if (t_stat == IO_NORMAL && (t_flags & GRAPHIC_EXTRA_MITERLIMIT) != 0)
		{
			t_stat = checkloadstat(p_stream . ReadFloat32(m_stroke_miter_limit));
			if (t_length == 0)
				t_corrected_length += 4;
		}

		if (t_stat == IO_NORMAL && (t_flags & GRAPHIC_EXTRA_FILLGRADIENT) != 0)
		{
			MCGradientFillInit(m_fill_gradient, rect);
			t_stat = checkloadstat(MCGradientFillUnserialize(m_fill_gradient, p_stream));
			if (t_length == 0)
				t_corrected_length += MCGradientFillMeasure(m_fill_gradient);
		}

		if (t_stat == IO_NORMAL && (t_flags & GRAPHIC_EXTRA_STROKEGRADIENT) != 0)
		{
			MCGradientFillInit(m_stroke_gradient, rect);
			t_stat = checkloadstat(MCGradientFillUnserialize(m_stroke_gradient, p_stream));
			if (t_length == 0)
				t_corrected_length += MCGradientFillMeasure(m_stroke_gradient);
		}

		// MW-2008-08-12: [[ Bug 2849 ]] Make sure margins are saved with the graphic object
		if (t_stat == IO_NORMAL && (t_flags & GRAPHIC_EXTRA_MARGINS) != 0)
		{
			t_stat = checkloadstat(p_stream . ReadS16(leftmargin));
			if (t_stat == IO_NORMAL)
				t_stat = checkloadstat(p_stream . ReadS16(topmargin));
			if (t_stat == IO_NORMAL)
				t_stat = checkloadstat(p_stream . ReadS16(rightmargin));
			if (t_stat == IO_NORMAL)
				t_stat = checkloadstat(p_stream . ReadS16(bottommargin));
		}

		// During the 3.0.0 development cycle, the graphic extended data area was different since it
		// was done before extendedload/save was added. This means that it is possible for flags to
		// be non-zero, and length to be zero. In this case, we rely on the file pointer not needing
		// updating so we only do the following for non-zero length.
		if (t_stat == IO_NORMAL && t_length != 0)
			t_stat = checkloadstat(p_stream . Skip(t_length));

		if (t_stat == IO_NORMAL)
		{
			if (t_length != 0)
				p_remaining -= t_length;
			else
				p_remaining -= t_corrected_length;

			p_remaining -= t_header_size;
		}
	}

	if (t_stat == IO_NORMAL)
		t_stat = MCObject::extendedload(p_stream, p_version, p_remaining);

	return t_stat;
}

// OXT-Beyond: What the flag becomes when the graphic is written. The table of
//   fonts is made before that. With the flag as it was before, the font of a
//   graphic whose label is new was not in the table, and the graphic got the
//   last one there: the font of another object.
//   A graphic without a label has the empty text that all that is empty shares,
//   which is Unicode in memory for good once its characters were asked for so
//   (sorting lines "international" does it when one is empty). It was then saved
//   with a font record and its extended part in the formats before 7.0.
bool MCGraphic::savesasunicode(uint32_t p_version)
{
	return !MCStringIsEmpty(label) && !MCStringIsNative(label);
}

IO_stat MCGraphic::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	uint2 i;
	IO_stat stat;

	// Ensure that the F_G_LABEL and FF_HAS_UNICODE flags is set correctly
	if (MCStringIsEmpty(label))
		flags &= ~F_G_LABEL;
	else 
		flags |= F_G_LABEL;
		
	if (savesasunicode(p_version))
		m_font_flags |= FF_HAS_UNICODE;
	else
		m_font_flags &= ~FF_HAS_UNICODE;

	
	if ((stat = IO_write_uint1(OT_GRAPHIC, stream)) != IO_NORMAL)
		return stat;

//---- 2.7+:
//  . F_G_ANTI_ALIASED now defined, default false
	uint4 t_old_flags;
	if (p_version < kMCStackFileFormatVersion_2_7)
	{
		t_old_flags = flags;
		flags &= ~F_G_ANTI_ALIASED;
	}
//----

	bool t_has_extensions;
	t_has_extensions = m_stroke_gradient != NULL || m_fill_gradient != NULL || m_stroke_miter_limit != 10.0 ||
		leftmargin != defaultmargin || topmargin != defaultmargin || rightmargin != defaultmargin || bottommargin != defaultmargin;
	if ((stat = MCControl::save(stream, p_part, t_has_extensions || p_force_ext, p_version)) != IO_NORMAL)
		return stat;

//---- 2.7+:
	if (p_version < kMCStackFileFormatVersion_2_7)
		flags = t_old_flags;
//----

	if ((stat = IO_write_uint2(angle, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_uint2(linesize, stream)) != IO_NORMAL)
		return stat;
	switch (flags & F_STYLE)
	{
	case F_G_RECTANGLE:
		break;
	case F_ROUNDRECT:
		if ((stat = IO_write_uint2(roundradius, stream)) != IO_NORMAL)
			return stat;
		break;
	case F_REGULAR:
		if ((stat = IO_write_uint2(nsides, stream)) != IO_NORMAL)
			return stat;
		break;
	case F_OVAL:
		if ((stat = IO_write_uint2(startangle, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_uint2(arcangle, stream)) != IO_NORMAL)
			return stat;
		break;
	case F_POLYGON:
		if ((stat = IO_write_uint2(markerlsize, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_uint2(nmarkerpoints, stream)) != IO_NORMAL)
			return stat;
		for (i = 0 ; i < nmarkerpoints ; i++)
		{
			if ((stat = IO_write_int2(markerpoints[i].x, stream)) != IO_NORMAL)
				return stat;
			if ((stat = IO_write_int2(markerpoints[i].y, stream)) != IO_NORMAL)
				return stat;
		}
	case F_LINE:
	case F_CURVE:
		if ((stat = IO_write_uint2(arrowsize, stream)) != IO_NORMAL)
			return stat;
		if ((stat = IO_write_uint2(nrealpoints, stream)) != IO_NORMAL)
			return stat;
		// MW-2012-02-22: [[ NoScrollSave ]] Adjust the real points by the current group offset.
		for (i = 0 ; i < nrealpoints ; i++)
		{
			if ((stat = IO_write_int2(realpoints[i].x + MCGroupSaveOffset::Get() . x, stream)) != IO_NORMAL)
				return stat;
			if ((stat = IO_write_int2(realpoints[i].y + MCGroupSaveOffset::Get() . y, stream)) != IO_NORMAL)
				return stat;
		}
	}
	if (flags & F_DASHES)
	{
		if ((stat = IO_write_uint2(ndashes, stream)) != IO_NORMAL)
			return stat;
		for (i = 0 ; i < ndashes ; i++)
			if ((stat = IO_write_int1(dashes[i], stream)) != IO_NORMAL)
				return stat;
	}
	
	// MW-2013-11-19: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode; otherwise use
	//   legacy unicode output.
    if (flags & F_G_LABEL)
	{
		if (p_version < kMCStackFileFormatVersion_7_0)
		{
			if ((stat = IO_write_stringref_legacy(label, stream, hasunicode())) != IO_NORMAL)
				return stat;
		}
		else
		{
			if ((stat = IO_write_stringref_new(label, stream, true)) != IO_NORMAL)
				return stat;
		}
	}

    return savepropsets(stream, p_version);
}

IO_stat MCGraphic::load(IO_handle stream, uint32_t version)
{
	uint2 i;
	IO_stat stat;
	Boolean loaddashes = False;

	if ((stat = MCControl::load(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);

//---- 2.7+:
//  . F_G_ANTI_ALIASED now defined
	if (version < kMCStackFileFormatVersion_2_7)
		flags &= ~F_G_ANTI_ALIASED;
//----

	// MW-2012-02-17: [[ IntrinsicUnicode ]] If the unicode tag is set, then we are unicode.
	if ((m_font_flags & FF_HAS_UNICODE_TAG) != 0)
		m_font_flags |= FF_HAS_UNICODE;

	if ((stat = IO_read_uint2(&angle, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if ((stat = IO_read_uint2(&linesize, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	switch (flags & F_STYLE)
	{
	case F_G_RECTANGLE:
		break;
	case F_ROUNDRECT:
		if ((stat = IO_read_uint2(&roundradius, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		break;
	case F_REGULAR:
		if ((stat = IO_read_uint2(&nsides, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		break;
	case F_OVAL:
		if ((stat = IO_read_uint2(&startangle, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_uint2(&arcangle, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		break;
	case F_POLYGON:
		if ((stat = IO_read_uint2(&markerlsize, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_uint2(&nmarkerpoints, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if (nmarkerpoints != 0)
		{
			// OXT-Beyond: C heap memory, as the copy constructor says.
			if (!MCMemoryNewArray(nmarkerpoints, markerpoints))
			{
				nmarkerpoints = 0;
				return checkloadstat(IO_ERROR);
			}
			for (i = 0 ; i < nmarkerpoints ; i++)
			{
				if ((stat = IO_read_int2(&markerpoints[i].x, stream)) != IO_NORMAL)
					return checkloadstat(stat);
				if ((stat = IO_read_int2(&markerpoints[i].y, stream)) != IO_NORMAL)
					return checkloadstat(stat);
			}
		}
	case F_LINE:
	case F_CURVE:
		if ((stat = IO_read_uint2(&arrowsize, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_uint2(&nrealpoints, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if (nrealpoints != 0)
		{
			// OXT-Beyond: C heap memory, as the copy constructor says.
			if (!MCMemoryNewArray(nrealpoints, realpoints))
			{
				nrealpoints = 0;
				return checkloadstat(IO_ERROR);
			}
			for (i = 0 ; i < nrealpoints ; i++)
			{
				if ((stat = IO_read_int2(&realpoints[i].x, stream)) != IO_NORMAL)
					return checkloadstat(stat);
				if ((stat = IO_read_int2(&realpoints[i].y, stream)) != IO_NORMAL)
					return checkloadstat(stat);
			}
		}
		if (version < kMCStackFileFormatVersion_1_4)
			loaddashes = True;
		if (version <= kMCStackFileFormatVersion_1_4)
			arrowsize = DEFAULT_ARROW_SIZE;
		break;
	}
	if (loaddashes || flags & F_DASHES)
	{
		if ((stat = IO_read_uint2(&ndashes, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if (ndashes != 0)
		{
			flags |= F_DASHES;
			// OXT-Beyond: C heap memory, as the copy constructor says.
			if (!MCMemoryNewArray(ndashes, dashes))
			{
				ndashes = 0;
				return checkloadstat(IO_ERROR);
			}
			for (i = 0 ; i < ndashes ; i++)
				if ((stat = IO_read_uint1(&dashes[i], stream)) != IO_NORMAL)
					return checkloadstat(stat);
			// sanity check: ensure dashes are not all 0
			bool t_allzero = true;
			for (i=0; i<ndashes && t_allzero; i++)
				if (dashes[i] > 0)
					t_allzero = false;
			if (t_allzero)
			{
				MCMemoryDeleteArray(dashes);
				dashes = NULL;
				ndashes = 0;
			}
		}
	}
	
	// MW-2013-11-19: [[ UnicodeFileFormat ]] If sfv >= 7000, use unicode; otherwise use
	//   legacy unicode output.
	if (flags & F_G_LABEL)
	{
		if (version < kMCStackFileFormatVersion_7_0)
		{
			if ((stat = IO_read_stringref_legacy(label, stream, hasunicode())) != IO_NORMAL)
				return checkloadstat(stat);
		}
		else
		{
			if ((stat = IO_read_stringref_new(label, stream, true)) != IO_NORMAL)
				return checkloadstat(stat);
		}
    }
	
    return loadpropsets(stream, version);
}

////////////////////////////////////////////////////////////////////////////////

IO_stat MCEPS::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	return defaultextendedsave(p_stream, p_part, p_version);
}

IO_stat MCEPS::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_length)
{
	return defaultextendedload(p_stream, p_version, p_length);
}

IO_stat MCEPS::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	IO_stat stat;

	if ((stat = IO_write_uint1(OT_MCEPS, stream)) != IO_NORMAL)
		return stat;
	if ((stat = MCObject::save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_uint4(size, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write(postscript, sizeof(char), size, stream)) != IO_NORMAL)
		return stat;
	// MW-2013-11-19: [[ UnicodeFileFormat ]] EPS is always ASCII so legacy.
	if ((stat = IO_write_cstring_legacy(prolog, stream, 2)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_int4(MCU_r8toi4(xscale), stream)) != IO_NORMAL)
		return stat;
	if (flags & F_SCALE_INDEPENDENTLY)
		if ((stat = IO_write_int4(MCU_r8toi4(yscale), stream)) != IO_NORMAL)
			return stat;
	if ((stat = IO_write_int2(angle, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_int2(tx, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_int2(ty, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_uint2(ex, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_uint2(ey, stream)) != IO_NORMAL)
		return stat;
	if (flags & F_RETAIN_IMAGE)
		if ((stat = image->save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
			return stat;
	if ((stat = IO_write_uint2(curpage, stream)) != IO_NORMAL)
		return stat;
	if ((stat = IO_write_uint2(pagecount, stream)) != IO_NORMAL)
		return stat;
	uint2 i;
	for (i = 0 ; i < pagecount ; i++)
		if ((stat = IO_write_uint4(pageIndex[i], stream)) != IO_NORMAL)
			return stat;
	return savepropsets(stream, p_version);
}

IO_stat MCEPS::load(IO_handle stream, uint32_t version)
{
	IO_stat stat;

	if ((stat = MCObject::load(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);
	// OXT-Beyond: both are made with new[], and were freed with delete;
	//   and left as they were, so that a read that failed below left them
	//   to be freed again when the object was deleted
	delete[] postscript;
	postscript = nil;
	delete[] prolog;
	prolog = nil;
	if ((stat = IO_read_uint4(&size, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	// OXT-Beyond: Damage, if it is longer than what is left of the file
	//   (IO_too_long_to_read): refused before it is made. The greatest
	//   length made size + 1 nothing, and the rest of the file was then
	//   read past the end of an empty block.
	if (size == MAXUINT4 || IO_too_long_to_read(size, stream))
	{
		size = 0;
		return checkloadstat(IO_ERROR);
	}
	postscript = new (nothrow) char[size + 1];
	if ((stat = IO_read(postscript, size, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	postscript[size] = '\0';
	// MW-2013-11-19: [[ UnicodeFileFormat ]] EPS is always ASCII so legacy.
	// OXT-Beyond: IO_read_cstring_legacy's string is from malloc, and the
	//   prolog is made with new[] everywhere else and freed with delete[]
	char *t_prolog = nil;
	if ((stat = IO_read_cstring_legacy(t_prolog, stream, 2)) != IO_NORMAL)
		return checkloadstat(stat);
	prolog = strclone(t_prolog);
	MCMemoryDeallocate(t_prolog);
	int4 i;
	if ((stat = IO_read_int4(&i, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	xscale = MCU_i4tor8(i);
	if (flags & F_SCALE_INDEPENDENTLY)
	{
		if ((stat = IO_read_int4(&i, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		yscale = MCU_i4tor8(i);
	}
	else
		yscale = xscale;
	if ((stat = IO_read_int2(&angle, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if ((stat = IO_read_int2(&tx, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if ((stat = IO_read_int2(&ty, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if ((stat = IO_read_uint2(&ex, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if ((stat = IO_read_uint2(&ey, stream)) != IO_NORMAL)
		return checkloadstat(stat);
	if (flags & F_RETAIN_IMAGE)
	{
		image = new (nothrow) MCImage;
		image->setparent(this);
		if ((stat = image->load(stream, version)) != IO_NORMAL)
			return checkloadstat(stat);
	}
	if (version > kMCStackFileFormatVersion_1_3)
	{
		if ((stat = IO_read_uint2(&curpage, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if ((stat = IO_read_uint2(&pagecount, stream)) != IO_NORMAL)
			return checkloadstat(stat);
		if (pagecount > 0)
		{
			pageIndex = new (nothrow) uint4[pagecount];
			for (i = 0 ; i < pagecount ; i++)
				if ((stat = IO_read_uint4(&pageIndex[i], stream)) != IO_NORMAL)
					return checkloadstat(stat);
		}
	}
	return loadpropsets(stream, version);
}

////////////////////////////////////////////////////////////////////////////////

IO_stat MCColors::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	return MCObject::defaultextendedsave(p_stream, p_part, p_version);
}

IO_stat MCColors::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_length)
{
	return MCObject::defaultextendedload(p_stream, p_version, p_length);
}

IO_stat MCColors::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	IO_stat stat;

	if ((stat = IO_write_uint1(OT_COLORS, stream)) != IO_NORMAL)
		return stat;
	if ((stat = MCObject::save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
		return stat;
	return savepropsets(stream, p_version);
}

IO_stat MCColors::load(IO_handle stream, uint32_t version)
{
	IO_stat stat;
	if ((stat = MCObject::load(stream, version)) != IO_NORMAL)
		return checkloadstat(stat);
	return loadpropsets(stream, version);
}

////////////////////////////////////////////////////////////////////////////////

IO_stat MCMagnify::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version)
{
	IO_stat stat;

	if ((stat = IO_write_uint1(OT_MAGNIFY, stream)) != IO_NORMAL)
		return stat;
	if ((stat = MCObject::save(stream, p_part, p_force_ext, p_version)) != IO_NORMAL)
		return stat;

	return IO_NORMAL;
}

IO_stat MCMagnify::load(IO_handle stream, uint32_t version)
{
	return MCObject::load(stream, version);
}

IO_stat MCMagnify::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_length)
{
	return defaultextendedload(p_stream, p_version, p_length);
}

IO_stat MCMagnify::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	return defaultextendedsave(p_stream, p_part, p_version);
}
