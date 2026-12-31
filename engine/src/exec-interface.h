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

#ifndef EXEC_INTERFACE_H
#define EXEC_INTERFACE_H

#include "exec-context.h"
#include "oxttristate.h"

////////////////////////////////////////////////////////////////////////////////

struct OXTInterfaceImagePaletteSettings
{
	OXTImagePaletteType type;
	union
	{
		struct
		{
			OXTColor *colors;
			uindex_t count;
		} custom;
		struct
		{
			uinteger_t palette_size;
		} optimal;
	};
};

void OXTInterfaceImagePaletteSettingsFree(OXTExecContext& ctxt, OXTInterfaceImagePaletteSettings& p_settings);

//////////

struct OXTInterfaceVisualEffectArgument
{
	OXTStringRef key;
	OXTStringRef value;
};

void OXTInterfaceVisualEffectArgumentCopy(OXTExecContext& ctxt, OXTInterfaceVisualEffectArgument p_source, OXTInterfaceVisualEffectArgument& r_target);
void OXTInterfaceVisualEffectArgumentFree(OXTExecContext& ctxt, OXTInterfaceVisualEffectArgument& p_arg);

//////////

struct OXTInterfaceVisualEffect
{
	OXTStringRef name;
	OXTStringRef sound;
	OXTInterfaceVisualEffectArgument *arguments;
	uindex_t nargs;

	Visual_effects type;
	Visual_effects direction;
	Visual_effects speed;
	Visual_effects image;
};

void OXTInterfaceVisualEffectFree(OXTExecContext& ctxt, OXTInterfaceVisualEffect& p_effect);

//////////

void OXTInterfaceMakeCustomImagePaletteSettings(OXTExecContext& ctxt, OXTColor *colors, uindex_t color_count, OXTInterfaceImagePaletteSettings& r_settings);
void OXTInterfaceMakeOptimalImagePaletteSettings(OXTExecContext& ctxt, integer_t *count, OXTInterfaceImagePaletteSettings& r_settings);
void OXTInterfaceMakeWebSafeImagePaletteSettings(OXTExecContext& ctxt, OXTInterfaceImagePaletteSettings& r_settings);

//////////

void OXTInterfaceMakeVisualEffect(OXTExecContext& ctxt, OXTStringRef name, OXTStringRef sound, OXTInterfaceVisualEffectArgument *effect_args, uindex_t count, Visual_effects type, Visual_effects direction, Visual_effects speed, Visual_effects image, OXTInterfaceVisualEffect& r_effect);
void OXTInterfaceMakeVisualEffectArgument(OXTExecContext& ctxt, OXTStringRef p_value, OXTStringRef p_key, bool p_has_id, OXTInterfaceVisualEffectArgument& r_arg);

////////////////////////////////////////////////////////////////////////////////

struct OXTInterfaceNamedColor
{
	OXTStringRef name;
	OXTColor color;
};

void OXTInterfaceNamedColorParse(OXTExecContext& ctxt, OXTStringRef p_input, OXTInterfaceNamedColor& r_output);
void OXTInterfaceNamedColorFormat(OXTExecContext& ctxt, const OXTInterfaceNamedColor& p_input, OXTStringRef& r_output);
void OXTInterfaceNamedColorInit(OXTExecContext& ctxt, OXTInterfaceNamedColor& r_output);
void OXTInterfaceNamedColorFree(OXTExecContext& ctxt, OXTInterfaceNamedColor& p_input);
void OXTInterfaceNamedColorCopy(OXTExecContext& ctxt, const OXTInterfaceNamedColor& p_source, OXTInterfaceNamedColor& r_target);
bool OXTInterfaceNamedColorIsEqualTo(const OXTInterfaceNamedColor& p_left, const OXTInterfaceNamedColor& p_right);

////////////////////////////////////////////////////////////////////////////////

void set_interface_color(OXTColor& x_color, OXTStringRef& x_color_name, const OXTInterfaceNamedColor& p_color);
void get_interface_color(const OXTColor& p_color, OXTStringRef p_color_name, OXTInterfaceNamedColor& r_color);

////////////////////////////////////////////////////////////////////////////////

struct OXTInterfaceTextStyle
{
	uint2 style;
};

////////////////////////////////////////////////////////////////////////////////

struct OXTInterfaceLayer
{
	uint4 layer;
};

void OXTInterfaceLayerParse(OXTExecContext& ctxt, OXTStringRef p_input, OXTInterfaceLayer& r_output);
void OXTInterfaceLayerFormat(OXTExecContext& ctxt, const OXTInterfaceLayer& p_input, OXTStringRef& r_output);
void OXTInterfaceLayerFree(OXTExecContext& ctxt, OXTInterfaceLayer& p_input);

