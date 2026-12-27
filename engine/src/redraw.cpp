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
#include "objdefs.h"
#include "parsedef.h"
#include "filedefs.h"
#include "mcio.h"

#include "globals.h"
#include "stack.h"
#include "stacklst.h"
#include "card.h"
#include "mccontrol.h"
#include "objptr.h"
#include "group.h"
#include "field.h"
#include "button.h"
#include "image.h"
#include "redraw.h"
#include "util.h"
#include "mctheme.h"
#include "bitmapeffect.h"
#include "tilecache.h"
#include "visual.h"
#include "context.h"
#include "variable.h"

#include "graphicscontext.h"

#include "resolution.h"

#include <time.h>

////////////////////////////////////////////////////////////////////////////////

// This method resets the layer-related attribtues to defaults and marks them
// as needing recomputing.
void MCControl::layer_resetattrs(void)
{
	m_layer_mode = kMCLayerModeHintStatic;
	m_layer_is_opaque = false;
	m_layer_is_unadorned = false;
	m_layer_is_sprite = false;
	m_layer_is_direct = false;
	m_layer_attr_changed = true;
	m_layer_id = 0;
}

void MCGroup::layer_resetattrs(void)
{
	MCControl::layer_resetattrs();

	if (controls == nil)
		return;

	MCControl *t_control;
	t_control = controls;
	do
	{
		t_control -> layer_resetattrs();
		t_control = t_control -> next();
	}
	while(t_control != controls);
}

// This method updates all the layer attributes of the control to make sure they
// are consistent with the controls current set of flags. If commit is false,
// then the new layermode is returned without changing anything.
MCLayerModeHint MCControl::layer_computeattrs(bool p_commit)
{
	// If the attrs have not changed, there is nothing to do.
	if (!m_layer_attr_changed)
		return m_layer_mode;

	// If the layer id is 0, then it means we should clear current settings.
	if (m_layer_id == 0)
	{
		m_layer_mode = kMCLayerModeHintStatic;
		m_layer_is_opaque = false;
		m_layer_is_unadorned = false;
		m_layer_is_sprite = false;
		m_layer_is_direct = false;
	}

	// The opacity of a control depends on what flags it has set - in particular
	// the 'opaque' flag. However, as 'opaque' determines themed bg rendering this
	// is not a sufficient condition.
	//
	// If a control has external bitmap effects (drop shadow, outerglow) then it
	// cannot be opaque. Similarly, if the control is rendered with themed bgs then
	// it cannot be opaque.
	//
	// Opacity is more dynamic an attribute than adornedness and should be handled
	// as a separate computation in the future.
	//
	bool t_is_opaque;
	t_is_opaque = false;
	if (MCBitmapEffectsIsInteriorOnly(getbitmapeffects()))
	{
		switch(gettype())
		{
		case CT_GROUP:
			// Only consider groups unadorned groups to be opaque.
			t_is_opaque = getflag(F_OPAQUE) &&
				!getflag(F_HSCROLLBAR | F_VSCROLLBAR | F_SHOW_NAME | F_SHOW_BORDER);
			break;
		case CT_FIELD:
			// Only consider unadorned fields to be opaque.
			t_is_opaque = getflag(F_OPAQUE) && 
				!getflag(F_HSCROLLBAR | F_VSCROLLBAR | F_SHOW_BORDER | F_SHADOW) && (extraflags & EF_NO_FOCUS_BORDER) != 0;
			break;
		case CT_BUTTON:
		case CT_IMAGE:
		case CT_SCROLLBAR:
		case CT_GRAPHIC:
		case CT_PLAYER:
		default:
			// The rest of the control types are hard to assess for opacity as
			// that depends on their content / or complex theming considerations.
			t_is_opaque = false;
			break;
		}
	}
	else
		t_is_opaque = false;

	// The unadorned state depends on control type, but in general  means that the
	// control consists of background + content. For a group content is the child
	// controls, for a field its the text, for an image its the bits, for a button
	// its the icon (if any), for a graphic it means just its shape.
	//
	// If a control has bitmap effects, it is always adorned as this requires further
	// processing of the image.
	//
	// If a control is selected, it is always adorned, since the selection handles
	// are part of the object.
	//
	bool t_is_unadorned;
	if (getbitmapeffects() == nil)
	{
		switch(gettype())
		{
		case CT_GROUP:
			// A group is unadorned if it has no scrollbars, no border and doesn't
			// show a name.
			t_is_unadorned = !getflag(F_HSCROLLBAR | F_VSCROLLBAR | F_SHOW_NAME | F_SHOW_BORDER);
				
			uint16_t t_index;
			// IM-2014-05-02: [[ Bugfix 12044 ]] An opaque group is unadorned if its background is a color and it disallows overscroll
			t_is_unadorned &= !getflag(F_OPAQUE) || (getcindex(DI_BACK, t_index) && !getflag(F_UNBOUNDED_HSCROLL | F_UNBOUNDED_VSCROLL));
			break;
		case CT_FIELD:
			// A field is unadorned if it has no shadow, no scrollbars, no border and no focus
			// border.
			t_is_unadorned = !getflag(F_HSCROLLBAR | F_VSCROLLBAR | F_SHOW_BORDER | F_SHADOW) && (extraflags & EF_NO_FOCUS_BORDER) != 0;
			break;
		case CT_BUTTON:
			// A button is unadorned if it is not a combo-box is showing an icon, has no border,
			// no name, no shadow, no hilite border, no arm border and no focus border.
			if (((MCButton *)this) -> getmenumode() != WM_COMBO)
				t_is_unadorned = getflag(F_SHOW_ICON) &&
									!getflag(F_SHOW_BORDER | F_SHOW_NAME | F_SHADOW | F_HILITE_BORDER | F_ARM_BORDER) &&
									(extraflags & EF_NO_FOCUS_BORDER) != 0;
			else
				t_is_unadorned = false;
			break;
		case CT_IMAGE:
			// An image is unadorned if it is not a pict, has no border and no focus border.
			if (static_cast<MCImage*>(this)->getcompression() != F_PICT)
				t_is_unadorned = !getflag(F_SHOW_BORDER) && (extraflags & EF_NO_FOCUS_BORDER) != 0;
			else
				t_is_unadorned = false;
			break;
		case CT_SCROLLBAR:
		case CT_GRAPHIC:
		case CT_PLAYER:
		default:
			t_is_unadorned = false;
			break;
		}
	}
	else
		t_is_unadorned = false;

	// A container layer must be unadorned, non-opaque and a group. What is not all of that
	// is a static one. OXT-Beyond: With the rule for the ink of those.
	MCLayerModeHint t_layer_mode_hint;
	t_layer_mode_hint = m_layer_mode_hint;
	if (t_layer_mode_hint == kMCLayerModeHintContainer &&
		(gettype() != CT_GROUP || t_is_opaque || !t_is_unadorned))
		t_layer_mode_hint = kMCLayerModeHintStatic;

	// The actual type of layer we will use depends on opacity, adornedness,
	// type and ink.
	MCLayerModeHint t_layer_mode;
	if (t_layer_mode_hint == kMCLayerModeHintStatic)
	{
		// To be a static layer, we must have an ink that is GXcopy or
		// GXblendSrcOver.
		if (ink == GXcopy || ink == GXblendSrcOver)
			t_layer_mode = kMCLayerModeHintStatic;
		else
			t_layer_mode = kMCLayerModeHintDynamic;
	}
	else if (t_layer_mode_hint == kMCLayerModeHintDynamic)
	{
		// There is no restriction on what control props can be to be
		// a dynamic layer.
		t_layer_mode = kMCLayerModeHintDynamic;
	}
	else if (t_layer_mode_hint == kMCLayerModeHintScrolling)
	{
		// A scrolling layer must be unadorned and a group.
		if (gettype() == CT_GROUP && t_is_unadorned)
			t_layer_mode = kMCLayerModeHintScrolling;
		else
			t_layer_mode = kMCLayerModeHintDynamic;
	}
	else if (t_layer_mode_hint == kMCLayerModeHintContainer)
	{
		// OXT-Beyond: The controls in it are layers of their own, so there is nothing that
		// could have the opacity and the ink of the group.
		if (getopacity() != 255 || (ink != GXcopy && ink != GXblendSrcOver))
			t_layer_mode = kMCLayerModeHintDynamic;
		else
			t_layer_mode = kMCLayerModeHintContainer;
	}
    else
    {
        MCUnreachableReturn(m_layer_mode);
    }

	// Now compute the sprite attribute.
	bool t_is_sprite;
	if (t_layer_mode == kMCLayerModeHintDynamic || t_layer_mode == kMCLayerModeHintScrolling)
		t_is_sprite = true;
	else
		t_is_sprite = false;

	// And now the direct attribute.
	bool t_is_direct;
	if (t_is_sprite)
	{
		// An unadorned image or button are direct.
		if (t_is_unadorned && (gettype() == CT_IMAGE || gettype() == CT_BUTTON))
			t_is_direct = true;
		else
			t_is_direct = false;
	}
	else
		t_is_direct = false;

	// Finally, sync the attribtues.
	if (p_commit)
	{
		m_layer_mode = t_layer_mode;
		m_layer_is_opaque = t_is_opaque;
		m_layer_is_unadorned = t_is_unadorned;
		m_layer_is_sprite = t_is_sprite;
		m_layer_is_direct = t_is_direct;

		// We've updated the layer attrs now - yay!
		m_layer_attr_changed = false;
	}

	return m_layer_mode;
}

