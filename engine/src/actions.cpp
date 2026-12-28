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

#include "prefix.h"

#include "globdefs.h"

#include "actions.h"

////////////////////////////////////////////////////////////////////////////////

uint32_t MCActionsRequired::s_mask = 0;

static MCActionsHost *s_actions_host = nil;

void MCActionsInitialize(void)
{
    MCActionsRequired::s_mask = 0;
}

void MCActionsSetHost(MCActionsHost *p_host)
{
    s_actions_host = p_host;
}

bool MCActionsIsScreenUpdateDue(void)
{
    return s_actions_host != nil && s_actions_host -> IsScreenUpdateDue();
}

void MCActionsDoRunSome(uint32_t p_mask)
{
    if (s_actions_host == nil)
        return;

    uint32_t t_actions;
    t_actions = MCActionsRequired::s_mask & p_mask;
    
    if ((t_actions & kMCActionsDrainDeletedObjects) != 0)
    {
        MCActionsRequired::s_mask &= ~kMCActionsDrainDeletedObjects;
        s_actions_host -> DrainDeletedObjects();
    }
    
    if ((t_actions & kMCActionsUpdateScreen) != 0)
    {
        MCActionsRequired::s_mask &= ~kMCActionsUpdateScreen;
        s_actions_host -> UpdateScreen();
    }

    // (last: it can end the engine)
    if ((t_actions & kMCActionsAnswerEndSignal) != 0)
    {
        MCActionsRequired::s_mask &= ~kMCActionsAnswerEndSignal;
        s_actions_host -> AnswerEndSignal();
    }
}

////////////////////////////////////////////////////////////////////////////////
