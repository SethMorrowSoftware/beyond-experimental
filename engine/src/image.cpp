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
#include "mcio.h"


#include "util.h"
#include "undolst.h"
#include "sellst.h"
#include "image.h"
#include "button.h"
#include "stack.h"
#include "card.h"
#include "mcerror.h"
#include "osspec.h"

#include "context.h"
#include "exec.h"

#include "globals.h"
#include "inputstate.h"
#include "interface-settings.h"

#include "resolution.h"


////////////////////////////////////////////////////////////////////////////////

MCImageHandle MCImage::activeimage;
MCImageHandle MCImage::editedimage;

int2 MCImage::magmx;
int2 MCImage::magmy;
MCRectangle MCImage::magrect;
MCObject *MCImage::magtoredraw;
Boolean MCImage::filledborder;
MCBrush MCImage::brush;
MCBrush MCImage::spray;
MCBrush MCImage::eraser;
MCCursorRef MCImage::cursor;
MCCursorRef MCImage::defaultcursor;

////////////////////////////////////////////////////////////////////////////////

MCPropertyInfo MCImage::kProperties[] =
{
	DEFINE_RW_OBJ_PROPERTY(P_XHOT, Int16, MCImage, XHot)
	DEFINE_RW_OBJ_PROPERTY(P_YHOT, Int16, MCImage, YHot)
	DEFINE_RW_OBJ_PROPERTY(P_HOT_SPOT, Point, MCImage, HotSpot)
	DEFINE_RW_OBJ_PROPERTY(P_FILE_NAME, OptionalString, MCImage, FileName)
	DEFINE_RW_OBJ_PROPERTY(P_ALWAYS_BUFFER, Bool, MCImage, AlwaysBuffer)
	DEFINE_RW_OBJ_PROPERTY(P_IMAGE_PIXMAP_ID, OptionalUInt16, MCImage, ImagePixmapId)
	DEFINE_RW_OBJ_PROPERTY(P_MASK_PIXMAP_ID, OptionalUInt16, MCImage, MaskPixmapId)
	DEFINE_RW_OBJ_PROPERTY(P_DONT_DITHER, Bool, MCImage, DontDither)
	DEFINE_RW_OBJ_PROPERTY(P_MAGNIFY, Bool, MCImage, Magnify)
	DEFINE_RO_OBJ_PROPERTY(P_SIZE, UInt16, MCImage, Size)
	DEFINE_RW_OBJ_PROPERTY(P_CURRENT_FRAME, UInt16, MCImage, CurrentFrame)
	DEFINE_RO_OBJ_PROPERTY(P_FRAME_COUNT, Int16, MCImage, FrameCount)
	DEFINE_RW_OBJ_PROPERTY(P_PALINDROME_FRAMES, Bool, MCImage, PalindromeFrames)
	DEFINE_RW_OBJ_PROPERTY(P_CONSTANT_MASK, Bool, MCImage, ConstantMask)
	DEFINE_RW_OBJ_PROPERTY(P_REPEAT_COUNT, Int16, MCImage, RepeatCount)
	// OXT-Beyond: the pace of an animated image, set from script
	DEFINE_RW_OBJ_PROPERTY(P_FRAME_DURATIONS, String, MCImage, FrameDurations)
	DEFINE_RW_OBJ_PROPERTY(P_PLAY_RATE, Double, MCImage, PlayRate)
	DEFINE_RO_OBJ_PROPERTY(P_FORMATTED_HEIGHT, Int16, MCImage, FormattedHeight)
	DEFINE_RO_OBJ_PROPERTY(P_FORMATTED_WIDTH, Int16, MCImage, FormattedWidth)
	DEFINE_RW_OBJ_PROPERTY(P_TEXT, BinaryString, MCImage, Text)
	DEFINE_RW_OBJ_PROPERTY(P_IMAGE_DATA, BinaryString, MCImage, ImageData)
	DEFINE_RW_OBJ_PROPERTY(P_MASK_DATA, BinaryString, MCImage, MaskData)
	DEFINE_RW_OBJ_PROPERTY(P_ALPHA_DATA, BinaryString, MCImage, AlphaData)
	DEFINE_RW_OBJ_ENUM_PROPERTY(P_RESIZE_QUALITY, InterfaceImageResizeQuality, MCImage, ResizeQuality)
	DEFINE_RO_OBJ_ENUM_PROPERTY(P_PAINT_COMPRESSION, InterfaceImagePaintCompression, MCImage, PaintCompression)
	DEFINE_RW_OBJ_PROPERTY(P_ANGLE, Int16, MCImage, Angle)
    DEFINE_RW_OBJ_PROPERTY(P_CENTER_RECTANGLE, OptionalRectangle, MCImage, CenterRectangle)
    DEFINE_RO_OBJ_RECORD_PROPERTY(P_METADATA, MCImage, Metadata)

};

MCObjectPropertyTable MCImage::kPropertyTable =
{
	&MCControl::kPropertyTable,
	sizeof(kProperties) / sizeof(kProperties[0]),
	&kProperties[0],
	nil,
};

////////////////////////////////////////////////////////////////////////////////

MCImage *MCImage::getactive(void)
{
	return activeimage . IsValid() ? activeimage . Get() : nil;
}

MCImage *MCImage::getedited(void)
{
	return editedimage . IsValid() ? editedimage . Get() : nil;
}

void MCImage::initializeinuse(void)
{
	activeimage = nil;
	editedimage = nil;
}

void MCImage::forgetedited(void)
{
	editedimage = nil;
}

////////////////////////////////////////////////////////////////////////////////

MCImage::MCImage()
{
	angle = 0;
	flags &= ~(F_SHOW_BORDER | F_TRAVERSAL_ON);
    
	m_rep = nil;
	m_resampled_rep = nil;
	m_image_opened = false;
	m_has_transform = false;

	// MW-2013-10-25: [[ Bug 11300 ]] Images start off unflipped.
	m_flip_x = false;
	m_flip_y = false;

	m_locked_rep = nil;
	m_locked_image = nil;
	m_locked_bitmap = nil;

	m_needs = nil;

	filename = MCValueRetain(kMCEmptyString);

	xhot = yhot = 1;
	currentframe = 0;
	repeatcount = 0;
	irepeatcount = 0;
	resizequality = INTERPOLATION_BOX;
    
    m_center_rect = MCRectangleMake(INT16_MIN, INT16_MIN, UINT16_MAX, UINT16_MAX);
    
    // MM-2014-07-31: [[ ThreadedRendering ]] Used to ensure the image animate message is only posted from a single thread.
    m_animate_posted = false;
    
	// OXT-Beyond: every frame keeps its file's own duration, at its own pace.
	m_frame_durations = nil;
	m_frame_durations_count = 0;
	m_play_rate = 1.0;
}