////////////////////////////////////////////////////////////////////////////////

MCRectangle MCControl::layer_getcontentrect(void)
{
	// As getcontentrect is only called if 'isscrolling' is true, this unchecked
	// cast is safe.
	MCRectangle t_content_rect = static_cast<MCGroup *>(this) -> getminrect();
	// IM-2014-04-16: [[ Bug 12044 ]] Include rect when computing the coverage of opaque groups
	if (flags & F_OPAQUE)
		t_content_rect = MCU_union_rect(t_content_rect, rect);
	return t_content_rect;
}

MCRectangle MCControl::layer_getoriginrect(void)
{
	// The controls in a scrolling group move with its minrect. The content rect does not
	// always: that of an opaque group is that of the group as well.
	if (layer_isscrolling())
		return static_cast<MCGroup *>(this) -> getminrect();

	return geteffectiverect();
}

bool MCControl::layer_iskept(void)
{
	// There can be sprites in it.
	if (layer_iscontainer())
		return true;

	// It can be a sprite, or be seen in one.
	MCControl *t_control;
	t_control = this;
	while(!t_control -> layer_issprite())
	{
		if (!t_control -> getflag(F_VISIBLE) || t_control -> parent -> gettype() != CT_GROUP)
			return false;

		t_control = t_control -> parent.GetAs<MCControl>();
	}

	return true;
}

void MCControl::layer_forget(void)
{
	MCTileCacheRef t_tilecache;
	t_tilecache = getstack() -> view_gettilecache();
	if (t_tilecache == nil)
		return;

	if (layer_iscontainer())
	{
		MCControl *t_first_control, *t_control;
		t_first_control = static_cast<MCGroup *>(this) -> getfirstcontrol();
		t_control = t_first_control;
		while(t_control != nil)
		{
			t_control -> layer_forget();
			t_control = t_control -> next() != t_first_control ? t_control -> next() : nil;
		}
	}
	else if (layer_issprite())
		MCTileCacheForgetSprite(t_tilecache, m_layer_id);
	else
		MCTileCacheForgetScenery(t_tilecache, m_layer_id);
}

// OXT-Beyond: (used by layer_redrawall, and where the rect is redrawn for another reason)
void MCControl::layer_dirtyall(bool p_update_card)
{
	// Scrolling layers are a special case as its the content that must be dirtied
	// not the effective image. OXT-Beyond: And containers are, too: they have none, but
	// what they are set to can be seen in what is in them.
	if (layer_isscrolling() || layer_iscontainer())
		layer_forget();

	if (!layer_isscrolling())
		layer_dirtyeffectiverect(geteffectiverect(), p_update_card);
	else if (p_update_card)
		getcard() -> layer_dirtyrect(geteffectiverect());
}

void MCControl::layer_redrawall(void)
{
	if (!opened)
		return;

	// Check the visibility state of the object.
	bool t_is_visible;
	t_is_visible = isvisible() || showinvisible();

	// If we are invisible and nothing is kept for that time (as it is for a sprite) there is
	// nothing to do; otherwise we must at least try to dump cached updated parts of it.
	if (!t_is_visible && !layer_iskept())
		return;

	layer_dirtyall(t_is_visible);

	// OXT-Beyond: The handles around a selected object are drawn by the card, above all
	// objects, and they reach a bit out of it. They show whether it is locked, too.
	if (t_is_visible)
		dirtyhandles();
}

void MCControl::layer_redrawrect(const MCRectangle& p_dirty_rect)
{
	if (!opened)
		return;

	// Check the visibility state of the object.
	bool t_is_visible;
	t_is_visible = isvisible() || showinvisible();

	// If we are invisible and nothing is kept for that time (as it is for a sprite) there is
	// nothing to do; otherwise we must at least try to dump cached updated parts of it.
	if (!t_is_visible && !layer_iskept())
		return;

	// Scrolling layers are a special case as its the content that must be dirtied
	// not the effective image.
	if (!layer_isscrolling())
	{
		MCRectangle t_dirty_rect;
		t_dirty_rect = p_dirty_rect;
		if (m_bitmap_effects != nil)
			MCBitmapEffectsComputeBounds(m_bitmap_effects, t_dirty_rect, t_dirty_rect);

		layer_dirtyeffectiverect(t_dirty_rect, t_is_visible);
	}
	else
		layer_dirtycontentrect(p_dirty_rect, t_is_visible);
}

