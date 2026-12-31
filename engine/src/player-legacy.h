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

//
// OXTPlayer class declarations
// This implementation is only made if FEATURE_PLATFORM_PLAYER is not set
//
#ifndef	PLAYER_LEGACY_H
#define	PLAYER_LEGACY_H

#ifndef FEATURE_PLATFORM_PLAYER

#include "oxtcontrol.h"
#include "player-interface.h"
#include "exec-interface.h"

typedef OXTObjectProxy<OXTPlayer>::Handle OXTPlayerHandle;

#ifdef __EMSCRIPTEN__
// OXT-Beyond: the web engine's player, a <video> element of the page
// (em-player.cpp)
struct OXTWebPlayer;
#endif

// SN-2014-07-23: [[ Bug 12893 ]] OXTControl must be the first class inherited
//  since we use &OXTControl::kPropertyTable
class OXTPlayer : public OXTControl, public OXTMixinObjectHandle<OXTPlayer>, public OXTPlayerInterface
{
public:
    
    enum { kObjectType = CT_PLAYER };
    using OXTMixinObjectHandle<OXTPlayer>::GetHandle;
    
private:
    
#ifdef FEATURE_MPLAYER
	char *command;
	MPlayer *m_player ;

	// OXT-Beyond: the time and duration the controller shows, and whether
	// the mouse went down in its well
	uint4 m_controller_time;
	uint4 m_controller_duration;
	bool m_controller_seeking;
#endif
	
    // The player that getplayers() gives, and the one after this one
    static OXTPlayerHandle players;
	OXTPlayerHandle nextplayer;

#ifdef __EMSCRIPTEN__
	OXTWebPlayer *m_web;
#endif
    
	static OXTPropertyInfo kProperties[];
	static OXTObjectPropertyTable kPropertyTable;

public:
	OXTPlayer();
	OXTPlayer(const OXTPlayer &sref);
	virtual ~OXTPlayer();
    
    // The players that are ready to play, on macOS and Windows all there are. The one that
    // was added last comes first (nil if there is none), and each has the next.
    static OXTPlayer *getplayers(void);
    OXTPlayerHandle getnextplayer()
    {
        return nextplayer;
    }
    
	// virtual functions from OXTObject
	virtual const OXTObjectPropertyTable *getpropertytable(void) const { return &kPropertyTable; }
    
    virtual bool visit_self(OXTObjectVisitor *p_visitor);
    
	virtual Chunk_term gettype() const;
	virtual const char *gettypestring();
    
	virtual void open();
	virtual void close();
	virtual Boolean kdown(OXTStringRef p_string, KeySym key);
	virtual Boolean kup(OXTStringRef p_string, KeySym key);
	virtual Boolean mfocus(int2 x, int2 y);
	virtual void munfocus();
	virtual Boolean mdown(uint2 which);
	virtual Boolean mup(uint2 which, bool p_release);
	virtual Boolean doubledown(uint2 which);
	virtual Boolean doubleup(uint2 which);
	virtual void applyrect(const OXTRectangle &nrect);
	virtual void timer(OXTNameRef mptr, OXTParameter *params);
    
	// MW-2011-09-23: [[ Bug ]] Implement buffer / unbuffer at the point of
	//   selection to stop redraw issues.
	virtual void select(void);
	virtual void deselect(void);
    
	// MW-2011-09-06: [[ Redraw ]] Added 'sprite' option - if true, ink and opacity are not set.
	virtual void draw(OXTDC *dc, const OXTRectangle &dirty, bool p_isolated, bool p_sprite);
    
    virtual void removereferences(void);
    void addtoplayers(void);
    void removefromplayers(void);

    // At the start there is none
    static void initializeplayers(void);
    
	// virtual functions from OXTControl
	IO_stat load(IO_handle stream, uint32_t version);
	IO_stat extendedload(OXTObjectInputStream& p_stream, uint32_t version, uint4 p_length);
	IO_stat save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version);
	IO_stat extendedsave(OXTObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version);
    
	virtual OXTControl *clone(Boolean attach, Object_pos p, bool invisible);
    
	// MW-2005-08-02: Return the rectangle of the player that bounds the active area
	OXTRectangle getactiverect(void);
    // End OXTObjet functions
	
#ifdef _LINUX_DESKTOP
	Boolean syncxanim();