MCImage::MCImage(const MCImage &iref) : MCControl(iref)
{
	m_rep = nil;
	m_resampled_rep = nil;
	m_image_opened = false;
	m_has_transform = false;

	// MW-2013-10-25: [[ Bug 11300 ]]  Images start off unflipped.
	m_flip_x = false;
	m_flip_y = false;
	
	m_locked_rep = nil;
	m_locked_image = nil;
	m_locked_bitmap = nil;
	m_needs = nil;
    
	// OXT-Beyond: (before setbitmap looks at it: it asked for whatever frame the
	//   memory had held before)
	currentframe = 0;
    
    filename = MCValueRetain(iref.filename);
	
    if (iref.isediting())
	{
		MCImageBitmap *t_bitmap = nil;
		/* UNCHECKED */static_cast<MCMutableImageRep*>(iref.m_rep)->copy_selection(t_bitmap);
		setbitmap(t_bitmap, 1.0);
		if (static_cast<MCMutableImageRep*>(iref.m_rep)->has_selection())
		{
			xhot = t_bitmap->width >> 1;
			yhot = t_bitmap->height >> 1;
		}
		MCImageFreeBitmap(t_bitmap);
	}
	else
	{
		xhot = iref.xhot;
		yhot = iref.yhot;
		if (iref . m_rep != nil)
			m_rep = iref . m_rep->Retain();
	}

	angle = iref.angle;
	repeatcount = iref.repeatcount;
	irepeatcount = 0;
	resizequality = iref.resizequality;
    
    m_center_rect = iref.m_center_rect;
    
    // MM-2014-07-31: [[ ThreadedRendering ]] Used to ensure the image animate message is only posted from a single thread.
    m_animate_posted = false;

	// OXT-Beyond: an image made from this one (clone, "copy ... to") animates
	//   as its original does now, script settings included; it gets none
	//   on failure. A paste from the clipboard is made from the image as it
	//   would be saved, so it keeps neither.
	m_frame_durations = nil;
	m_frame_durations_count = 0;
	if (iref.m_frame_durations != nil &&
		MCMemoryNewArray(iref.m_frame_durations_count, m_frame_durations))
	{
		MCMemoryCopy(m_frame_durations, iref.m_frame_durations, iref.m_frame_durations_count * sizeof(uint32_t));
		m_frame_durations_count = iref.m_frame_durations_count;
	}
	m_play_rate = iref.m_play_rate;
}

MCImage::~MCImage()
{
	while (opened)
		close();

	if (m_needs != nil)
		notifyneeds(true);

	if (m_rep != nil)
	{
		m_rep->Release();
		m_rep = nil;
	}

	if (m_resampled_rep != nil)
	{
		m_resampled_rep->Release();
		m_resampled_rep = nil;
	}
	
	MCValueRelease(filename);

	MCMemoryDeleteArray(m_frame_durations);
}

// OXT-Beyond: see image.h. The default path (no frameDurations, a playRate
//   of 1) answers the image rep's own duration untouched, so the pace of
//   every animation no script has changed is exactly what it was.
bool MCImage::getplaybackframeduration(uindex_t p_index, uint32_t &r_duration)
{
	if (m_rep == nil)
		return false;

	uint32_t t_duration;
	if (!m_rep->GetFrameDuration(p_index, t_duration))
		return false;

	if (m_frame_durations != nil && p_index < m_frame_durations_count &&
		m_frame_durations[p_index] != kMCImageFrameDurationFromFile)
		t_duration = m_frame_durations[p_index];

	if (m_play_rate != 1.0)
	{
		// The rate is positive (SetPlayRate refuses anything else); round to
		// the nearest millisecond and keep within the timer's range.
		double t_scaled;
		t_scaled = floor(t_duration / m_play_rate + 0.5);
		if (t_scaled > (double)INT32_MAX)
			t_scaled = (double)INT32_MAX;
		t_duration = (uint32_t)t_scaled;
	}

	r_duration = t_duration;
	return true;
}

Chunk_term MCImage::gettype() const
{
	return CT_IMAGE;
}

const char *MCImage::gettypestring()
{
	return MCimagestring;
}

bool MCImage::visit_self(MCObjectVisitor* p_visitor)
{
    return p_visitor -> OnImage(this);
}

void MCImage::open()
{
	MCControl::open();
	
	// MW-2012-08-27: [[ Bug ]] Force image opening when there is no drawdata
	//   and buffer image is set.
	if ((opened == 1) && (MCInterfaceControlSettings() . buffer_hidden_images || flags & F_I_ALWAYS_BUFFER))
		openimage();
}

void MCImage::close()
{
	if (state & CS_OWN_SELECTION)
		endsel();
	if (state & CS_MAGNIFY)
		endmag(True);
	
	// IM-2014-06-26: [[ Bug 12702 ]] Make sure editing is finished when closing.
	recompress();
	// OXT-Beyond: and pixels held uncompressed are compressed, as the paint
	//   tools' are, so an image off screen keeps only its compressed data.
	ensurecompressed();
	
	if (opened == 1 && m_image_opened)
		closeimage();
	MCControl::close();
}

Boolean MCImage::mfocus(int2 x, int2 y)
{
	if (!(flags & F_VISIBLE || showinvisible())
	    || (flags & F_DISABLED && getstack()->gettool(this) == T_BROWSE))
		return False;
	
	mx = x;
	my = y;
	
	if (state & CS_MAGNIFY && state & CS_MAG_DRAG)
	{
		MCRectangle brect;
		brect = MCU_reduce_rect(magrect, -MAG_WIDTH);
		magrect.x += mx - startx;
		magrect.y += my - starty;
		int2 oldx = magrect.x;
		int2 oldy = magrect.y;
		MCRectangle trect = MCU_intersect_rect(rect, getcard()->getrect());
		magrect = MCU_bound_rect(magrect, trect.x - rect.x, trect.y - rect.y,
		                         trect.width, trect.height);
		brect = MCU_union_rect(brect, MCU_reduce_rect(magrect, -MAG_WIDTH));
		startx = mx + (magrect.x - oldx);
		starty = my + (magrect.y - oldy);
		brect.x += rect.x;
		brect.y += rect.y;

		layer_redrawrect(brect);
		magredrawdest(brect);

		return True;
	}

	if (isediting() &&
		static_cast<MCMutableImageRep *>(m_rep) -> image_mfocus(x, y))
		return True;
	

	switch(getstack() -> gettool(this))
	{
	case T_BRUSH:
	case T_BUCKET:
	case T_CURVE:
	case T_ERASER:
	case T_LASSO:
	case T_LINE:
	case T_OVAL:
	case T_PENCIL:
	case T_POLYGON:
	case T_RECTANGLE:
	case T_REGULAR_POLYGON:
	case T_ROUND_RECT:
	case T_SELECT:
	case T_SPRAY:
	case T_TEXT:
		if (!iseditable() || !MCU_point_in_rect(rect, x, y))
			return False;
		message_with_args(MCM_mouse_move, x, y);
		break;
	case T_BROWSE:
	case T_POINTER:
	case T_IMAGE:
	case T_HELP:
		return MCControl::mfocus(x, y);
	default:
		return False;
	}
	return True;

}

Boolean MCImage::mdown(uint2 which)
{
	if (state & CS_MFOCUSED)
		return False;
		
	if (state & CS_MENU_ATTACHED)
		return MCObject::mdown(which);
	
	state |= CS_MFOCUSED;
	
	switch (which)
	{
	case Button3:
	case Button1:
			switch (getstack()->gettool(this))
			{
			case T_BROWSE:
				message_with_args(MCM_mouse_down, which);
				break;
			case T_POINTER:
			case T_IMAGE:
				if (which != Button1)
				{
					message_with_args(MCM_mouse_down, which);
					break;
				}
				if (state & CS_MAGNIFY)
					endmag(True);
				finishediting();
				start(True);
				if (state & CS_SIZE)
				{
					if (MCInputGetModifiers() & MS_CONTROL)
					{ //cropping
						state |= CS_EDITED;
						m_current_width = rect.width;
						m_current_height = rect.height;
					}
					if (state & CS_IMAGE_PM)
					{
						state &= ~CS_SIZE;
						state |= CS_MOVE;
						MCselected->startmove(mx, my, False);
					}
				}
				break;
			case T_HELP:
				break;
			default:
				if (state & CS_MAGNIFY
						&& !MCU_point_in_rect(magrect, mx - rect.x, my - rect.y)
						&& MCU_point_in_rect(MCU_reduce_rect(magrect, -MAG_WIDTH),
											 mx - rect.x, my - rect.y))
				{
					startx = mx;
					starty = my;
					MCRectangle brect;
					state &= ~CS_MAGNIFY;
					brect = MCU_reduce_rect(magrect, -MAG_WIDTH);
					brect.x += rect.x;
					brect.y += rect.y;
					brect.width = (brect.width + (brect.x & 0x07) + 0x07) & ~0x07;
					brect.x &= ~0x07;
					// MW-2011-08-18: [[ Layers ]] Invalidate the brush rect.
					layer_redrawrect(brect);
					state |= CS_MAGNIFY | CS_MAG_DRAG;

					if (state & CS_MAGNIFY)
						magredrawdest(brect);
				}
				else
				{
					switch (getstack()->gettool(this))
					{
					case T_BRUSH:
					case T_SPRAY:
					case T_ERASER:
					case T_PENCIL:
						if (MCInputGetModifiers() & MS_CONTROL)
						{
							if (state & CS_MAGNIFY)
								endmag(True);
							else
								startmag(mx - rect.x, my - rect.y);

							return True;
						}
					default:
						break;
					}

					if (canedit() &&
						static_cast<MCMutableImageRep *>(m_rep) -> image_mdown(which))
						return True;

					startediting(which);
				}

				break;
			}
		break;
	case Button2:
		message_with_valueref_args(MCM_mouse_down, MCSTR("2"));
		break;
	}
	return True;
}