void MCControl::layer_transientchangedandredrawall(int32_t p_old_transient)
{
	if (!opened)
		return;

	// Check the visibility state of the object.
	bool t_is_visible;
	t_is_visible = isvisible() || showinvisible();

	// If we are invisible and nothing is kept for that time (as it is for a sprite) there is
	// nothing to do; otherwise we must at least try to dump cached updated parts of it.
	if (!t_is_visible && !layer_iskept())
		return;

	MCRectangle t_old_effectiverect;
	t_old_effectiverect = MCU_reduce_rect(rect, -p_old_transient);
	if (m_bitmap_effects != nil)
		MCBitmapEffectsComputeBounds(m_bitmap_effects, t_old_effectiverect, t_old_effectiverect);

	if (layer_iscontainer())
		layer_forget();

	layer_changeeffectiverect(t_old_effectiverect, true, t_is_visible);
}

void MCControl::layer_setrect(const MCRectangle& p_new_rect, bool p_redraw_all)
{
	if (!opened)
	{
		setrect(p_new_rect);
		return;
	}
	
	// Check the visibility state of the object.
	bool t_is_visible;
	t_is_visible = isvisible() || showinvisible();
	
	// If we are invisible and nothing is kept for that time (as it is for a sprite) there is
	// nothing to do; otherwise we must at least try to dump cached updated parts of it.
	if (!t_is_visible && !layer_iskept())
	{
		setrect(p_new_rect);
		return;
	}

	// IM-2016-09-26: [[ Bug 17247 ]] dirty old selection rect
	dirtyhandles();
	
	MCRectangle t_old_effectiverect;
	t_old_effectiverect = geteffectiverect();

	// If the rect has changed size and we aren't a scrolling layer, then we
	// redraw all.
	if (!layer_isscrolling() && 
		(rect . width != p_new_rect . width || rect . height != p_new_rect . height))
		p_redraw_all = true;
		
	setrect(p_new_rect);

	// IM-2016-09-26: [[ Bug 17247 ]] dirty new selection rect
	dirtyhandles();

	layer_changeeffectiverect(t_old_effectiverect, p_redraw_all, t_is_visible);
}

void MCControl::layer_rectchanged(const MCRectangle& p_old_rect, bool p_redraw_all)
{
	if (!opened)
		return;

	// Check the visibility state of the object.
	bool t_is_visible;
	t_is_visible = isvisible() || showinvisible();
	
    /* If the control is visible and selected, make sure we dirty the selection
     * layer. */
    if (t_is_visible && getselected())
    {
		getcard()->dirtyselection(p_old_rect);
        getcard()->dirtyselection(rect);
    }
    
	// If we are invisible and nothing is kept for that time (as it is for a sprite) there is
	// nothing to do; otherwise we must at least try to dump cached updated parts of it.
	if (!t_is_visible && !layer_iskept())
		return;

	// Cache the new rectangle.
	MCRectangle t_new_rect;
	t_new_rect = rect;

	// Temporarily set it back to the old one so we can compute the old effective
	// rect.
	MCRectangle t_old_effectiverect;
	rect = p_old_rect;
	t_old_effectiverect = geteffectiverect();

	// If the rect has changed size and we aren't a scrolling layer, then we
	// redraw all.
	if (!layer_isscrolling() && 
		(rect . width != t_new_rect . width || rect . height != t_new_rect . height))
		p_redraw_all = true;

	// Replace the new rect and do the rect changed updates.
	rect = t_new_rect;
	layer_changeeffectiverect(t_old_effectiverect, p_redraw_all, t_is_visible);
}

void MCControl::layer_effectiverectchangedandredrawall(const MCRectangle& p_old_effective_rect)
{
	if (!opened)
		return;

	// Check the visibility state of the object.
	bool t_is_visible;
	t_is_visible = isvisible() || showinvisible();
	
	// If we are invisible and nothing is kept for that time (as it is for a sprite) there is
	// nothing to do; otherwise we must at least try to dump cached updated parts of it.
	if (!t_is_visible && !layer_iskept())
		return;

	if (layer_iscontainer())
		layer_forget();

	layer_changeeffectiverect(p_old_effective_rect, true, t_is_visible);
}

void MCControl::layer_effectschanged(const MCRectangle& p_old_effective_rect)
{
	layer_effectiverectchangedandredrawall(p_old_effective_rect);
}

// MW-2011-10-17: [[ Bug 9813 ]] We need the effective rect before visibility is
//   changed, else focus border might be not included in our calculation.
void MCControl::layer_visibilitychanged(const MCRectangle& p_old_effective_rect)
{
	if (!opened)
		return;

	// OXT-Beyond: In a hidden group, it can still be seen in what is cached of that.
	bool t_is_visible;
	t_is_visible = parent -> isvisible() || showinvisible();
	if (!t_is_visible && (parent -> gettype() != CT_GROUP || !parent.GetAs<MCControl>() -> layer_iskept()))
		return;

	// If the control is currently visible, then its old rect must have been
	// empty; otherwise the old rect is its effectiverect.
	layer_changeeffectiverect(getflag(F_VISIBLE) ? MCU_make_rect(0, 0, 0, 0) : p_old_effective_rect, false, t_is_visible);
}

void MCControl::layer_contentoriginchanged(int32_t p_dx, int32_t p_dy)
{
	if (!opened)
		return;

	if (!layer_isscrolling())
		return;

	// If the layer id is 0 then return.
	if (m_layer_id == 0)
		return;

	// Fetch the tilecache we are using.
	MCTileCacheRef t_tilecache;
	t_tilecache = getstack() -> view_gettilecache();

	// Scroll the sprite - note that this method is only called if
	// layer_isscrolling() is true, which is only possible if we have a tilecache.
	// IM-2013-08-21: [[ ResIndependence ]] Use device coords for tilecache operation
	// IM-2013-09-30: [[ FullscreenMode ]] Use stack transform to get device coords
	// OXT-Beyond: The way from the old origin to the new one, both as they are used to
	// render: the transform can move the stack and scale it.
	MCGAffineTransform t_transform;
	t_transform = getstack() -> getdevicetransform();

	MCRectangle32 t_old_origin, t_new_origin;
	t_new_origin = MCRectangle32GetTransformedBounds(layer_getoriginrect(), t_transform);
	t_old_origin = MCRectangle32GetTransformedBounds(MCU_offset_rect(layer_getoriginrect(), p_dx, p_dy), t_transform);
	MCTileCacheScrollSprite(t_tilecache, m_layer_id, t_old_origin . x - t_new_origin . x, t_old_origin . y - t_new_origin . y);
}

