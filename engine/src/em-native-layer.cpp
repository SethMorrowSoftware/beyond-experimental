/* Copyright (C) 2017 LiveCode Ltd.
 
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


#include "util.h"
#include "oxterror.h"
#include "sellst.h"
#include "stack.h"
#include "card.h"
#include "image.h"
#include "widget.h"
#include "param.h"
#include "osspec.h"
#include "cmds.h"
#include "scriptpt.h"
#include "hndlrlst.h"
#include "redraw.h"
#include "font.h"
#include "chunk.h"
#include "graphicscontext.h"
#include "objptr.h"

#include "globals.h"
#include "context.h"

#include "group.h"

#include "em-native-layer.h"
#include "jsobject.h"

////////////////////////////////////////////////////////////////////////////////

extern "C" void OXTEmscriptenElementSetRect(OXTJSObjectID p_element, int p_left, int p_top, int p_right, int p_bottom);
extern "C" void OXTEmscriptenElementSetClip(OXTJSObjectID p_element, int p_left, int p_top, int p_right, int p_bottom);
extern "C" void OXTEmscriptenElementSetVisible(OXTJSObjectID p_element, bool p_visible);
extern "C" void OXTEmscriptenElementAddToWindow(OXTJSObjectID p_element, OXTJSObjectID p_container);
extern "C" void OXTEmscriptenElementRemoveFromWindow(OXTJSObjectID p_element, OXTJSObjectID p_container);
extern "C" void OXTEmscriptenElementPlaceAbove(OXTJSObjectID p_element, OXTJSObjectID p_above, OXTJSObjectID p_container);

////////////////////////////////////////////////////////////////////////////////

inline void OXTEmscriptenElementSetRect(OXTJSObjectID p_element, const OXTRectangle &p_rect)
{
	OXTEmscriptenElementSetRect(p_element, p_rect.x, p_rect.y, p_rect.x + p_rect.width, p_rect.y + p_rect.height);
}

inline void OXTEmscriptenElementSetClip(OXTJSObjectID p_element, const OXTRectangle &p_rect)
{
	OXTEmscriptenElementSetClip(p_element, p_rect.x, p_rect.y, p_rect.x + p_rect.width, p_rect.y + p_rect.height);
}

////////////////////////////////////////////////////////////////////////////////

OXTNativeLayerEmscripten::OXTNativeLayerEmscripten(OXTObject *p_object, OXTJSObjectRef p_element)
{
	OXTLog("new native layer for %p, %d", p_object, p_element);
	m_object = p_object;
	m_element = OXTValueRetain(p_element);
}

OXTNativeLayerEmscripten::~OXTNativeLayerEmscripten()
{
	if (m_element)
	{
		// OXT-Beyond: take the element out of the page, as the Mac and
		// Windows layers take their views out of the window
		if (isAttached())
			doDetach();
		OXTValueRelease(m_element);
	}
}

void OXTNativeLayerEmscripten::doAttach()
{
    if (!m_element)
        return;
	
	OXTLog("attach element %d", OXTJSObjectGetID(m_element));
	OXTEmscriptenElementAddToWindow(OXTJSObjectGetID(m_element), getStackWindow());

    // Act as if there were a re-layer to put the widget in the right place
    doRelayer();
    doSetViewportGeometry(m_viewport_rect);
    doSetGeometry(m_rect);
	doSetVisible(ShouldShowLayer());
}

void OXTNativeLayerEmscripten::doDetach()
{
    if (!m_element)
        return;
    
    // Remove the element from the stack's content view
    OXTLog("detach element %d");
	OXTEmscriptenElementRemoveFromWindow(OXTJSObjectGetID(m_element), getStackWindow());
}

// Rendering view to context not supported in HTML5.
bool OXTNativeLayerEmscripten::GetCanRenderToContext()
{
	return false;
}

bool OXTNativeLayerEmscripten::doPaint(OXTGContextRef p_context)
{
	return false;
}

void OXTNativeLayerEmscripten::doSetViewportGeometry(const OXTRectangle& p_rect)
{
	if (!m_element)
		return;
		
	OXTLog("set element rect");
	OXTEmscriptenElementSetClip(OXTJSObjectGetID(m_element), p_rect);
}

void OXTNativeLayerEmscripten::doSetGeometry(const OXTRectangle &p_rect)
{
    if (!m_element)
        return;
	
	OXTEmscriptenElementSetRect(OXTJSObjectGetID(m_element), p_rect);
}

void OXTNativeLayerEmscripten::doSetVisible(bool p_visible)
{
    if (!m_element)
        return;
    
    OXTEmscriptenElementSetVisible(OXTJSObjectGetID(m_element), p_visible);
}

void OXTNativeLayerEmscripten::doRelayer()
{
    // Find which native layer this should be inserted above
    OXTObject *t_previous;
    t_previous = findNextLayerBelow(m_object);
    
    // Insert the widget in the correct place (but only if the card is current)
    if (isAttached() && m_object->getstack()->getcard() == m_object->getstack()->getcurcard())
    {
        // If t_previous_element == 0, this will put the element on the bottom layer
        OXTJSObjectID t_previous_element = 0;

        if (t_previous != nil)
        {
			OXTNativeLayerEmscripten *t_previous_layer = nil;
            t_previous_layer = reinterpret_cast<OXTNativeLayerEmscripten*>(t_previous->getNativeLayer());
            t_previous_element = OXTJSObjectGetID(t_previous_layer->m_element);
		}

		OXTEmscriptenElementPlaceAbove(OXTJSObjectGetID(m_element), t_previous_element, getStackWindow());
    }
}

bool OXTNativeLayerEmscripten::GetNativeView(void *&r_view)
{
	if (!m_element)
		return false;
	
	r_view = (void*)m_element;
	
	return true;
}

OXTJSObjectID OXTNativeLayerEmscripten::getStackWindow()
{
    return (OXTJSObjectID)m_object->getstack()->getwindow();
}

////////////////////////////////////////////////////////////////////////////////

OXTNativeLayer* OXTNativeLayer::CreateNativeLayer(OXTObject *p_object, void *p_view)
{
    return new OXTNativeLayerEmscripten(p_object, static_cast<OXTJSObjectRef>(p_view));
}

bool OXTNativeLayer::CreateNativeContainer(OXTObject *p_object, void *&r_view)
{
	return false;
}

void OXTNativeLayer::ReleaseNativeView(void *p_view)
{
}

////////////////////////////////////////////////////////////////////////////////
