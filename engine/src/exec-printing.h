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

#ifndef __OXT_EXEC_PRINTING__
#define __OXT_EXEC_PRINTING__

// Printing, and the printer.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

struct OXTPrintingPrintDeviceOutput;
struct OXTPrintingPrinterPageRange;

extern OXTExecSetTypeInfo *kOXTPrintingPrinterFeaturesTypeInfo;
extern OXTExecEnumTypeInfo *kOXTPrintingPrinterOrientationTypeInfo;
extern OXTExecCustomTypeInfo *kOXTPrintingPrintDeviceOutputTypeInfo;
extern OXTExecCustomTypeInfo *kOXTPrintingPrinterPageRangeTypeInfo;
extern OXTExecEnumTypeInfo *kOXTPrintingPrinterLinkTypeInfo;
extern OXTExecEnumTypeInfo *kOXTPrintingPrinterBookmarkInitialStateTypeInfo;
extern OXTExecEnumTypeInfo *kOXTPrintingPrintJobDuplexTypeInfo;

void OXTPrintingFinalize(void);

void OXTPrintingExecAnswerPageSetup(OXTExecContext &ctxt, bool p_is_sheet);
void OXTPrintingExecAnswerPrinter(OXTExecContext &ctxt, bool p_is_sheet);

void OXTPrintingExecCancelPrinting(OXTExecContext& ctxt);
void OXTPrintingExecResetPrinting(OXTExecContext& ctxt);
void OXTPrintingExecPrintAnchor(OXTExecContext& ctxt, OXTStringRef name, OXTPoint location);
void OXTPrintingExecPrintLink(OXTExecContext& ctxt, int type, OXTStringRef target, OXTRectangle area);
void OXTPrintingExecPrintBookmark(OXTExecContext& ctxt, OXTStringRef title, OXTPoint location, integer_t level, bool initially_closed);
void OXTPrintingExecPrintUnicodeBookmark(OXTExecContext& ctxt, OXTDataRef title, OXTPoint location, integer_t level, bool initially_closed);
void OXTPrintingExecPrintBreak(OXTExecContext& ctxt);
void OXTPrintingExecPrintAllCards(OXTExecContext& ctxt, OXTStack *stack, bool only_marked);
void OXTPrintingExecPrintRectOfAllCards(OXTExecContext& ctxt, OXTStack *stack, bool p_only_marked, OXTPoint from, OXTPoint to);
void OXTPrintingExecPrintCard(OXTExecContext& ctxt, OXTCard *target);
void OXTPrintingExecPrintRectOfCard(OXTExecContext& ctxt, OXTCard *target, OXTPoint from, OXTPoint to);
void OXTPrintingExecPrintSomeCards(OXTExecContext& ctxt, integer_t count);
void OXTPrintingExecPrintRectOfSomeCards(OXTExecContext& ctxt, integer_t count, OXTPoint from, OXTPoint to);
void OXTPrintingExecPrintCardIntoRect(OXTExecContext& ctxt, OXTCard *card, OXTRectangle destination);
void OXTPrintingExecPrintRectOfCardIntoRect(OXTExecContext& ctxt, OXTCard *card, OXTPoint from, OXTPoint to, OXTRectangle destination);

void OXTPrintingExecClosePrinting(OXTExecContext& ctxt);

void OXTPrintingExecOpenPrintingToDestination(OXTExecContext& ctxt, OXTStringRef p_destination, OXTStringRef p_filename, OXTArrayRef p_options);
void OXTPrintingExecOpenPrinting(OXTExecContext& ctxt);
void OXTPrintingExecOpenPrintingWithDialog(OXTExecContext& ctxt, bool p_as_sheet);

void OXTPrintingGetPrinterNames(OXTExecContext& ctxt, OXTStringRef& r_printers);

void OXTPrintingGetPrintDeviceFeatures(OXTExecContext& ctxt, unsigned int& r_features);
void OXTPrintingSetPrintDeviceOutput(OXTExecContext& ctxt, const OXTPrintingPrintDeviceOutput& output);
void OXTPrintingGetPrintDeviceOutput(OXTExecContext& ctxt, OXTPrintingPrintDeviceOutput& r_output);
void OXTPrintingGetPrintDeviceRectangle(OXTExecContext& ctxt, OXTRectangle &r_rectangle);
void OXTPrintingGetPrintDeviceRectangle(OXTExecContext& ctxt, OXTRectangle &r_rectangle);
void OXTPrintingGetPrintDeviceSettings(OXTExecContext& ctxt, OXTDataRef &r_settings);
void OXTPrintingSetPrintDeviceSettings(OXTExecContext& ctxt, OXTDataRef p_settings);
void OXTPrintingGetPrintDeviceName(OXTExecContext& ctxt, OXTStringRef &r_name);
void OXTPrintingSetPrintDeviceName(OXTExecContext& ctxt, OXTStringRef p_name);