void MCControl::layer_scrolled(void)
{
	if (!opened)
		return;
		
	// Check the visibility state of the object.
	bool t_is_visible;
	t_is_visible = isvisible() || showinvisible();

	// If the layer isn't scrolling, we must redraw the whole thing. Otherwise
	// we just need to invalidate a portion of the card. OXT-Beyond: The same for a
	// container: the layers in it have moved, and need not be redrawn for that.
	if (!layer_isscrolling() && !layer_iscontainer())
	{
		// We only actually need to do something if we are in the sprite
		// case, or we are visible
		if (t_is_visible || layer_iskept())
			layer_dirtyeffectiverect(geteffectiverect(), t_is_visible);
	}
	else
	{
		// If we are a scrolling layer or a container and not visible, there is
		// nothing to do.
		if (t_is_visible)
			getcard()->layer_dirtyrect(geteffectiverect());
	}
}

void MCControl::layer_dirtycontentrect(const MCRectangle& p_updated_rect, bool p_update_card)
{
	if (MCU_empty_rect(p_updated_rect))
		return;

	MCTileCacheRef t_tilecache;
	t_tilecache = getstack() -> view_gettilecache();

	// Note that this method is only called if layer_isscrolling() is true, which is only
	// possible if we have a tilecache.
	if (m_layer_id != 0)
	{
		// IM-2013-08-21: [[ ResIndependence ]] Use device coords for tilecache operation
		// IM-2013-09-30: [[ FullscreenMode ]] Use stack transform to get device coords
		MCGAffineTransform t_transform;
		t_transform = getstack()->getdevicetransform();
		
		MCRectangle32 t_device_updated_rect, t_device_origin_rect;
		t_device_updated_rect = MCRectangle32GetTransformedBounds(p_updated_rect, t_transform);
		t_device_origin_rect = MCRectangle32GetTransformedBounds(layer_getoriginrect(), t_transform);
		MCTileCacheUpdateSprite(t_tilecache, m_layer_id, MCRectangle32Offset(t_device_updated_rect, -t_device_origin_rect . x, -t_device_origin_rect . y));
	}
		
	// Add the rect to the update region - but only if instructed (update_card will be
	// false if the object was invisible).
	if (p_update_card)
		getcard()->layer_dirtyrect(MCU_intersect_rect(p_updated_rect, geteffectiverect()));
}

void MCControl::layer_dirtyeffectiverect(const MCRectangle& p_effective_rect, bool p_update_card)
{
	// The dirty rect will be the input effective rect expanded by any effects
	// applied by the parent groups (if any).
	MCRectangle t_dirty_rect;
	t_dirty_rect = p_effective_rect;
    
    // Fetch the tilecache we are using (if any).
    MCTileCacheRef t_tilecache;
    t_tilecache = getstack() -> view_gettilecache();

	// Expand the effective rect by that of all parent groups or controls up
    // until we hit a layer (if tilecache is present).
	MCControl *t_control;
	t_control = this;
	while(t_control -> parent -> gettype() != CT_CARD &&
          (t_tilecache == nullptr || t_control->m_layer_id == 0))
	{
        // If we have reached a stack before finding a card, this control is
        // not on an open card (it might be an image being used as a button icon
        // for example). In this case, there is nothing that needs to be done
        if (t_control->parent->gettype() == CT_STACK)
            return;

        MCControl *t_parent_control;
		t_parent_control = t_control->parent.GetAs<MCControl>();
		
		// If the parent control is scrolling, we are done - defer to content
		// dirtying.
		if (t_parent_control -> layer_isscrolling())
		{
			t_parent_control -> layer_dirtycontentrect(t_dirty_rect, p_update_card);
			return;
		}
		
		// Otherwise intersect the dirty rect with the parent's rect.
		t_dirty_rect = MCU_intersect_rect(t_dirty_rect, t_control -> parent -> getrect());

		// Expand due to bitmap effects (if any).
		if (t_parent_control -> m_bitmap_effects != nil)
			MCBitmapEffectsComputeBounds(t_parent_control -> m_bitmap_effects, t_dirty_rect, t_dirty_rect);

		t_control = t_parent_control;
	}

	// IM-2013-08-21: [[ ResIndependence ]] Use device coords for tilecache operation
	// IM-2013-09-30: [[ FullscreenMode ]] Use stack transform to get device coords
	MCGAffineTransform t_transform;
	t_transform = getstack()->getdevicetransform();
	
	MCRectangle32 t_device_rect;
	t_device_rect = MCRectangle32GetTransformedBounds(t_dirty_rect, t_transform);
	
    // Notify any tilecache of the changes
    // If the layer id is zero, there is nothing to do.
	if (t_tilecache != nil && t_control -> m_layer_id != 0)
	{
		// How we handle the layer depends on whether it is a sprite or not.
		if (!t_control -> layer_issprite())
		{
			// Non-dynamic layers are scenery in the tilecache, their rect is in
			// canvas co-ords.
			MCTileCacheUpdateScenery(t_tilecache, t_control -> m_layer_id, t_device_rect);
		}
		else
		{
			// Dynamic layers are sprites in the tilecache, their rect is in
			// sprite co-ords. OXT-Beyond: These do not start at the top-left of
			// the rect: a glow, a shadow or a focus border lies outside of it.
			MCRectangle t_origin_rect, t_offset_rect;
			t_origin_rect = t_control -> layer_getoriginrect();
			t_offset_rect = MCU_offset_rect(t_dirty_rect, -t_origin_rect . x, -t_origin_rect . y);
			
			// MW-2013-10-29: [[ Bug 11329 ]] Tilecache expects sprite rects to be
			//   relative to top-left of sprite.
			t_transform . tx = 0.0f;
			t_transform . ty = 0.0f;
			
			// IM-2013-08-21: [[ ResIndependence ]] Use device coords for tilecache operation
			// IM-2013-09-30: [[ FullscreenMode ]] Use stack transform to get device coords
			t_device_rect = MCRectangle32GetTransformedBounds(t_offset_rect, t_transform);
			MCTileCacheUpdateSprite(t_tilecache, t_control -> m_layer_id, t_device_rect);
		}
	}

	// Add the rect to the update region - but only if instructed (update_card will be
	// false if the object was invisible) - parent must be a card here due to the
    // above loop.
	if (p_update_card)
		t_control->getcard()->layer_dirtyrect(t_dirty_rect);
}

