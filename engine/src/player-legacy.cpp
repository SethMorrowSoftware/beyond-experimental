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


// SN-2014-07-03: [[ PlatformPlayer ]]
// We do not want to compile this in case the PlatformPlayer
// is the one targeted
#ifndef FEATURE_PLATFORM_PLAYER

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "oxtio.h"


#include "util.h"
#include "font.h"
#include "sellst.h"
#include "stack.h"
#include "control-host.h"
#include "stacklst.h"
#include "card.h"
#include "field.h"
#include "aclip.h"
#include "oxterror.h"
#include "param.h"
#include "globals.h"
#include "oxttheme.h"
#include "interface-settings.h"
#include "context.h"
#include "osspec.h"
#include "redraw.h"

#include "player-legacy.h"

#include "graphics_util.h"
#include "exec-interface.h"

//// X11

#undef X11
#ifdef TARGET_PLATFORM_LINUX
#define X11
#endif

//////////

extern bool OXTFiltersBase64Encode(OXTDataRef p_src, OXTStringRef& r_dst);
extern void copy_custom_list_as_string_and_release(OXTExecContext& ctxt, OXTExecCustomTypeInfo *p_type, void *p_elements, uindex_t p_count, char_t p_delimiter, OXTStringRef& r_string);

//-----------------------------------------------------------------------------
// Control Implementation
//

#define XANIM_WAIT 10.0
#define XANIM_COMMAND 1024

OXTPlayer::OXTPlayer()
{	
	flags |= F_TRAVERSAL_ON;
	nextplayer = nil;
#ifdef __EMSCRIPTEN__
	m_web = nil;
#endif
	rect.width = rect.height = 128;
	filename = OXTValueRetain(kOXTEmptyString);
	istmpfile = False;
	scale = 1.0;
	rate = 1.0;
	lasttime = 0;
	starttime = endtime = MAXUINT4;
	disposable = istmpfile = False;
	userCallbackStr = OXTValueRetain(kOXTEmptyString);
	formattedwidth = formattedheight = 0;
	loudness = 100;
	dontuseqt = False;
	usingqt = False;
	
	m_left_balance = 100.0;
	m_right_balance = 100.0;
	m_audio_pan = 0.0;
	
#ifdef FEATURE_MPLAYER
	command = NULL;
	m_player = NULL ;
	m_controller_time = 0;
	m_controller_duration = 0;
	m_controller_seeking = false;
#endif
    
}

OXTPlayer::OXTPlayer(const OXTPlayer &sref) : OXTControl(sref)
{
	nextplayer = nil;
#ifdef __EMSCRIPTEN__
	m_web = nil;
#endif
	filename = OXTValueRetain(sref.filename);
	istmpfile = False;
	scale = 1.0;
	rate = sref.rate;
	lasttime = sref.lasttime;
	starttime = sref.starttime;
	endtime = sref.endtime;
	disposable = istmpfile = False;
	userCallbackStr = OXTValueRetain(sref.userCallbackStr);
	formattedwidth = formattedheight = 0;
	loudness = sref.loudness;
	dontuseqt = False;
	usingqt = False;
	
	m_left_balance = sref.m_left_balance;
	m_right_balance = sref.m_right_balance;
	m_audio_pan = sref.m_audio_pan;
	
#ifdef FEATURE_MPLAYER
	command = NULL;
	m_player = NULL ;
	m_controller_time = 0;
	m_controller_duration = 0;
	m_controller_seeking = false;
#endif
    
}

OXTPlayer::~OXTPlayer()
{
    removefromplayers();
    
#ifdef FEATURE_MPLAYER
	x11_close();
#endif
#ifdef __EMSCRIPTEN__
	web_release();
#endif
    
	OXTValueRelease(filename);
	OXTValueRelease(userCallbackStr);
}

Chunk_term OXTPlayer::gettype() const
{
	return CT_PLAYER;
}

const char *OXTPlayer::gettypestring()
{
	return OXTplayerstring;
}

void OXTPlayer::open()
{
	OXTControl::open();
#ifdef __EMSCRIPTEN__
	// As the Mac and Windows players do, the page loads the movie when the
	// player opens, so it shows its first frame (play videoClip prepares
	// its player once it has placed it)
	if (!disposable)
		prepare(kOXTEmptyString);
#else
	if (flags & F_ALWAYS_BUFFER && !isbuffering())
		prepare(kOXTEmptyString);
#endif
}

