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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "player.h"
#include "exec.h"
#include "multimedia-settings.h"

#include "globals.h"

////////////////////////////////////////////////////////////////////////////////

// (multimedia-settings.h)
static bool s_dont_use_qt = true;

bool OXTMultimediaDontUseQT(void)
{
	return s_dont_use_qt;
}

void OXTMultimediaChangeDontUseQT(bool p_value)
{
	s_dont_use_qt = p_value;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTPlayer::visit_self(OXTObjectVisitor* p_visitor)
{
    return p_visitor -> OnPlayer(this);
}

void OXTPlayer::removereferences()
{
    // OK-2009-04-30: [[Bug 7517]] - Ensure the player is actually closed before deletion, otherwise dangling references may still exist.
    while (opened)
        close();
    
    playstop();
    
    OXTObject::removereferences();
}

OXTPlayerHandle OXTPlayer::players;

OXTPlayer *OXTPlayer::getplayers(void)
{
    return players . IsValid() ? players . Get() : nil;
}

void OXTPlayer::initializeplayers(void)
{
    players = nil;
}

void OXTPlayer::addtoplayers(void)
{
    nextplayer = players;
    players = this;
}

void OXTPlayer::removefromplayers()
{
    if (players)
    {
        if (players == this)
            players = nextplayer;
        else
        {
            OXTPlayer *tptr = players;
            while (tptr->nextplayer.IsValid() && tptr->nextplayer != this)
                tptr = tptr->nextplayer;
            
            if (tptr->nextplayer.IsValid() && tptr->nextplayer == this)
                tptr->nextplayer = nextplayer;
        }
     }
     nextplayer = nullptr;
}

void OXTPlayer::SyncPlayers(OXTStack* p_stack, OXTContext *p_context)
{
    for(OXTPlayerHandle t_player = players;
        t_player.IsValid();
        t_player = t_player -> getnextplayer())
    {
        if (p_stack == nullptr ||
            t_player -> getstack() == p_stack)
            t_player -> syncbuffering(p_context);
    }
}

void OXTPlayer::StopPlayers(OXTStack* p_stack)
{
    OXTPlayerHandle t_player = players;
    while(t_player.IsValid())
    {
        if (t_player -> getstack() == p_stack)
        {
#ifdef FEATURE_PLATFORM_PLAYER
            // (The player of a video clip is gone after this)
            OXTPlayerHandle t_next = t_player->getnextplayer();
            t_player->playstop();
            t_player = t_next;
            continue;
#else
            if (t_player->playstop())
            {
                // player was removed from list, start search over
                t_player = players;
                continue;
            }
                
#endif
        }
        t_player = t_player->getnextplayer();
    }
}

void OXTPlayer::ClosePlayers(OXTStack* p_stack)
{
    OXTPlayerHandle t_player = players;
    while(t_player.IsValid())
    {
        OXTPlayer *oldptr = t_player;
        t_player = t_player->getnextplayer();
        if (oldptr->getstack() == p_stack)
            oldptr->close();
    }
}

OXTPlayer* OXTPlayer::FindPlayerByName(OXTNameRef p_name)
{
    OXTPlayerHandle t_player = players;
    while (t_player.IsValid())
    {
        if (t_player -> hasname(p_name))
        {
            return t_player;
        }
        t_player = t_player->getnextplayer();
    }
    
    return nil;
}

OXTPlayer* OXTPlayer::FindPlayerById(uint32_t p_id)
{
    OXTPlayerHandle t_player = players;
    while (t_player.IsValid())
    {
        if (t_player -> getaltid() == p_id)
        {
            return t_player;
        }
        t_player = t_player->getnextplayer();
    }
    return nil;
}

void OXTPlayer::SetPlayersVolume(uinteger_t p_volume)
{
    OXTPlayerHandle t_player = players;
    while (t_player.IsValid())
    {
        t_player -> setvolume(p_volume);
        t_player = t_player->getnextplayer();
    }
}
