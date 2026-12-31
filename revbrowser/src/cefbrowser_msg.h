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

#define OXT_CEFMSG_EXECUTE_SCRIPT "cefbrowser_request_execute_script"
#define OXT_CEFMSG_CALL_SCRIPT "cefbrowser_request_call_script"
#define OXT_CEFMSG_GET_SELECTED_TEXT "cefbrowser_request_get_seleted_text"
#define OXT_CEFMSG_GET_TITLE "cefbrowser_request_get_title"
#define OXT_CEFMSG_ENABLE_JS_HANDLER "cebrowser_request_enable_js_handler"

#define OXT_CEFMSG_JS_HANDLER "cefbrowser_js_handler"

// OXT-Beyond: a page was clicked, so its browser takes the keyboard (Linux
// only: libbrowser_cef_take_focus_lnx.h)
#define OXT_CEFMSG_TAKE_FOCUS "cefbrowser_take_focus"

#define OXT_CEFMSG_RESULT "cefbrowser_result"