void OXTPlayer::close()
{
	OXTControl::close();
	if (opened == 0)
	{
		state |= CS_CLOSING;
		playstop();
		state &= ~CS_CLOSING;
	}
}

Boolean OXTPlayer::kdown(OXTStringRef p_string, KeySym key)
{
	if (!(state & CS_NO_MESSAGES))
		if (OXTObject::kdown(p_string, key))
			return True;
    
	return False;
}

Boolean OXTPlayer::kup(OXTStringRef p_string, KeySym key)
{
	return False;
}

Boolean OXTPlayer::mfocus(int2 x, int2 y)
{
	if (!(flags & F_VISIBLE || showinvisible())
        || (flags & F_DISABLED && getstack()->gettool(this) == T_BROWSE))
		return False;
    
#ifdef X11
	// While the mouse is down in the controller's well, the movie follows it
	// (when the mouse went up elsewhere, as under a dialog the script opened
	// on mouseDown, the seek has ended)
	if (m_controller_seeking && !(state & CS_MFOCUSED))
		m_controller_seeking = false;
	if (m_controller_seeking)
	{
		OXTControl::mfocus(x, y);
		x11_controllerseek(x);
		return True;
	}
#endif

	return OXTControl::mfocus(x, y);
}

void OXTPlayer::munfocus()
{
	getstack()->resetcursor(True);
	OXTControl::munfocus();
}

Boolean OXTPlayer::mdown(uint2 which)
{
	if (state & CS_MFOCUSED || flags & F_DISABLED)
		return False;
	if (state & CS_MENU_ATTACHED)
		return OXTObject::mdown(which);
	state |= CS_MFOCUSED;
	if (flags & F_TRAVERSAL_ON && !(state & CS_KFOCUSED))
		OXTControlGetHost()->SetKeyFocus(getstack(), this);
	switch (which)
	{
        case Button1:
            switch (getstack()->gettool(this))
		{
            case T_BROWSE:
#ifdef X11
                // The controller acts on a click before the script hears of
                // it, as the Mac and Windows players' one does
                if (x11_controllerdown())
                {
                    message_with_valueref_args(OXTM_mouse_down, OXTSTR("1"));
                    return True;
                }
#endif
                if (message_with_valueref_args(OXTM_mouse_down, OXTSTR("1")) == ES_NORMAL)
                    return True;
                break;
            case T_POINTER:
            case T_PLAYER:  //when the movie object is in editing mode
                start(True); //starting draggin or resizing
                playpause(True);  //pause the movie
                break;
            case T_HELP:
                break;
            default:
                return False;
		}
            break;
		case Button2:
            if (message_with_valueref_args(OXTM_mouse_down, OXTSTR("2")) == ES_NORMAL)
                return True;
            break;
		case Button3:
            message_with_valueref_args(OXTM_mouse_down, OXTSTR("3"));
            break;
	}
	return True;
}

Boolean OXTPlayer::mup(uint2 which, bool p_release) //mouse up
{
	if (!(state & CS_MFOCUSED))
		return False;
	if (state & CS_MENU_ATTACHED)
		return OXTObject::mup(which, p_release);
	state &= ~CS_MFOCUSED;
	if (state & CS_GRAB)
	{
		ungrab(which);
		return True;
	}
	switch (which)
	{
        case Button1:
            switch (getstack()->gettool(this))
		{
            case T_BROWSE:
#ifdef X11
                x11_controllerup();
#endif
                if (!p_release && OXTU_point_in_rect(rect, mx, my))
                    message_with_valueref_args(OXTM_mouse_up, OXTSTR("1"));
                else
                    message_with_valueref_args(OXTM_mouse_release, OXTSTR("1"));
                
                break;
            case T_PLAYER:
            case T_POINTER:
                end(true, p_release);       //stop dragging or moving the movie object, will change controller size
                break;
            case T_HELP:
                help();
                break;
            default:
                return False;
		}
            break;
        case Button2:
        case Button3:
            if (!p_release && OXTU_point_in_rect(rect, mx, my))
                message_with_args(OXTM_mouse_up, which);
            else
                message_with_args(OXTM_mouse_release, which);
            break;
	}
	return True;
}

