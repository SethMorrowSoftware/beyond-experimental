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

////////////////////////////////////////////////////////////////////////////////

struct OXTColorVector2
{
	OXTGFloat x;
	OXTGFloat y;
};

struct OXTColorVector3
{
	OXTGFloat x;
	OXTGFloat y;
	OXTGFloat z;
};

struct OXTColorMatrix3x3
{
	OXTGFloat m[3][3];
};

inline OXTColorVector2 OXTColorVector2Make(OXTGFloat x, OXTGFloat y)
{
	OXTColorVector2 t_vector;
	t_vector.x = x;
	t_vector.y = y;
	return t_vector;
}

inline OXTColorVector3 OXTColorVector3Make(OXTGFloat x, OXTGFloat y, OXTGFloat z)
{
	OXTColorVector3 t_vector;
	t_vector.x = x;
	t_vector.y = y;
	t_vector.z = z;
	return t_vector;
}

//////////

bool OXTColorTransformLinearRGBToXYZ(const OXTColorVector2 &p_white, const OXTColorVector2 &p_red, const OXTColorVector2 &p_green, const OXTColorVector2 &p_blue,
									OXTColorVector3 &r_white, OXTColorMatrix3x3 &r_matrix);

////////////////////////////////////////////////////////////////////////////////
