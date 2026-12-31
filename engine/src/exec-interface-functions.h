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

#ifndef __OXT_EXEC_INTERFACE_FUNCTIONS__
#define __OXT_EXEC_INTERFACE_FUNCTIONS__

// Stacks, cards and controls, the selection, menus, the screen and the mouse. (The
// values of their properties are in exec-interface.h and exec-interface-types.h.)

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

struct OXTInterfaceBackdrop;
struct OXTInterfaceNamedColor;
struct OXTInterfaceImagePaletteSettings;
struct OXTInterfaceVisualEffect;
struct OXTInterfaceVisualEffectArgument;
struct OXTInterfaceStackFileVersion;

extern OXTExecCustomTypeInfo *kOXTInterfaceNamedColorTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfacePaintCompressionTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceLookAndFeelTypeInfo;
extern OXTExecCustomTypeInfo *kOXTInterfaceBackdropTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceProcessTypeTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceSelectionModeTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceWindowPositionTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceWindowAlignmentTypeInfo;
extern OXTExecCustomTypeInfo *kOXTInterfacePaletteSettingsTypeInfo;
extern OXTExecCustomTypeInfo *kOXTInterfaceVisualEffectTypeInfo;
extern OXTExecCustomTypeInfo *kOXTInterfaceVisualEffectArgumentTypeInfo;
extern OXTExecCustomTypeInfo *kOXTInterfaceButtonIconTypeInfo;
extern OXTExecCustomTypeInfo *kOXTInterfaceTriStateTypeInfo;
extern OXTExecCustomTypeInfo *kOXTInterfaceStackFileVersionTypeInfo;
extern OXTExecEnumTypeInfo *kOXTInterfaceSystemAppearanceTypeInfo;

// The settings of interface-settings.h, as an engine that has not begun has them
void OXTInterfaceInitializeSettings(void);
void OXTInterfaceInitialize(OXTExecContext& ctxt);
void OXTInterfaceFinalize(OXTExecContext& ctxt);

// What "reset paint" makes of the paint tools' settings, which is not all as they
// begin. It leaves the angles, the roundRadius and the dashes as they are
void OXTInterfaceResetPaintToolSettings(void);

void OXTInterfaceImagePaletteSettingsFree(OXTExecContext& ctxt, OXTInterfaceImagePaletteSettings& p_settings);
void OXTInterfaceVisualEffectFree(OXTExecContext& ctxt, OXTInterfaceVisualEffect& p_effect);
void OXTInterfaceVisualEffectArgumentFree(OXTExecContext& ctxt, OXTInterfaceVisualEffectArgument& p_arg);

bool OXTInterfaceTryToResolveObject(OXTExecContext& ctxt, OXTStringRef long_id, OXTObjectPtr& r_object);

void OXTInterfaceMakeCustomImagePaletteSettings(OXTExecContext& ctxt, OXTColor *colors, uindex_t color_count, OXTInterfaceImagePaletteSettings& r_settings);
void OXTInterfaceMakeOptimalImagePaletteSettings(OXTExecContext& ctxt, integer_t *count, OXTInterfaceImagePaletteSettings& r_settings);
void OXTInterfaceMakeWebSafeImagePaletteSettings(OXTExecContext& ctxt, OXTInterfaceImagePaletteSettings& r_settings);

void OXTInterfaceMakeVisualEffect(OXTExecContext& ctxt, OXTStringRef name, OXTStringRef sound, OXTInterfaceVisualEffectArgument *effect_args, uindex_t count, Visual_effects type, Visual_effects direction, Visual_effects speed, Visual_effects image, OXTInterfaceVisualEffect& r_effect);
void OXTInterfaceMakeVisualEffectArgument(OXTExecContext& ctxt, OXTStringRef p_value, OXTStringRef p_key, bool p_has_id, OXTInterfaceVisualEffectArgument& r_arg);

void OXTInterfaceEvalScreenColors(OXTExecContext& ctxt, real64_t& r_colors);
void OXTInterfaceEvalScreenDepth(OXTExecContext& ctxt, integer_t& r_depth);
void OXTInterfaceEvalScreenName(OXTExecContext& ctxt, OXTNameRef& r_name);
void OXTInterfaceEvalScreenRect(OXTExecContext& ctxt, bool p_working, bool p_plural, bool p_effective, OXTStringRef& r_string);

void OXTInterfaceEvalScreenLoc(OXTExecContext& ctxt, OXTStringRef& r_string);