Boolean OXTPlayer::doubledown(uint2 which)
{
#ifdef X11
	// A second click on the controller is a click of its own
	if (which == Button1 && getstack() -> gettool(this) == T_BROWSE && x11_controllerdown())
		return True;
#endif
	return OXTControl::doubledown(which);
}

Boolean OXTPlayer::doubleup(uint2 which)
{
#ifdef X11
	if (which == Button1 && getstack() -> gettool(this) == T_BROWSE &&
		(m_controller_seeking || (x11_hascontroller() && OXTU_point_in_rect(x11_getcontrollerrect(), mx, my))))
	{
		x11_controllerup();
		return True;
	}
#endif
	return OXTControl::doubleup(which);
}

void OXTPlayer::applyrect(const OXTRectangle &nrect)
{
#if defined(X11)
	x11_setrect(nrect);
#elif defined(__EMSCRIPTEN__)
	// The page's video element follows the rect (as the native layer of
	// the player, OXTObject::setrect moves it)
	rect = nrect;
#endif
}

void OXTPlayer::timer(OXTNameRef mptr, OXTParameter *params)
{
#ifdef X11
    if (OXTNameIsEqualToCaseless(mptr, OXTM_internal))
    {
        x11_controllertick();
        return;
    }
#endif
#ifdef __EMSCRIPTEN__
    // The page plays the movie as the Mac and Windows players do, and so
    // sends playStarted and currentTimeChanged as they do
    if (OXTNameIsEqualToCaseless(mptr, OXTM_play_started))
        state &= ~CS_PAUSED;
    else if (OXTNameIsEqualToCaseless(mptr, OXTM_current_time_changed))
    {
        // The time when the message is sent, and another may follow
        if (params != nil)
        {
            state &= ~CS_CTC_PENDING;
            params -> setn_argument(getmoviecurtime());
        }
    }
    else
#endif
    if (OXTNameIsEqualToCaseless(mptr, OXTM_play_stopped))
    {
        state |= CS_PAUSED;
#ifdef X11
        // mplayer has ended (at the end of the movie): the controller shows
        // that end, as mplayer cannot tell the time any more
        m_controller_time = m_controller_duration;
        x11_redrawcontroller();
#endif
        if (isbuffering()) //so the last frame gets to be drawn
        {
            // MW-2011-08-18: [[ Layers ]] Invalidate the whole object.
            layer_redrawall();
        }
        if (disposable)
        {
            playstop();
            return; //obj is already deleted, do not pass msg up.
        }
    }
    else if (OXTNameIsEqualToCaseless(mptr, OXTM_play_paused))
    {
        state |= CS_PAUSED;
        if (isbuffering()) //so the last frame gets to be drawn
        {
            // MW-2011-08-18: [[ Layers ]] Invalidate the whole object.
            layer_redrawall();
        }
    }
    
	OXTControl::timer(mptr, params);
}

// MW-2011-09-23: Make sure we sync the buffer state at this point, rather than
//   during drawing.
void OXTPlayer::select(void)
{
	OXTControl::select();
	syncbuffering(nil);
}

// MW-2011-09-23: Make sure we sync the buffer state at this point, rather than
//   during drawing.
void OXTPlayer::deselect(void)
{
	OXTControl::deselect();
	syncbuffering(nil);
}

OXTControl *OXTPlayer::clone(Boolean attach, Object_pos p, bool invisible)
{
	OXTPlayer *newplayer = new (nothrow) OXTPlayer(*this);
	if (attach)
		newplayer->attach(p, invisible);
	return newplayer;
}

// MW-2011-09-23: Ensures the buffering state is consistent with current flags
//   and state.
void OXTPlayer::syncbuffering(OXTContext *p_dc)
{
	bool t_should_buffer;
	
	// MW-2011-09-13: [[ Layers ]] If the layer is dynamic then the player must be buffered.
	t_should_buffer = getstate(CS_SELECTED) || getflag(F_ALWAYS_BUFFER) || getstack() -> getstate(CS_EFFECT) || (p_dc != nil && p_dc -> gettype() != CONTEXT_TYPE_SCREEN) || layer_issprite();
    
    // MW-2014-04-24: [[ Bug 12249 ]] If we are not in browse mode for this object, then it should be buffered.
    t_should_buffer = t_should_buffer || getstack() -> gettool(this) != T_BROWSE;
}