#endif
    
    // virtual function from OXTPlayerInterface
	virtual bool getversion(OXTStringRef& r_string);
	virtual void freetmp();
	virtual OXTPlayerDuration getduration();    //get movie duration/length
	virtual OXTPlayerDuration gettimescale();  //get movie time scale
	virtual OXTPlayerDuration getmoviecurtime();//get movie current time
	virtual void setcurtime(OXTPlayerDuration curtime, bool notify);
	virtual void setselection(bool notify);                  //set movie selection
	virtual void setlooping(Boolean loop);        //to loop or not to loop a movie
	virtual void setplayrate();                   //set the movie playing rate
	virtual void showbadge(Boolean show);         //show & hide the movie's badge
	virtual void showcontroller(Boolean show);
	virtual void editmovie(Boolean edit);
	virtual void playselection(Boolean play);     //play the selected part of QT moive only
	virtual Boolean ispaused();
	virtual OXTRectangle getpreferredrect();
    virtual uint2 getloudness();
	virtual void setloudness();
	virtual double getleftbalance();
	virtual void setleftbalance(double p_left_balance);
	virtual double getrightbalance();
	virtual void setrightbalance(double p_right_balance);
	virtual double getaudiopan();
	virtual void setaudiopan(double p_pan);

	virtual Boolean prepare(OXTStringRef options);
	virtual Boolean playstart(OXTStringRef options);
	virtual Boolean playpause(Boolean on);
    virtual void playstepforward();
	virtual void playstepback();
	virtual Boolean playstop();
	virtual void setvolume(uint2 tloudness);
	virtual void setfilename(OXTStringRef vcname, OXTStringRef fname, Boolean istmp);
    
	virtual void setstarttime(OXTPlayerDuration stime)
	{
		starttime = stime;
	}
	virtual void setendtime(OXTPlayerDuration etime)
	{
		endtime = etime;
	}
	virtual void setlasttime(OXTPlayerDuration ltime)
	{
		lasttime = ltime;
	}
    
    virtual void syncbuffering(OXTContext *dc);
    
    virtual void setcallbacks(OXTStringRef p_callbacks);
    
    virtual void setmoviecontrollerid(integer_t p_id);
    virtual integer_t getmoviecontrollerid();
    virtual integer_t getmediatypes();
    virtual uinteger_t getcurrentnode();
    virtual bool changecurrentnode(uinteger_t p_node_id);
	virtual real8 getpan();
	virtual bool changepan(real8 pan);
	virtual real8 gettilt();
	virtual bool changetilt(real8 tilt);
	virtual real8 getzoom();
	virtual bool changezoom(real8 zoom);
    virtual void gettracks(OXTStringRef &r_tracks);
    virtual uinteger_t gettrackcount();
    virtual void getnodes(OXTStringRef &r_nodes);
    virtual void gethotspots(OXTStringRef &r_nodes);
    virtual void getconstraints(OXTMultimediaQTVRConstraints &r_constraints);
    virtual void getenabledtracks(uindex_t &r_count, uint32_t *&r_tracks_id);
    virtual void setenabledtracks(uindex_t p_count, uint32_t *p_tracks_id);
    
    
    virtual void updatevisibility();
    virtual void updatetraversal();

    // SN-2015-01-06: [[ Merge-6.7.2-rc-1 ]]
    virtual bool resolveplayerfilename(OXTStringRef p_filename, OXTStringRef &r_filename);
    
    // End of virtual functions from OXTPlayerInterface
    
	//////////////////////////////
	// QT ACCESSORS

	void getqtvrconstraints(uint1 index, real4& minrange, real4& maxrange);
	uint2 getnodecount();
	virtual bool getnode(uindex_t index, uint2 &id, OXTMultimediaQTVRNodeType &type);
	virtual uint2 gethotspotcount();
	virtual bool gethotspot(uindex_t index, uint2 &id, OXTMultimediaQTVRHotSpotType &type);
    
	virtual Boolean isbuffering()
	{
		return False;
	}