void OXTInterfaceEvalClickH(OXTExecContext& ctxt, integer_t& r_value);
void OXTInterfaceEvalClickV(OXTExecContext& ctxt, integer_t& r_value);
void OXTInterfaceEvalClickLoc(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalClickChar(OXTExecContext& ctxt, OXTStringRef& r_result);
void OXTInterfaceEvalClickText(OXTExecContext& ctxt, OXTStringRef& r_result);
void OXTInterfaceEvalClickCharChunk(OXTExecContext& ctxt, OXTStringRef& r_result);
void OXTInterfaceEvalClickChunk(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalClickLine(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalClickField(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalClickStack(OXTExecContext& ctxt, OXTStringRef& r_string);

void OXTInterfaceEvalMouse(OXTExecContext& ctxt, integer_t p_which, OXTNameRef& r_result);
void OXTInterfaceEvalMouseClick(OXTExecContext& ctxt, bool& r_bool);
void OXTInterfaceEvalMouseColor(OXTExecContext& ctxt, OXTColor& r_color);

void OXTInterfaceEvalMouseH(OXTExecContext& ctxt, integer_t& r_value);
void OXTInterfaceEvalMouseV(OXTExecContext& ctxt, integer_t& r_value);
void OXTInterfaceEvalMouseLoc(OXTExecContext& ctxt, OXTStringRef& r_loc);
void OXTInterfaceEvalMouseChar(OXTExecContext& ctxt, OXTStringRef& r_result);
void OXTInterfaceEvalMouseText(OXTExecContext& ctxt, OXTStringRef& r_result);
void OXTInterfaceEvalMouseCharChunk(OXTExecContext& ctxt, OXTStringRef& r_result);
void OXTInterfaceEvalMouseChunk(OXTExecContext& ctxt, OXTStringRef& r_result);
void OXTInterfaceEvalMouseLine(OXTExecContext& ctxt, OXTStringRef& r_result);
void OXTInterfaceEvalMouseControl(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalMouseStack(OXTExecContext& ctxt, OXTStringRef& r_string);

void OXTInterfaceEvalFoundText(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalFoundField(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalFoundChunk(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalFoundLine(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalFoundLoc(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalFoundField(OXTExecContext& ctxt, OXTStringRef& r_string);

void OXTInterfaceEvalSelectedText(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalSelectedTextOf(OXTExecContext& ctxt, OXTObjectPtr p_target, OXTStringRef& r_string);
void OXTInterfaceEvalSelectedChunk(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalSelectedChunkOf(OXTExecContext& ctxt, OXTObjectPtr p_target, OXTStringRef& r_string);
void OXTInterfaceEvalSelectedLine(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalSelectedLineOf(OXTExecContext& ctxt, OXTObjectPtr p_target, OXTStringRef& r_string);
void OXTInterfaceEvalSelectedLoc(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalSelectedLocOf(OXTExecContext& ctxt, OXTObjectPtr p_target, OXTStringRef& r_string);

void OXTInterfaceEvalSelectedField(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalSelectedImage(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalSelectedObject(OXTExecContext& ctxt, OXTStringRef& r_string);

void OXTInterfaceEvalCapsLockKey(OXTExecContext& ctxt, OXTNameRef& r_result);
void OXTInterfaceEvalCommandKey(OXTExecContext& ctxt, OXTNameRef& r_result);
void OXTInterfaceEvalControlKey(OXTExecContext& ctxt, OXTNameRef& r_result);
void OXTInterfaceEvalOptionKey(OXTExecContext& ctxt, OXTNameRef& r_result);
void OXTInterfaceEvalShiftKey(OXTExecContext& ctxt, OXTNameRef& r_result);
void OXTInterfaceEvalEventCapsLockKey(OXTExecContext& ctxt, OXTNameRef& r_result);
void OXTInterfaceEvalEventCommandKey(OXTExecContext& ctxt, OXTNameRef& r_result);
void OXTInterfaceEvalEventControlKey(OXTExecContext& ctxt, OXTNameRef& r_result);
void OXTInterfaceEvalEventOptionKey(OXTExecContext& ctxt, OXTNameRef& r_result);
void OXTInterfaceEvalEventShiftKey(OXTExecContext& ctxt, OXTNameRef& r_result);
void OXTInterfaceEvalKeysDown(OXTExecContext& ctxt, OXTStringRef& r_string);

void OXTInterfaceEvalMainStacks(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalOpenStacks(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalStacks(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalTopStack(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalTopStackOf(OXTExecContext& ctxt, integer_t p_stack_number, OXTStringRef& r_string);

void OXTInterfaceEvalFocusedObject(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalColorNames(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalFlushEvents(OXTExecContext& ctxt, OXTNameRef p_name, OXTStringRef& r_string);
void OXTInterfaceEvalGlobalLoc(OXTExecContext& ctxt, OXTPoint point, OXTPoint& r_global_point);
void OXTInterfaceEvalLocalLoc(OXTExecContext& ctxt, OXTPoint point, OXTPoint& r_local_point);
void OXTInterfaceEvalMovingControls(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTInterfaceEvalWaitDepth(OXTExecContext& ctxt, integer_t& r_depth);

void OXTInterfaceEvalIntersect(OXTExecContext& ctxt, OXTObjectPtr p_object_a, OXTObjectPtr p_object_b, bool& r_intersect);
void OXTInterfaceEvalIntersectWithThreshold(OXTExecContext& ctxt, OXTObjectPtr p_object_a, OXTObjectPtr p_object_b, OXTStringRef p_threshold, bool& r_intersect);
void OXTInterfaceEvalWithin(OXTExecContext& ctxt, OXTObjectPtr p_object, OXTPoint p_point, bool& r_within);

void OXTInterfaceEvalThereIsAnObject(OXTExecContext& ctxt, OXTChunk *p_object, bool& r_exists);
void OXTInterfaceEvalThereIsNotAnObject(OXTExecContext& ctxt, OXTChunk *p_object, bool& r_not_exists);

void OXTInterfaceEvalControlAtLoc(OXTExecContext& ctxt, OXTPoint p_location, OXTStringRef& r_control);
void OXTInterfaceEvalControlAtScreenLoc(OXTExecContext& ctxt, OXTPoint p_location, OXTStringRef& r_control);

void OXTInterfaceExecBeep(OXTExecContext& ctxt, integer_t p_count);
void OXTInterfaceExecClickCmd(OXTExecContext& ctxt, uint2 p_button, OXTPoint p_location, uint2 p_modifiers);

void OXTInterfaceExecCloseStack(OXTExecContext& ctxt, OXTStack *p_target);
void OXTInterfaceExecCloseDefaultStack(OXTExecContext& ctxt);

void OXTInterfaceExecDrag(OXTExecContext& ctxt, uint2 p_which, OXTPoint p_start, OXTPoint p_end, uint2 p_modifiers);

void OXTInterfaceExecFocusOnNothing(OXTExecContext &ctxt);
void OXTInterfaceExecFocusOn(OXTExecContext &ctxt, OXTObject *p_object);

void OXTInterfaceExecGrab(OXTExecContext &ctxt, OXTControl *control);

void OXTInterfaceExecGroupControls(OXTExecContext& ctxt, OXTObjectPtr *p_controls, uindex_t p_control_count);
void OXTInterfaceExecGroupSelection(OXTExecContext& ctxt);

void OXTInterfaceExecPopToLast(OXTExecContext& ctxt);
void OXTInterfaceExecPop(OXTExecContext& ctxt, OXTStringRef& r_element);
void OXTInterfaceExecPushRecentCard(OXTExecContext& ctxt);
void OXTInterfaceExecPushCurrentCard(OXTExecContext& ctxt);
void OXTInterfaceExecPushCard(OXTExecContext& ctxt, OXTCard *p_target);

void OXTInterfaceExecPlaceGroupOnCard(OXTExecContext& ctxt, OXTObject *p_group, OXTCard *p_target);
void OXTInterfaceExecRemoveGroupFromCard(OXTExecContext& ctxt, OXTObjectPtr p_group, OXTCard *p_target);
void OXTInterfaceExecResetCursors(OXTExecContext& ctxt);
void OXTInterfaceExecResetTemplate(OXTExecContext& ctxt, Reset_type type);

void OXTInterfaceExecRevert(OXTExecContext& ctxt);
void OXTInterfaceExecRevertStack(OXTExecContext& ctxt, OXTObject *p_stack);

void OXTInterfaceExecSelectEmpty(OXTExecContext& ctxt);
void OXTInterfaceExecSelectAllTextOfField(OXTExecContext& ctxt, OXTObjectPtr target);
void OXTInterfaceExecSelectAllTextOfButton(OXTExecContext& ctxt, OXTObjectPtr target);
void OXTInterfaceExecSelectTextOfField(OXTExecContext& ctxt, Preposition_type preposition, OXTObjectChunkPtr target);
void OXTInterfaceExecSelectTextOfButton(OXTExecContext& ctxt, Preposition_type preposition, OXTObjectChunkPtr target);
void OXTInterfaceExecSelectObjects(OXTExecContext& ctxt, OXTObjectPtr *p_controls, uindex_t p_control_count);

void OXTInterfaceExecStartEditingGroup(OXTExecContext& ctxt, OXTGroup *p_target);

void OXTInterfaceExecStopEditingDefaultStack(OXTExecContext& ctxt);
void OXTInterfaceExecStopEditingGroup(OXTExecContext& ctxt, OXTGroup *p_target);
void OXTInterfaceExecStopMovingObject(OXTExecContext& ctxt, OXTObject *p_target);

void OXTInterfaceExecType(OXTExecContext& ctxt, OXTStringRef p_typing, uint2 p_modifiers);

void OXTInterfaceExecUndo(OXTExecContext& ctxt);

void OXTInterfaceExecUngroupObject(OXTExecContext& ctxt, OXTObject *p_group);
void OXTInterfaceExecUngroupSelection(OXTExecContext& ctxt);

void OXTInterfaceExecCopyObjectsToContainer(OXTExecContext& ctxt, OXTObjectPtr *p_targets, uindex_t p_target_count, OXTObjectPtr p_destination);
void OXTInterfaceExecCutObjectsToContainer(OXTExecContext& ctxt, OXTObjectPtr *p_targets, uindex_t p_target_count, OXTObjectPtr p_destination);

void OXTInterfaceExecDelete(OXTExecContext& ctxt);
void OXTInterfaceExecDeleteObjects(OXTExecContext& ctxt, OXTObjectPtr *objects, uindex_t object_count);
void OXTInterfaceExecDeleteObjectChunks(OXTExecContext& ctxt, OXTObjectChunkPtr *chunks, uindex_t chunk_count);

void OXTInterfaceExecDisableChunkOfButton(OXTExecContext& ctxt, OXTObjectChunkPtr p_targets);
void OXTInterfaceExecEnableChunkOfButton(OXTExecContext& ctxt, OXTObjectChunkPtr p_targets);
void OXTInterfaceExecUnhiliteChunkOfButton(OXTExecContext& ctxt, OXTObjectChunkPtr p_targets);
void OXTInterfaceExecHiliteChunkOfButton(OXTExecContext& ctxt, OXTObjectChunkPtr p_targets);

void OXTInterfaceExecDisableObject(OXTExecContext& ctxt, OXTObjectPtr p_targets);
void OXTInterfaceExecEnableObject(OXTExecContext& ctxt, OXTObjectPtr p_targets);
void OXTInterfaceExecUnhiliteObject(OXTExecContext& ctxt, OXTObjectPtr p_targets);
void OXTInterfaceExecHiliteObject(OXTExecContext& ctxt, OXTObjectPtr p_targets);

void OXTInterfaceExecSaveStack(OXTExecContext& ctxt, OXTStack *p_target);
void OXTInterfaceExecSaveStackWithVersion(OXTExecContext & ctxt, OXTStack *p_target, OXTStringRef p_version);
void OXTInterfaceExecSaveStackWithNewestVersion(OXTExecContext & ctxt, OXTStack *p_target);
void OXTInterfaceExecSaveStackAs(OXTExecContext& ctxt, OXTStack *p_target, OXTStringRef p_new_filename);
void OXTInterfaceExecSaveStackAsWithVersion(OXTExecContext& ctxt, OXTStack *p_target, OXTStringRef p_new_filename, OXTStringRef p_version);
void OXTInterfaceExecSaveStackAsWithNewestVersion(OXTExecContext& ctxt, OXTStack *p_target, OXTStringRef p_new_filename);

void OXTInterfaceExecMoveObjectBetween(OXTExecContext& ctxt, OXTObject *p_target, OXTPoint p_from, OXTPoint p_to, double p_duration, int p_units, bool p_wait, bool p_dispatch);
void OXTInterfaceExecMoveObjectAlong(OXTExecContext& ctxt, OXTObject *p_target, OXTPoint *p_motion, uindex_t p_motion_count, bool p_is_relative, double p_duration, int p_units, bool p_wait, bool p_dispatch);

void OXTInterfaceExecHideGroups(OXTExecContext& ctxt);
void OXTInterfaceExecHideObject(OXTExecContext& ctxt, OXTObjectPtr p_target);
void OXTInterfaceExecHideObjectWithEffect(OXTExecContext& ctxt, OXTObjectPtr p_target, OXTVisualEffect *p_effect);
void OXTInterfaceExecHideMenuBar(OXTExecContext& ctxt);
void OXTInterfaceExecHideTaskBar(OXTExecContext& ctxt);

void OXTInterfaceExecShowGroups(OXTExecContext& ctxt);
void OXTInterfaceExecShowAllCards(OXTExecContext& ctxt);
void OXTInterfaceExecShowMarkedCards(OXTExecContext& ctxt);
void OXTInterfaceExecShowCards(OXTExecContext& ctxt, uint2 p_count);
void OXTInterfaceExecShowObject(OXTExecContext& ctxt, OXTObjectPtr p_target, OXTPoint *p_at);
void OXTInterfaceExecShowObjectWithEffect(OXTExecContext& ctxt, OXTObjectPtr p_target, OXTPoint *p_at, OXTVisualEffect *p_effect);
void OXTInterfaceExecShowMenuBar(OXTExecContext& ctxt);
void OXTInterfaceExecShowTaskBar(OXTExecContext& ctxt);

void OXTInterfaceExecPopupWidget(OXTExecContext &ctxt, OXTNameRef p_kind, OXTPoint *p_at, OXTArrayRef p_properties);
void OXTInterfaceExecPopupButton(OXTExecContext& ctxt, OXTButton *p_target, OXTPoint *p_at);
void OXTInterfaceExecDrawerStack(OXTExecContext& ctxt, OXTStack *p_target, OXTNameRef parent, bool p_parent_is_thisstack, int p_at, int p_aligned);
void OXTInterfaceExecDrawerStackByName(OXTExecContext& ctxt, OXTNameRef p_target, OXTNameRef parent, bool p_parent_is_thisstack, int p_at, int p_aligned);
void OXTInterfaceExecDrawerStackLegacy(OXTExecContext& ctxt, OXTStack *p_target, OXTNameRef parent, bool p_parent_is_thisstack, intenum_t p_at, intenum_t p_aligned);
void OXTInterfaceExecDrawerStackByNameLegacy(OXTExecContext& ctxt, OXTNameRef p_target, OXTNameRef parent, bool p_parent_is_thisstack, intenum_t p_at, intenum_t p_aligned);
void OXTInterfaceExecSheetStack(OXTExecContext& ctxt, OXTStack *p_target, OXTNameRef parent, bool p_parent_is_thisstack);
void OXTInterfaceExecSheetStackByName(OXTExecContext& ctxt, OXTNameRef p_target, OXTNameRef parent, bool p_parent_is_thisstack);
void OXTInterfaceExecOpenStack(OXTExecContext& ctxt, OXTStack *p_target, int p_mode);
void OXTInterfaceExecOpenStackByName(OXTExecContext& ctxt, OXTNameRef p_target, int p_mode);
void OXTInterfaceExecPopupStack(OXTExecContext& ctxt, OXTStack *p_target, OXTPoint *p_at, int p_mode);
void OXTInterfaceExecPopupStackByName(OXTExecContext& ctxt, OXTNameRef p_target, OXTPoint *p_at, int p_mode);

void OXTInterfaceExecCreateStack(OXTExecContext& ctxt, OXTStack *p_owner, OXTStringRef p_new_name, bool p_force_invisible);
void OXTInterfaceExecCreateScriptOnlyStack(OXTExecContext& ctxt, OXTStringRef p_new_name);
void OXTInterfaceExecCreateStackWithGroup(OXTExecContext& ctxt, OXTGroup *p_group_to_copy, OXTStringRef p_new_name, bool p_force_invisible);
void OXTInterfaceExecCreateCard(OXTExecContext& ctxt, OXTStringRef p_new_name, OXTStack *p_parent, bool p_force_invisible);
void OXTInterfaceExecCreateControl(OXTExecContext& ctxt, OXTStringRef p_new_name, int p_type, OXTObject *p_container, bool p_force_invisible);
void OXTInterfaceExecCreateWidget(OXTExecContext& ctxt, OXTStringRef p_new_name, OXTNameRef p_kind, OXTObject *p_container, bool p_force_invisible);

void OXTInterfaceExecClone(OXTExecContext& ctxt, OXTObject *p_target, OXTStringRef p_new_name, bool p_force_invisible);

void OXTInterfaceExecFind(OXTExecContext& ctxt, int p_mode, OXTStringRef p_needle, OXTChunk *p_target);

void OXTInterfaceExecPutIntoObject(OXTExecContext& ctxt, OXTStringRef value, int where, OXTObjectChunkPtr target);
void OXTInterfaceExecPutIntoObject(OXTExecContext& ctxt, OXTExecValue value, int where, OXTObjectChunkPtr target);
void OXTInterfaceExecPutIntoField(OXTExecContext& ctxt, OXTStringRef value, int where, OXTObjectChunkPtr target);
void OXTInterfaceExecPutUnicodeIntoField(OXTExecContext& ctxt, OXTDataRef p_data, int p_where, OXTObjectChunkPtr p_chunk);

void OXTInterfaceExecLockCursor(OXTExecContext& ctxt);
void OXTInterfaceExecLockMenus(OXTExecContext& ctxt);
void OXTInterfaceExecLockMoves(OXTExecContext& ctxt);
void OXTInterfaceExecLockRecent(OXTExecContext& ctxt);
void OXTInterfaceExecLockScreen(OXTExecContext& ctxt);
void OXTInterfaceExecLockScreenForEffect(OXTExecContext& ctxt, OXTRectangle *region);

void OXTInterfaceExecUnlockCursor(OXTExecContext& ctxt);
void OXTInterfaceExecUnlockMenus(OXTExecContext& ctxt);
void OXTInterfaceExecUnlockMoves(OXTExecContext& ctxt);
void OXTInterfaceExecUnlockRecent(OXTExecContext& ctxt);
void OXTInterfaceExecUnlockScreen(OXTExecContext& ctxt);
void OXTInterfaceExecUnlockScreenWithEffect(OXTExecContext& ctxt, OXTVisualEffect *region);

void OXTInterfaceExecImportSnapshotOfScreen(OXTExecContext& ctxt, OXTRectangle *p_region, OXTPoint *p_at_size);
void OXTInterfaceExecImportSnapshotOfStack(OXTExecContext& ctxt, OXTStringRef p_stack, OXTStringRef p_display, OXTRectangle *p_region, OXTPoint *p_at_size);
void OXTInterfaceExecImportSnapshotOfObject(OXTExecContext& ctxt, OXTObject *p_target, OXTRectangle *p_region, bool p_with_effects, OXTPoint *p_at_size);
void OXTInterfaceExecImportAudioClip(OXTExecContext& ctxt, OXTStringRef p_filename);
void OXTInterfaceExecImportVideoClip(OXTExecContext& ctxt, OXTStringRef p_filename);
void OXTInterfaceExecImportImage(OXTExecContext& ctxt, OXTStringRef p_filename, OXTStringRef p_mask_filename, OXTObject *p_container);
void OXTInterfaceExecImportObjectFromArray(OXTExecContext& ctxt, OXTArrayRef p_array, OXTObject *p_container);

void OXTInterfaceExecExportSnapshotOfScreen(OXTExecContext& ctxt, OXTRectangle *p_region, OXTPoint *p_size, int format, OXTInterfaceImagePaletteSettings *p_palette, OXTImageMetadata* p_metadata, OXTDataRef &r_data);
void OXTInterfaceExecExportSnapshotOfScreenToFile(OXTExecContext& ctxt, OXTRectangle *p_region, OXTPoint *p_size, int format, OXTInterfaceImagePaletteSettings *p_palette, OXTImageMetadata* p_metadata, OXTStringRef p_filename, OXTStringRef p_mask_filename);
void OXTInterfaceExecExportSnapshotOfStack(OXTExecContext& ctxt, OXTStringRef p_stack, OXTStringRef p_display, OXTRectangle *p_region, OXTPoint *p_size, int format, OXTInterfaceImagePaletteSettings *p_palette, OXTImageMetadata* p_metadata, OXTDataRef &r_data);
void OXTInterfaceExecExportSnapshotOfStackToFile(OXTExecContext& ctxt, OXTStringRef p_stack, OXTStringRef p_display, OXTRectangle *p_region, OXTPoint *p_size, int format, OXTInterfaceImagePaletteSettings *p_palette, OXTImageMetadata* p_metadata, OXTStringRef p_filename, OXTStringRef p_mask_filename);
void OXTInterfaceExecExportSnapshotOfObject(OXTExecContext& ctxt, OXTObject *p_target, OXTRectangle *p_region, bool p_with_effects, OXTPoint *p_at_size, int format, OXTInterfaceImagePaletteSettings *p_palette, OXTImageMetadata* p_metadata, OXTDataRef &r_data);
void OXTInterfaceExecExportSnapshotOfObjectToFile(OXTExecContext& ctxt, OXTObject *p_target, OXTRectangle *p_region, bool p_with_effects, OXTPoint *p_at_size, int format, OXTInterfaceImagePaletteSettings *p_palette, OXTImageMetadata* p_metadata, OXTStringRef p_filename, OXTStringRef p_mask_filename);
void OXTInterfaceExecExportImage(OXTExecContext& ctxt, OXTImage *p_target, int p_format, OXTInterfaceImagePaletteSettings *p_palette, OXTImageMetadata* p_metadata, OXTDataRef &r_data);
void OXTInterfaceExecExportImageToFile(OXTExecContext& ctxt, OXTImage *p_target, int p_format, OXTInterfaceImagePaletteSettings *p_palette, OXTImageMetadata* p_metadata, OXTStringRef p_filename, OXTStringRef p_mask_filename);
void OXTInterfaceExecExportObjectToArray(OXTExecContext& ctxt, OXTObject *p_container, OXTArrayRef& r_array);

void OXTInterfaceExecSortCardsOfStack(OXTExecContext &ctxt, OXTStack *p_target, bool p_ascending, int p_format, OXTExpression *p_by, bool p_only_marked);
void OXTInterfaceExecSortField(OXTExecContext &ctxt, OXTObjectPtr p_target, int p_chunk_type, bool p_ascending, int p_format, OXTExpression *p_by);
void OXTInterfaceExecReplaceInField(OXTExecContext& ctxt, OXTStringRef p_pattern, OXTStringRef p_replacement, OXTObjectChunkPtr& p_container, bool p_preserve_styles);

void OXTInterfaceExecChooseTool(OXTExecContext& ctxt, OXTStringRef p_input, int p_tool);

enum OXTInterfaceExecGoVisibility
{
	kOXTInterfaceExecGoVisibilityImplicit,
	kOXTInterfaceExecGoVisibilityExplicitVisible,
	kOXTInterfaceExecGoVisibilityExplicitInvisible
};
void OXTInterfaceExecGoCardAsMode(OXTExecContext& ctxt, OXTCard *p_card, int p_mode, OXTInterfaceExecGoVisibility p_visibility_type, bool p_this_stack);
void OXTInterfaceExecGoCardInWindow(OXTExecContext& ctxt, OXTCard *p_card, OXTStringRef p_window, OXTInterfaceExecGoVisibility p_visibility_type, bool p_this_stack);
void OXTInterfaceExecGoRecentCard(OXTExecContext& ctxt);
void OXTInterfaceExecGoCardRelative(OXTExecContext& ctxt, bool p_forward, real8 p_amount);
void OXTInterfaceExecGoCardEnd(OXTExecContext& ctxt, bool p_is_start);
void OXTInterfaceExecGoHome(OXTExecContext& ctxt, OXTCard *p_card);

void OXTInterfaceExecVisualEffect(OXTExecContext& ctxt, OXTInterfaceVisualEffect p_effect);

void OXTInterfaceGetDialogData(OXTExecContext& ctxt, OXTValueRef& r_value);
void OXTInterfaceSetDialogData(OXTExecContext& ctxt, OXTValueRef p_value);

void OXTInterfaceGetLookAndFeel(OXTExecContext& ctxt, intenum_t& r_value);
void OXTInterfaceSetLookAndFeel(OXTExecContext& ctxt, intenum_t p_value);
void OXTInterfaceGetScreenMouseLoc(OXTExecContext& ctxt, OXTPoint& r_value);
void OXTInterfaceSetScreenMouseLoc(OXTExecContext& ctxt, OXTPoint p_value);

void OXTInterfaceGetBackdrop(OXTExecContext& ctxt, OXTInterfaceBackdrop& r_backdrop);
void OXTInterfaceSetBackdrop(OXTExecContext& ctxt, const OXTInterfaceBackdrop& p_backdrop);
void OXTInterfaceGetBufferImages(OXTExecContext& ctxt, bool &r_value);
void OXTInterfaceSetBufferImages(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetSystemFileSelector(OXTExecContext& ctxt, bool &r_value);
void OXTInterfaceSetSystemFileSelector(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetSystemColorSelector(OXTExecContext& ctxt, bool &r_value);
void OXTInterfaceSetSystemColorSelector(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetSystemPrintSelector(OXTExecContext& ctxt, bool &r_value);
void OXTInterfaceSetSystemPrintSelector(OXTExecContext& ctxt, bool p_value);

void OXTInterfaceGetPaintCompression(OXTExecContext& ctxt, intenum_t& r_value);
void OXTInterfaceSetPaintCompression(OXTExecContext& ctxt, intenum_t value);

void OXTInterfaceGetBrushBackColor(OXTExecContext& ctxt, OXTValueRef& r_color);
void OXTInterfaceSetBrushBackColor(OXTExecContext& ctxt, OXTValueRef color);
void OXTInterfaceGetPenBackColor(OXTExecContext& ctxt, OXTValueRef& r_color);
void OXTInterfaceSetPenBackColor(OXTExecContext& ctxt, OXTValueRef color);
void OXTInterfaceGetBrushColor(OXTExecContext& ctxt, OXTInterfaceNamedColor& r_color);
void OXTInterfaceSetBrushColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& color);
void OXTInterfaceGetPenColor(OXTExecContext& ctxt, OXTInterfaceNamedColor& r_color);
void OXTInterfaceSetPenColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& color);
void OXTInterfaceGetBrushPattern(OXTExecContext& ctxt, uinteger_t*& r_pattern);
void OXTInterfaceSetBrushPattern(OXTExecContext& ctxt, uinteger_t* pattern);
void OXTInterfaceGetPenPattern(OXTExecContext& ctxt, uinteger_t*& r_pattern);
void OXTInterfaceSetPenPattern(OXTExecContext& ctxt, uinteger_t* pattern);
void OXTInterfaceGetFilled(OXTExecContext& ctxt, bool& r_filled);
void OXTInterfaceSetFilled(OXTExecContext& ctxt, bool filled);
void OXTInterfaceGetPolySides(OXTExecContext& ctxt, uinteger_t& r_sides);
void OXTInterfaceSetPolySides(OXTExecContext& ctxt, uinteger_t sides);
void OXTInterfaceGetLineSize(OXTExecContext& ctxt, uinteger_t& r_size);
void OXTInterfaceSetLineSize(OXTExecContext& ctxt, uinteger_t size);
void OXTInterfaceGetRoundRadius(OXTExecContext& ctxt, uinteger_t& r_radius);
void OXTInterfaceSetRoundRadius(OXTExecContext& ctxt, uinteger_t radius);
void OXTInterfaceGetStartAngle(OXTExecContext& ctxt, uinteger_t& r_radius);
void OXTInterfaceSetStartAngle(OXTExecContext& ctxt, uinteger_t radius);
void OXTInterfaceGetArcAngle(OXTExecContext& ctxt, uinteger_t& r_radius);
void OXTInterfaceSetArcAngle(OXTExecContext& ctxt, uinteger_t radius);
void OXTInterfaceGetRoundEnds(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetRoundEnds(OXTExecContext& ctxt, bool value);
void OXTInterfaceGetDashes(OXTExecContext& ctxt, uindex_t& r_count, uinteger_t*& r_points);
void OXTInterfaceSetDashes(OXTExecContext& ctxt, uindex_t p_count, uinteger_t* p_points);

void OXTInterfaceGetRecentCards(OXTExecContext& ctxt, OXTStringRef& r_cards);
void OXTInterfaceGetRecentNames(OXTExecContext& ctxt, OXTStringRef& r_names);

void OXTInterfaceGetEditBackground(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetEditBackground(OXTExecContext& ctxt, bool value);

void OXTInterfaceGetLockScreen(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetLockScreen(OXTExecContext& ctxt, bool value);

void OXTInterfaceGetAccentColor(OXTExecContext& ctxt, OXTInterfaceNamedColor& r_color);
void OXTInterfaceSetAccentColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& color);
void OXTInterfaceGetHiliteColor(OXTExecContext& ctxt, OXTInterfaceNamedColor& r_color);
void OXTInterfaceSetHiliteColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& color);
void OXTInterfaceGetLinkColor(OXTExecContext& ctxt, OXTInterfaceNamedColor& r_color);
void OXTInterfaceSetLinkColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& color);
void OXTInterfaceGetLinkHiliteColor(OXTExecContext& ctxt, OXTInterfaceNamedColor& r_color);
void OXTInterfaceSetLinkHiliteColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& color);
void OXTInterfaceGetLinkVisitedColor(OXTExecContext& ctxt, OXTInterfaceNamedColor& r_color);
void OXTInterfaceSetLinkVisitedColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& color);
void OXTInterfaceGetUnderlineLinks(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetUnderlineLinks(OXTExecContext& ctxt, bool value);

void OXTInterfaceGetSelectGroupedControls(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetSelectGroupedControls(OXTExecContext& ctxt, bool value);

void OXTInterfaceGetIcon(OXTExecContext& ctxt, uinteger_t& r_icon);
void OXTInterfaceSetIcon(OXTExecContext& ctxt, uinteger_t icon);

void OXTInterfaceGetAllowInlineInput(OXTExecContext& ctxt, bool &r_value);
void OXTInterfaceSetAllowInlineInput(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetDragDelta(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetDragDelta(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetStackFileType(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTInterfaceSetStackFileType(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTInterfaceGetStackFileVersion(OXTExecContext& ctxt, OXTInterfaceStackFileVersion& r_value);
void OXTInterfaceSetStackFileVersion(OXTExecContext& ctxt, const OXTInterfaceStackFileVersion& p_value);

void OXTInterfaceGetIconMenu(OXTExecContext& ctxt, OXTStringRef& r_menu);
void OXTInterfaceSetIconMenu(OXTExecContext& ctxt, OXTStringRef menu);
void OXTInterfaceGetStatusIcon(OXTExecContext& ctxt, uinteger_t& r_icon);
void OXTInterfaceSetStatusIcon(OXTExecContext& ctxt, uinteger_t icon);
void OXTInterfaceGetStatusIconToolTip(OXTExecContext& ctxt, OXTStringRef& r_tooltip);
void OXTInterfaceSetStatusIconToolTip(OXTExecContext& ctxt, OXTStringRef tooltip);
void OXTInterfaceGetStatusIconMenu(OXTExecContext& ctxt, OXTStringRef& r_icon_menu);
void OXTInterfaceSetStatusIconMenu(OXTExecContext& ctxt, OXTStringRef icon_menu);

void OXTInterfaceGetProcessType(OXTExecContext& ctxt, intenum_t& r_value);
void OXTInterfaceSetProcessType(OXTExecContext& ctxt, intenum_t value);
void OXTInterfaceGetShowInvisibles(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetShowInvisibles(OXTExecContext& ctxt, bool p_value);

// SN-2015-07-29: [[ Bug 15649 ]] The cursor can be empty - it is optional
void OXTInterfaceGetCursor(OXTExecContext& ctxt, uinteger_t *&r_value);
void OXTInterfaceSetCursor(OXTExecContext& ctxt, uinteger_t* p_value);
void OXTInterfaceGetDefaultCursor(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetDefaultCursor(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetDefaultStack(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTInterfaceSetDefaultStack(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTInterfaceGetDefaultMenubar(OXTExecContext& ctxt, OXTNameRef& r_value);
void OXTInterfaceSetDefaultMenubar(OXTExecContext& ctxt, OXTNameRef p_value);
void OXTInterfaceGetDragSpeed(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetDragSpeed(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetMoveSpeed(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetMoveSpeed(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetLockCursor(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetLockCursor(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetLockErrors(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetLockErrors(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetLockMenus(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetLockMenus(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetLockMessages(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetLockMessages(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetLockMoves(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetLockMoves(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetLockRecent(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetLockRecent(OXTExecContext& ctxt, bool p_value);

void OXTInterfaceGetIdleRate(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetIdleRate(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetIdleTicks(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetIdleTicks(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetBlinkRate(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetBlinkRate(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetRepeatRate(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetRepeatRate(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetRepeatDelay(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetRepeatDelay(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetTypeRate(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetTypeRate(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetSyncRate(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetSyncRate(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetEffectRate(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetEffectRate(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetDoubleDelta(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetDoubleDelta(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetDoubleTime(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetDoubleTime(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetTooltipDelay(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetTooltipDelay(OXTExecContext& ctxt, uinteger_t p_value);

void OXTInterfaceGetNavigationArrows(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetNavigationArrows(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetTextArrows(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetTextArrows(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetExtendKey(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetExtendKey(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetPointerFocus(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetPointerFocus(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetEmacsKeyBindings(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetEmacsKeyBindings(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetRaiseMenus(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetRaiseMenus(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetModifierRawKeys(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetModifierRawKeys(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetActivatePalettes(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetActivatePalettes(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetHidePalettes(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetHidePalettes(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetRaisePalettes(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetRaisePalettes(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetRaiseWindows(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetRaiseWindows(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetHideBackdrop(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetHideBackdrop(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetDontUseNavigationServices(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetDontUseNavigationServices(OXTExecContext& ctxt, bool p_value);

void OXTInterfaceGetProportionalThumbs(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetProportionalThumbs(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetSharedMemory(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetSharedMemory(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetScreenGamma(OXTExecContext& ctxt, double& r_value);
void OXTInterfaceSetScreenGamma(OXTExecContext& ctxt, double p_value);
void OXTInterfaceGetSelectionMode(OXTExecContext& ctxt, intenum_t& r_value);
void OXTInterfaceSetSelectionMode(OXTExecContext& ctxt, intenum_t p_value);
void OXTInterfaceGetSystemAppearance(OXTExecContext& ctxt, intenum_t& r_value);
void OXTInterfaceGetUseSystemWindowColor(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetUseSystemWindowColor(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetUseDesktopAppearance(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetUseDesktopAppearance(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetSelectionHandleColor(OXTExecContext& ctxt, OXTInterfaceNamedColor& r_color);
void OXTInterfaceSetSelectionHandleColor(OXTExecContext& ctxt, const OXTInterfaceNamedColor& p_color);
void OXTInterfaceGetWindowBoundingRect(OXTExecContext& ctxt, OXTRectangle& r_value);
void OXTInterfaceSetWindowBoundingRect(OXTExecContext& ctxt, OXTRectangle p_value);
void OXTInterfaceGetJpegQuality(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetJpegQuality(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetRelayerGroupedControls(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetRelayerGroupedControls(OXTExecContext& ctxt, bool p_value);

void OXTInterfaceGetBrush(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetBrush(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetEraser(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetEraser(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetSpray(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetSpray(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetCentered(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetCentered(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetGrid(OXTExecContext& ctxt, bool& r_value);
void OXTInterfaceSetGrid(OXTExecContext& ctxt, bool p_value);
void OXTInterfaceGetGridSize(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetGridSize(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetSlices(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTInterfaceSetSlices(OXTExecContext& ctxt, uinteger_t p_value);
void OXTInterfaceGetBeepLoudness(OXTExecContext& ctxt, integer_t& r_value);
void OXTInterfaceSetBeepLoudness(OXTExecContext& ctxt, integer_t p_value);
void OXTInterfaceGetBeepPitch(OXTExecContext& ctxt, integer_t& r_value);
void OXTInterfaceSetBeepPitch(OXTExecContext& ctxt, integer_t p_value);
void OXTInterfaceGetBeepDuration(OXTExecContext& ctxt, integer_t& r_value);
void OXTInterfaceSetBeepDuration(OXTExecContext& ctxt, integer_t p_value);
void OXTInterfaceGetBeepSound(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTInterfaceSetBeepSound(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTInterfaceGetTool(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTInterfaceSetTool(OXTExecContext& ctxt, OXTStringRef p_value);

void OXTInterfaceGetScreenRect(OXTExecContext& ctxt, bool p_working, bool p_effective, OXTRectangle& r_value);
void OXTInterfaceGetScreenRects(OXTExecContext& ctxt, bool p_working, bool p_effective, OXTStringRef& r_value);

void OXTInterfaceEvalHelpStackAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTInterfaceEvalHomeStackAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTInterfaceEvalSelectedObjectAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTInterfaceEvalTopStackAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTInterfaceEvalClickStackAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);

OXTStack *OXTInterfaceTryToEvalStackFromString(OXTStringRef p_data);
bool OXTInterfaceStringCouldBeStack(OXTStringRef p_string);

void OXTInterfaceEvalMouseStackAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTInterfaceEvalClickFieldAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTInterfaceEvalSelectedFieldAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTInterfaceEvalSelectedImageAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTInterfaceEvalFoundFieldAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTInterfaceEvalMouseControlAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTInterfaceEvalFocusedObjectAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTInterfaceEvalBinaryStackAsObject(OXTExecContext& ctxt, OXTStringRef p_data, OXTObjectPtr& r_object);
void OXTInterfaceEvalDefaultStackAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_object);
void OXTInterfaceEvalStackOfStackByName(OXTExecContext& ctxt, OXTObjectPtr p_parent, OXTNameRef p_name, OXTObjectPtr& r_stack);
void OXTInterfaceEvalStackOfStackById(OXTExecContext& ctxt, OXTObjectPtr p_parent, uinteger_t p_id, OXTObjectPtr& r_stack);
void OXTInterfaceEvalStackByValue(OXTExecContext& ctxt, OXTValueRef p_value, OXTObjectPtr& r_stack);
void OXTInterfaceEvalSubstackOfStackByName(OXTExecContext& ctxt, OXTObjectPtr p_parent, OXTNameRef p_name, OXTObjectPtr& r_stack);
void OXTInterfaceEvalSubstackOfStackById(OXTExecContext& ctxt, OXTObjectPtr p_parent, uinteger_t p_id, OXTObjectPtr& r_stack);
void OXTInterfaceEvalAudioClipOfStackByOrdinal(OXTExecContext& ctxt, OXTObjectPtr p_stack, uinteger_t p_ordinal_type, OXTObjectPtr& r_clip);
void OXTInterfaceEvalAudioClipOfStackById(OXTExecContext& ctxt, OXTObjectPtr p_stack, uinteger_t p_id, OXTObjectPtr& r_clip);
void OXTInterfaceEvalAudioClipOfStackByName(OXTExecContext& ctxt, OXTObjectPtr p_stack, OXTNameRef p_name, OXTObjectPtr& r_clip);
void OXTInterfaceEvalVideoClipOfStackByOrdinal(OXTExecContext& ctxt, OXTObjectPtr p_stack, uinteger_t p_ordinal_type, OXTObjectPtr& r_clip);
void OXTInterfaceEvalVideoClipOfStackById(OXTExecContext& ctxt, OXTObjectPtr p_stack, uinteger_t p_id, OXTObjectPtr& r_clip);
void OXTInterfaceEvalVideoClipOfStackByName(OXTExecContext& ctxt, OXTObjectPtr p_stack, OXTNameRef p_name, OXTObjectPtr& r_clip);
void OXTInterfaceEvalBackgroundOfStackByOrdinal(OXTExecContext& ctxt, OXTObjectPtr p_stack, Chunk_term p_ordinal_type, OXTObjectPtr& r_bg);
void OXTInterfaceEvalBackgroundOfStackById(OXTExecContext& ctxt, OXTObjectPtr p_stack, uinteger_t p_id, OXTObjectPtr& r_bg);
void OXTInterfaceEvalBackgroundOfStackByName(OXTExecContext& ctxt, OXTObjectPtr p_stack, OXTNameRef p_name, OXTObjectPtr& r_bg);
void OXTInterfaceEvalStackWithBackgroundByOrdinal(OXTExecContext& ctxt, OXTObjectPtr p_stack, Chunk_term p_ordinal_type, OXTObjectPtr& r_stack);
void OXTInterfaceEvalStackWithBackgroundById(OXTExecContext& ctxt, OXTObjectPtr p_stack, uinteger_t p_id, OXTObjectPtr& r_stack);
void OXTInterfaceEvalStackWithBackgroundByName(OXTExecContext& ctxt, OXTObjectPtr p_stack, OXTNameRef p_name, OXTObjectPtr& r_stack);
void OXTInterfaceEvalCardOfStackByOrdinal(OXTExecContext& ctxt, OXTObjectPtr p_stack, bool p_marked, Chunk_term p_ordinal_type, OXTObjectPtr& r_card);
void OXTInterfaceEvalThisCardOfStack(OXTExecContext& ctxt, OXTObjectPtr p_stack, OXTObjectPtr& r_card);
void OXTInterfaceEvalCardOfStackById(OXTExecContext& ctxt, OXTObjectPtr p_stack, bool p_marked, uinteger_t p_id, OXTObjectPtr& r_card);
void OXTInterfaceEvalCardOfStackByName(OXTExecContext& ctxt, OXTObjectPtr p_stack, bool p_marked, OXTNameRef p_name, OXTObjectPtr& r_card);
void OXTInterfaceEvalCardOfBackgroundByOrdinal(OXTExecContext& ctxt, OXTObjectPtr p_background, bool p_marked, Chunk_term p_ordinal_type, OXTObjectPtr& r_card);
void OXTInterfaceEvalCardOfBackgroundById(OXTExecContext& ctxt, OXTObjectPtr p_background, bool p_marked, uinteger_t p_id, OXTObjectPtr& r_card);
void OXTInterfaceEvalCardOfBackgroundByName(OXTExecContext& ctxt, OXTObjectPtr p_background, bool p_marked, OXTNameRef p_name, OXTObjectPtr& r_card);
void OXTInterfaceEvalGroupOfCardByOrdinal(OXTExecContext& ctxt, OXTObjectPtr p_card, Chunk_term p_parent_type, Chunk_term p_ordinal_type, OXTObjectPtr& r_group);
void OXTInterfaceEvalGroupOfCardById(OXTExecContext& ctxt, OXTObjectPtr p_card, Chunk_term p_parent_type, uinteger_t p_id, OXTObjectPtr& r_group);
void OXTInterfaceEvalGroupOfCardByName(OXTExecContext& ctxt, OXTObjectPtr p_card, Chunk_term p_parent_type, OXTNameRef p_name, OXTObjectPtr& r_group);
void OXTInterfaceEvalGroupOfCardOrStackById(OXTExecContext& ctxt, OXTObjectPtr p_card, Chunk_term p_parent_type, uinteger_t p_id, OXTObjectPtr& r_group);
void OXTInterfaceEvalGroupOfGroupByOrdinal(OXTExecContext& ctxt, OXTObjectPtr p_group, Chunk_term p_ordinal_type, OXTObjectPtr& r_group);
void OXTInterfaceEvalGroupOfGroupById(OXTExecContext& ctxt, OXTObjectPtr p_group, uinteger_t p_id, OXTObjectPtr& r_group);
void OXTInterfaceEvalGroupOfGroupByName(OXTExecContext& ctxt, OXTObjectPtr p_group, OXTNameRef p_name, OXTObjectPtr& r_group);
void OXTInterfaceEvalMenubarAsObject(OXTExecContext& ctxt, OXTObjectPtr& r_menubar);
void OXTInterfaceEvalObjectOfGroupByOrdinal(OXTExecContext& ctxt, OXTObjectPtr p_group, Chunk_term p_object_type, Chunk_term p_ordinal_type, OXTObjectPtr& r_object);
void OXTInterfaceEvalObjectOfGroupById(OXTExecContext& ctxt, OXTObjectPtr p_group, Chunk_term p_object_type, uinteger_t p_id, OXTObjectPtr& r_object);
void OXTInterfaceEvalObjectOfGroupByName(OXTExecContext& ctxt, OXTObjectPtr p_group, Chunk_term p_object_type, OXTNameRef p_name, OXTObjectPtr& r_object);
void OXTInterfaceEvalObjectOfCardByOrdinal(OXTExecContext& ctxt, OXTObjectPtr p_card, Chunk_term p_object_type, Chunk_term p_parent_type, Chunk_term p_ordinal_type, OXTObjectPtr& r_object);
void OXTInterfaceEvalObjectOfCardById(OXTExecContext& ctxt, OXTObjectPtr p_card, Chunk_term p_object_type, Chunk_term p_parent_type, uinteger_t p_id, OXTObjectPtr& r_object);
void OXTInterfaceEvalObjectOfCardOrStackById(OXTExecContext& ctxt, OXTObjectPtr p_card, Chunk_term p_object_type, Chunk_term p_parent_type, uinteger_t p_id, OXTObjectPtr& r_object);
void OXTInterfaceEvalObjectOfCardByName(OXTExecContext& ctxt, OXTObjectPtr p_card, Chunk_term p_object_type, Chunk_term p_parent_type, OXTNameRef p_name, OXTObjectPtr& r_object);

void OXTInterfaceEvalStackOfObject(OXTExecContext& ctxt, OXTObjectPtr p_object, OXTObjectPtr& r_object);
void OXTInterfaceEvalStackWithOptionalBackground(OXTExecContext& ctxt, OXTObjectPtr p_object, OXTObjectPtr& r_object);

void OXTInterfaceMarkObject(OXTExecContext& ctxt, OXTObjectPtr p_object, Boolean wholechunk, OXTMarkedText& r_mark);
void OXTInterfaceMarkContainer(OXTExecContext& ctxt, OXTObjectPtr p_container, Boolean wholechunk, OXTMarkedText& r_mark);
void OXTInterfaceMarkFunction(OXTExecContext& ctxt, OXTObjectPtr p_object, Functions p_function, bool p_whole_chunk, OXTMarkedText& r_mark);
void OXTInterfaceMarkCharsOfField(OXTExecContext& ctxt, OXTObjectPtr t_field, OXTCRef *character, OXTMarkedText &x_mark);

void OXTInterfaceEvalTextOfContainer(OXTExecContext& ctxt, OXTObjectPtr p_container, OXTStringRef &r_text);

void OXTInterfaceExecMarkCard(OXTExecContext& ctxt, OXTObjectPtr t_object);
void OXTInterfaceExecUnmarkCard(OXTExecContext& ctxt, OXTObjectPtr t_object);
void OXTInterfaceExecMarkCardsConditional(OXTExecContext& ctxt, OXTExpression *p_where);
void OXTInterfaceExecMarkAllCards(OXTExecContext& ctxt);
void OXTInterfaceExecUnmarkCardsConditional(OXTExecContext& ctxt, OXTExpression *p_where);
void OXTInterfaceExecUnmarkAllCards(OXTExecContext& ctxt);
void OXTInterfaceExecMarkFind(OXTExecContext& ctxt, Find_mode p_mode, OXTStringRef p_needle, OXTChunk *p_field);
void OXTInterfaceExecUnmarkFind(OXTExecContext& ctxt, Find_mode p_mode, OXTStringRef p_needle, OXTChunk *p_field);

void OXTInterfaceExecRelayer(OXTExecContext& ctxt, int p_relation, OXTObjectPtr p_source, uinteger_t p_layer);
void OXTInterfaceExecRelayerRelativeToControl(OXTExecContext& ctxt, int p_relation, OXTObjectPtr p_source, OXTObjectPtr p_target);
void OXTInterfaceExecRelayerRelativeToOwner(OXTExecContext& ctxt, int p_relation, OXTObjectPtr p_source);

void OXTInterfaceExecResolveImageById(OXTExecContext& ctxt, OXTObject *p_object, uinteger_t p_id);
void OXTInterfaceExecResolveImageByName(OXTExecContext& ctxt, OXTObject *p_object, OXTStringRef p_name);

void OXTInterfaceGetPixelScale(OXTExecContext& ctxt, double &r_scale);
void OXTInterfaceSetPixelScale(OXTExecContext& ctxt, double p_scale);
void OXTInterfaceGetSystemPixelScale(OXTExecContext& ctxt, double &r_scale);
void OXTInterfaceSetUsePixelScaling(OXTExecContext& ctxt, bool p_setting);
void OXTInterfaceGetUsePixelScaling(OXTExecContext& ctxt, bool &r_setting);
void OXTInterfaceGetScreenPixelScale(OXTExecContext& ctxt, double& r_scale);
void OXTInterfaceGetScreenPixelScales(OXTExecContext& ctxt, uindex_t& r_count, double*& r_scale);

void OXTInterfaceExecGoBackInWidget(OXTExecContext& ctxt, OXTWidget *p_widget);
void OXTInterfaceExecGoForwardInWidget(OXTExecContext& ctxt, OXTWidget *p_widget);
void OXTInterfaceExecLaunchUrlInWidget(OXTExecContext& ctxt, OXTStringRef p_url, OXTWidget *p_widget);
void OXTInterfaceExecDoInWidget(OXTExecContext& ctxt, OXTStringRef p_script, OXTWidget *p_widget);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_INTERFACE_FUNCTIONS__
