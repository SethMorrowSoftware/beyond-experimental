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

#include "bitmapeffect.h"
#include "card.h"
#include "graphics_util.h"
#include "group.h"
#include "oxtcontrol.h"
#include "redraw.h"
#include "scrollmessages.h"
#include "stack.h"
#include "tilecache.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

// What of the card must be drawn again when a control changes, moves, or is shown or hidden. A card
// can be drawn in layers that are kept (tilecache.cpp), and then this is what of these is no
// longer right. redraw.cpp draws them.

// This method resets the layer-related attribtues to defaults and marks them
// as needing recomputing.
void OXTControl::layer_resetattrs(void)
{
	m_layer_mode = kOXTLayerModeHintStatic;
	m_layer_is_opaque = false;
	m_layer_is_unadorned = false;
	m_layer_is_sprite = false;
	m_layer_is_direct = false;
	m_layer_attr_changed = true;
	m_layer_id = 0;
}

void OXTGroup::layer_resetattrs(void)
{
	OXTControl::layer_resetattrs();

	if (controls == nil)
		return;

	OXTControl *t_control;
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
OXTLayerModeHint OXTControl::layer_computeattrs(bool p_commit)
{
	// If the attrs have not changed, there is nothing to do.
	if (!m_layer_attr_changed)
		return m_layer_mode;

	// If the layer id is 0, then it means we should clear current settings.
	if (m_layer_id == 0)
	{
		m_layer_mode = kOXTLayerModeHintStatic;
		m_layer_is_opaque = false;
		m_layer_is_unadorned = false;
		m_layer_is_sprite = false;
		m_layer_is_direct = false;
	}

	// Can anything be seen through it, and is there anything around its content? A control of
	// each kind says so itself (layer_computeopaque, layer_computeunadorned), but for what is
	// the same for all of them.
	//
	// If a control has external bitmap effects (drop shadow, outerglow) then it
	// cannot be opaque.
	bool t_is_opaque;
	t_is_opaque = OXTBitmapEffectsIsInteriorOnly(getbitmapeffects()) && layer_computeopaque();

	// If a control has bitmap effects, it is always adorned as this requires further
	// processing of the image.
	bool t_is_unadorned;
	t_is_unadorned = getbitmapeffects() == nil && layer_computeunadorned();

	// A container layer must be unadorned, non-opaque and a group. What is not all of that
	// is a static one. OXT-Beyond: With the rule for the ink of those.
	OXTLayerModeHint t_layer_mode_hint;
	t_layer_mode_hint = m_layer_mode_hint;
	if (t_layer_mode_hint == kOXTLayerModeHintContainer &&
		(gettype() != CT_GROUP || t_is_opaque || !t_is_unadorned))
		t_layer_mode_hint = kOXTLayerModeHintStatic;

	// The actual type of layer we will use depends on opacity, adornedness,
	// type and ink.
	OXTLayerModeHint t_layer_mode;
	if (t_layer_mode_hint == kOXTLayerModeHintStatic)
	{
		// To be a static layer, we must have an ink that is GXcopy or
		// GXblendSrcOver.
		if (ink == GXcopy || ink == GXblendSrcOver)
			t_layer_mode = kOXTLayerModeHintStatic;
		else
			t_layer_mode = kOXTLayerModeHintDynamic;
	}
	else if (t_layer_mode_hint == kOXTLayerModeHintDynamic)
	{
		// There is no restriction on what control props can be to be
		// a dynamic layer.
		t_layer_mode = kOXTLayerModeHintDynamic;
	}
	else if (t_layer_mode_hint == kOXTLayerModeHintScrolling)
	{
		// A scrolling layer must be unadorned and a group.
		if (gettype() == CT_GROUP && t_is_unadorned)
			t_layer_mode = kOXTLayerModeHintScrolling;
		else
			t_layer_mode = kOXTLayerModeHintDynamic;
	}
	else if (t_layer_mode_hint == kOXTLayerModeHintContainer)
	{
		// OXT-Beyond: The controls in it are layers of their own, so there is nothing that
		// could have the opacity and the ink of the group.
		if (getopacity() != 255 || (ink != GXcopy && ink != GXblendSrcOver))
			t_layer_mode = kOXTLayerModeHintDynamic;
		else
			t_layer_mode = kOXTLayerModeHintContainer;
	}
    else
    {
        OXTUnreachableReturn(m_layer_mode);
    }

	// Now compute the sprite attribute.
	bool t_is_sprite;
	if (t_layer_mode == kOXTLayerModeHintDynamic || t_layer_mode == kOXTLayerModeHintScrolling)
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

OXTRectangle OXTControl::layer_getcontentrect(void)
{
	// As getcontentrect is only called if 'isscrolling' is true, this unchecked
	// cast is safe.
	OXTRectangle t_content_rect = static_cast<OXTGroup *>(this) -> getminrect();
	// IM-2014-04-16: [[ Bug 12044 ]] Include rect when computing the coverage of opaque groups
	if (flags & F_OPAQUE)
		t_content_rect = OXTU_union_rect(t_content_rect, rect);
	return t_content_rect;
}

OXTRectangle OXTControl::layer_getoriginrect(void)
{
	// The controls in a scrolling group move with its minrect. The content rect does not
	// always: that of an opaque group is that of the group as well.
	if (layer_isscrolling())
		return static_cast<OXTGroup *>(this) -> getminrect();

	return geteffectiverect();
}

bool OXTControl::layer_iskept(void)
{
	// There can be sprites in it.
	if (layer_iscontainer())
		return true;

	// It can be a sprite, or be seen in one.
	OXTControl *t_control;
	t_control = this;
	while(!t_control -> layer_issprite())
	{
		if (!t_control -> getflag(F_VISIBLE) || t_control -> parent -> gettype() != CT_GROUP)
			return false;

		t_control = t_control -> parent.GetAs<OXTControl>();
	}

	return true;
}

void OXTControl::layer_forget(void)
{
	OXTTileCacheRef t_tilecache;
	t_tilecache = getstack() -> view_gettilecache();
	if (t_tilecache == nil)
		return;

	if (layer_iscontainer())
	{
		OXTControl *t_first_control, *t_control;
		t_first_control = static_cast<OXTGroup *>(this) -> getfirstcontrol();
		t_control = t_first_control;
		while(t_control != nil)
		{
			t_control -> layer_forget();
			t_control = t_control -> next() != t_first_control ? t_control -> next() : nil;
		}
	}
	else if (layer_issprite())
		OXTTileCacheForgetSprite(t_tilecache, m_layer_id);
	else
		OXTTileCacheForgetScenery(t_tilecache, m_layer_id);
}

// OXT-Beyond: (used by layer_redrawall, and where the rect is redrawn for another reason)
void OXTControl::layer_dirtyall(bool p_update_card)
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

void OXTControl::layer_redrawall(void)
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

void OXTObject::Redraw(void)
{
	if (!opened)
		return;
	
	// MW-2011-08-18: [[ Layers ]] Invalidate the whole object.
	if (gettype() >= CT_GROUP)
		static_cast<OXTControl *>(this) -> layer_redrawall();
}

void OXTControl::layer_redrawrect(const OXTRectangle& p_dirty_rect)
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
		OXTRectangle t_dirty_rect;
		t_dirty_rect = p_dirty_rect;
		if (m_bitmap_effects != nil)
			OXTBitmapEffectsComputeBounds(m_bitmap_effects, t_dirty_rect, t_dirty_rect);

		layer_dirtyeffectiverect(t_dirty_rect, t_is_visible);
	}
	else
		layer_dirtycontentrect(p_dirty_rect, t_is_visible);
}