Boolean MCImage::mup(uint2 which, bool p_release)
{
	if (!(state & CS_MFOCUSED))
		return False;

	if (state & CS_MENU_ATTACHED)
		return MCObject::mup(which, p_release);
		
	state &= ~CS_MFOCUSED;
	if (state & CS_GRAB)
	{
		ungrab(which);
		return True;
	}
	
	if (state & CS_MAGNIFY && state & CS_MAG_DRAG)
	{
		state &= ~CS_MAG_DRAG;
		return True;
	}

	if (isediting() &&
		static_cast<MCMutableImageRep *>(m_rep) -> image_mup(which))
		return True;

	MCRectangle srect;
	MCU_set_rect(srect, mx, my, 1, 1);
	switch(getstack() -> gettool(this))
	{
	case T_BROWSE:
		if (!p_release && maskrect(srect))
			message_with_args(MCM_mouse_up, which);
		else
			message_with_args(MCM_mouse_release, which);
		break;
	case T_IMAGE:
	case T_POINTER:
		{
			if (which != Button1)
			{
                if (p_release)
                    message_with_args(MCM_mouse_release, which);
                else
                    message_with_args(MCM_mouse_up, which);
				break;
			}
			uint32_t t_pixwidth, t_pixheight;
			getgeometry(t_pixwidth, t_pixheight);

			if ((t_pixwidth != rect.width || t_pixheight != rect.height)
					&& state & CS_SIZE && state & CS_EDITED)
			{
				crop(NULL);
			}
			// MM-2014-04-09: [[ Bug 11689 ]] Let end take care of unsetting the CS_SIZE flag.
			//  Doing so here prevents resize control being sent.
			state &= ~CS_EDITED;
			end(false, p_release);
			if (state & CS_MAGNIFY)
				magredrawdest(rect);
			if (!p_release && maskrect(srect))
				message_with_args(MCM_mouse_up, which);
            else
                message_with_args(MCM_mouse_release, which);
		}
		break;
	case T_HELP:
		help();
		break;
	default:
		break;
	}
	return True;
}

Boolean MCImage::doubledown(uint2 which)
{
	if (isediting() && static_cast<MCMutableImageRep*>(m_rep)->image_doubledown(which) == True)
		return True;
	return MCControl::doubledown(which);
}

Boolean MCImage::doubleup(uint2 which)
{
	if (isediting() && static_cast<MCMutableImageRep*>(m_rep)->image_doubleup(which) == True)
		return True;
	return MCControl::doubleup(which);
}

void MCImage::timer(MCNameRef mptr, MCParameter *params)
{
	if (MCNameIsEqualToCaseless(mptr, MCM_internal))
	{
		if (state & CS_OWN_SELECTION)
		{
			dashoffset++;
			dashoffset &= 0x07;
			MCRectangle trect = selrect;
			trect.x += rect.x;
			trect.y += rect.y;
			// MW-2011-08-18: [[ Layers ]] Redraw the affected rect.
			layer_redrawrect(trect);
			if (state & CS_MAGNIFY)
				magredrawdest(trect);
			MCscreen->addtimer(this, MCM_internal, MCInterfaceRateSettings() . move_speed);
		}
		else
			if ((isvisible() || m_needs) && irepeatcount && m_rep != nil && m_rep->GetFrameCount() > 1)
			{
                // MM-2014-07-31: [[ ThreadedRendering ]] Flag that there is no longer an image animation message pending.
                m_animate_posted = false;
                
				advanceframe();
				if (irepeatcount)
				{
					// IM-2014-11-25: [[ ImageRep ]] Use ImageRep method to get frame duration
					uint32_t t_frame_duration;
					// OXT-Beyond: through the frameDurations and playRate
					if (getplaybackframeduration(currentframe, t_frame_duration))
						MCscreen->addtimer(this, MCM_internal, t_frame_duration);
				}
			}
	}
	else if (MCNameIsEqualToCaseless(mptr, MCM_internal2))
		{
			if (state & CS_MAGNIFY)
			{
				switch (getstack()->gettool(this))
				{
				case T_BROWSE:
				case T_POINTER:
				case T_IMAGE:
				case T_BRUSH:
				case T_BUCKET:
				case T_CURVE:
				case T_DROPPER:
				case T_ERASER:
				case T_LASSO:
				case T_LINE:
				case T_OVAL:
				case T_PENCIL:
				case T_POLYGON:
				case T_RECTANGLE:
				case T_REGULAR_POLYGON:
				case T_ROUND_RECT:
				case T_SELECT:
				case T_SPRAY:
				case T_TEXT:
					{
						if (!(state & CS_OWN_SELECTION))
						{
							dashoffset++;
							dashoffset &= 0x07;
						}
						MCRectangle trect = MCU_reduce_rect(magrect, -MAG_WIDTH);
						trect.x += rect.x;
						trect.y += rect.y;
						// MW-2011-08-18: [[ Layers ]] Redraw the affected rect.
						layer_redrawrect(trect);
						MCscreen->addtimer(this, MCM_internal2, MCInterfaceRateSettings() . move_speed);
					}
					break;
				default:
					endmag(True);
					break;
				}
			}
		}
		else
			MCControl::timer(mptr, params);
}

void MCImage::applyrect(const MCRectangle &nrect)
{
	MCRectangle orect = rect;
	rect = nrect;

	// IM-2013-12-17: [[ Bug 11604 ]] Notify mutable image rep of change in image rect
	if (m_rep != nil && m_rep->GetType() == kMCImageRepMutable)
		static_cast<MCMutableImageRep*>(m_rep)->owner_rect_changed(rect);
	
	if (!(state & CS_SIZE) || !(state & CS_EDITED))
	{
		// IM-2013-04-15: [[ BZ 10827 ]] if the image has rotation then apply_transform()
		// will reset the rect otherwise it will stay as set, in which case we can avoid
		// the call to apply_transform() and any costly image loading that might cause
		if (angle != 0)
		apply_transform();
		if ((rect.width != orect.width || rect.height != orect.height) && m_rep != nil)
		{
			layer_rectchanged(orect, true);
			notifyneeds(false);
		}
	}
}

