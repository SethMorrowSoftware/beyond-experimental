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
   Seth Morrow (2026), Tom Perry (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "card.h"
#include "graphics_util.h"
#include "objptr.h"
#include "redraw.h"
#include "region.h"
#include "stack.h"
#include "tilecache.h"
#include "util.h"

#include "interface-settings.h"

////////////////////////////////////////////////////////////////////////////////

// How a place on a stack becomes one in its window and on the screen

MCGAffineTransform MCStack::view_getviewtransform(void) const
{
	return m_view_transform;
}

MCRectangle MCStack::view_getstackvisiblerect(void)
{
	return m_view_stack_visible_rect;
}

MCGFloat MCStack::view_getbackingscale(void) const
{
	return m_view_backing_scale;
}

// MW-2011-09-12: [[ MacScroll ]] Return the scroll of the stack as currently
//   applied.
int32_t MCStack::getscroll(void) const
{
	return m_scroll;
}

MCGAffineTransform MCStack::gettransform(void) const
{
	MCGAffineTransform t_transform;
	// IM-2013-10-11: [[ FullscreenMode ]] Add scroll offset to stack transform
	t_transform = MCGAffineTransformMakeTranslation(0.0, -(MCGFloat)getscroll());
	
	return t_transform;
}

MCGAffineTransform MCStack::getviewtransform(void) const
{
	return MCGAffineTransformConcat(view_getviewtransform(), gettransform());
}

MCPoint MCStack::stacktowindowloc(const MCPoint &p_stackloc) const
{
	// IM-2014-01-07: [[ StackScale ]] Use stack->view transform to convert coords
	return MCGPointToMCPoint(MCGPointApplyAffineTransform(MCPointToMCGPoint(p_stackloc), getviewtransform()));
}

MCPoint MCStack::windowtostackloc(const MCPoint &p_windowloc) const
{
	// IM-2014-01-07: [[ StackScale ]] Use view->stack transform to convert coords
	return MCGPointToMCPoint(MCGPointApplyAffineTransform(MCPointToMCGPoint(p_windowloc), MCGAffineTransformInvert(getviewtransform())));
}

MCGAffineTransform MCStack::getdevicetransform(void) const
{
	MCGFloat t_scale;
	t_scale = view_getbackingscale();
	
	return MCGAffineTransformConcat(MCGAffineTransformMakeScale(t_scale, t_scale), getviewtransform());
}

MCGFloat MCStack::getdevicescale(void) const
{
	MCGAffineTransform t_transform;
	t_transform = getdevicetransform();
	
	return MCMax(fabsf(t_transform.a), fabsf(t_transform.d));
}

MCGAffineTransform MCStack::view_getroottransform(void) const
{
	return MCGAffineTransformMakeTranslation(m_view_rect.x, m_view_rect.y);
}

MCGAffineTransform MCStack::getroottransform(void) const
{
	return MCGAffineTransformConcat(view_getroottransform(), getviewtransform());
}

MCPoint MCStack::globaltostackloc(const MCPoint &p_windowloc) const
{
	// IM-2014-01-07: [[ StackScale ]] Use root->stack transform to convert coords
	return MCGPointToMCPoint(MCGPointApplyAffineTransform(MCPointToMCGPoint(p_windowloc), MCGAffineTransformInvert(getroottransform())));
}

MCPoint MCStack::stacktogloballoc(const MCPoint &p_stackloc) const
{
	// IM-2014-01-07: [[ StackScale ]] Use stack->root transform to convert coords
	return MCGPointToMCPoint(MCGPointApplyAffineTransform(MCPointToMCGPoint(p_stackloc), getroottransform()));
}

MCRectangle MCStack::recttoroot(const MCRectangle& p_rect)
{
	// IM-2014-01-07: [[ StackScale ]] Use stack->root transform to convert coords
	return MCRectangleGetTransformedBounds(p_rect, getroottransform());
}

// (util.h)
MCRectangle MCU_recttoroot(MCStack *sptr, const MCRectangle &orect)
{
	return sptr -> recttoroot(orect);
}

void MCStack::translatecoords(MCStack *dest, int2 &x, int2 &y)
{
	// WEBREV
	// IM-2013-10-09: [[ FullscreenMode ]] Reimplement using MCStack::stacktogloballoc
	MCPoint t_loc;
	t_loc = MCPointMake(x, y);

	t_loc = stacktogloballoc(t_loc);
	t_loc = dest->globaltostackloc(t_loc);

	x = t_loc.x;
	y = t_loc.y;
}

////////////////////////////////////////////////////////////////////////////////

// What of a stack, and of its card, must be drawn again

// IM-2013-10-14: [[ FullscreenMode ]] Move update region tracking into view abstraction
void MCStack::view_dirty_rect(const MCRectangle &p_rect)
{
    MCRectangle t_visible_rect = MCRectangleGetTransformedBounds(view_getstackvisiblerect(), view_getviewtransform());
    MCRectangle t_dirty_rect = MCU_intersect_rect(p_rect, t_visible_rect);

	if (t_dirty_rect.width == 0 || t_dirty_rect.height == 0)
		return;
	
	// If there is no region yet, make one.
	if (m_view_update_region == nil)
		/* UNCHECKED */ MCRegionCreate(m_view_update_region);
	
	MCRegionIncludeRect(m_view_update_region, t_dirty_rect);
	
	// Mark the stack as needing a redraw and schedule an update.
	m_view_need_redraw = true;

	MCRedrawScheduleUpdateForStack(this);
}

void MCStack::dirtyrect(const MCRectangle& p_dirty_rect)
{
	// Make sure we are open and visible.
	if (!opened || !getflag(F_VISIBLE))
		return;

	// Make sure we have a card.
	if (curcard == nil)
		return;

	// IM-2013-12-19: [[ ShowAll ]] clip the transformed dirty rect to the visible viewport
	MCRectangle t_dirty_rect;
	t_dirty_rect = MCRectangleGetTransformedBounds(p_dirty_rect, gettransform());
	
	t_dirty_rect = MCU_intersect_rect(view_getstackvisiblerect(), t_dirty_rect);

	// Make sure the dirty rect falls within the windowshape bounds.
	if (m_window_shape != nil)
		t_dirty_rect = MCU_intersect_rect(MCU_make_rect(0, 0, m_window_shape -> width, m_window_shape -> height), t_dirty_rect);

	if (MCU_empty_rect(t_dirty_rect))
		return;
	
	MCRectangle t_view_rect;
	t_view_rect = MCRectangleGetTransformedBounds(t_dirty_rect, view_getviewtransform());
	
	view_dirty_rect(t_view_rect);
}

void MCStack::view_flushtilecache(void)
{
	if (m_view_tilecache == nil)
		return;
	
	MCTileCacheFlush(m_view_tilecache);
}

MCRectangle MCStack::getvisiblerect(void)
{
	MCRectangle t_rect;
	t_rect = view_getstackvisiblerect();
	
	return MCRectangleGetTransformedBounds(t_rect, MCGAffineTransformInvert(gettransform()));
}

void MCStack::dirtyall(void)
{
	// Make sure we are open and visible.
	if (!opened || !getflag(F_VISIBLE))
		return;

	// Make sure we have a card.
	if (curcard == nil)
		return;

	// MW-2011-09-08: [[ TileCache ]] A 'dirtyall' request means wipe all cached
	//   data.
	view_flushtilecache();

	// MW-2011-09-21: [[ Layers ]] Make sure all the layers on the current card
	//   recompute their id's and other attrs.
	MCObjptr *t_objptr;
	t_objptr = curcard -> getobjptrs();
	if (t_objptr != nil)
	{
		do
		{
			t_objptr -> getref() -> layer_resetattrs();
			t_objptr = t_objptr -> next();
		}
		while(t_objptr != curcard -> getobjptrs());
	}

    // The forum's report of 2026-11-28 (neville, p=27062; inherited from
    //   LiveCode): on a Mac, with the menu bar hack (a stack whose menubar
    //   group is shifted up out of view, editMenus false), "go to card"
    //   left the bottom of the window drawn as the card before, as tall as
    //   the menu bar. The visible rect is in stack coordinates; dirtyrect()
    //   takes card coordinates and shifts them up by the scroll, so the
    //   bottom 'scroll' pixels were never dirtied. Hand it the visible rect
    //   in card coordinates. Where the scroll is 0 (every other platform,
    //   and a Mac stack without the hack) the two are the same rect.
    dirtyrect(getvisiblerect());
}

MCRectangle MCStack::getcardrect() const
{
	MCRectangle t_stackrect;
	t_stackrect = MCRectangleMake(0, 0, rect.width, rect.height);
	
	MCRectangle t_cardrect;
	t_cardrect = MCRectangleGetTransformedBounds(t_stackrect, MCGAffineTransformInvert(gettransform()));
	
	t_cardrect.x = t_cardrect.y = 0;
	t_cardrect.height += getscroll();
	
	return t_cardrect;
}

void MCStack::dirtywindowname(void)
{
	state |= CS_TITLE_CHANGED;
	MCValueAssign(titlestring, kMCEmptyString);

	MCRedrawScheduleUpdateForStack(this);
}

void MCCard::layer_dirtyrect(const MCRectangle& p_dirty_rect)
{
	getstack() -> dirtyrect(p_dirty_rect);
}

void MCCard::dirtyselection(const MCRectangle &p_rect)
{
    MCRectangle t_rect = MCU_reduce_rect(p_rect, -(1 + MCsizewidth / 2));
    
    MCTileCacheRef t_tilecache = getstack()->view_gettilecache();
    if (t_tilecache != nullptr)
    {
        MCGAffineTransform t_transform =
                getstack()->getdevicetransform();
        
        MCRectangle32 t_device_rect =
                MCRectangle32GetTransformedBounds(t_rect, t_transform);
        
        MCTileCacheUpdateScenery(t_tilecache, m_fg_layer_id, t_device_rect);
    }
    
    layer_dirtyrect(t_rect);
}

////////////////////////////////////////////////////////////////////////////////