//////////

enum OXTInterfaceMarginsType
{
    kOXTInterfaceMarginsTypeSingle,
    kOXTInterfaceMarginsTypeQuadruple
    
};

struct OXTInterfaceMargins
{
    OXTInterfaceMarginsType type;
    
    union
    {
        int2 margin;
        int2 margins[4];
    };
};

//////////

struct OXTMultimediaTrack
{
	uint4 id;
	OXTStringRef name;
	uint4 offset;
	uint4 duration;
};

struct OXTMultimediaTrackList
{
	OXTMultimediaTrack track;
	OXTMultimediaTrackList *next;
};

enum OXTMultimediaQTVRHotSpotType
{
	kOXTQTVRHotSpotLinkType,
	kOXTQTVRHotSpotURLType,
	kOXTQTVRHotSpotUndefinedType,
};

enum OXTMultimediaQTVRNodeType
{
	kOXTQTVRNodePanoramaType,
	kOXTQTVRNodeObjectType,
};

struct OXTMultimediaQTVRNode
{
	uint2 id;
	OXTMultimediaQTVRNodeType type;
};

struct OXTMultimediaQTVRHotSpot
{
	uint2 id;
	OXTMultimediaQTVRHotSpotType type;
};

//////////

// SN-2014-06-25: [[ PlatformPlayer ]]
// OXTMultimediaQTVRConstraints must follow the definitions of OXTPlatformPlayerQTVRConstraints
// SN-2014-07-03: [[ PlatformPlayer ]]
// Now having a common interface, both former and new players must have the same constraints struct
struct OXTMultimediaQTVRConstraints
{
	real4 minpan, maxpan;
	real4 mintilt, maxtilt;
	real4 minzoom, maxzoom;
};

//////////

struct OXTInterfaceTriState
{
    OXTTristate value;
};

void OXTInterfaceTriStateParse(OXTExecContext& ctxt, OXTStringRef p_input, OXTInterfaceTriState& r_output);
void OXTInterfaceTriStateFormat(OXTExecContext& ctxt, const OXTInterfaceTriState& p_input, OXTStringRef& r_output);
void OXTInterfaceTriStateFree(OXTExecContext& ctxt, OXTInterfaceTriState& p_input);

//////////

struct OXTInterfaceFieldRange
{
    uint32_t start;
    uint32_t end;
};

struct OXTInterfaceFieldRanges
{
    OXTInterfaceFieldRange *ranges;
    uindex_t count;
};

//////////

struct OXTInterfaceStackFileVersion
{
    uint4 version;
};

void OXTInterfaceStackFileVersionParse(OXTExecContext& ctxt, OXTStringRef p_input, OXTInterfaceStackFileVersion& r_output);
void OXTInterfaceStackFileVersionFormat(OXTExecContext& ctxt, const OXTInterfaceStackFileVersion& p_input, OXTStringRef& r_output);
void OXTInterfaceStackFileVersionFree(OXTExecContext& ctxt, OXTInterfaceStackFileVersion& p_input);

//////////

void OXTInterfaceTabStopsParse(OXTExecContext& ctxt, bool p_is_relative, uinteger_t* p_tabs, uindex_t p_count, uint2*& r_new_stops, uindex_t& r_new_stop_count);

//////////

enum OXTInterfaceKeyboardType : unsigned
{
    kOXTInterfaceKeyboardTypeNone,
    kOXTInterfaceKeyboardTypeDefault,
    kOXTInterfaceKeyboardTypeAlphabet,
    kOXTInterfaceKeyboardTypeNumeric,
    kOXTInterfaceKeyboardTypeDecimal,
    kOXTInterfaceKeyboardTypeNumber,
    kOXTInterfaceKeyboardTypePhone,
    kOXTInterfaceKeyboardTypeEmail,
    kOXTInterfaceKeyboardTypeUrl,
    kOXTInterfaceKeyboardTypeContact
};


enum OXTInterfaceReturnKeyType : unsigned
{
    kOXTInterfaceReturnKeyTypeNone,
    kOXTInterfaceReturnKeyTypeDefault,
    kOXTInterfaceReturnKeyTypeGo,
    kOXTInterfaceReturnKeyTypeGoogle,
    kOXTInterfaceReturnKeyTypeJoin,
    kOXTInterfaceReturnKeyTypeNext,
    kOXTInterfaceReturnKeyTypeRoute,
    kOXTInterfaceReturnKeyTypeSearch,
    kOXTInterfaceReturnKeyTypeSend,
    kOXTInterfaceReturnKeyTypeYahoo,
    kOXTInterfaceReturnKeyTypeDone,
    kOXTInterfaceReturnKeyTypeEmergencyCall
};

#endif // EXEC_INTERFACE_H

//////////