void MCImageSetMask(MCImageBitmap *p_bitmap, uint8_t *p_mask_data, uindex_t p_mask_size, bool p_is_alpha)
{
	uint32_t t_mask_stride = MCMin(p_mask_size / p_bitmap->height, p_bitmap->width);
	uint32_t t_width = t_mask_stride;

	uint8_t *t_src_ptr = p_mask_data;
	uint8_t *t_dst_ptr = (uint8_t*)p_bitmap->data;
	for (uindex_t y = 0; y < p_bitmap->height; y++)
	{
		uint8_t *t_src_row = t_src_ptr;
		uint32_t *t_dst_row = (uint32_t*)t_dst_ptr;
		for (uindex_t x = 0; x < t_width; x++)
		{
			uint8_t t_r, t_g, t_b, t_alpha;
			MCGPixelUnpackNative(*t_dst_row, t_r, t_g, t_b, t_alpha);
			
			t_alpha = *t_src_row++;
			
			// with maskdata, nonzero is fully opaque
			if (!p_is_alpha && t_alpha > 0)
				t_alpha = 0xFF;
			*t_dst_row++ = MCGPixelPackNative(t_r, t_g, t_b, t_alpha);
		}
		t_src_ptr += t_mask_stride;
		t_dst_ptr += p_bitmap->stride;
	}

	MCImageBitmapCheckTransparency(p_bitmap);
}

void MCImage::select()
{
	MCControl::select();
	if (state & CS_MAGNIFY)
		magredrawdest(rect);
}

void MCImage::deselect()
{
	MCControl::deselect();
	if (state & CS_MAGNIFY)
		magredrawdest(rect);
}

void MCImage::undo(Ustruct *us)
{
	switch (us->type)
	{
	case UT_PAINT:
		{
			// The image has another picture than the one that was painted in when it was
			// saved or copied, say, or got new data. The painting can be taken back in it
			// if it has the same size.
			if (!isediting() && !reopenediting(us->ud.picture))
				break;

			static_cast<MCMutableImageRep*>(m_rep)->image_undo(us);
		}
		break;
	default:
		MCControl::undo(us);
	}
}

void MCImage::freeundo(Ustruct *us)
{
	switch (us->type)
	{
	case UT_PAINT:
		MCImageFreeBitmap(us->ud.picture);
		us->ud.picture = nil;
		break;
	default:
		MCControl::freeundo(us);
		break;
	}
}

MCControl *MCImage::clone(Boolean attach, Object_pos p, bool invisible)
{
	recompress();
	MCImage *newiptr = new (nothrow) MCImage(*this);
	if (attach)
		newiptr->attach(p, invisible);
	return newiptr;
}

Boolean MCImage::maskrect(const MCRectangle &srect)
{
	if (!(flags & F_VISIBLE || showinvisible()))
		return False;
	MCRectangle drect = MCU_intersect_rect(srect, rect);
	if (drect.width == 0 || drect.height == 0)
		return False;
	if (srect.width != 1 || srect.height != 1)
		return True; // selection rect is not masked
	if (state & CS_IMAGE_PM && !(state & CS_MASK_PM))
		return True;

	// MW-2007-09-11: [[ Bug 5177 ]] If the object is currently selected, make its mask the whole rectangle
	MCGImageFrame t_frame;
	if (!getstate(CS_SELECTED) && m_rep != nil && m_rep->LockImageFrame(currentframe, getdevicescale(), t_frame))
	{
		int32_t t_x = srect.x - rect.x;
		int32_t t_y = srect.y - rect.y;
		if (m_has_transform)
		{
			MCGAffineTransform t_inverted = MCGAffineTransformInvert(m_transform);
			MCGPoint t_src_point = MCGPointApplyAffineTransform(MCGPointMake(t_x, t_y), t_inverted);
			t_x = t_src_point.x;
			t_y = t_src_point.y;
		}
		
		// IM-2013-10-30: [[ FullscreenMode ]] Account for image density when locating pixel position
		// IM-2014-08-07: [[ Bug 13021 ]] Split density into x / y scale components
		t_x = t_x * t_frame.x_scale;
		t_y = t_y * t_frame.y_scale;
		
		uint32_t t_width, t_height;
		t_width = MCGImageGetWidth(t_frame.image);
		t_height = MCGImageGetHeight(t_frame.image);

		uint32_t t_pixel = 0;
		if (t_x >= 0 && t_y >= 0 && t_x < t_width && t_y < t_height)
			MCGImageGetPixel(t_frame.image, t_x, t_y, t_pixel);

		m_rep->UnlockImageFrame(currentframe, t_frame);
		return MCGPixelGetNativeAlpha(t_pixel) != 0;
	}
	else
		return True;
}

// MW-2011-09-20: [[ Collision ]] The image's shape depends on its properties.
bool MCImage::lockshape(MCObjectShape& r_shape)
{
	// Make sure we consider the case where only the image bits are rendered.
	if (getflag(F_SHOW_BORDER) ||
	    (getstate(CS_KFOCUSED) && (extraflags & EF_NO_FOCUS_BORDER) == 0) ||
		getcompression() == F_PICT || m_rep == nil)
	{
		r_shape . type = kMCObjectShapeComplex;
		r_shape . bounds = getrect();
		return true;
	}
	
	MCRectangle t_bounds;
	t_bounds = getrect();
	
	MCPoint t_origin;
	t_origin = MCPointMake(t_bounds.x, t_bounds.y);

	return lockbitmapshape(t_bounds, t_origin, r_shape);
}

// IM-2013-10:16: [[ ResIndependence ]] Split out image bitmap shape functionality for use
// when locking button icon shapes
bool MCImage::lockbitmapshape(const MCRectangle &p_bounds, const MCPoint &p_origin, MCObjectShape &r_shape)
{
	bool t_mask, t_alpha;
	MCImageBitmap *t_bitmap = nil;
	
	if (!lockbitmap(t_bitmap, true))
		return false;
	
	t_mask = MCImageBitmapHasTransparency(t_bitmap, t_alpha);
	
	// If the image has no mask, then it is a solid rectangle.
	if (!t_mask)
	{
		MCRectangle t_rect;
		t_rect = getrect();
		
		r_shape . type = kMCObjectShapeRectangle;
		r_shape . bounds = p_bounds;
		r_shape . rectangle = MCRectangleMake(p_origin . x, p_origin . y, t_rect . width, t_rect . height);
		unlockbitmap(t_bitmap);
		return true;
	}
	
	// Otherwise we have a nice mask to pass back!
	// IM-2014-08-01: [[ Bug 13021 ]] lockbitmap() always returns an image with 1.0 scale
	r_shape . type = kMCObjectShapeMask;
	r_shape . bounds = p_bounds;
	r_shape . mask . origin . x = p_origin . x;
	r_shape . mask . origin . y = p_origin . y;
	r_shape . mask . bits = t_bitmap;
	r_shape . mask . scale = 1.0;
	return true;
}

void MCImage::unlockshape(MCObjectShape& p_shape)
{
	if (p_shape . type == kMCObjectShapeMask)
		unlockbitmap(p_shape . mask . bits);
}

//-----------------------------------------------------------------------------
//  Redraw Management