void MCControl::layer_changeeffectiverect(const MCRectangle& p_old_effective_rect, bool p_force_update, bool p_update_card)
{
	// Compute the 'new' effectiverect based on visibility.
	MCRectangle t_new_effective_rect;
	if (getflag(F_VISIBLE) || showinvisible())
		t_new_effective_rect = geteffectiverect();
	else
		MCU_set_rect(t_new_effective_rect, 0, 0, 0, 0);

	// If the effective rect has not changed this is at most an update.
	if (MCU_equal_rect(p_old_effective_rect, t_new_effective_rect))
	{
		// If we are forcing an update, use the dirty method.
		if (p_force_update)
			layer_dirtyall(p_update_card);

		// We are done.
		return;
	}

	// Fetch the tilecache, making it nil if the parent is a non-container group
    // (in the latter case, this is just a dirty op).
	MCTileCacheRef t_tilecache;
	if (parent->gettype() == CT_CARD ||
        (parent->gettype() == CT_GROUP && parent.GetAs<MCGroup>()->layer_iscontainer()))
		t_tilecache = getstack() -> view_gettilecache();
	else
		t_tilecache = nil;
	
	// If no tilecache, then just dirty the old and new effective rects.
	if (t_tilecache == nil)
	{
		layer_dirtyeffectiverect(p_old_effective_rect, p_update_card);
		layer_dirtyeffectiverect(t_new_effective_rect, p_update_card);
		return;
	}

	// MW-2011-10-17: [[ Bug 9808 ]] Make sure we update the card regardless of
	//    whether we have a layer id - otherwise new objects don't show!
	// Add the rects to the update region - but only if instructed (update_card will be
	// false if the object was invisible).
	if (p_update_card)
	{
        MCCard *t_card = getcard();
		t_card->layer_dirtyrect(p_old_effective_rect);
		t_card->layer_dirtyrect(t_new_effective_rect);
	}
	
	// OXT-Beyond: What is in a container has layers, and those are compared with where they
	// were when the next frame is put together. (So is the layer of a control that is one, but
	// it can have changed as well.)
	if (layer_iscontainer())
		return;

	// Dynamic layers are sprites in the tilecache, and there is nothing to
	// do unless 'force update' is required. In particular, if the layer is
	// just moving then no redraw of the layer will be needed. Note, however,
	// that this implicitly assumes that 'force update' is true if the content
	// in a sprite-relative co-ord system has changed.
	if (!layer_issprite() || p_force_update)
		layer_forget();
}

////////////////////////////////////////////////////////////////////////////////

// OXT-Beyond: All that these two do about the tilecache is to make sure that the control is
// a new layer in the next frame, and no layer until then. What was cached for the place where
// it is now, or was before, goes when that frame is put together.

void MCCard::layer_added(MCControl *p_control)
{
	layer_dirtyrect(p_control -> geteffectiverect());

	p_control -> layer_resetattrs();

	// Without a tilecache, all layers are static.
	if (getstack() -> view_gettilecache() != nil)
		p_control -> layer_computeattrs(true);
}

void MCCard::layer_removed(MCControl *p_control)
{
	layer_dirtyrect(p_control -> geteffectiverect());

	p_control -> layer_resetattrs();
}

void MCCard::layer_setviewport(int32_t p_x, int32_t p_y, int32_t p_width, int32_t p_height)
{
	// Get the current rect, before updating it.
	MCRectangle t_old_rect;
	t_old_rect = rect;
	
	// Update the rect.
	resize(p_width, p_height);
	
	// Add the rects to the update region.

	// MW-2012-05-01: [[ Bug 10157 ]] If the card has a border then add the whole card
	//   rect to the update region; otherwise just add the exposed rects.
	if (!getflag(F_SHOW_BORDER))
	{
	if (p_width > t_old_rect.width)
		layer_dirtyrect(MCU_make_rect(t_old_rect.width, 0, p_width - t_old_rect.width, p_height));
	if (p_height > t_old_rect.height)
		layer_dirtyrect(MCU_make_rect(0, t_old_rect.height, p_width, p_height - t_old_rect.height));
}
	else
		layer_dirtyrect(rect);
}

void MCCard::layer_dirtyrect(const MCRectangle& p_dirty_rect)
{
	getstack() -> dirtyrect(p_dirty_rect);
}

////////////////////////////////////////////////////////////////////////////////

// IM-2013-08-21: [[ ResIndependence ]] callback wrapper function to create scaled MCContext
// IM-2013-08-21: [[ ResIndependence ]] Use device coords for tilecache operation
typedef bool (*MCTileCacheDeviceRenderCallback)(void *context, MCContext *target, const MCRectangle& region);
static bool tilecache_device_renderer(MCTileCacheDeviceRenderCallback p_callback, void *p_context, MCGContextRef p_target, const MCRectangle32 &p_rectangle, bool p_is_sprite)
{
	MCControl *t_control;
	t_control = static_cast<MCControl*>(p_context);
	
	// IM-2013-09-30: [[ FullscreenMode ]] Apply stack transform to device context
	MCGAffineTransform t_transform;
	t_transform = t_control->getstack()->getdevicetransform();
	
	// MW-2013-10-29: [[ Bug 11329 ]] Tilecache expects sprite rects to be
	//   relative to top-left of sprite.
	if (p_is_sprite)
	{
		t_transform . tx = 0.0f;
		t_transform . ty = 0.0f;
	}
	
	MCGContextSave(p_target);
	MCGContextConcatCTM(p_target, t_transform);
	
	MCGraphicsContext *t_gfx_context;
	/* UNCHECKED */ t_gfx_context = new (nothrow) MCGraphicsContext(p_target);
	
	MCRectangle t_user_rect;
	t_user_rect = MCRectangleGetTransformedBounds(p_rectangle, MCGAffineTransformInvert(t_transform));
    
	bool t_success;
	t_success = p_callback(p_context, t_gfx_context, t_user_rect);
	
	delete t_gfx_context;
	
	MCGContextRestore(p_target);
	
	return t_success;
}

static bool testtilecache_sprite_renderer(void *p_context, MCContext *p_target, const MCRectangle& p_rectangle)
{
	MCControl *t_control;
	t_control = (MCControl *)p_context;
				
	// A scrolling layer is an unadorned group.
	bool t_scrolling;
	t_scrolling = t_control -> layer_isscrolling();

	MCRectangle t_control_rect, t_dirty_rect;
	t_control_rect = t_control -> layer_getoriginrect();
	t_dirty_rect = MCU_offset_rect(p_rectangle, t_control_rect . x, t_control_rect . y);

	// OXT-Beyond: A scrolling layer is rendered beyond the content rect: that can become
	// larger, and the background of an opaque group is not redrawn for it.
	if (!t_scrolling)
		t_dirty_rect = MCU_intersect_rect(t_control_rect, t_dirty_rect);
	
	if (MCU_empty_rect(t_dirty_rect))
		return true;
	
	// IM-2014-07-03: [[ GraphicsPerformance ]] Context origin is the topleft of the sprite so adjust to card coords.
	p_target -> setorigin(-t_control_rect . x, -t_control_rect . y);
	p_target -> cliprect(t_dirty_rect);
	p_target -> setfunction(GXcopy);
	p_target -> setopacity(255);

	t_control -> draw(p_target, t_dirty_rect, false, true);

	return true;
}

