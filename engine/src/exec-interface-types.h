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

#ifndef __OXT_EXEC_INTERFACE_TYPES__
#define __OXT_EXEC_INTERFACE_TYPES__

// How a script writes the values of the properties of stacks, cards and controls.
// (What such a value is in the engine is in exec-interface.h.)

#include "exec-types.h"

////////////////////////////////////////////////////////////////////////////////

struct OXTInterfaceLayer;

extern OXTExecCustomTypeInfo *kOXTInterfaceLayerTypeInfo;
extern OXTExecCustomTypeInfo *kOXTInterfaceShadowTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceTextAlignTypeInfo;
extern OXTExecCustomTypeInfo *kOXTInterfaceTextStyleTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceInkNamesTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceEncodingTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceListStyleTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceThemeTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceThemeControlTypeTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceScriptStatusTypeInfo;

///////////

extern OXTExecEnumTypeInfo *kOXTInterfacePlayDestinationTypeInfo;

///////////

extern OXTExecEnumTypeInfo *kOXTInterfaceStackStyleTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceCharsetTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceCompositorTypeTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceStackFullscreenModeTypeInfo;
extern OXTExecCustomTypeInfo *kOXTInterfaceDecorationTypeInfo;

///////////

extern OXTExecCustomTypeInfo *kOXTInterfaceMarginsTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceLayerModeTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceBitmapEffectSourceTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceBitmapEffectBlendModeTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceBitmapEffectFilterTypeInfo;

///////////

extern OXTExecEnumTypeInfo *kOXTInterfaceButtonStyleTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceButtonMenuModeTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceButtonIconGravityTypeInfo;
extern OXTExecSetTypeInfo *kOXTInterfaceButtonAcceleratorModifiersTypeInfo;

///////////

struct OXTInterfaceFieldTabAlignments
{
    uindex_t m_count;
    intenum_t *m_alignments;
};

extern OXTExecEnumTypeInfo *kOXTInterfaceFieldStyleTypeInfo;
extern OXTExecCustomTypeInfo *kOXTInterfaceFieldRangesTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceFieldCursorMovementTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceTextDirectionTypeInfo;
extern OXTExecCustomTypeInfo *kOXTInterfaceFieldTabAlignmentsTypeInfo;
extern OXTExecEnumTypeInfo* kOXTInterfaceKeyboardTypeTypeInfo;
extern OXTExecEnumTypeInfo* kOXTInterfaceReturnKeyTypeTypeInfo;

///////////

extern OXTExecEnumTypeInfo *kOXTInterfaceGraphicFillRuleTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceGraphicEditModeTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceGraphicCapStyleTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceGraphicJoinStyleTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceGraphicStyleTypeInfo;

extern OXTExecEnumTypeInfo *kOXTInterfaceGradientFillKindTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceGradientFillQualityTypeInfo;

///////////

extern OXTExecEnumTypeInfo *kOXTInterfaceImageResizeQualityTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceImagePaintCompressionTypeInfo;

///////////

extern OXTExecEnumTypeInfo *kOXTInterfacePlayerStatusTypeInfo;
extern OXTExecSetTypeInfo *kOXTInterfaceMediaTypesTypeInfo;
extern OXTExecCustomTypeInfo *kOXTMultimediaTrackTypeInfo;
extern OXTExecCustomTypeInfo *kOXTMultimediaQTVRConstraintsTypeInfo;
extern OXTExecCustomTypeInfo *kOXTMultimediaQTVRNodeTypeInfo;
extern OXTExecCustomTypeInfo *kOXTMultimediaQTVRHotSpotTypeInfo;

///////////

extern OXTExecEnumTypeInfo *kOXTInterfaceScrollbarStyleTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceScrollbarOrientationTypeInfo;

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_INTERFACE_TYPES__