void OXTPrintingGetPrintPageOrientation(OXTExecContext& ctxt, int& r_orientation);
void OXTPrintingSetPrintPageOrientation(OXTExecContext& ctxt, int orientation);

void OXTPrintingSetPrintJobRanges(OXTExecContext& ctxt, const OXTPrintingPrinterPageRange& p_ranges);
void OXTPrintingGetPrintJobRanges(OXTExecContext& ctxt, OXTPrintingPrinterPageRange& r_ranges);

void OXTPrintingSetPrintPageSize(OXTExecContext& ctxt, integer_t p_value[2]);
void OXTPrintingGetPrintPageSize(OXTExecContext& ctxt, integer_t r_value[2]);
void OXTPrintingSetPrintPageScale(OXTExecContext& ctxt, double p_value);
void OXTPrintingGetPrintPageScale(OXTExecContext& ctxt, double &r_value);
void OXTPrintingGetPrintPageRectangle(OXTExecContext& ctxt, OXTRectangle &r_value);

void OXTPrintingGetPrintJobName(OXTExecContext& ctxt, OXTStringRef &r_value);
void OXTPrintingSetPrintJobName(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTPrintingGetPrintJobCopies(OXTExecContext& ctxt, integer_t &r_value);
void OXTPrintingSetPrintJobCopies(OXTExecContext& ctxt, integer_t p_value);
void OXTPrintingGetPrintJobDuplex(OXTExecContext& ctxt, intenum_t &r_value);
void OXTPrintingSetPrintJobDuplex(OXTExecContext& ctxt, intenum_t p_value);
void OXTPrintingGetPrintJobCollate(OXTExecContext& ctxt, bool &r_value);
void OXTPrintingSetPrintJobCollate(OXTExecContext& ctxt, bool p_value);
void OXTPrintingGetPrintJobColor(OXTExecContext& ctxt, bool &r_value);
void OXTPrintingSetPrintJobColor(OXTExecContext& ctxt, bool p_value);
// SN-2014-09-17: [[ Bug 13467 ]] PrintPageNumber may return empty
void OXTPrintingGetPrintJobPage(OXTExecContext& ctxt, integer_t *&r_value);

void OXTPrintingGetPrintCardBorders(OXTExecContext& ctxt, bool &r_card_borders);
void OXTPrintingSetPrintCardBorders(OXTExecContext& ctxt, bool p_card_borders);
void OXTPrintingGetPrintGutters(OXTExecContext& ctxt, integer_t r_gutters[2]);
void OXTPrintingSetPrintGutters(OXTExecContext& ctxt, integer_t p_gutters[2]);
void OXTPrintingGetPrintMargins(OXTExecContext& ctxt, integer_t r_margins[4]);
void OXTPrintingSetPrintMargins(OXTExecContext& ctxt, integer_t p_margins[4]);
void OXTPrintingGetPrintRowsFirst(OXTExecContext& ctxt, bool &r_rows_first);
void OXTPrintingSetPrintRowsFirst(OXTExecContext& ctxt, bool p_rows_first);
void OXTPrintingGetPrintScale(OXTExecContext& ctxt, double &r_scale);
void OXTPrintingSetPrintScale(OXTExecContext& ctxt, double p_scale);
void OXTPrintingGetPrintRotated(OXTExecContext& ctxt, bool &r_rotated);
void OXTPrintingSetPrintRotated(OXTExecContext& ctxt, bool p_rotated);
void OXTPrintingGetPrintCommand(OXTExecContext& ctxt, OXTStringRef &r_command);
void OXTPrintingSetPrintCommand(OXTExecContext& ctxt, OXTStringRef p_command);
void OXTPrintingGetPrintFontTable(OXTExecContext& ctxt, OXTStringRef &r_table);
void OXTPrintingSetPrintFontTable(OXTExecContext& ctxt, OXTStringRef p_table);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_PRINTING__