static bool testtilecache_device_sprite_renderer(void *p_context, MCGContextRef p_target, const MCRectangle32& p_rectangle)
{
	return tilecache_device_renderer(testtilecache_sprite_renderer, p_context, p_target, p_rectangle, true);
}

static bool testtilecache_scenery_renderer(void *p_context, MCContext *p_target, const MCRectangle& p_rectangle)
{
	MCControl *t_control;
	t_control = (MCControl *)p_context;
    
    p_target->setclip(t_control->getstack()->getvisiblerect());

	// OXT-Beyond: no more of it can be seen than of the containers that it is in
	for(MCObject *t_parent = t_control->getparent(); t_parent->gettype() == CT_GROUP; t_parent = t_parent->getparent())
	{
		MCGroup *t_group;
		t_group = static_cast<MCGroup *>(t_parent);
		if (!t_group->getflag(F_VISIBLE) && !t_group->showinvisible())
			return true;
		p_target->cliprect(t_group->getrect());
		if (t_group->layer_has_clip_rect())
			p_target->cliprect(t_group->layer_get_clip_rect());
	}

	// IM-2014-07-02: [[ GraphicsPerformance ]] Use the redraw() method instead of 
	// reproducing the visibility tests and context clipping here.
	t_control->redraw(p_target, p_rectangle);

	return true;
}

static bool testtilecache_device_scenery_renderer(void *p_context, MCGContextRef p_target, const MCRectangle32& p_rectangle)
{
	return tilecache_device_renderer(testtilecache_scenery_renderer, p_context, p_target, p_rectangle, false);
}

bool MCCard::tilecache_render_foreground(void *p_context, MCContext *p_target, const MCRectangle& p_dirty)
{
	MCCard *t_card;
	t_card = (MCCard *)p_context;
	
	p_target -> setfunction(GXcopy);
	p_target -> setopacity(255);
    
    t_card -> drawcardborder(p_target, p_dirty);
    t_card -> drawselection(p_target, p_dirty);
    
	return true;
}

bool device_render_foreground(void *p_context, MCGContextRef p_target, const MCRectangle32& p_rectangle)
{
	return tilecache_device_renderer(MCCard::tilecache_render_foreground, p_context, p_target, p_rectangle, false);
}

bool MCCard::tilecache_render_background(void *p_context, MCContext *p_target, const MCRectangle& p_dirty)
{
	MCCard *t_card;
	t_card = (MCCard *)p_context;
	
	// MW-2013-10-23: [[ FullscreenMode ]] Make sure we set the clip to the visible rect.
	// IM-2013-12-20: [[ ShowAll ]] Use MCStack::getvisiblerect() to get the visible area
	MCRectangle t_visible_rect;
	t_visible_rect = t_card->getstack()->getvisiblerect();
	
	// IM-2014-07-02: [[ GraphicsPerformance ]] Use cliprect() to reduce the clipping region.
	p_target -> cliprect(t_visible_rect);
	p_target -> setfunction(GXcopy);
	p_target -> setopacity(255);

	// IM-2013-09-13: [[ RefactorGraphics ]] Use shared code to render card background
	t_card -> drawbackground(p_target, p_dirty);

	return true;
}

bool device_render_background(void *p_context, MCGContextRef p_target, const MCRectangle32& p_rectangle)
{
	return tilecache_device_renderer(MCCard::tilecache_render_background, p_context, p_target, p_rectangle, false);
}

void MCCard::render_control(MCTileCacheRef p_tiler, MCControl *p_control, const MCRectangle& p_visible_rect, const MCGAffineTransform& p_transform)
{
	// Take note of what kind of layer it was.
	bool t_was_container, t_was_sprite, t_was_scrolling;
	t_was_container = p_control -> layer_iscontainer();
	t_was_sprite = p_control -> layer_issprite();
	t_was_scrolling = p_control -> layer_isscrolling();
    
    // Sync the attributes, make sure we commit the new values. OXT-Beyond: Always, for not
	// everything that they depend on (the colors and the blendLevel of a group, the format of
	// an image) takes note of a change.
	p_control -> layer_attrschanged();
    p_control -> layer_computeattrs(true);

    // Now compute the layer's region/clip.
    MCRectangle t_layer_region, t_layer_clip;
    if (!p_control -> getflag(F_VISIBLE) && !showinvisible())
    {
        // Invisible layers just have empty region/clip.
        t_layer_region = MCU_make_rect(0, 0, 0, 0);
        t_layer_clip = MCU_make_rect(0, 0, 0, 0);
    }
    else if (!p_control -> layer_isscrolling())
    {
        // Non-scrolling layer's are the size of their effective rects.
        t_layer_region = p_control -> geteffectiverect();
        t_layer_clip = t_layer_region;
    }
    else
    {
        // For a scrolling layer, the clip is the bounds of the control, while
        // the region we draw is the group's minrect.
        t_layer_region = p_control -> layer_getcontentrect();
        t_layer_clip = p_control -> geteffectiverect();
    }
    
    // IM-2013-10-14: [[ FullscreenMode ]] Constrain each layer to the visible area
    t_layer_clip = MCU_intersect_rect(t_layer_clip, p_visible_rect);
    
    /* If the layer has a layerClipRect, then apply it here. */
    if (p_control->layer_has_clip_rect())
    {
        t_layer_clip = MCU_intersect_rect(t_layer_clip, p_control->layer_get_clip_rect());
    }

	// OXT-Beyond: a container is no layer, but the controls in it are
	if (p_control -> layer_iscontainer())
	{
		p_control -> layer_setid(0);

		MCControl *t_controls, *t_child;
		t_controls = static_cast<MCGroup *>(p_control) -> getfirstcontrol();
		if (t_controls != nil)
		{
			t_child = t_controls -> prev();
			do
			{
				render_control(p_tiler, t_child, t_layer_clip, p_transform);
				t_child = t_child -> prev();
			}
			while(t_child != t_controls -> prev());
		}

		return;
	}

	// OXT-Beyond: ... and if it was one, those no longer are.
	if (t_was_container)
	{
		p_control -> layer_resetattrs();
		p_control -> layer_computeattrs(true);
	}

	// OXT-Beyond: Scenery and sprites are cached in different ways, and so are sprites that
	// scroll and others. What was cached of a layer that is of another kind now goes as that of
	// one that is gone.
	if (p_control -> layer_issprite() != t_was_sprite || p_control -> layer_isscrolling() != t_was_scrolling)
		p_control -> layer_setid(0);

    // Initialize the layer props.
    MCTileCacheLayer t_layer;
    t_layer . id = p_control -> layer_getid();
    t_layer . opacity = p_control -> getopacity();
    t_layer . ink = p_control -> getink();
    t_layer . context = p_control;
    
    // The opaqueness of a layer has already been computed. OXT-Beyond: But what is below it
	// is needed for the inks that mix it with that.
    t_layer . is_opaque = p_control -> layer_isopaque() &&
							(t_layer . ink == GXcopy || t_layer . ink == GXblendSrcOver);
    
    // IM-2013-08-21: [[ ResIndependence ]] Use device coords for tilecache operation
    // IM-2013-09-30: [[ FullscreenMode ]] Use stack transform to get device coords
    t_layer . region = MCRectangle32GetTransformedBounds(t_layer_region, p_transform);
    t_layer . clip = MCRectangle32GetTransformedBounds(t_layer_clip, p_transform);
	
	MCRectangle32 t_origin_rect;
	t_origin_rect = MCRectangle32GetTransformedBounds(p_control -> layer_getoriginrect(), p_transform);
	t_layer . origin_x = t_origin_rect . x;
	t_layer . origin_y = t_origin_rect . y;

	// Now render the layer - what method we use depends on whether the
	// layer is a sprite or not.
	if (p_control -> layer_issprite())
	{
		t_layer . callback = testtilecache_device_sprite_renderer;
		MCTileCacheRenderSprite(p_tiler, t_layer);
	}
	else
	{
		t_layer . callback = testtilecache_device_scenery_renderer;
		MCTileCacheRenderScenery(p_tiler, t_layer);
	}
    
    MCLog("Layer %d - sprite %d, region %d,%d,%d,%d", t_layer.id, p_control->layer_issprite(), t_layer.region.x, t_layer.region.y, t_layer.region.width, t_layer.region.height);
    
    // Upate the id.
    p_control -> layer_setid(t_layer . id);
}