// MW-2007-08-14: [[ Bug 1949 ]] On Windows ensure we load and unload QT if not
//   currently in use.
bool OXTPlayer::getversion(OXTStringRef& r_string)
{
#if defined(X11)
	return OXTStringCreateWithNativeChars((const char_t*)"2.0", 3, r_string);
#else
	r_string = OXTValueRetain(kOXTEmptyString);
    return true;
#endif
}

void OXTPlayer::freetmp()
{
	if (istmpfile)
	{
		OXTS_unlink(filename);
		OXTValueAssign(filename, kOXTEmptyString);
	}
}

OXTPlayerDuration OXTPlayer::getduration() //get movie duration/length
{
#if defined(X11)
	return x11_getduration();
#elif defined(__EMSCRIPTEN__)
	return web_getduration();
#else
	return 0;
#endif
}

OXTPlayerDuration OXTPlayer::gettimescale() //get moive time scale
{
#if defined(X11) //X11 stuff
	return x11_gettimescale();
#elif defined(__EMSCRIPTEN__)
	return web_gettimescale();
#else
	return 0;
#endif
}

OXTPlayerDuration OXTPlayer::getmoviecurtime()
{
#if defined(X11)
	return x11_getmoviecurtime();
#elif defined(__EMSCRIPTEN__)
	return web_getmoviecurtime();
#else
	return 0;
#endif
}

void OXTPlayer::setcurtime(OXTPlayerDuration newtime, bool notify)
{
	lasttime = newtime;
#if defined(X11)
	x11_setcurtime(newtime);
#elif defined(__EMSCRIPTEN__)
	web_setcurtime(newtime);
#endif
}

void OXTPlayer::setselection(bool notify)
{
#if defined(X11)
	x11_setselection();
#elif defined(__EMSCRIPTEN__)
	web_setselection();
#endif
}

void OXTPlayer::setlooping(Boolean loop)
{
#if defined(X11)
	x11_setlooping(loop);
#elif defined(__EMSCRIPTEN__)
	web_setlooping(loop);
#endif
}

void OXTPlayer::setplayrate()
{
#if defined(X11)
	x11_setplayrate();
#elif defined(__EMSCRIPTEN__)
	// As the Mac and Windows players do, a playRate that plays a paused
	// movie sends playStarted, and one that pauses it playPaused (the page
	// plays no rate below zero, so that rate pauses too)
	if (web_haselement())
	{
		web_setplayrate();
		if (rate > 0 && getstate(CS_PAUSED))
			timer(OXTM_play_started, nil);
		else if (rate <= 0 && !getstate(CS_PAUSED))
			timer(OXTM_play_paused, nil);
		setstate(rate <= 0, CS_PAUSED);
		return;
	}
#endif
    
	if (rate != 0)
		state = state & ~CS_PAUSED;
	else
		state = state | CS_PAUSED;
}

void OXTPlayer::showbadge(Boolean show)
{
#if defined(X11)
	x11_showbadge(show);
#endif
}

void OXTPlayer::editmovie(Boolean edit)
{
#if defined(X11)
	x11_editmovie(edit);
#endif
}

void OXTPlayer::playselection(Boolean play)
{
#if defined(X11)
	x11_playselection(play);
#elif defined(__EMSCRIPTEN__)
	web_setselection();
#endif
}

Boolean OXTPlayer::ispaused()
{
#if defined(X11)
	return x11_ispaused();
#elif defined(__EMSCRIPTEN__)
	return web_ispaused();
#else
	return True;
#endif
}

void OXTPlayer::showcontroller(Boolean show)
{
#if defined(X11)
	x11_showcontroller(show);
#elif defined(__EMSCRIPTEN__)
	web_showcontroller(show);
#endif
}