#if defined(_LINUX_DESKTOP)
	Boolean x11_prepare(void) ;
	void x11_close(void);
	// Whether the program that plays is there: its window is gone when it has ended
	bool x11_hasvideowindow(void);
	Boolean x11_playpause(Boolean on) ;
	void x11_playstepforward(void) ;
	void x11_playstepback(void) ;
	Boolean x11_playstop(void) ;
	void x11_setrect(const OXTRectangle& nrect);
	uint4 x11_getduration(void);
	uint4 x11_gettimescale(void);
	uint4 x11_getmoviecurtime(void);
	void x11_setlooping(Boolean loop);
	void x11_setplayrate(void);
	Boolean x11_ispaused(void);
	uint2 x11_getloudness(void);
	void x11_setloudness(uint2 loudn);
	void x11_setcurtime(uint4 newtime);
	
	// Not supported
	void x11_setselection(void) {}
	void x11_showbadge(Boolean show) {}
	void x11_editmovie(Boolean edit) {}
	void x11_playselection(Boolean play) {}
	OXTRectangle x11_getpreferredrect(void);
    void x11_gettracks(OXTStringRef &r_tracks) { r_tracks = OXTValueRetain(kOXTEmptyString); }
    void x11_getenabledtracks(uindex_t &r_count, uint32_t *&r_tracks_id) { r_count = 0; }
    void x11_setenabledtracks(uindex_t p_count, uint32_t *p_tracks_id) {}
	void x11_draw(OXTDC *dc, const OXTRectangle& dirty) {}

	// OXT-Beyond: mplayer only draws the video, so the engine draws the
	// controller below it (a play/pause button and a well to seek in)
	void x11_showcontroller(Boolean show);
	bool x11_hascontroller(void);
	OXTRectangle x11_getcontrollerrect(void);
	OXTRectangle x11_getcontrollerwellrect(void);
	OXTRectangle x11_getvideorect(void);
	void x11_drawcontroller(OXTDC *dc);
	void x11_redrawcontroller(void);
	bool x11_controllerplaying(void);
	void x11_synccontroller(void);
	void x11_controllertick(void);
	bool x11_controllerdown(void);
	void x11_controllerseek(int2 x);
	void x11_controllerup(void);
	
	pid_t getpid(void);
	void  shutdown(void);
	// OXT-Beyond: true once when GStreamer has played the movie to its end
	bool takeended(void);
#endif

#ifdef __EMSCRIPTEN__
	// OXT-Beyond: the web engine's player (em-player.cpp)
	bool web_create(void);
	void web_release(void);
	bool web_haselement(void);
	Boolean web_prepare(void);
	void web_fitmovie(void);
	Boolean web_playpause(Boolean on);
	void web_playstep(int p_direction);
	void web_playstop(void);
	OXTPlayerDuration web_getduration(void);
	OXTPlayerDuration web_gettimescale(void);
	OXTPlayerDuration web_getmoviecurtime(void);
	OXTPlayerDuration web_getloadedtime(void);
	void web_setcurtime(OXTPlayerDuration p_time);
	void web_setselection(void);
	void web_setlooping(Boolean p_loop);
	void web_setplayrate(void);
	Boolean web_ispaused(void);
	void web_showcontroller(Boolean p_show);
	void web_setloudness(uint2 p_loudness);
	uint2 web_getloudness(void);
	OXTRectangle web_getpreferredrect(void);
	void web_synccallbacks(void);
	void web_handleevent(uint32_t p_event);
	static OXTPlayer *web_find(uint32_t p_id);

	// The video is inside the player's border
	virtual OXTRectangle GetNativeViewRect(const OXTRectangle &p_object_rect);
