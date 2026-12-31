/* Copyright (C) 2015 LiveCode Ltd.
 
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


#ifndef __OXT_NATIVE_LAYER_MAC__
#define __OXT_NATIVE_LAYER_MAC__

#include "native-layer.h"

#import <AppKit/NSView.h>
#import <AppKit/NSImageView.h>

class OXTNativeLayerMac : public OXTNativeLayer
{
public:
    
	virtual bool GetNativeView(void *&r_view);
	
    OXTNativeLayerMac(OXTObject *p_object, NSView *p_view);
    ~OXTNativeLayerMac();
    
private:
    
    NSView* m_view;
    NSBitmapImageRep *m_cached;

    // Returns the NSWindow* for the stack containing this widget
    NSWindow* getStackWindow();
	// Returns the nsview of the parent of this control
	bool getParentView(NSView *&r_view);

	NSRect calculateFrameRect(const OXTRectangle &p_rect);
    
    // Performs the attach/detach operations
	virtual void doAttach();
	virtual void doDetach();
	
	virtual bool doPaint(OXTGContextRef p_context);
	virtual void doSetGeometry(const OXTRectangle &p_rect);
	virtual void doSetViewportGeometry(const OXTRectangle &p_rect);
	virtual void doSetVisible(bool p_visible);
	
	// Performs a relayering operation
	virtual void doRelayer();
};

#endif // ifndef __OXT_NATIVE_LAYER_MAC__