// MW-2011-09-06: [[ Redraw ]] Added 'sprite' option - if true, ink and opacity are not set.
void MCImage::draw(MCDC *dc, const MCRectangle& p_dirty, bool p_isolated, bool p_sprite)
{
	MCRectangle dirty;
	dirty = p_dirty;

	/* OVERHAUL - REVISIT - not sure setting F_OPAQUE has any effect here */
	//if (maskimagealpha != NULL)
	//	flags &= ~F_OPAQUE;
	//else
	//	flags |= F_OPAQUE;
	
	if (!p_isolated)
	{
		// MW-2011-09-06: [[ Redraw ]] If rendering as a sprite, don't change opacity or ink.
		if (!p_sprite)
		{
			dc -> setfunction(ink);
			dc -> setopacity(blendlevel * 255 / 100);
		}
	}

	bool t_need_group = false;
	if (!p_isolated)
	{
		// MW-2009-06-10: [[ Bitmap Effects ]]
		t_need_group = getflag(F_SHOW_BORDER) || getstate(CS_KFOCUSED) || getcompression() == F_PICT || m_bitmap_effects != NULL;
		if (t_need_group)
		{
			if (m_bitmap_effects == NULL)
				dc -> begin(false);
			else
			{
				if (!dc -> begin_with_effects(m_bitmap_effects, rect))
					return;
				dirty = dc -> getclip();
			}
		}
	}

	int2 xorigin;
	int2 yorigin;

	MCRectangle trect;
	trect = MCU_intersect_rect(dirty, getrect());
	uint32_t t_pixwidth, t_pixheight;
	getgeometry(t_pixwidth, t_pixheight);
	if (state & CS_SIZE && state & CS_EDITED && (t_pixwidth != rect.width || t_pixheight != rect.height))
		compute_gravity(trect, xorigin, yorigin);
	else
	{
		xorigin = trect.x - rect.x;
		yorigin = trect.y - rect.y;
	}
	drawme(dc, xorigin, yorigin, trect.width, trect.height, trect.x, trect.y, trect.width, trect.height);

	if (getflag(F_SHOW_BORDER))
	{
		if (getflag(F_3D))
			draw3d(dc, rect, ETCH_RAISED, borderwidth);
		else
			drawborder(dc, rect, borderwidth);
	}

	if (getstate(CS_KFOCUSED))
		drawfocus(dc, p_dirty);

	if (!p_isolated)
	{
		if (t_need_group)
			dc -> end();

		if (isediting())
			static_cast<MCMutableImageRep*>(m_rep)->drawsel(dc);

		if (getstate(CS_MAGNIFY))
			drawmagrect(dc);
	}
}

//  Redraw Management
//-----------------------------------------------------------------------------

// MW-2012-03-28: [[ Bug 10130 ]] This is a no-op as the image object has no
//   font.
bool MCImage::recomputefonts(MCFontRef p_parent_font, bool p_force)
{
	return false;
}

///////////////////////////////////////////////////////////////////////////////

bool MCImage::getclipboardtext(MCDataRef& r_data)
{
	bool t_success = true;
	
	recompress();
	// OXT-Beyond: the clipboard has the data the image would save.
	if (!ensurecompressed())
		return false;
	if (getcompression() == F_RLE)
	{
		MCImageBitmap *t_bitmap = nil;
		t_success = lockbitmap(t_bitmap, false);

		if (t_success)
			t_success = MCImageCreateClipboardData(t_bitmap, r_data);
		unlockbitmap(t_bitmap);
	}
	else if (m_rep != nil)
	{
		MCImageRepType t_type = m_rep->GetType();
		void *t_bytes = nil;
		uindex_t t_size = 0;
		if (t_type == kMCImageRepResident)
			static_cast<MCResidentImageRep*>(m_rep)->GetData(t_bytes, t_size);
		else if (t_type == kMCImageRepVector)
			static_cast<MCVectorImageRep*>(m_rep)->GetData(t_bytes, t_size);
		else
			t_success = false;
		
		if (t_success)
			t_success = MCDataCreateWithBytes((const char_t *)t_bytes, t_size, r_data);
	}
	else
		t_success = false;
	
	return t_success;
}

///////////////////////////////////////////////////////////////////////////////

void MCImage::flip(bool p_horz)
{
	// Invert the flip states.
	if (p_horz)
		m_flip_x = !m_flip_x;
	else
		m_flip_y = !m_flip_y;
	
	// Update the transform.
	apply_transform();

	// Ensure we redraw.
	layer_redrawall();
	notifyneeds(false);
}

void MCImage::apply_transform()
{
	uindex_t t_width = rect.width;
	uindex_t t_height = rect.height;
	/* UNCHECKED */ getsourcegeometry(t_width, t_height);

	// MW-2013-10-25: [[ Bug 11300 ]] Make sure we apply a flip transform if
	//   required and there are no other transforms to apply.
	if (angle != 0)
		rotate_transform(angle);
	else if (rect.width != t_width || rect.height != t_height)
		resize_transform();
	else if (m_flip_x || m_flip_y)
		flip_transform();
	else
		m_has_transform = false;
	
	if (m_resampled_rep != nil && !(m_has_transform && MCGAffineTransformIsRectangular(m_transform) && m_resampled_rep->Matches(rect.width, rect.height, m_transform.a == -1.0, m_transform.d == -1.0, m_rep)))
	{
		m_resampled_rep->Release();
		m_resampled_rep = nil;
	}
}

// OXT-Beyond: (from drawme, so that MCControl::redraw can ask for it before it
//   decides what is drawn)
bool MCImage::updaterect(void)
{
	if (m_rep == nil || ((state & CS_SIZE) && (state & CS_EDITED)))
		return false;

	MCRectangle t_old_rect;
	t_old_rect = rect;
	apply_transform();

	return !MCU_equal_rect(rect, t_old_rect);
}

///////////////////////////////////////////////////////////////////////////////

void MCImage::sourcerectchanged(MCRectangle p_new_rect)
{
	MCRectangle t_old_rect = rect;
	rect = p_new_rect;
	layer_rectchanged(t_old_rect, true);
}

void MCImage::invalidate_rep(MCRectangle &p_rect)
{
	layer_redrawrect(p_rect);

	if (state & CS_MAGNIFY)
		magredrawdest(p_rect);
}

bool MCImage::isediting() const
{
	return m_rep != nil && m_rep->GetType() == kMCImageRepMutable;
}

bool MCImage::iseditingtosize() const
{
	uindex_t t_width, t_height;
	return isediting() && angle == 0 && m_rep->GetGeometry(t_width, t_height)
	        && t_width == rect.width && t_height == rect.height;
}

bool MCImage::canedit() const
{
	return isediting()
	        && (static_cast<MCMutableImageRep *>(m_rep)->isbusy() || iseditingtosize());
}

bool MCImage::convert_to_mutable()
{
	// referenced images cannot be edited
	if (getflag(F_HAS_FILENAME))
		return false;

	if (canedit())
		return true;

	bool t_success = true;

	MCMutableImageRep *t_rep = nil;
	MCImageBitmap *t_bitmap = nil;
	if (m_rep != nil)
	{
		t_success = lockbitmap(t_bitmap, true);
		if (t_success)
			t_success = nil != (t_rep = new (nothrow) MCMutableImageRep(this, t_bitmap));
		unlockbitmap(t_bitmap);
	}
	else
	{
		t_success = MCImageBitmapCreate(rect.width, rect.height, t_bitmap);
		if (t_success)
		{
			MCImageBitmapClear(t_bitmap);
			t_success = nil != (t_rep = new (nothrow) MCMutableImageRep(this, t_bitmap));
		}
		MCImageFreeBitmap(t_bitmap);
	}

	if (t_success)
	{
		setrep(t_rep);
		// MW-2010-12-14: [[ Bug 9240 ]] Make sure the angle is reset to 0 (as we've
		//   ditched the 'original' data now).
		angle = 0;
	}

	return t_success;
}

// Makes the picture that the image has one to edit, as it is: the image goes on to show it at
// the size and the angle that it has. It must have the size of another picture.
bool MCImage::reopenediting(const MCImageBitmap *p_like)
{
	uindex_t t_width, t_height;
	if (p_like == nil || m_rep == nil || getflag(F_HAS_FILENAME)
	    || m_rep->GetType() == kMCImageRepVector
	    || !m_rep->GetGeometry(t_width, t_height)
	    || t_width != p_like->width || t_height != p_like->height)
		return false;

	MCMutableImageRep *t_rep = nil;
	MCImageBitmap *t_bitmap = nil;
	MCImageRep *t_old_rep = m_rep;
	if (t_old_rep->LockBitmap(0, 1.0, t_bitmap))
	{
		t_rep = new (nothrow) MCMutableImageRep(this, t_bitmap);
		t_old_rep->UnlockBitmap(0, t_bitmap);
	}
	if (t_rep == nil)
		return false;

	setrep(t_rep);

	return true;
}