#endif
    
	////////// PROPERTY SUPPORT METHODS
    
	virtual void Redraw(void);
    
	////////// PROPERTY ACCESSORS
    
	virtual void GetFileName(OXTExecContext& ctxt, OXTStringRef& r_name);
	virtual void SetFileName(OXTExecContext& ctxt, OXTStringRef p_name);
	virtual void GetDontRefresh(OXTExecContext& ctxt, bool& r_setting);
	virtual void SetDontRefresh(OXTExecContext& ctxt, bool setting);
	virtual void GetCurrentTime(OXTExecContext& ctxt, double& r_time);
	virtual void SetCurrentTime(OXTExecContext& ctxt, double p_time);
	virtual void GetDuration(OXTExecContext& ctxt, double& r_duration);
    virtual void GetLoadedTime(OXTExecContext& ctxt, double& r_time);
	virtual void GetLooping(OXTExecContext& ctxt, bool& r_setting);
	virtual void SetLooping(OXTExecContext& ctxt, bool setting);
	virtual void GetPaused(OXTExecContext& ctxt, bool& r_setting);
	virtual void SetPaused(OXTExecContext& ctxt, bool setting);
	virtual void GetAlwaysBuffer(OXTExecContext& ctxt, bool& r_setting);
	virtual void SetAlwaysBuffer(OXTExecContext& ctxt, bool setting);
	virtual void GetPlayRate(OXTExecContext& ctxt, double& r_rate);
	virtual void SetPlayRate(OXTExecContext& ctxt, double p_rate);
	virtual void GetStartTime(OXTExecContext& ctxt, double*& r_time);
	virtual void SetStartTime(OXTExecContext& ctxt, double* p_time);
	virtual void GetEndTime(OXTExecContext& ctxt, double*& r_time);
	virtual void SetEndTime(OXTExecContext& ctxt, double* p_time);
	virtual void GetShowBadge(OXTExecContext& ctxt, bool& r_setting);
	virtual void SetShowBadge(OXTExecContext& ctxt, bool setting);
	virtual void GetShowController(OXTExecContext& ctxt, bool& r_setting);
	virtual void SetShowController(OXTExecContext& ctxt, bool setting);
	virtual void GetPlaySelection(OXTExecContext& ctxt, bool& r_setting);
	virtual void SetPlaySelection(OXTExecContext& ctxt, bool setting);
	virtual void GetShowSelection(OXTExecContext& ctxt, bool& r_setting);
	virtual void SetShowSelection(OXTExecContext& ctxt, bool setting);
	virtual void GetCallbacks(OXTExecContext& ctxt, OXTStringRef& r_callbacks);
	virtual void SetCallbacks(OXTExecContext& ctxt, OXTStringRef p_callbacks);
	virtual void GetTimeScale(OXTExecContext& ctxt, double& r_scale);
	virtual void GetFormattedHeight(OXTExecContext& ctxt, integer_t& r_height);
	virtual void GetFormattedWidth(OXTExecContext& ctxt, integer_t& r_width);
	virtual void GetMovieControllerId(OXTExecContext& ctxt, integer_t& r_id);
	virtual void SetMovieControllerId(OXTExecContext& ctxt, integer_t p_id);
	virtual void GetPlayLoudness(OXTExecContext& ctxt, uinteger_t& r_loudness);
	virtual void SetPlayLoudness(OXTExecContext& ctxt, uinteger_t p_loudness);
	virtual void GetTrackCount(OXTExecContext& ctxt, uinteger_t& r_count);
	virtual void GetMediaTypes(OXTExecContext& ctxt, intset_t& r_types);
	virtual void GetCurrentNode(OXTExecContext& ctxt, uinteger_t& r_node);
	virtual void SetCurrentNode(OXTExecContext& ctxt, uinteger_t p_node);
	virtual void GetPan(OXTExecContext& ctxt, double& r_pan);
	virtual void SetPan(OXTExecContext& ctxt, double p_pan);
	virtual void GetTilt(OXTExecContext& ctxt, double& r_tilt);
	virtual void SetTilt(OXTExecContext& ctxt, double p_tilt);
	virtual void GetZoom(OXTExecContext& ctxt, double& r_zoom);
	virtual void SetZoom(OXTExecContext& ctxt, double p_zoom);
	virtual void GetLeftBalance(OXTExecContext& ctxt, double &r_left_balance);
	virtual void SetLeftBalance(OXTExecContext& ctxt, double p_left_balance);
	virtual void GetRightBalance(OXTExecContext& ctxt, double &r_right_balance);
	virtual void SetRightBalance(OXTExecContext& ctxt, double p_right_balance);
	virtual void GetAudioPan(OXTExecContext& ctxt, double &r_pan);
	virtual void SetAudioPan(OXTExecContext& ctxt, double p_pan);

	virtual void GetTracks(OXTExecContext& ctxt, OXTStringRef& r_tracks);
    
	virtual void GetConstraints(OXTExecContext& ctxt, OXTMultimediaQTVRConstraints& r_constraints);
	virtual void GetNodes(OXTExecContext& ctxt, OXTStringRef& r_nodes);
	virtual void GetHotSpots(OXTExecContext& ctxt, OXTStringRef& r_spots);
    
    virtual void SetShowBorder(OXTExecContext& ctxt, bool setting);
    virtual void SetBorderWidth(OXTExecContext& ctxt, uinteger_t width);
    virtual void SetVisible(OXTExecContext& ctxt, uinteger_t part, bool setting);
    virtual void SetTraversalOn(OXTExecContext& ctxt, bool setting);
    
    virtual void GetEnabledTracks(OXTExecContext& ctxt, uindex_t& r_count, uinteger_t*& r_tracks);
    virtual void SetEnabledTracks(OXTExecContext& ctxt, uindex_t p_count, uinteger_t* p_tracks);
    
    virtual void GetDontUseQT(OXTExecContext& ctxt, bool &p_dont_use_qt);
    virtual void SetDontUseQT(OXTExecContext& ctxt, bool r_dont_use_qt);
    
    // Each of them, or those of one stack
    static void StopPlayers(OXTStack* p_stack);
    static void SyncPlayers(OXTStack* p_stack, OXTContext* p_context);
    static void ClosePlayers(OXTStack* p_stack);
    static void SetPlayersVolume(uinteger_t p_volume);
    
    static OXTPlayer* FindPlayerByName(OXTNameRef p_name);
    static OXTPlayer* FindPlayerById(uint32_t p_id);
    
#endif // FEATURE_PLATFORM_PLAYER
};


#endif // PLAYER_LEGACY_H
