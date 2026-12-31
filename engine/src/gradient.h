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

#ifndef __OXT_GRADIENT__
#define __OXT_GRADIENT__

enum OXTGradientFillKind
{
	kOXTGradientKindNone,
	kOXTGradientKindLinear = 3,
	kOXTGradientKindRadial,
	kOXTGradientKindConical,
	kOXTGradientKindDiamond,
	kOXTGradientKindSpiral,
	kOXTGradientKindXY,
	kOXTGradientKindSqrtXY
};

enum OXTGradientFillQuality
{
	kOXTGradientQualityNormal,
	kOXTGradientQualityGood
};

enum OXTGradientFillProperty
{
	P_GRADIENT_FILL_TYPE,
	P_GRADIENT_FILL_RAMP,
	P_GRADIENT_FILL_ORIGIN,
	P_GRADIENT_FILL_PRIMARY_POINT,
	P_GRADIENT_FILL_SECONDARY_POINT,
	P_GRADIENT_FILL_QUALITY,
	P_GRADIENT_FILL_MIRROR,
	P_GRADIENT_FILL_REPEAT,
	P_GRADIENT_FILL_WRAP,
};

struct OXTGradientFillStop
{
	uint4 offset;
	uint4 color;
	uint4 hw_color;
	uint4 difference;
};

struct OXTGradientFill
{
	unsigned kind : 4;
	unsigned quality : 2;
	unsigned mirror : 1;
	unsigned wrap : 1;
	uint1 repeat;
	uint1 ramp_length;
	OXTPoint origin;
	OXTPoint primary;
	OXTPoint secondary;
	OXTPoint old_origin;
	OXTPoint old_primary;
	OXTPoint old_secondary;
	OXTRectangle old_rect;
	OXTGradientFillStop *ramp;
};

#define GRADIENT_HEADER_SIZE (1 + 1 + 1 + 3 * sizeof(OXTPoint))

// MM-2013-03-04: Moved from gradient.cpp into header.
#define STOP_DIFF_PRECISION 24
#define STOP_DIFF_MULT ((1 << STOP_DIFF_PRECISION) * (uint4)255)
#define STOP_INT_PRECISION 16
#define STOP_INT_MAX ((1 << STOP_INT_PRECISION) - 1)
#define STOP_INT_MIRROR_MAX ((2 << STOP_INT_PRECISION) - 1)
#define GRADIENT_ROUND_EPSILON (float)0.000005

#define GRADIENT_AA_SCALE (2)

class OXTString;
struct OXTGradientCombiner;

void OXTGradientFillInit(OXTGradientFill *&r_gradient, OXTRectangle p_rect);
void OXTGradientFillFree(OXTGradientFill *gradient);
OXTGradientFill *OXTGradientFillCopy(const OXTGradientFill *p_gradient);

bool OXTGradientFillGetProperties(OXTExecContext& ctxt, OXTGradientFill* p_gradient, OXTExecValue& r_array);
bool OXTGradientFillSetProperties(OXTExecContext& ctxt, OXTGradientFill* &x_gradient, OXTRectangle rect, OXTExecValue p_array, bool& r_dirty);
bool OXTGradientFillGetElement(OXTExecContext& ctxt, OXTGradientFill* p_gradient, OXTNameRef p_prop, OXTExecValue& r_value);
bool OXTGradientFillSetElement(OXTExecContext& ctxt, OXTGradientFill* &x_gradient, OXTNameRef p_prop, OXTRectangle rect, OXTExecValue p_value, bool& r_dirty);

Boolean OXTGradientFillRampParse(OXTGradientFillStop* &r_stops, uint1 &r_stop_count, OXTStringRef p_data);
bool OXTGradientFillRampUnparse(OXTGradientFillStop* p_stops, uint1 p_stop_count, OXTStringRef &r_data);

OXTGradientCombiner *OXTGradientFillCreateCombiner(OXTGradientFill *p_gradient, OXTRectangle &p_clip);
void OXTGradientFillUnserialize(OXTGradientFill *p_gradient, uint1 *p_data, uint4 &r_length);

IO_stat OXTGradientFillSerialize(OXTGradientFill *p_gradient, OXTObjectOutputStream& p_stream);
IO_stat OXTGradientFillUnserialize(OXTGradientFill *p_gradient, OXTObjectInputStream& p_stream);
uint4 OXTGradientFillMeasure(OXTGradientFill *p_gradient);

#endif
