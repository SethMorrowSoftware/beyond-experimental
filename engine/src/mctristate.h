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

#ifndef OXT_TRISTATE_H
#define OXT_TRISTATE_H

/* In a few places in the engine, a type is needed that can be true,
 * false, or somewhere between the two.  This is provided by the
 * OXTTristate type.  The values in the OXTTristateValue enumeration
 * shouldn't be used except to implement a switch over an OXTTristate.
 *
 * Always use an OXTTristate as a value (just like bool or int).
 */

enum OXTTristateValue {
    kOXTTristateFalse = 0,
    kOXTTristateTrue = 1,
    kOXTTristateMixed = 2,
};

class OXTTristate {
 public:
    OXTTristate() : value(kOXTTristateFalse) {}

    OXTTristate(const OXTTristate& t) : value (t.value) {}

    OXTTristate(OXTTristateValue v) : value(v) {}

    OXTTristate(bool b) : value(b ? kOXTTristateTrue : kOXTTristateFalse) {}

    bool isFalse() const { return value == kOXTTristateFalse; }

    bool isMixed() const { return value == kOXTTristateMixed; }

    bool isTrue() const { return value == kOXTTristateTrue; }

    bool operator==(const OXTTristate& t) const
    {
        return value == t.value;
    }

    bool operator!=(const OXTTristate& t) const
    {
        return !operator==(t);
    }

    OXTTristate& operator=(const OXTTristate& t)
    {
        value = t.value;
        return *this;
    }

    OXTTristateValue value;
};

#endif /* !OXT_TRISTATE_H */