void MCImage::startediting(uint16_t p_which)
{
	bool t_success = convert_to_mutable();

	if (t_success)
	{
		static_cast<MCMutableImageRep*>(m_rep)->image_mfocus(mx, my);
		static_cast<MCMutableImageRep*>(m_rep)->image_mdown(p_which);
	}

	/* UNCHECKED */ MCAssert(t_success);
}

void MCImage::finishediting()
{
	if (!isediting())
		return;

	if (getedited() == this)
		editedimage = nil;

	if (getactive() == this)
		activeimage = nil;

	// (What was moved with the select tool, or pasted, is where it is seen. The dashes
	// around it go)
	if (static_cast<MCMutableImageRep *>(m_rep)->has_selection())
		layer_redrawall();
	static_cast<MCMutableImageRep *>(m_rep)->putdownsel();

	bool t_success = true;

	MCImageRep *t_rep = m_rep;
	MCImageBitmap *t_bitmap = nil;

	// (An angle that was set since the editing began turns this picture, so it stays)
	uint2 t_angle = angle;

	t_success = t_rep->LockBitmap(0, 1.0, t_bitmap);
	if (t_success)
		// OXT-Beyond: a picture that a PNG or JPEG cannot hold (wider than
		//   they may be, or with no pixels) was left as it was here, and the
		//   image was saved without it.
		t_success = setbitmap(t_bitmap, 1.0) || setrlebitmap(t_bitmap);
	t_rep->UnlockBitmap(0, t_bitmap);

	angle = t_angle;

	/* UNCHECKED */ MCAssert(t_success);
}

///////////////////////////////////////////////////////////////////////////////

void MCImage::setrep(MCImageRep *p_rep)
{
	if (p_rep == m_rep)
		return;

	MCImageRep *t_rep = nil;
	if (p_rep != nil)
		t_rep = p_rep->Retain();

	if (m_rep != nil)
		m_rep->Release();

	m_rep = t_rep;

	m_has_transform = false;
	if (m_resampled_rep != nil)
	{
		m_resampled_rep->Release();
		m_resampled_rep = nil;
	}
	
	// IM-2013-03-11: [[ BZ 10723 ]] If we have a new image, ensure that the current frame falls within the new framecount
	// IM-2013-04-15: [[ BZ 10827 ]] Skip this check if the currentframe is 0 (preventing unnecessary image loading)
	if (currentframe != 0)
		setframe(currentframe);

	notifyneeds(false);
}

bool MCImage::setfilename(MCStringRef p_filename)
{
	bool t_success = true;

	if (MCStringIsEmpty(p_filename))
	{
		setrep(nil);
		flags &= ~(F_COMPRESSION | F_TRUE_COLOR | F_NEED_FIXING);
		flags &= ~F_HAS_FILENAME;
		
		MCValueAssign(filename, p_filename);
		
		return true;
	}
    
	MCImageRep *t_rep = nil;

	if (t_success)
	{
		t_success = MCImageGetRepForReferenceWithStackContext(p_filename, getstack(), t_rep);

		// MM-2013-11-27: [[ Bug 11522 ]] If we can't get the image rep, make sure we still store the filename.
		if (t_success)
		{
			setrep(t_rep);
			if (t_rep != nil)
				t_rep->Release();
			
			flags &= ~(F_COMPRESSION | F_TRUE_COLOR | F_NEED_FIXING);
			flags |= F_HAS_FILENAME;
			
            MCValueAssign(filename, p_filename);
		}
		else
		{
			setrep(nil);
			flags &= ~(F_COMPRESSION | F_TRUE_COLOR | F_NEED_FIXING);
			flags |= F_HAS_FILENAME;
			
            MCValueAssign(filename, p_filename);
		}		
	}

	return t_success;	
}

/* Special case used by set_gif() */
bool MCImage::setdata(void *p_data, uindex_t p_size)
{
	bool t_success = true;

	MCImageRep *t_rep = nil;

	t_success = MCImageRepGetResident(p_data, p_size, t_rep);

	if (t_success)
	{
		// MW-2013-09-05: [[ UnicodifyImage ]] Clear the filename property.
		MCValueAssign(filename, kMCEmptyString);
		
		setrep(t_rep);
		t_rep->Release();
	}

	return t_success;
}

bool MCImage::setbitmap(MCImageBitmap *p_bitmap, MCGFloat p_scale, bool p_update_geometry)
{
	bool t_success = true;

	// OXT-Beyond: while the paintCompression is "none" the new pixels are
	//   held as they are, and compressed only when their data is needed
	//   (ensurecompressed), so a script that sets the imageData many times a
	//   second no longer compresses every frame, nor decompresses it to draw.
	if (MCInterfaceFormatSettings() . paint_compression == EX_RAW)
		t_success = setuncompressedbitmap(p_bitmap);
	else
	{
		MCImageCompressedBitmap *t_compressed = nil;

		t_success = MCImageCompress(p_bitmap, (flags & F_DONT_DITHER) == 0, t_compressed);

		if (t_success)
			t_success = setcompressedbitmap(t_compressed);

		MCImageFreeCompressedBitmap(t_compressed);
	}

	if (t_success)
	{
		angle = 0;
		// IM-2013-10-30: [[ FullscreenMode ]] REVISIT: currently, the scale will always be 1.0 but if it becomes
		// possible to set the bitmap at some other scale this section will need to be revised
		
		if (p_update_geometry)
		{
	#ifdef FEATURE_DONT_RESIZE
			if (!(flags & F_LOCK_LOCATION) && !(flags & F_PLAYER_DONT_RESIZE))
	#else
			if (!(flags & F_LOCK_LOCATION))
	#endif
			{
				uint32_t t_width, t_height;
				/* UNCHECKED */ getsourcegeometry(t_width, t_height);
				rect . width = t_width;
				rect . height = t_height;
			}
		}
	}

	return t_success;
}

bool MCImage::setcompressedbitmap(MCImageCompressedBitmap *p_compressed)
{
	bool t_success = true;

	MCImageRep *t_rep = nil;

	switch (p_compressed->compression)
	{
	case F_GIF:
	case F_PNG:
	case F_JPEG:
		t_success = MCImageRepGetResident(p_compressed->data, p_compressed->size, t_rep);
		break;
	case F_PICT:
		t_success = MCImageRepGetVector(p_compressed->data, p_compressed->size, t_rep);
		break;
	case F_RLE:
		t_success = MCImageRepGetCompressed(p_compressed, t_rep);
		break;
	default:
		t_success = false;
	}

	if (t_success)
	{
		setrep(t_rep);
		t_rep->Release();
		flags &= ~(F_HAS_FILENAME | F_COMPRESSION | F_TRUE_COLOR | F_NEED_FIXING);
		flags |= p_compressed->compression;

		if (p_compressed->compression == F_RLE)
		{
			if (p_compressed->color_count == 0)
				flags |= F_TRUE_COLOR;
		}
		
		// MW-2013-09-05: [[ UnicodifyImage ]] Clear the filename property.
		MCValueAssign(filename, kMCEmptyString);
	}

	return t_success;
}

// OXT-Beyond: as setcompressedbitmap, with the pixels kept uncompressed. The
//   compression flags are cleared and stay so: the flags say how the data
//   is saved, and these pixels are compressed (ensurecompressed) before
//   anything saves them or reads their data.
bool MCImage::setuncompressedbitmap(MCImageBitmap *p_bitmap)
{
	MCImageRep *t_rep = nil;
	if (!MCImageRepCreateUncompressed(p_bitmap, t_rep))
		return false;

	setrep(t_rep);
	t_rep->Release();
	flags &= ~(F_HAS_FILENAME | F_COMPRESSION | F_TRUE_COLOR | F_NEED_FIXING);

	MCValueAssign(filename, kMCEmptyString);

	return true;
}