void MCCard::render(void)
{
	MCTileCacheRef t_tiler;
	t_tiler = getstack() -> view_gettilecache();
    
    MCObjptr *t_objptrs;
    t_objptrs = getobjptrs();
    
	if (t_objptrs != nullptr && MCTileCacheIsClean(t_tiler))
    {
        MCObjptr *t_objptr;
        t_objptr = t_objptrs -> prev();
        do
        {
            MCControl *t_control;
            t_control = t_objptr -> getref();
            
            t_control -> layer_resetattrs();
            
            t_objptr = t_objptr -> prev();
        }
        while(t_objptr != t_objptrs -> prev());
    }

	// IM-2013-09-30: [[ FullscreenMode ]] Use stack transform to get device coords
	MCGAffineTransform t_transform;
	t_transform = getstack()->getdevicetransform();
	
	// IM-2013-10-14: [[ FullscreenMode ]] Get the visible area of the stack
	// IM-2013-12-20: [[ ShowAll ]] Use MCStack::getvisiblerect() to get the visible area
	MCRectangle t_visible_rect;
	t_visible_rect = getstack()->getvisiblerect();
    
    MCTileCacheLayer t_fg_layer;
    t_fg_layer . id = m_fg_layer_id;
    t_fg_layer . region = MCRectangle32GetTransformedBounds(rect, t_transform);
    t_fg_layer . clip = MCRectangle32GetTransformedBounds(t_visible_rect, t_transform);
    t_fg_layer . is_opaque = false;
    t_fg_layer . opacity = 255;
    t_fg_layer . ink = GXblendSrcOver;
    t_fg_layer . callback = device_render_foreground;
    t_fg_layer . context = this;
    MCTileCacheRenderScenery(t_tiler, t_fg_layer);
    m_fg_layer_id = t_fg_layer . id;
    
	if (t_objptrs != nil)
	{
		MCObjptr *t_objptr;
		t_objptr = t_objptrs -> prev();
		do
		{
			MCControl *t_control;
			t_control = t_objptr -> getref();
            
            render_control(t_tiler, t_control, t_visible_rect, t_transform);

			// Advance to the object below.
			t_objptr = t_objptr -> prev();
		}
		while(t_objptr != t_objptrs -> prev());
	}

	// IM-2013-10-14: [[ FullscreenMode ]] Render the background into the card's visible area
	MCTileCacheLayer t_bg_layer;
	t_bg_layer . id = m_bg_layer_id;
	t_bg_layer . region = MCRectangle32GetTransformedBounds(t_visible_rect, t_transform);
	t_bg_layer . clip = t_bg_layer . region;
	t_bg_layer . is_opaque = true;
	t_bg_layer . opacity = 255;
	t_bg_layer . ink = GXblendSrcOver;
	t_bg_layer . callback = device_render_background;
	t_bg_layer . context = this;
	MCTileCacheRenderScenery(t_tiler, t_bg_layer);
	m_bg_layer_id = t_bg_layer . id;
}

////////////////////////////////////////////////////////////////////////////////

static bool s_screen_is_dirty = false;
static bool s_screen_updates_disabled = false;

// OXT-Beyond: how many locks of the screen there are ("lock screen"): what has changed is
// drawn once there are none
static uint2 s_screen_locks = 0;

void MCRedrawInitialize(void)
{
	s_screen_locks = 0;
}

bool MCRedrawIsScreenLocked(void)
{
	return s_screen_locks != 0;
}

void MCRedrawSaveLockScreen(uint2& r_lock)
{
	r_lock = s_screen_locks;
}

void MCRedrawRestoreLockScreen(uint2 p_lock)
{
	s_screen_locks = p_lock;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        MCActionsSchedule(kMCActionsUpdateScreen);
}

void MCRedrawLockScreen(void)
{
	s_screen_locks++;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        MCActionsSchedule(kMCActionsUpdateScreen);
}

void MCRedrawUnlockScreen(void)
{
	if (s_screen_locks == 0)
		return;

	s_screen_locks--;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        MCActionsSchedule(kMCActionsUpdateScreen);
}

void MCRedrawUnlockScreenWithEffects(void)
{
	// MW-2011-09-20: [[ Bug ]] If the screen is unlocked, do nothing.
	if (s_screen_locks == 0)
		return;

	s_screen_locks--;
	if (s_screen_locks == 0 && MCEffectsAreWaiting())
	{
		Boolean t_abort;
		
		// MW-2011-09-24: [[ Effects ]] Play an effect in the chosen rect.
		MCdefaultstackptr -> effectrect(MCEffectsGetRect(), t_abort);
	}
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        MCActionsSchedule(kMCActionsUpdateScreen);
}

void MCRedrawForceUnlockScreen(void)
{
	s_screen_locks = 0;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        MCActionsSchedule(kMCActionsUpdateScreen);
}

////////////////////////////////////////////////////////////////////////////////

bool MCRedrawIsScreenDirty(void)
{
	return s_screen_is_dirty;
}