Boolean OXTPlayer::prepare(OXTStringRef options)
{
	Boolean ok = False;
    
	if (state & CS_PREPARED || OXTStringIsEmpty(filename))
		return True;
	
	if (!opened)
		return False;

#ifdef X11
	ok = x11_prepare();
#elif defined(__EMSCRIPTEN__)
	ok = web_prepare();
#endif
    
	if (ok)
	{
		state |= CS_PREPARED | CS_PAUSED;
        
#ifdef X11
		// If we get here and the last window is DNULL it means that it
		// was set to DNULL and the video window destroyed in the SIGCHLD handler -- this
		// means that the child process has terminated, which is most likly caused by
		// mplayer not being available.
		if (!x11_hasvideowindow())
		{
		}
		else
#endif
		{
			addtoplayers();
		}
	}
    
	return ok;
}

Boolean OXTPlayer::playstart(OXTStringRef options)
{
	if (!prepare(options))
		return False;
	playpause(False);
	return True;
}

Boolean OXTPlayer::playpause(Boolean on)
{
	if (!(state & CS_PREPARED))
		return False;
	
	Boolean ok;
	ok = False;
    
#if defined(X11)
	ok = x11_playpause(on);
#elif defined(__EMSCRIPTEN__)
	ok = web_playpause(on);

	// As the Mac and Windows players do, playing a paused movie sends
	// playStarted, and pausing a playing one playPaused
	if (ok)
	{
		if (getstate(CS_PAUSED) && !on)
			timer(OXTM_play_started, nil);
		else if (!getstate(CS_PAUSED) && on)
			timer(OXTM_play_paused, nil);
	}
#endif
	
	if (ok)
		setstate(on, CS_PAUSED);
    
	return ok;
}

void OXTPlayer::playstepforward()
{
	if (!getstate(CS_PREPARED))
		return;
    
#if defined(X11)
	x11_playstepforward();
#elif defined(__EMSCRIPTEN__)
	web_playstep(1);
#endif
}

void OXTPlayer::playstepback()
{
	if (!getstate(CS_PREPARED))
		return;
	
#if defined(X11)
	x11_playstepback();
#elif defined(__EMSCRIPTEN__)
	web_playstep(-1);
#endif
}

Boolean OXTPlayer::playstop()
{
	formattedwidth = formattedheight = 0;
	if (!getstate(CS_PREPARED))
		return False;
    
	Boolean needmessage = True;
	
	state &= ~(CS_PREPARED | CS_PAUSED);
	lasttime = 0;
		
#if defined(X11)
	needmessage = x11_playstop();
#elif defined(__EMSCRIPTEN__)
	// As the Mac and Windows players do, a player sends playStopped when
	// its movie ends, not when it is unloaded (its card closes, or its
	// filename changes); the card still hears of the end of a videoClip
	web_playstop();
	needmessage = disposable;
#endif
    
	freetmp();
    
	removefromplayers();
    
	if (disposable)
	{
		if (needmessage)
			getcard()->message_with_valueref_args(OXTM_play_stopped, getname());
		delete this;
	}
	else
		if (needmessage)
			message_with_valueref_args(OXTM_play_stopped, getname());
    
	return True;
}


void OXTPlayer::setfilename(OXTStringRef vcname,
                           OXTStringRef fname, Boolean istmp)
{
	// AL-2014-05-27: [[ Bug 12517 ]] Incoming strings can be nil
    OXTNewAutoNameRef t_vcname;
    if (vcname != nil)
        OXTNameCreate(vcname, &t_vcname);
    else
        t_vcname = kOXTEmptyName;
    
	setname(*t_vcname);
	filename = OXTValueRetain(fname != nil ? fname : kOXTEmptyString);
	istmpfile = istmp;
	disposable = True;
}

void OXTPlayer::setvolume(uint2 tloudness)
{
}

OXTRectangle OXTPlayer::getpreferredrect()
{
	if (!getstate(CS_PREPARED))
	{
		OXTRectangle t_bounds;
		OXTU_set_rect(t_bounds, 0, 0, formattedwidth, formattedheight);
		return t_bounds;
	}
    
#if defined(X11)
	return x11_getpreferredrect();
#elif defined(__EMSCRIPTEN__)
	return web_getpreferredrect();
#else
	OXTRectangle t_bounds;
	OXTU_set_rect(t_bounds, 0, 0, 0, 0);
	return t_bounds;
#endif
}