bool MCImage::ensurecompressed()
{
	if (m_rep == nil || m_rep->GetType() != kMCImageRepUncompressed)
		return true;

	// The bitmap belongs to the rep, which setcompressedbitmap lets go of, so
	// it is not touched after that. Nothing about the image changes but how
	// it holds its pixels: no angle, size or filename, and nothing to redraw.
	MCImageBitmap *t_bitmap = static_cast<MCUncompressedImageRep*>(m_rep)->GetBitmap();

	MCImageCompressedBitmap *t_compressed = nil;
	bool t_success = MCImageCompress(t_bitmap, (flags & F_DONT_DITHER) == 0, t_compressed);

	if (t_success)
		t_success = setcompressedbitmap(t_compressed);
	else
		// A picture that a PNG or JPEG cannot hold (wider than they may be, or
		// with no pixels): without its data, the stack it is on could not be
		// saved.
		t_success = setrlebitmap(t_bitmap);

	MCImageFreeCompressedBitmap(t_compressed);

	return t_success;
}

bool MCImage::setrlebitmap(MCImageBitmap *p_bitmap)
{
	MCImageCompressedBitmap *t_compressed = nil;
	bool t_success = MCImageCompressRLE(p_bitmap, t_compressed) &&
		setcompressedbitmap(t_compressed);

	MCImageFreeCompressedBitmap(t_compressed);

	return t_success;
}

///////////////////////////////////////////////////////////////////////////////

// IM-2013-11-06: [[ RefactorGraphics ]] Return a copy of the bitmap with the given transform applied
// IM-2014-05-12: [[ ImageRepUpdate ]] Modify function to take MCGImage parameter
// IM-2014-09-02: [[ Bug 13295 ]] Add optional target size param.
bool MCImageBitmapCreateWithTransformedMCGImage(MCGImageRef p_src, MCGAffineTransform p_transform, MCGImageFilter p_quality, const MCGIntegerSize *p_target_size, MCImageBitmap *&r_bitmap)
{
	if (p_src == nil)
		return false;
	
	bool t_success;
	t_success = true;
	
	MCGRectangle t_image_rect;
	t_image_rect = MCGRectangleMake(0, 0, MCGImageGetWidth(p_src), MCGImageGetHeight(p_src));
	
	// IM-2013-11-06: [[ Bug 11390 ]] Calculate target bitmap dimensions by transforming the source image rect.
	MCGRectangle t_trans_rect;
	t_trans_rect = MCGRectangleApplyAffineTransform(t_image_rect, p_transform);
	
	uint32_t t_trans_width = ceilf(t_trans_rect.size.width);
	uint32_t t_trans_height = ceilf(t_trans_rect.size.height);
	
	if (p_target_size != nil)
	{
		// IM-2014-09-02: [[ Bug 13295 ]] Adjust transform to fit transformed image within target size
		p_transform = MCGAffineTransformConcat(MCGAffineTransformMakeScale(p_target_size->width / t_trans_rect.size.width, p_target_size->height / t_trans_rect.size.height), p_transform);
		t_trans_width = p_target_size->width;
		t_trans_height = p_target_size->height;
	}

	MCImageBitmap *t_bitmap;
	t_bitmap = nil;
	
	t_success = MCImageBitmapCreate(t_trans_width, t_trans_height, t_bitmap);
	
	MCGContextRef t_context;
	t_context = nil;
	
	if (t_success)
	{
		MCImageBitmapClear(t_bitmap);
		t_success = MCGContextCreateWithPixels(t_bitmap->width, t_bitmap->height, t_bitmap->stride, t_bitmap->data, true, t_context);
	}
	
	if (t_success)
	{
		MCGContextConcatCTM(t_context, p_transform);
		MCGContextDrawImage(t_context, p_src, t_image_rect, p_quality);
		
		MCImageBitmapCheckTransparency(t_bitmap);
	}
	
	MCGContextRelease(t_context);
	
	if (t_success)
		r_bitmap = t_bitmap;
	else
		MCImageFreeBitmap(t_bitmap);
	
	return t_success;
}

// IM-2014-05-12: [[ ImageRepUpdate ]] Refactor code common to lockbitmap/copybitmap to this method
// IM-2013-07-26: [[ ResIndependence ]] render the image at the requested size,
// with any transformations (scale, angle) applied
// IM-2024-09-02: [[ Bug 13295 ]] Replace scale param with optional target size.
bool MCImage::lockbitmap(bool p_premultiplied, bool p_update_transform, const MCGIntegerSize *p_size, MCImageBitmap *&r_bitmap)
{
	bool t_success;
	t_success = true;
	
	if (p_update_transform)
		apply_transform();

	// IM-2013-11-06: [[ RefactorGraphics ]] Use common method to get image rep & transform
	// so imagedata & rendered image have the same appearance
	MCImageRep *t_rep;
	bool t_has_transform;
	MCGAffineTransform t_transform;
	
	MCGImageFrame t_frame;
	
	uint32_t t_width, t_height;
	MCGFloat t_transform_scale;
	
	t_success = get_rep_and_transform(t_rep, t_has_transform, t_transform);
	
	if (t_success)
		t_success = t_rep != nil;
	
	// IM-2014-08-01: [[ Bug 13021 ]] We can't reliably determine the image density before
	// locking, so instead we lock the image, then calculate the resulting horizontal &
	// vertical densities.
	if (t_success)
		t_success = t_rep->GetGeometry(t_width, t_height);
	
	MCGIntegerSize t_size;
	if (p_size == nil)
		t_size = MCGIntegerSizeMake(rect.width, rect.height);
	else
		t_size = *p_size;

    /* Special case vector image reps - as they don't have pixels! */
    if (t_success &&
        t_rep->GetType() == kMCImageRepVector)
    {
        /* Start with the identity transform, if none */
		if (!t_has_transform)
			t_transform = MCGAffineTransformMakeIdentity();
        
        /* Scale from the rect size to the requested size. */
		MCGFloat t_x_scale, t_y_scale;
		t_x_scale = (MCGFloat)t_size.width / (MCGFloat)rect.width;
		t_y_scale = (MCGFloat)t_size.height / (MCGFloat)rect.height;
		t_transform = MCGAffineTransformConcat(MCGAffineTransformMakeScale(t_x_scale, t_y_scale), t_transform);
        
        MCImageBitmap *t_bitmap = nullptr;
        t_success = MCImageBitmapCreate(t_size.width, t_size.height, t_bitmap);
        
        MCGContextRef t_context = nullptr;
        if (t_success)
        {
            MCImageBitmapClear(t_bitmap);
            t_success = MCGContextCreateWithPixels(t_bitmap->width, t_bitmap->height, t_bitmap->stride, t_bitmap->data, true, t_context);
        }
        
        if (t_success)
        {
            MCGContextConcatCTM(t_context, t_transform);
            
            auto t_vector_rep = static_cast<MCVectorImageRep *>(t_rep);
            
            void* t_data;
            uindex_t t_data_size;
            t_vector_rep->GetData(t_data, t_data_size);
            
            MCGPaintRef t_current_color;
            getcurrentcolor(t_current_color);
            
            MCGContextPlaybackRectOfDrawing(t_context, MCMakeSpan((const byte_t*)t_data, t_data_size), MCGRectangleMake(0, 0, t_width, t_height), MCGRectangleMake(0, 0, t_size.width, t_size.height), t_current_color);
            
            MCGPaintRelease(t_current_color);
        }
        
        MCGContextRelease(t_context);
        
        if (t_success)
        {
            MCImageBitmapCheckTransparency(t_bitmap);
            if (!p_premultiplied)
            {
                MCImageBitmapUnpremultiply(t_bitmap);
            }
            
            r_bitmap = t_bitmap;
        }
        else
        {
            MCImageFreeBitmap(t_bitmap);
        }
        
        return t_success;
    }

	if (t_success)
	{
		if (!t_has_transform)
			t_transform = MCGAffineTransformMakeIdentity();
		
		// IM-2014-09-02: [[ Bug 13295 ]] Adjust transform to fit transformed image within target size
		MCGFloat t_x_scale, t_y_scale;
		t_x_scale = (MCGFloat)t_size.width / (MCGFloat)rect.width;
		t_y_scale = (MCGFloat)t_size.height / (MCGFloat)rect.height;
		t_transform = MCGAffineTransformConcat(MCGAffineTransformMakeScale(t_x_scale, t_y_scale), t_transform);
		
		t_transform_scale = MCGAffineTransformGetEffectiveScale(t_transform);
		t_success = t_rep->LockImageFrame(currentframe, t_transform_scale, t_frame);
	}

	if (t_success)
	{
		// IM-2014-08-01: [[ Bug 13021 ]] Scale image frame size -> logical size
		t_transform = MCGAffineTransformConcat(t_transform, MCGAffineTransformMakeScale(t_width / (MCGFloat)MCGImageGetWidth(t_frame.image), t_height / (MCGFloat)MCGImageGetHeight(t_frame.image)));
		
		bool t_copy_pixels;
		t_copy_pixels = MCGAffineTransformIsIdentity(t_transform);

		if (t_copy_pixels && !p_premultiplied)
		{
			// IM-2014-08-01: [[ Bug 13021 ]] The locked frame has premultiplied alpha,
			// so we have to release and lock the unpremultiplied bitmap frame.
			t_rep->UnlockImageFrame(currentframe, t_frame);
			
			MCImageBitmap *t_bitmap;
			t_bitmap = nil;
			
			t_success = t_rep->LockBitmap(currentframe, t_transform_scale, t_bitmap);
			
			if (t_success)
			{
				m_locked_bitmap = t_bitmap;
				m_locked_rep = t_rep;
			}
		}
		else if (t_copy_pixels && p_premultiplied)
		{
			MCGRaster t_raster;
			t_success = MCGImageGetRaster(t_frame.image, t_raster);

			if (t_success)
				t_success = MCMemoryNew(m_locked_bitmap);

			if (t_success)
			{
				*m_locked_bitmap = MCImageBitmapFromMCGRaster(t_raster);
				m_locked_image = MCGImageRetain(t_frame.image);
			}
		
			t_rep->UnlockImageFrame(currentframe, t_frame);
		}
		else
		{
			// IM-2013-11-06: [[ RefactorGraphics ]] Factor out transformed image creation code
			// MM-2014-01-27: [[ UpdateImageFilters ]] Updated to use new libgraphics image filter types.
			MCGImageFilter t_filter;
			t_filter = getimagefilter();
			
			t_success = MCImageBitmapCreateWithTransformedMCGImage(t_frame.image, t_transform, t_filter, &t_size, m_locked_bitmap);
			
			if (t_success && !p_premultiplied)
				MCImageBitmapUnpremultiply(m_locked_bitmap);
			
			t_rep->UnlockImageFrame(currentframe, t_frame);
		}
	}
	
	if (t_success)
		r_bitmap = m_locked_bitmap;

	return t_success;
}

