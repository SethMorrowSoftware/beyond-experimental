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
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026),
   Emily-Elizabeth Howard (2026) and Stam Kapetanakis (2026); its Git
   history and CHANGELOG.md say what changed. */

#ifndef __OXT_EXEC_MULTIMEDIA__
#define __OXT_EXEC_MULTIMEDIA__

// Sounds, players and recording.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

struct OXTMultimediaRecordFormat;
extern OXTExecCustomTypeInfo *kOXTMultimediaRecordFormatTypeInfo;

void OXTMultimediaInitialize(void);

void OXTMultimediaExecAnswerEffect(OXTExecContext &ctxt);
void OXTMultimediaExecAnswerRecord(OXTExecContext &ctxt);

void OXTMultimediaEvalQTVersion(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTMultimediaEvalQTEffects(OXTExecContext& ctxt, OXTStringRef& r_result);
void OXTMultimediaEvalRecordCompressionTypes(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTMultimediaEvalRecordFormats(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTMultimediaEvalRecordLoudness(OXTExecContext& ctxt, integer_t& r_loudness);
void OXTMultimediaEvalMovie(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTMultimediaEvalOXTISendString(OXTExecContext& ctxt, OXTStringRef p_command, OXTStringRef& r_result);
void OXTMultimediaEvalSound(OXTExecContext& ctxt, OXTStringRef& r_sound);

void OXTMultimediaExecRecord(OXTExecContext& ctxt, OXTStringRef p_filename);
void OXTMultimediaExecRecordPause(OXTExecContext& ctxt);
void OXTMultimediaExecRecordResume(OXTExecContext& ctxt);

void OXTMultimediaExecStartPlayer(OXTExecContext& ctxt, OXTPlayer *p_target);

void OXTMultimediaExecStopPlaying(OXTExecContext& ctxt);
void OXTMultimediaExecStopPlayingObject(OXTExecContext& ctxt, OXTObject *p_object);
void OXTMultimediaExecStopRecording(OXTExecContext& ctxt);

void OXTMultimediaExecPrepareVideoClip(OXTExecContext& ctxt, OXTStack *p_target, int p_chunk_type, OXTStringRef p_clip, bool p_looping, OXTPoint *p_at, OXTStringRef p_options);
// OXT-Beyond: p_notes (HyperCard's notes, hcnotes.h), when not nil or
// empty, are played with the clip at p_tempo
void OXTMultimediaExecPlayAudioClip(OXTExecContext& ctxt, OXTStack *p_target, int p_chunk_type, OXTStringRef p_clip, bool p_looping, OXTStringRef p_notes = nil, double p_tempo = 0.0);
void OXTMultimediaExecPlayVideoClip(OXTExecContext& ctxt, OXTStack *p_target, int p_chunk_type, OXTStringRef p_clip, bool p_looping, OXTPoint *p_at, OXTStringRef p_options);
void OXTMultimediaExecPlayStopAudio(OXTExecContext& ctxt);
void OXTMultimediaExecPlayPlayerOperation(OXTExecContext& ctxt, OXTStack *p_target, int p_chunk_type, OXTStringRef p_player, int p_player_chunk_type, int p_operation);
void OXTMultimediaExecPlayVideoOperation(OXTExecContext& ctxt, OXTStack *p_target, int p_chunk_type, OXTStringRef p_clip, int p_operation);
void OXTMultimediaExecPlayLastVideoOperation(OXTExecContext& ctxt, int p_operation);

void OXTMultimediaGetRecordFormat(OXTExecContext& ctxt, OXTMultimediaRecordFormat& r_value);
void OXTMultimediaSetRecordFormat(OXTExecContext& ctxt, const OXTMultimediaRecordFormat& p_value);
void OXTMultimediaGetRecordCompression(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTMultimediaSetRecordCompression(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTMultimediaGetRecordInput(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTMultimediaSetRecordInput(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTMultimediaGetRecordSampleSize(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTMultimediaSetRecordSampleSize(OXTExecContext& ctxt, uinteger_t p_value);
void OXTMultimediaGetRecordChannels(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTMultimediaSetRecordChannels(OXTExecContext& ctxt, uinteger_t p_value);
void OXTMultimediaGetRecordRate(OXTExecContext& ctxt, double& r_value);
void OXTMultimediaSetRecordRate(OXTExecContext& ctxt, double p_value);

void OXTMultimediaGetPlayDestination(OXTExecContext& ctxt, intenum_t& r_dest);
void OXTMultimediaSetPlayDestination(OXTExecContext& ctxt, intenum_t dest);
void OXTMultimediaGetPlayLoudness(OXTExecContext& ctxt, uinteger_t& r_loudness);
void OXTMultimediaSetPlayLoudness(OXTExecContext& ctxt, uinteger_t loudness);

void OXTMultimediaGetQtIdleRate(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTMultimediaSetQtIdleRate(OXTExecContext& ctxt, uinteger_t p_value);
void OXTMultimediaGetDontUseQt(OXTExecContext& ctxt, bool& r_value);
void OXTMultimediaSetDontUseQt(OXTExecContext& ctxt, bool p_value);
void OXTMultimediaGetDontUseQtEffects(OXTExecContext& ctxt, bool& r_value);
void OXTMultimediaSetDontUseQtEffects(OXTExecContext& ctxt, bool p_value);

void OXTMultimediaGetRecording(OXTExecContext& ctxt, bool& r_value);
void OXTMultimediaSetRecording(OXTExecContext& ctxt, bool p_value);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_MULTIMEDIA__
