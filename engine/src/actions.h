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

#ifndef __MC_ACTIONS__
#define __MC_ACTIONS__

// Work that a statement of a script can make necessary, and that is done once, after the
// statement or when somebody waits for it. All of it is on the thread that scripts run on.

enum
{
    kMCActionsUpdateScreen = 1 << 0,
    kMCActionsDrainDeletedObjects = 1 << 2,
    // (Linux: MCS_answerendsignal, osspec.h)
    kMCActionsAnswerEndSignal = 1 << 3,
};

// Who does the work. The language only knows that there is some; the engine's own is in
// language-host.cpp, and a test can have another.
class MCActionsHost
{
public:
    virtual void DrainDeletedObjects(void) = 0;
    virtual void UpdateScreen(void) = 0;
    virtual void AnswerEndSignal(void) = 0;

    // Whether a screen update that is necessary is made after this statement already. If
    // not it stays scheduled for a later statement or the next wait.
    virtual bool IsScreenUpdateDue(void) = 0;

protected:
    // (nobody deletes one)
    ~MCActionsHost(void) = default;
};

// As long as there is none, nothing is done, and what is necessary stays so
void MCActionsSetHost(MCActionsHost *p_host);

bool MCActionsIsScreenUpdateDue(void);

// What of it is necessary now. Only the functions below use it, which are here because
// they run after every statement
class MCActionsRequired
{
    static uint32_t s_mask;

    friend void MCActionsInitialize(void);
    friend void MCActionsDoRunSome(uint32_t mask);
    friend void MCActionsSchedule(uint32_t mask);
    friend void MCActionsRunAll(void);
    friend void MCActionsRunSome(uint32_t mask);
    friend void MCActionsRunAfterStatement(void);
};

// Called by X_clear_globals: nothing is
void MCActionsInitialize(void);

void MCActionsDoRunSome(uint32_t mask);

inline void MCActionsSchedule(uint32_t mask)
{
    MCActionsRequired::s_mask |= mask;
}

inline void MCActionsRunAll(void)
{
    if (MCActionsRequired::s_mask != 0)
        MCActionsDoRunSome(UINT32_MAX);
}

inline void MCActionsRunSome(uint32_t mask)
{
    if ((MCActionsRequired::s_mask & mask) != 0)
        MCActionsDoRunSome(mask);
}

// After each statement of a script: everything the statement made
// necessary, except a screen update that is not due yet
inline void MCActionsRunAfterStatement(void)
{
    if (MCActionsRequired::s_mask == 0)
        return;
    if ((MCActionsRequired::s_mask & kMCActionsUpdateScreen) != 0 && !MCActionsIsScreenUpdateDue())
        MCActionsRunSome(~uint32_t(kMCActionsUpdateScreen));
    else
        MCActionsDoRunSome(UINT32_MAX);
}

inline void MCRedrawUpdateScreen(void)
{
    MCActionsRunSome(kMCActionsUpdateScreen);
}

inline void MCDeletedObjectsDrain(void)
{
    MCActionsRunSome(kMCActionsDrainDeletedObjects);
}

#endif
