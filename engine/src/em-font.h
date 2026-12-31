/* Copyright (C) 2020 LiveCode Ltd.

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

#ifndef __OXT_EM_FONT_H__
#define __OXT_EM_FONT_H__

bool OXTEmscriptenCustomFontsInitialize();
void OXTEmscriptenCustomFontsFinalize();

bool OXTEmscriptenCustomFontsLoad();

/* OXT-Beyond: "start using font file" and "stop using font file"
 * (em-font.cpp) */
bool OXTEmscriptenCustomFontLoadFile(OXTStringRef p_path, void *&r_handle);
bool OXTEmscriptenCustomFontUnloadFile(void *p_handle);

bool OXTEmscriptenListFontFamilies(OXTListRef& r_names);
bool OXTEmscriptenListFontsForFamily(OXTStringRef p_family, uint32_t p_fsize, OXTListRef& r_styles);

void* OXTEmscriptenFontCreate(OXTStringRef p_name, uint32_t p_size, bool p_bold, bool p_italic);
void OXTEmscriptenFontDestroy(void *p_font);
void OXTEmscriptenFontGetMetrics(void *p_font, float &r_ascent, float &r_descent, float &r_leading, float &r_xheight);
float OXTEmscriptenFontMeasureText(void *p_font, const char *p_text, uint32_t p_text_length, bool p_is_unicode);

#endif // __OXT_EM_FONT_H__