void OXTControl::layer_transientchangedandredrawall(int32_t p_old_transient)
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

	OXTRectangle t_old_effectiverect;
	t_old_effectiverect = OXTU_reduce_rect(rect, -p_old_transient);
	if (m_bitmap_effects != nil)
		OXTBitmapEffectsComputeBounds(m_bitmap_effects, t_old_effectiverect, t_old_effectiverect);

	if (layer_iscontainer())
		layer_forget();

	layer_changeeffectiverect(t_old_effectiverect, true, t_is_visible);
}

void OXTControl::layer_setrect(const OXTRectangle& p_new_rect, bool p_redraw_all)
{
	OXTScrollMessagesWait t_wait;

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
	
	OXTRectangle t_old_effectiverect;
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

void OXTControl::layer_rectchanged(const OXTRectangle& p_old_rect, bool p_redraw_all)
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
	OXTRectangle t_new_rect;
	t_new_rect = rect;

	// Temporarily set it back to the old one so we can compute the old effective
	// rect.
	OXTRectangle t_old_effectiverect;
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

void OXTControl::layer_effectiverectchangedandredrawall(const OXTRectangle& p_old_effective_rect)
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

void OXTControl::layer_effectschanged(const OXTRectangle& p_old_effective_rect)
{
	layer_effectiverectchangedandredrawall(p_old_effective_rect);
}

// MW-2011-10-17: [[ Bug 9813 ]] We need the effective rect before visibility is
//   changed, else focus border might be not included in our calculation.
void OXTControl::layer_visibilitychanged(const OXTRectangle& p_old_effective_rect)
{
	if (!opened)
		return;

	// OXT-Beyond: In a hidden group, it can still be seen in what is cached of that.
	bool t_is_visible;
	t_is_visible = parent -> isvisible() || showinvisible();
	if (!t_is_visible && (parent -> gettype() != CT_GROUP || !parent.GetAs<OXTControl>() -> layer_iskept()))
		return;

	// If the control is currently visible, then its old rect must have been
	// empty; otherwise the old rect is its effectiverect.
	layer_changeeffectiverect(getflag(F_VISIBLE) ? OXTU_make_rect(0, 0, 0, 0) : p_old_effective_rect, false, t_is_visible);
}

void OXTControl::layer_contentoriginchanged(int32_t p_dx, int32_t p_dy)
{
	if (!opened)
		return;

	if (!layer_isscrolling())
		return;

	// If the layer id is 0 then return.
	if (m_layer_id == 0)
		return;

	// Fetch the tilecache we are using.
	OXTTileCacheRef t_tilecache;
	t_tilecache = getstack() -> view_gettilecache();

	// Scroll the sprite - note that this method is only called if
	// layer_isscrolling() is true, which is only possible if we have a tilecache.
	// IM-2013-08-21: [[ ResIndependence ]] Use device coords for tilecache operation
	// IM-2013-09-30: [[ FullscreenMode ]] Use stack transform to get device coords
	// OXT-Beyond: The way from the old origin to the new one, both as they are used to
	// render: the transform can move the stack and scale it.
	OXTGAffineTransform t_transform;
	t_transform = getstack() -> getdevicetransform();

	OXTRectangle32 t_old_origin, t_new_origin;
	t_new_origin = OXTRectangle32GetTransformedBounds(layer_getoriginrect(), t_transform);
	t_old_origin = OXTRectangle32GetTransformedBounds(OXTU_offset_rect(layer_getoriginrect(), p_dx, p_dy), t_transform);
	OXTTileCacheScrollSprite(t_tilecache, m_layer_id, t_old_origin . x - t_new_origin . x, t_old_origin . y - t_new_origin . y);
}

void OXTControl::layer_scrolled(void)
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

void OXTControl::layer_dirtycontentrect(const OXTRectangle& p_updated_rect, bool p_update_card)
{
	if (OXTU_empty_rect(p_updated_rect))
		return;

	OXTTileCacheRef t_tilecache;
	t_tilecache = getstack() -> view_gettilecache();

	// Note that this method is only called if layer_isscrolling() is true, which is only
	// possible if we have a tilecache.
	if (m_layer_id != 0)
	{
		// IM-2013-08-21: [[ ResIndependence ]] Use device coords for tilecache operation
		// IM-2013-09-30: [[ FullscreenMode ]] Use stack transform to get device coords
		OXTGAffineTransform t_transform;
		t_transform = getstack()->getdevicetransform();
		
		OXTRectangle32 t_device_updated_rect, t_device_origin_rect;
		t_device_updated_rect = OXTRectangle32GetTransformedBounds(p_updated_rect, t_transform);
		t_device_origin_rect = OXTRectangle32GetTransformedBounds(layer_getoriginrect(), t_transform);
		OXTTileCacheUpdateSprite(t_tilecache, m_layer_id, OXTRectangle32Offset(t_device_updated_rect, -t_device_origin_rect . x, -t_device_origin_rect . y));
	}
		
	// Add the rect to the update region - but only if instructed (update_card will be
	// false if the object was invisible).
	if (p_update_card)
		getcard()->layer_dirtyrect(OXTU_intersect_rect(p_updated_rect, geteffectiverect()));
}

void OXTControl::layer_dirtyeffectiverect(const OXTRectangle& p_effective_rect, bool p_update_card)
{
	// The dirty rect will be the input effective rect expanded by any effects
	// applied by the parent groups (if any).
	OXTRectangle t_dirty_rect;
	t_dirty_rect = p_effective_rect;
    
    // Fetch the tilecache we are using (if any).
    OXTTileCacheRef t_tilecache;
    t_tilecache = getstack() -> view_gettilecache();

	// Expand the effective rect by that of all parent groups or controls up
    // until we hit a layer (if tilecache is present).
	OXTControl *t_control;
	t_control = this;
	while(t_control -> parent -> gettype() != CT_CARD &&
          (t_tilecache == nullptr || t_control->m_layer_id == 0))
	{
        // If we have reached a stack before finding a card, this control is
        // not on an open card (it might be an image being used as a button icon
        // for example). In this case, there is nothing that needs to be done
        if (t_control->parent->gettype() == CT_STACK)
            return;

        OXTControl *t_parent_control;
		t_parent_control = t_control->parent.GetAs<OXTControl>();
		
		// If the parent control is scrolling, we are done - defer to content
		// dirtying.
		if (t_parent_control -> layer_isscrolling())
		{
			t_parent_control -> layer_dirtycontentrect(t_dirty_rect, p_update_card);
			return;
		}
		
		// Otherwise intersect the dirty rect with the parent's rect.
		t_dirty_rect = OXTU_intersect_rect(t_dirty_rect, t_control -> parent -> getrect());

		// Expand due to bitmap effects (if any).
		if (t_parent_control -> m_bitmap_effects != nil)
			OXTBitmapEffectsComputeBounds(t_parent_control -> m_bitmap_effects, t_dirty_rect, t_dirty_rect);

		t_control = t_parent_control;
	}

	// IM-2013-08-21: [[ ResIndependence ]] Use device coords for tilecache operation
	// IM-2013-09-30: [[ FullscreenMode ]] Use stack transform to get device coords
	OXTGAffineTransform t_transform;
	t_transform = getstack()->getdevicetransform();
	
	OXTRectangle32 t_device_rect;
	t_device_rect = OXTRectangle32GetTransformedBounds(t_dirty_rect, t_transform);
	
    // Notify any tilecache of the changes
    // If the layer id is zero, there is nothing to do.
	if (t_tilecache != nil && t_control -> m_layer_id != 0)
	{
		// How we handle the layer depends on whether it is a sprite or not.
		if (!t_control -> layer_issprite())
		{
			// Non-dynamic layers are scenery in the tilecache, their rect is in
			// canvas co-ords.
			OXTTileCacheUpdateScenery(t_tilecache, t_control -> m_layer_id, t_device_rect);
		}
		else
		{
			// Dynamic layers are sprites in the tilecache, their rect is in
			// sprite co-ords. OXT-Beyond: These do not start at the top-left of
			// the rect: a glow, a shadow or a focus border lies outside of it.
			OXTRectangle t_origin_rect, t_offset_rect;
			t_origin_rect = t_control -> layer_getoriginrect();
			t_offset_rect = OXTU_offset_rect(t_dirty_rect, -t_origin_rect . x, -t_origin_rect . y);
			
			// MW-2013-10-29: [[ Bug 11329 ]] Tilecache expects sprite rects to be
			//   relative to top-left of sprite.
			t_transform . tx = 0.0f;
			t_transform . ty = 0.0f;
			
			// IM-2013-08-21: [[ ResIndependence ]] Use device coords for tilecache operation
			// IM-2013-09-30: [[ FullscreenMode ]] Use stack transform to get device coords
			t_device_rect = OXTRectangle32GetTransformedBounds(t_offset_rect, t_transform);
			OXTTileCacheUpdateSprite(t_tilecache, t_control -> m_layer_id, t_device_rect);
		}
	}

	// Add the rect to the update region - but only if instructed (update_card will be
	// false if the object was invisible) - parent must be a card here due to the
    // above loop.
	if (p_update_card)
		t_control->getcard()->layer_dirtyrect(t_dirty_rect);
}

void OXTControl::layer_changeeffectiverect(const OXTRectangle& p_old_effective_rect, bool p_force_update, bool p_update_card)
{
	// Compute the 'new' effectiverect based on visibility.
	OXTRectangle t_new_effective_rect;
	if (getflag(F_VISIBLE) || showinvisible())
		t_new_effective_rect = geteffectiverect();
	else
		OXTU_set_rect(t_new_effective_rect, 0, 0, 0, 0);

	// If the effective rect has not changed this is at most an update.
	if (OXTU_equal_rect(p_old_effective_rect, t_new_effective_rect))
	{
		// If we are forcing an update, use the dirty method.
		if (p_force_update)
			layer_dirtyall(p_update_card);

		// We are done.
		return;
	}

	// Fetch the tilecache, making it nil if the parent is a non-container group
    // (in the latter case, this is just a dirty op).
	OXTTileCacheRef t_tilecache;
	if (parent->gettype() == CT_CARD ||
        (parent->gettype() == CT_GROUP && parent.GetAs<OXTGroup>()->layer_iscontainer()))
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
        OXTCard *t_card = getcard();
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