void MCRedrawDirtyScreen(void)
{
	MCStacknode *t_stacks;
	t_stacks = MCstacks -> topnode();
	if (t_stacks == nil)
		return;

	// MW-2011-10-17: [[ Bug 9810 ]] Make sure we don't miss any stacks
	//   (was previously looping back to t_stacks, not prev(t_stacks).
	MCStacknode *tptr = t_stacks->prev();
	do
	{
		MCStack *sptr = tptr->getstack();
		sptr -> dirtyall();
		tptr = tptr->prev();
	}
	while (tptr != t_stacks -> prev());
}

void MCRedrawScheduleUpdateForStack(MCStack *stack)
{
	s_screen_is_dirty = true;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        MCActionsSchedule(kMCActionsUpdateScreen);
}

bool MCRedrawIsScreenUpdateEnabled(void)
{
	return !s_screen_updates_disabled;
}

void MCRedrawDisableScreenUpdates(void)
{
	s_screen_updates_disabled = true;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        MCActionsSchedule(kMCActionsUpdateScreen);
}

void MCRedrawEnableScreenUpdates(void)
{
	s_screen_updates_disabled = false;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        MCActionsSchedule(kMCActionsUpdateScreen);
}

// A script updates the screen after each of its statements that changed
// what is shown (MCActionsRunAfterStatement). On macOS 11 and later a
// window update waits until AppKit has drawn the window, a display frame
// or more (MCMacPlatformWindow::DoUpdate), so a script that changed a
// field at every statement spent nearly all its time waiting: a Sudoku
// stack filling its 81 cells with the screen unlocked took 30 seconds on
// an Intel Mac CI runner, and a fifth of a second on Linux. There, the
// first few updates a script asks for after a wait are still made at once
// (a message it shows before a long command is on screen while that
// runs), and after those an update is made once the script has run twice
// as long as the last update took (at least a sixtieth of a second, at
// most a quarter): the screen follows the script many times a second, and
// the script gets two thirds of the time. Until then the update stays
// scheduled; a wait (wait, a dialog, the end of the handler), lock screen
// and a snapshot of the screen make it at once. An update that comes after a
// later statement leaves the script's result as it was (MCRedrawKeepResult).
#if defined(_MAC_DESKTOP)
// When the next update after a statement is due, how many were made
// before they were due since the last wait, and whether one was left
static real8 s_screen_update_due = 0.0;
static uint32_t s_screen_early_updates = 0;
static bool s_screen_update_left = false;
static const uint32_t kMCRedrawEarlyUpdates = 3;

// Seconds on a clock that a change of the time of day does not move
static real8 MCRedrawClock(void)
{
	struct timespec t_time;
	clock_gettime(CLOCK_MONOTONIC, &t_time);
	return t_time.tv_sec + t_time.tv_nsec / 1e9;
}
#endif

bool MCRedrawIsScreenUpdateDue(void)
{
#if defined(_MAC_DESKTOP)
	if (MCRedrawClock() >= s_screen_update_due)
		return true;
	if (s_screen_early_updates < kMCRedrawEarlyUpdates)
	{
		s_screen_early_updates++;
		return true;
	}
	s_screen_update_left = true;
	return false;
#else
	return true;
#endif
}

void MCRedrawUpdateScreenForWait(void)
{
	MCRedrawUpdateScreen();
#if defined(_MAC_DESKTOP)
	s_screen_early_updates = 0;
#endif
}

void MCRedrawCatchUpScreen(void)
{
#if defined(_MAC_DESKTOP)
	if (s_screen_update_left)
		MCRedrawUpdateScreen();
#endif
}

#if defined(_MAC_DESKTOP)
// Keeps the result, and what kind of result it is, while the screen is
// updated. A window update on macOS 11 and later runs the run loop for a
// moment (MCMacPlatformWindow::DoUpdate), and a message that comes in there
// (suspendStack and resumeStack, when a window that was minimized, restored
// or shown has moved the focus) runs its handler at once; every handler
// starts by emptying the result.
// Now that an update can come after any later statement
// (MCRedrawIsScreenUpdateDue), it can come after a return and before the
// caller has the value, which was then empty, and before the caller looks
// at the result of a command. So what runs in an update starts with no
// result, and what it leaves goes when the script gets its own back.
//
// The value is set aside, not the variable: externals are given the result
// as the variable it was when the first of them asked
// (MCExternalContextQuery). One made for the update would be freed while
// they still have it, and with the script's own put away, what they do in a
// handler that runs in the update would be done to the script's result.
class MCRedrawKeepResult
{
public:
	MCRedrawKeepResult(void)
		: m_result_mode(MCresultmode)
	{
		MCresult -> exchangevalue(m_result);
	}

	~MCRedrawKeepResult(void)
	{
		MCresult -> exchangevalue(m_result);
		MCExecTypeRelease(m_result);
		MCresultmode = m_result_mode;
	}

private:
	// (nothing, until the constructor has the result's value here)
	MCExecValue m_result;
	MCExecResultMode m_result_mode;
};
#endif

void MCRedrawDoUpdateScreen(void)
{
	if (s_screen_locks != 0)
		return;

	if (!s_screen_is_dirty)
		return;
	
	if (s_screen_updates_disabled)
		return;
		
	MCStacknode *t_stacks;
	t_stacks = MCstacks -> topnode();
	if (t_stacks == nil)
		return;

#if defined(_MAC_DESKTOP)
	MCRedrawKeepResult t_keep_result;
	real8 t_started = MCRedrawClock();
#endif

	MCStacknode *tptr = t_stacks->prev();
	do
	{
		MCStack *sptr = tptr->getstack();

		if (sptr->getstate(CS_NEED_RESIZE))
		{
			sptr->setgeom();
            sptr->openrect(sptr->getrect(), WM_LAST, NULL, WP_DEFAULT, OP_NONE);

            // SN-2015-08-31: [[ Bug 15705 ]] From 6.7.7, MCRedrawUpdateScreen
            //  also removes kMCActionUpdateScreen from the actions required,
            //  which was not the case beforehand - and the redrawing could nest
            //  here, and eventually set s_screen_is_dirty to false (l.1383)
            if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
                MCActionsSchedule(kMCActionsUpdateScreen);

            MCRedrawUpdateScreen();
			return;
		}

		sptr -> applyupdates();

		tptr = tptr->prev();
	}
	while (tptr != t_stacks->prev());

	s_screen_is_dirty = false;

#if defined(_MAC_DESKTOP)
	real8 t_finished = MCRedrawClock();
	s_screen_update_due = t_finished + MCMin(MCMax(2 * (t_finished - t_started), 1.0 / 60), 0.25);
	s_screen_update_left = false;
#endif
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        MCActionsSchedule(kMCActionsUpdateScreen);
}

////////////////////////////////////////////////////////////////////////////////
