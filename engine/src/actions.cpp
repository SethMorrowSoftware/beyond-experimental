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

uint32_t OXTActionsRequired::s_mask = 0;

static OXTActionsHost *s_actions_host = nil;

void OXTActionsInitialize(void)
{
    OXTActionsRequired::s_mask = 0;
}

void OXTActionsSetHost(OXTActionsHost *p_host)
{
    s_actions_host = p_host;
}

bool OXTActionsIsScreenUpdateDue(void)
{
    return s_actions_host != nil && s_actions_host -> IsScreenUpdateDue();
}

void OXTActionsDoRunSome(uint32_t p_mask)
{
    if (s_actions_host == nil)
        return;

    uint32_t t_actions;
    t_actions = OXTActionsRequired::s_mask & p_mask;
    
    if ((t_actions & kOXTActionsDrainDeletedObjects) != 0)
    {
        OXTActionsRequired::s_mask &= ~kOXTActionsDrainDeletedObjects;
        s_actions_host -> DrainDeletedObjects();
    }
    
    if ((t_actions & kOXTActionsUpdateScreen) != 0)
    {
        OXTActionsRequired::s_mask &= ~kOXTActionsUpdateScreen;
        s_actions_host -> UpdateScreen();
    }

    // (last: it can end the engine)
    if ((t_actions & kOXTActionsAnswerEndSignal) != 0)
    {
        OXTActionsRequired::s_mask &= ~kOXTActionsAnswerEndSignal;
        s_actions_host -> AnswerEndSignal();
    }
}

////////////////////////////////////////////////////////////////////////////////