uint2 OXTPlayer::getloudness()
{
	if (getstate(CS_PREPARED))
#if defined(X11)
    loudness = x11_getloudness();
#elif defined(__EMSCRIPTEN__)
    loudness = web_getloudness();
#else
    loudness = loudness;
#endif
	return loudness;
}

void OXTPlayer::setloudness()
{
	if (state & CS_PREPARED)
#if defined(X11)
    x11_setloudness(loudness);
#elif defined(__EMSCRIPTEN__)
    web_setloudness(loudness);
#else
	loudness = loudness;
#endif
}

double OXTPlayer::getleftbalance()
{
	/* UNSUPPORTED */
	return 1.0;
}

void OXTPlayer::setleftbalance(double p_left_balance)
{
	/* UNSUPPORTED */
}

double OXTPlayer::getrightbalance()
{
	/* UNSUPPORTED */
	return 1.0;
}

void OXTPlayer::setrightbalance(double p_right_balance)
{
	/* UNSUPPORTED */
}

double OXTPlayer::getaudiopan()
{
	/* UNSUPPORTED */
	return 0.0;
}

void OXTPlayer::setaudiopan(double p_pan)
{
	/* UNSUPPORTED */
}

void OXTPlayer::setenabledtracks(uindex_t p_count, uint32_t *p_tracks_id)
{
	if (getstate(CS_PREPARED))
#if defined(X11)
    x11_setenabledtracks(p_count, p_tracks_id);
#else
    0 == 0;
#endif
}

integer_t OXTPlayer::getmediatypes()
{
    OXTPlayerMediaTypeSet types = 0;
    return (integer_t)types;
}

uinteger_t OXTPlayer::getcurrentnode()
{
    uint2 i = 0;
    return i;
}

bool OXTPlayer::changecurrentnode(uinteger_t nodeid)
{
    return false;
}

real8 OXTPlayer::getpan()
{
    real8 pan = 0.0;
    return pan;
}

bool OXTPlayer::changepan(real8 pan)
{
    return isbuffering() == True;
}

real8 OXTPlayer::gettilt()
{
    real8 tilt = 0.0;
    return tilt;
}

bool OXTPlayer::changetilt(real8 tilt)
{
    return isbuffering() == True;
}

real8 OXTPlayer::getzoom()
{
    real8 zoom = 0.0;
    return zoom;
}

bool OXTPlayer::changezoom(real8 zoom)
{
    return isbuffering() == True;
}


void OXTPlayer::getenabledtracks(uindex_t &r_count, uint32_t *&r_tracks_id)
{
    uindex_t t_count;
    uint32_t *t_tracks_id;
    
    t_count = 0;
    t_tracks_id = nil;
    
    if (getstate(CS_PREPARED))
#if defined(X11)
        x11_getenabledtracks(t_count, t_tracks_id);
#else
    // SN-2015-06-19: [[ CID 100295 ]] Use brackets instead of true assertion
    {}
#endif
    
    r_count = t_count;
    r_tracks_id = t_tracks_id;
}

void OXTPlayer::gettracks(OXTStringRef &r_tracks)
{
    if (getstate(CS_PREPARED))
#if defined(X11)
        x11_gettracks(r_tracks);
#else
        r_tracks = OXTValueRetain(kOXTEmptyString);
#endif
    else
        r_tracks = OXTValueRetain(kOXTEmptyString);
}

void OXTPlayer::getconstraints(OXTMultimediaQTVRConstraints &r_constraints)
{
    // OXT-Beyond: zeroes, as player-platform.cpp's for a player without a
    //   QTVR movie. The script got what happened to be in memory.
    OXTMemoryClear(&r_constraints, sizeof(r_constraints));
}

void OXTPlayer::getnodes(OXTStringRef &r_nodes)
{
    OXTStringRef t_nodes;
    t_nodes = OXTValueRetain(kOXTEmptyString);
    r_nodes = t_nodes;
}

void OXTPlayer::gethotspots(OXTStringRef &r_hotspots)
{
    OXTStringRef t_spots;
    t_spots = OXTValueRetain(kOXTEmptyString);
    
    r_hotspots = t_spots;
}

void OXTPlayer::updatevisibility()
{
}

void OXTPlayer::updatetraversal()
{
}

void OXTPlayer::setmoviecontrollerid(integer_t p_id)
{
}

