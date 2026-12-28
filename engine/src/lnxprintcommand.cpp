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
bool MCLinuxPrintAppendWord(MCStringRef x_command, MCStringRef p_word)
{
    MCAutoStringRef t_word;
    return MCStringMutableCopy(p_word, &t_word) &&
           MCStringFindAndReplace(*t_word, MCSTR("'"), MCSTR("'\\''"), kMCStringOptionCompareExact) &&
           MCStringAppendFormat(x_command, " '%@'", *t_word);
}

bool MCLinuxPrintAppendOption(MCStringRef x_options, const char *p_name, const char *p_value)
{
    MCAutoStringRef t_value, t_option;
    if (!MCStringCreateWithBytes((const byte_t *)p_value, strlen(p_value), kMCStringEncodingUTF8, false, &t_value) ||
        !MCStringCreateMutable(0, &t_option) ||
        !MCStringAppendFormat(*t_option, "%s=", p_name))
        return false;

    // lp takes a space for the start of another option, and reads quotes
    for (uindex_t i = 0; i < MCStringGetLength(*t_value); i++)
    {
        unichar_t t_char = MCStringGetCharAtIndex(*t_value, i);
        if ((t_char == ' ' || t_char == '\'' || t_char == '"' || t_char == '\\' || t_char == '{') &&
            !MCStringAppendChar(*t_option, '\\'))
            return false;
        if (!MCStringAppendChar(*t_option, t_char))
            return false;
    }

    return MCStringAppendFormat(x_options, " -o") &&
           MCLinuxPrintAppendWord(x_options, *t_option);
}

////////////////////////////////////////////////////////////////////////////////
