/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

// The part of tools/ci/input_check.py that runs inside an engine on a Mac: it puts a
// character into the text as macOS does for its palette of characters (Edit > Emoji &
// Symbols), without a key. mac_peer.mm says which one, for "insert NUMBER".
//
// input_check.py builds it as a library, which macOS loads into the engine
// (DYLD_INSERT_LIBRARIES).

#import <Cocoa/Cocoa.h>

__attribute__((constructor)) static void WaitForCharacters()
{
	[[NSDistributedNotificationCenter defaultCenter]
		addObserverForName:@"OXTInputCheckInsert" object:nil queue:nil usingBlock:^(NSNotification *p_notification) {
			[NSTextInputContext.currentInputContext.client insertText:p_notification.object
													 replacementRange:NSMakeRange(NSNotFound, 0)];
		}];
}
