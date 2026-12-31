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

#include "lnxprefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "printer.h"
#include "lnxpsprinter.h"

////////////////////////////////////////////////////////////////////////////////

// The words of a command that prints

// Adds a word to a command for the shell, whatever is in the word
bool OXTLinuxPrintAppendWord(OXTStringRef x_command, OXTStringRef p_word)
{
    OXTAutoStringRef t_word;
    return OXTStringMutableCopy(p_word, &t_word) &&
           OXTStringFindAndReplace(*t_word, OXTSTR("'"), OXTSTR("'\\''"), kOXTStringOptionCompareExact) &&
           OXTStringAppendFormat(x_command, " '%@'", *t_word);
}

bool OXTLinuxPrintAppendOption(OXTStringRef x_options, const char *p_name, const char *p_value)
{
    OXTAutoStringRef t_value, t_option;
    if (!OXTStringCreateWithBytes((const byte_t *)p_value, strlen(p_value), kOXTStringEncodingUTF8, false, &t_value) ||
        !OXTStringCreateMutable(0, &t_option) ||
        !OXTStringAppendFormat(*t_option, "%s=", p_name))
        return false;

    // lp takes a space for the start of another option, and reads quotes
    for (uindex_t i = 0; i < OXTStringGetLength(*t_value); i++)
    {
        unichar_t t_char = OXTStringGetCharAtIndex(*t_value, i);
        if ((t_char == ' ' || t_char == '\'' || t_char == '"' || t_char == '\\' || t_char == '{') &&
            !OXTStringAppendChar(*t_option, '\\'))
            return false;
        if (!OXTStringAppendChar(*t_option, t_char))
            return false;
    }

    return OXTStringAppendFormat(x_options, " -o") &&
           OXTLinuxPrintAppendWord(x_options, *t_option);
}

////////////////////////////////////////////////////////////////////////////////