integer_t OXTPlayer::getmoviecontrollerid()
{
    return (integer_t)NULL;
}

uinteger_t OXTPlayer::gettrackcount()
{
    uint2 i = 0;
    return i;
}

void OXTPlayer::setcallbacks(OXTStringRef p_callbacks)
{
    OXTValueAssign(userCallbackStr, p_callbacks);
#ifdef __EMSCRIPTEN__
    web_synccallbacks();
#endif
}

// End of property setters/getters
////////////////////////////////////////////////////////////////////////

//-----------------------------------------------------------------------------
//  Redraw Management

// MW-2011-09-06: [[ Redraw ]] Added 'sprite' option - if true, ink and opacity are not set.
void OXTPlayer::draw(OXTDC *dc, const OXTRectangle& p_dirty, bool p_isolated, bool p_sprite)
{
	OXTRectangle dirty;
	dirty = p_dirty;
    
	if (!p_isolated)
	{
		// MW-2011-09-06: [[ Redraw ]] If rendering as a sprite, don't change opacity or ink.
		if (!p_sprite)
		{
			dc -> setopacity(blendlevel * 255 / 100);
			dc -> setfunction(ink);
		}
        
		// MW-2009-06-11: [[ Bitmap Effects ]]
		if (m_bitmap_effects == NULL)
			dc -> begin(false);
		else
		{
			if (!dc -> begin_with_effects(m_bitmap_effects, rect))
				return;
			dirty = dc -> getclip();
		}
	}
    
	if (OXTThemeGetLook() == LF_MOTIF && state & CS_KFOCUSED && !(extraflags & EF_NO_FOCUS_BORDER))
		drawfocus(dc, p_dirty);
    
	setforeground(dc, DI_BACK, False);
	dc->setbackground(OXTscreen->getwhite());
	dc->setfillstyle(FillOpaqueStippled, nil, 0, 0);
	dc->fillrect(rect);
	dc->setbackground(OXTscreen->zero_pixel);
	dc->setfillstyle(FillSolid, nil, 0, 0);

#ifdef __EMSCRIPTEN__
	// OXT-Beyond: the native video layer is hidden while editing. Draw a
	// transport placeholder on the canvas instead of an empty rectangle.
	// Browse-mode rendering remains unchanged for existing stacks.
	if (getstack()->gettool(this) != T_BROWSE)
	{
		OXTColor t_color;
		t_color.red = t_color.green = t_color.blue = 0x6666;
		dc->setforeground(t_color);
		dc->fillrect(rect);
		if (rect.width >= 24 && rect.height >= 24)
		{
			int2 t_x = rect.x + rect.width / 2;
			int2 t_y = rect.y + rect.height / 2;
			OXTPoint t_play[3] = {{(int2)(t_x - 6), (int2)(t_y - 9)},
			                      {(int2)(t_x - 6), (int2)(t_y + 9)},
			                      {(int2)(t_x + 9), t_y}};
			dc->setforeground(OXTscreen->getwhite());
			dc->fillpolygon(t_play, 3);
		}
	}
#endif

#ifdef X11
	if (x11_hascontroller())
		x11_drawcontroller(dc);
#endif

	if (getflag(F_SHOW_BORDER))
	{
		if (getflag(F_3D))
			draw3d(dc, rect, ETCH_SUNKEN, borderwidth);
		else
			drawborder(dc, rect, borderwidth);
	}
	
	if (!p_isolated)
	{
		dc -> end();
	}
}

    
////////////////////////////////////////////////////////////////////
// QUICKTIME ACCESSORS

void OXTPlayer::getqtvrconstraints(uint1 index, real4& minrange, real4& maxrange)
{
}

uint2 OXTPlayer::getnodecount()
{
    uint2 numnodes = 0;
    return numnodes;
}

bool OXTPlayer::getnode(uindex_t index, uint2 &id, OXTMultimediaQTVRNodeType &type)
{
    return false;
}

uint2 OXTPlayer::gethotspotcount()
{
    uint2 numspots = 0;
    return numspots;
}

bool OXTPlayer::gethotspot(uindex_t index, uint2 &id, OXTMultimediaQTVRHotSpotType &type)
{
    return false;
}

#endif // ifndef FEATURE_PLATFORM_PLAYER
