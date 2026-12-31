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

#ifndef MENUITEM_H
#define MENUITEM_H


struct OXTMenuItem
{
	int4 depth;
	OXTStringRef label;
	bool is_disabled: 1;
	bool is_radio: 1;
	bool is_hilited: 1;
    // SN-2014-07-29: [[ Bug 12998 ]] has_tag member put back
    bool has_tag: 1;
	// OXT-Beyond: whether the line gave the item a mark of either kind,
	// ticked or not (!c, !n, !r, !u): a submenu with such an item is drawn
	// with room for its ticks (ButtonMenuCallback, button.cpp)
	bool has_mark: 1;
	uint4 accelerator;
	OXTStringRef accelerator_name;
	uint1 modifiers;
	uint4 mnemonic;
	OXTStringRef tag;
	uint1 menumode;
	
	OXTMenuItem()
	{
		depth = 0;
		label = OXTValueRetain(kOXTEmptyString);
		is_disabled = 0;
		is_radio = 0;
		is_hilited = 0;
		accelerator = 0;
		accelerator_name = OXTValueRetain(kOXTEmptyString);
		modifiers = 0;
		mnemonic = 0;
		tag = OXTValueRetain(kOXTEmptyString);
        // SN-2014-07-29: [[ Bug 12998 ]] has_tag member put back
        has_tag = false;
		has_mark = false;
		menumode = 0;
	}
	
	~OXTMenuItem()
	{
		OXTValueRelease(label);
		OXTValueRelease(accelerator_name);
		OXTValueRelease(tag);
	}
	
	void assignFrom(OXTMenuItem *p_from);
};

class IParseMenuCallback
{
public:
	virtual bool Start() {return false;}
	virtual bool ProcessItem(OXTMenuItem *p_menuitem) = 0;
	virtual bool End(bool p_has_tags) {return false;}
};

extern void OXTParseMenuString(OXTStringRef p_string, IParseMenuCallback *p_callback, uint1 p_menumode);
extern uint4 OXTLookupAcceleratorKeysym(OXTStringRef p_name);
extern const char *OXTLookupAcceleratorName(uint4 p_keysym);

#endif