// IM-2014-05-12: [[ ImageRepUpdate ]] Reimplement by locking the bitmap and taking
// ownership of the produced bitmap (if the result of transforming the source) or copying it otherwise.
// IM-2013-07-26: [[ ResIndependence ]] render the image with any transformations (scale, angle) applied
// IM-2014-09-02: [[ Bug 13295 ]] Remove unused scale param.
bool MCImage::copybitmap(bool p_premultiplied, MCImageBitmap *&r_bitmap)
{
	bool t_success;
	t_success = true;
	
	MCImageBitmap *t_bitmap;
	t_bitmap = nil;

    // PM-2014-11-05: [[ Bug 13938 ]] Make sure new alphaData does not add to previous one
	t_success = lockbitmap(t_bitmap, p_premultiplied);

	if (t_success)
	{
		if (m_locked_rep == nil && m_locked_image == nil)
		{
			r_bitmap = t_bitmap;
			m_locked_bitmap = nil;
		}
		else
		{
			t_success = MCImageCopyBitmap(t_bitmap, r_bitmap);
			unlockbitmap(t_bitmap);
		}
	}

	return t_success;
}

bool MCImage::lockbitmap(MCImageBitmap *&r_bitmap, bool p_premultiplied, bool p_update_transform)
{
	return lockbitmap(p_premultiplied, p_update_transform, nil, r_bitmap);
}

void MCImage::unlockbitmap(MCImageBitmap *p_bitmap)
{
	if (m_locked_rep != nil)
	{
		m_locked_rep->UnlockBitmap(currentframe, m_locked_bitmap);
		m_locked_rep = nil;
		m_locked_bitmap = nil;
	}
	else if (m_locked_image != nil)
	{
		MCGImageRelease(m_locked_image);
		m_locked_image = nil;
		MCMemoryDelete(m_locked_bitmap);
		m_locked_bitmap = nil;
	}
	else if (m_locked_bitmap != nil)
	{
		MCImageFreeBitmap(m_locked_bitmap);
		m_locked_bitmap = nil;
	}
}

///////////////////////////////////////////////////////////////////////////////

uint32_t MCImage::getcompression()
{
	uint32_t t_compression = F_RLE;

	// IM-2013-10-30: [[ FullscreenMode ]] getDataCompression() now part of base MCImageRep class
	if (m_rep != nil)
		t_compression = m_rep->GetDataCompression();

	return t_compression;
}

void MCImage::getrawdata(MCDataRef& r_data)
{
 	if (m_rep == nil || m_rep->GetType() != kMCImageRepResident)
    {
        r_data = MCValueRetain(kMCEmptyData);
    }
	
	void *t_data;
	uindex_t t_size;
	static_cast<MCResidentImageRep*>(m_rep)->GetData(t_data, t_size);
	
	/* UNCHECKED */ MCDataCreateWithBytes((const byte_t*)t_data, t_size, r_data);
}
// PM-2014-12-12: [[ Bug 13860 ]] Allow exporting referenced images to album
void MCImage::getimagefilename(MCStringRef &r_filename)
{
    MCStringRef t_filename;
    if (m_rep == nil || m_rep->GetType() != kMCImageRepReferenced)
        r_filename = MCValueRetain(kMCEmptyString);
    
    t_filename = static_cast<MCReferencedImageRep*>(m_rep)->GetSearchKey();
    
    MCStringCopy(t_filename, r_filename);
    
}

bool MCImage::isReferencedImage()
{
    return m_rep->GetType() == kMCImageRepReferenced;
}


bool MCImage::getsourcegeometry(uint32_t &r_pixwidth, uint32_t &r_pixheight)
{
	// IM-2014-08-01: [[ Bug 13021 ]] GetGeometry() now returns the logical image size, so just pass that through without scaling
	return m_rep != nil && m_rep->GetGeometry(r_pixwidth, r_pixheight);
}

void MCImage::getgeometry(uint32_t &r_pixwidth, uint32_t &r_pixheight)
{
	// while cropping
	if ((state & CS_EDITED) && (state & CS_SIZE))
	{
		r_pixwidth = m_current_width;
		r_pixheight = m_current_height;
		return;
	}

	if (getsourcegeometry(r_pixwidth, r_pixheight))
		return;

	r_pixwidth = rect.width;
	r_pixheight = rect.height;
}

MCGFloat MCImage::getdevicescale(void)
{
	if (!getstack())
		return 1.0;
	else
		return getstack()->getdevicescale();
}

///////////////////////////////////////////////////////////////////////////////
