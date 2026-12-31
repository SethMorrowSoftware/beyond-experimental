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

#include "uidc.h"
#include "field.h"
#include "paragraf.h"
#include "cdata.h"
#include "oxterror.h"

#include "exec.h"
#include "util.h"
#include "OXTBlock.h"

#include "globals.h"
#include "exec-interface.h"

////////////////////////////////////////////////////////////////////////////////

// Context for styled text export.
struct export_styled_text_t
{
    //OXTExecContext ctxt;
	// Whether a request was made for effective styles.
	bool effective;
	// Whether a request was made for formatted form.
	bool formatted;
	// The index of the last processed paragraph.
	uint32_t paragraph_index;
	// The index of the last processed run.
	uint32_t run_index;
	// The array of paragraphs.
	OXTArrayRef paragraphs_array;
	// The current paragraph being built.
	OXTArrayRef paragraph_array;
	// The array of runs in the paragraph currently being processed.
	OXTArrayRef runs_array;
	// The last run in the current paragraph (or nil if there hasn't been any).
	bool last_run_unicode;
	OXTArrayRef last_run;
	
};

// Copy the styles from the struct into the array.
static void export_styled_text_paragraph_style(OXTArrayRef p_style_array, const OXTFieldParagraphStyle& p_style, bool p_effective)
{
	if (p_style . has_text_align || p_effective)
	{
        OXTAutoValueRef t_value;
		OXTF_unparsetextatts(P_TEXT_ALIGN, p_style . text_align << F_ALIGNMENT_SHIFT, nil, 0, 0, 0, &t_value);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("textAlign"), *t_value);
	}
	if (p_style . has_list_style)
	{
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("listStyle"), OXTSTR(OXTliststylestrings[p_style . list_style]));
    
		// MW-2012-02-22: [[ Bug ]] The listDepth property is stored internally as depth - 1, so adjust.
        OXTAutoNumberRef t_depth;
        /* UNCHECKED */ OXTNumberCreateWithInteger(p_style . list_depth + 1, &t_depth);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("listDepth"), *t_depth);
		if (p_style . has_list_indent)
		{
            OXTAutoNumberRef t_indent;
            /* UNCHECKED */ OXTNumberCreateWithInteger(p_style . list_indent, &t_indent);
            /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("listIndent"), *t_indent);
		}
	}
	if (!p_style . has_list_indent && (p_style . has_first_indent || p_effective))
	{
        OXTAutoNumberRef t_first_indent;
        /* UNCHECKED */ OXTNumberCreateWithInteger(p_style . first_indent, &t_first_indent);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("firstIndent"), *t_first_indent);
	}
	if (p_style . has_left_indent || p_effective)
	{
        OXTAutoNumberRef t_left_indent;
        /* UNCHECKED */ OXTNumberCreateWithInteger(p_style . left_indent, &t_left_indent);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("leftIndent"), *t_left_indent);
	}
	if (p_style . has_list_index)
	{
        OXTAutoNumberRef t_index;
        /* UNCHECKED */ OXTNumberCreateWithInteger(p_style . list_index, &t_index);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("listIndex"), *t_index);
	}
	if (p_style . has_right_indent || p_effective)
	{
        OXTAutoNumberRef t_right_indent;
        /* UNCHECKED */ OXTNumberCreateWithInteger(p_style . right_indent, &t_right_indent);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("rightIndent"), *t_right_indent);
	}
	if (p_style . has_space_above || p_effective)
	{
        OXTAutoNumberRef t_space_above;
        /* UNCHECKED */ OXTNumberCreateWithInteger(p_style . space_above, &t_space_above);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("spaceAbove"), *t_space_above);
	}
	if (p_style . has_space_below || p_effective)
	{
        OXTAutoNumberRef t_space_below;
        /* UNCHECKED */ OXTNumberCreateWithInteger(p_style . space_below, &t_space_below);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("spaceBelow"), *t_space_below);
	}
	if (p_style . has_tabs || p_effective)
	{
        OXTAutoStringRef t_string;
		OXTField::formattabstops(P_TAB_STOPS, p_style . tabs, p_style . tab_count, &t_string);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("tabStops"), *t_string);
	}
	if (p_style . has_tab_alignments || p_effective)
	{
		OXTAutoStringRef t_string;
		/* UNCHECKED */ OXTField::formattabalignments(p_style . tab_alignments, p_style . tab_alignment_count, &t_string);
		/* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("tabAlign"), *t_string);
	}
	if (p_style . has_background_color)
	{
        OXTAutoStringRef t_string;
        OXTColor t_color;
        OXTColorSetPixel(t_color, p_style . background_color);
        /* UNCHECKED */ OXTU_format_color(t_color, &t_string);
		/* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("backgroundColor"), *t_string);
	}
	if (p_style . has_border_width || p_effective)
	{
        OXTAutoNumberRef t_border_width;
        /* UNCHECKED */ OXTNumberCreateWithInteger(p_style . border_width, &t_border_width);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("borderWidth"), *t_border_width);
    }
	if (p_style . has_hgrid || p_effective)
	{
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("hGrid"), p_style . hgrid == True ? kOXTTrue : kOXTFalse);
	}
	if (p_style . has_vgrid || p_effective)
	{
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("vGrid"), p_style . vgrid == True ? kOXTTrue : kOXTFalse);
	}
	if (p_style . has_border_color || p_effective)
	{
        OXTAutoStringRef t_string;
        OXTColor t_color;
        OXTColorSetPixel(t_color, p_style . border_color);
        /* UNCHECKED */ OXTU_format_color(t_color, &t_string);
		/* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("borderColor"), *t_string);
	}
	if (p_style . has_dont_wrap || p_effective)
	{
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("dontWrap"), p_style . dont_wrap == True ? kOXTTrue : kOXTFalse);
	}
	if (p_style . has_padding || p_effective)
	{
        OXTAutoNumberRef t_padding;
        /* UNCHECKED */ OXTNumberCreateWithInteger(p_style . padding, &t_padding);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("padding"), *t_padding);
    }
    
    if (p_style . hidden  || p_effective)
    {
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("hidden"), p_style . hidden == True ? kOXTTrue : kOXTFalse);
    }
}


// Copy the styles from the struct into the array.
static void export_styled_text_character_style(OXTArrayRef p_style_array, const OXTFieldCharacterStyle& p_style, bool p_effective)
{
	if (p_style . has_text_color || p_effective)
	{
        OXTAutoStringRef t_string;
        OXTColor t_color;
        OXTColorSetPixel(t_color, p_style . text_color);
        /* UNCHECKED */ OXTU_format_color(t_color, &t_string);
		/* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("textColor"), *t_string);
	}
	if (p_style . has_background_color)
	{
        OXTAutoStringRef t_string;
        OXTColor t_color;
        OXTColorSetPixel(t_color, p_style . background_color);
        /* UNCHECKED */ OXTU_format_color(t_color, &t_string);
		/* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("backgroundColor"), *t_string);
	}
	if (p_style . has_link_text)
	{
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("linkText"), p_style . link_text);
	}
	if (p_style . has_image_source)
	{
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("imageSource"), p_style . image_source);
	}
	if (p_style . has_text_font || p_effective)
	{
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("textFont"), p_style . text_font);
	}
	if (p_style . has_text_style || p_effective)
	{
        OXTAutoValueRef t_value;
		OXTF_unparsetextatts(P_TEXT_STYLE, 0, nil, 0, 0, p_style . text_style, &t_value);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("textStyle"), *t_value);
	}
	if (p_style . has_text_size || p_effective)
	{
        OXTAutoNumberRef t_text_size;
        /* UNCHECKED */ OXTNumberCreateWithInteger(p_style . text_size, &t_text_size);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("textSize"), *t_text_size);
	}
	if (p_style . has_text_shift)
	{
        OXTAutoNumberRef t_text_shift;
        /* UNCHECKED */ OXTNumberCreateWithInteger(p_style . text_shift, &t_text_shift);
        /* UNCHECKED */ OXTArrayStoreValue(p_style_array, true, OXTNAME("textShift"), *t_text_shift);
	}
}

// The callback for exporting as styled text.
static bool export_styled_text(void *p_context, OXTFieldExportEventType p_event_type, const OXTFieldExportEventData& p_event_data)
{
	export_styled_text_t& ctxt = *(export_styled_text_t *)p_context;

	if (p_event_type == kOXTFieldExportEventBeginParagraph)
	{
		// Update the paragraph index.
		ctxt . paragraph_index += 1;
		
		// Lookup (and create) the next paragraph array entry in the top-level
		// array.
		/* UNCHECKED */ OXTArrayCreateMutable(ctxt . paragraph_array);

		// If the paragraph has styling, then apply it.
		if (p_event_data . has_paragraph_style || ctxt . effective)
		{
			OXTAutoArrayRef t_paragraph_style_array;
			/* UNCHECKED */ OXTArrayCreateMutable(&t_paragraph_style_array);
			export_styled_text_paragraph_style(*t_paragraph_style_array, p_event_data . paragraph_style, ctxt . effective);
            /* UNCHECKED */ OXTArrayStoreValue(ctxt . paragraph_array, true, OXTNAME("style"), *t_paragraph_style_array);
		}

		// MW-2012-11-13: [[ ParaMetadata ]] If the paragraph has metadata, then apply it.
		if (p_event_data . has_paragraph_style && p_event_data . paragraph_style . has_metadata)
		{
            /* UNCHECKED */ OXTArrayStoreValue(ctxt . paragraph_array, true, OXTNAME("metadata"), p_event_data . paragraph_style . metadata);
		}
		
		// Now create the 'runs' entry in the paragraph array.
		/* UNCHECKED */ OXTArrayCreateMutable(ctxt . runs_array);

		ctxt . run_index = 0;
		ctxt . last_run = nil;
	}
	else if (p_event_type == kOXTFieldExportEventEndParagraph)
	{
		if (ctxt . last_run != nil)
		{
            /* UNCHECKED */ OXTArrayStoreValueAtIndex(ctxt . runs_array, ctxt . run_index, ctxt . last_run);
			OXTValueRelease(ctxt . last_run);
			ctxt . last_run = nil;
		}

        /* UNCHECKED */ OXTArrayStoreValue(ctxt . paragraph_array, true, OXTNAME("runs"), ctxt . runs_array);
		OXTValueRelease(ctxt . runs_array);
		ctxt . runs_array = nil;

        /* UNCHECKED */ OXTArrayStoreValueAtIndex(ctxt . paragraphs_array, ctxt . paragraph_index, ctxt . paragraph_array);
		OXTValueRelease(ctxt . paragraph_array);
		ctxt . paragraph_array = nil;
	}
	else if (p_event_type == kOXTFieldExportEventNativeRun || p_event_type == kOXTFieldExportEventUnicodeRun)
	{
		if (ctxt . last_run != nil)
		{
            /* UNCHECKED */ OXTArrayStoreValueAtIndex(ctxt . runs_array, ctxt . run_index, ctxt . last_run);
			OXTValueRelease(ctxt . last_run);
			ctxt . last_run = nil;
		}

		// Update the run index.
		ctxt . run_index += 1;

		// Create the block's 'run' entry in the paragraph's runs array.
		/* UNCHECKED */ OXTArrayCreateMutable(ctxt . last_run);
		ctxt . last_run_unicode = p_event_type == kOXTFieldExportEventUnicodeRun;

		// Set the block's 'text' or 'unicodeText' entry in the block's run array.
		// Depending on whether its unicode or not.
        // FG-2014-10-21: [[ Bugfix 13742 ]] Only export as "text" in 7.0+
		OXTAutoStringRef t_string;
		/* UNCHECKED */ OXTStringCopySubstring(p_event_data.m_text, p_event_data.m_range, &t_string);
        /* UNCHECKED */ OXTArrayStoreValue(ctxt . last_run, true, OXTNAME("text"), *t_string);

		// Set the block's 'metadata' entry in the block's run array.
		if (p_event_data . character_style . has_metadata)
		{
            OXTArrayStoreValue(ctxt . last_run, true, OXTNAME("metadata"), p_event_data . character_style . metadata);
		}

		// Now if the block has any attributes then build the array.
		if (p_event_data . has_character_style || ctxt . effective)
		{
			OXTAutoArrayRef t_run_style_array;
			/* UNCHECKED */ OXTArrayCreateMutable(&t_run_style_array);
			export_styled_text_character_style(*t_run_style_array, p_event_data . character_style, ctxt . effective);
            
            OXTArrayStoreValue(ctxt . last_run, true, OXTNAME("style"), *t_run_style_array);
		}
	}
	else if (p_event_type == kOXTFieldExportEventLineBreak)
	{
		if (ctxt . last_run == nil)
		{
			// Update the run index.
			ctxt . run_index += 1;
			
			// Create a run entry.
			/* UNCHECKED */ OXTArrayCreateMutable(ctxt . last_run);
			ctxt . last_run_unicode = false;
		}

		// Now append the line break char - either as UTF-16 or native, depending
		// on what mode we are in.
        
        OXTValueRef t_value;
        OXTNameRef t_key;
        t_key = OXTNAME("text");
        OXTAutoStringRef t_new_string;
        OXTArrayFetchValue(ctxt . last_run, true, t_key, t_value);
        
        OXTStringFormat(&t_new_string, "%@\x0b", (OXTStringRef)t_value);
        
        /* UNCHECKED */ OXTArrayStoreValue(ctxt . last_run, true, t_key, *t_new_string);
	}

	return true;
}

////////////////////////////////////////////////////////////////////////////////

// This method builds a 'styledText' array. The top-level of the array is a
// sequence of paragraph arrays.
//
// Each paragraph array has two keys (style, runs). Where 'style' is an array
// of style properties and 'runs' is a sequence of block arrays. If the para-
// graph has no non-default styles set, then the style key is not present. If the
// paragraph has no blocks (i.e. is empty) then the runs key is empty.
//
// Each block array has two keys (style, text). Where 'style' is an array
// of style properties and 'text' is the sequence of chars making up that
// block. If the block has no non-default styles then the style key is not
// present.
//
bool OXTField::exportasstyledtext(uint32_t p_part_id, int32_t p_start_index, int32_t p_finish_index, bool p_formatted, bool p_effective, OXTArrayRef &r_array)
{
    return exportasstyledtext(resolveparagraphs(p_part_id), p_start_index, p_finish_index, p_formatted, p_effective, r_array);
}

bool OXTField::exportasstyledtext(OXTParagraph* p_paragraphs, int32_t p_start_index, int32_t p_finish_index, bool p_formatted, bool p_effective, OXTArrayRef &r_array)
{
	export_styled_text_t t_context;
	t_context . effective = p_effective;
	t_context . formatted = p_formatted;
	t_context . paragraph_index = 0;
	t_context . run_index = 0;
	t_context . runs_array = nil;
	if (OXTArrayCreateMutable(t_context . paragraphs_array))
	{
		// Compute the flags we need - in particular flattening styles if effective
		// is true.
		uint32_t t_flags;
		t_flags = kOXTFieldExportRuns | kOXTFieldExportParagraphs | kOXTFieldExportCharacterStyles | kOXTFieldExportParagraphStyles;
		if (p_effective)
			t_flags |= kOXTFieldExportFlattenStyles;
		if (p_formatted)
			t_flags |= kOXTFieldExportLines;
		doexport(t_flags, p_paragraphs, p_start_index, p_finish_index, export_styled_text, &t_context);

		if (OXTArrayCopyAndRelease(t_context . paragraphs_array, r_array))
			return true;
        
        OXTValueRelease(t_context.paragraphs_array);
	}

	return false;
}

////////////////////////////////////////////////////////////////////////////////

// This method converts a general styledText array to paragraphs objects. The
// 'parsing' of the array is quite permissive, implementing the following
// algorithm:
//	parseStyledTextArray pStyledText
//		repeat for each element tEntry of pStyledText
//			if tEntry is a sequence then
//				parseStyledTextArray tEntry
//			else if tEntry has key "runs" then
//				begin paragraph with style tEntry["style"]
//				repeat for each element tRun in tEntry["runs"
//					append tRun["text"] with style tRun["style"]
//				end paragraph
//			else if tEntry is an array then
//				append tEntry["text"] with style tEntry["style"]
//
OXTParagraph *OXTField::styledtexttoparagraphs(OXTArrayRef p_array)
{	
	if (!OXTArrayIsSequence(p_array))
		return nil;

	OXTParagraph *t_paragraphs;
	t_paragraphs = nil;
	parsestyledtextarray(p_array, true, t_paragraphs);

	return t_paragraphs;
}

OXTParagraph *OXTField::parsestyledtextappendparagraph(OXTArrayRef p_style, OXTStringRef p_metadata, bool p_split, OXTParagraph*& x_paragraphs)
{
	OXTParagraph *t_new_paragraph;
	t_new_paragraph = new (nothrow) OXTParagraph;
	t_new_paragraph -> setparent(this);
	t_new_paragraph -> inittext();
	
	if (p_style != nil || p_metadata != nil)
	{
		if (p_style != nil)
			t_new_paragraph -> fetchattrs(p_style);
		if (p_metadata != nil)
			t_new_paragraph -> setmetadata(p_metadata);
	}
	else if (p_split)
	{
		t_new_paragraph -> copyattrs(*(x_paragraphs -> prev()));

		// Splitting paragraphs shouldn't copy the list index.
		t_new_paragraph -> setlistindex(0);
	}
	
	if (x_paragraphs != nil)
		x_paragraphs -> prev() -> append(t_new_paragraph);
	else
		x_paragraphs = t_new_paragraph;
	
	return t_new_paragraph;
}

static bool convert_array_value_to_number_if_non_empty(OXTExecContext& ctxt, OXTArrayRef p_array, OXTNameRef p_key, OXTNumberRef &r_value)
{
	OXTValueRef t_value;
	if (!OXTArrayFetchValue(p_array, false, p_key, t_value))
		return false;
	if (OXTValueIsEmpty(t_value))
		return false;
	if (!ctxt . ConvertToNumber(t_value, r_value))
		return false;
	return true;
} 

static bool copy_element_as_color_if_non_empty(OXTExecContext& ctxt, OXTArrayRef array, OXTNameRef key, OXTColor& r_value)
{
	OXTValueRef t_value;
	if (!OXTArrayFetchValue(array, false, key, t_value))
		return false;
	if (OXTValueIsEmpty(t_value))
		return false;
	OXTAutoStringRef t_string;
	if (!ctxt . ConvertToString(t_value, &t_string))
		return false;
	return OXTscreen -> parsecolor(*t_string, r_value, nil);
}

void OXTField::parsestyledtextappendblock(OXTParagraph *p_paragraph, OXTArrayRef p_style, OXTStringRef p_string, OXTStringRef p_metadata)
{
	// Do nothing if there is no text to add
	if (OXTStringIsEmpty(p_string))
        return;

    OXTExecContext ctxt(nil, nil, nil);

	// Create a block for the text we wish to append
	OXTBlock *t_block = p_paragraph->AppendText(p_string);
		
	// Now set the block styles.
	
	// Set metadata
	if (p_metadata != nil)
        t_block -> SetMetadata(ctxt, p_metadata);

	if (p_style == nil)
		return;

	OXTValueRef t_valueref;
    t_valueref = nil;

	// Set foreground
	{
		OXTColor t_color;
		if (copy_element_as_color_if_non_empty(ctxt, p_style, OXTNAME("textColor"), t_color))
			t_block -> setcolor(&t_color);
	}
	
	// Set background
	{
		OXTColor t_color;
		if (copy_element_as_color_if_non_empty(ctxt, p_style, OXTNAME("backgroundColor"), t_color))
			t_block -> setbackcolor(&t_color);
	}
	// Set textshift
	{
		OXTAutoNumberRef t_number;
		if (convert_array_value_to_number_if_non_empty(ctxt, p_style, OXTNAME("textShift"), &t_number))
            t_block -> setshift(OXTNumberFetchAsInteger(*t_number));
	}

    OXTAutoStringRef t_font;
	// If the block is unicode then we always have to set textFont. In either
	// case if there is a textFont key, strip any ,unicode tag first.
	if (OXTArrayFetchValue(p_style, false, OXTNAME("textFont"), t_valueref) && !OXTValueIsEmpty(t_valueref))
	{
		OXTAutoStringRef t_string;
		/* UNCHECKED */ ctxt . ConvertToString(t_valueref, &t_string);
		uindex_t t_comma;
		if (OXTStringFirstIndexOfChar(*t_string, ',', 0, kOXTCompareExact, t_comma))
			OXTStringCopySubstring(*t_string, OXTRangeMake(0, t_comma), &t_font);
        else
            t_font = *t_string;
	}

	// Now if we have unicode, or a textFont style set it.
	if (*t_font != nil)
        t_block -> SetTextFont(ctxt, *t_font);
	
	// Set textsize
	{
		OXTAutoNumberRef t_number;
        uinteger_t t_size;
		if (convert_array_value_to_number_if_non_empty(ctxt, p_style, OXTNAME("textSize"), &t_number))
        {
            t_size = OXTNumberFetchAsUnsignedInteger(*t_number);
            t_block -> SetTextSize(ctxt, &t_size);
        }
	}
	
	// Set textstyle
	if (OXTArrayFetchValue(p_style, false, OXTNAME("textStyle"), t_valueref) && !OXTValueIsEmpty(t_valueref))
	{
		OXTAutoStringRef t_string;
		/* UNCHECKED */ ctxt . ConvertToString(t_valueref, &t_string);
		uint4 flags;
		OXTAutoStringRef fname;
		uint2 height;
		uint2 size;
        uint2 style;

		OXTF_parsetextatts(P_TEXT_STYLE, *t_string, flags, &fname, height, size, style);

        OXTInterfaceTextStyle t_style;
        t_style . style = style;
        t_block -> SetTextStyle(ctxt, t_style);
	}

	// Set linktext
	if (OXTArrayFetchValue(p_style, false, OXTNAME("linkText"), t_valueref))
	{	
        OXTAutoStringRef t_string;
        if (ctxt . ConvertToString(t_valueref, &t_string))
            t_block -> SetLinktext(ctxt, *t_string);
	}

	// Set imagesource
	if (OXTArrayFetchValue(p_style, false, OXTNAME("imageSource"), t_valueref))
	{
        OXTAutoStringRef t_string;
        if (ctxt . ConvertToString(t_valueref, &t_string))
            t_block -> SetImageSource(ctxt, *t_string);
	}

}

// OXT-Beyond: A sequence can have sequences in it, and those have more. The
//   ones that are open are in a list: they can be more in each other than the
//   stack has room for.
struct OXTStyledTextSequence
{
	OXTArrayRef array;
	uindex_t next_index;
	bool paragraph_break;
};

void OXTField::parsestyledtextblockarray(OXTArrayRef p_block_value, OXTParagraph*& x_paragraphs)
{
	// If the value is a sequence, go through its elements, and theirs.
	if (!OXTArrayIsSequence(p_block_value))
	{
		parsestyledtextblock(p_block_value, x_paragraphs);
		return;
	}

	OXTAutoArray<OXTStyledTextSequence> t_open;
	if (!t_open . Push({p_block_value, 1, false}))
		return;

	while(t_open . Size() > 0)
	{
		OXTStyledTextSequence& t_sequence = t_open[t_open . Size() - 1];
		if (t_sequence . next_index > OXTArrayGetCount(t_sequence . array))
		{
			// (The list keeps its room, which Shrink gives back each time.)
			OXTStyledTextSequence t_done;
			t_open . Pop(t_done);
			continue;
		}

		// (What is no array has no text.)
		OXTValueRef t_block_entry;
		if (!OXTArrayFetchValueAtIndex(t_sequence . array, t_sequence . next_index++, t_block_entry) ||
			!OXTValueIsArray(t_block_entry))
			continue;

		if (!OXTArrayIsSequence((OXTArrayRef)t_block_entry))
			parsestyledtextblock((OXTArrayRef)t_block_entry, x_paragraphs);
		else if (!t_open . Push({(OXTArrayRef)t_block_entry, 1, false}))
			return;
	}
}

void OXTField::parsestyledtextblock(OXTArrayRef p_block_value, OXTParagraph*& x_paragraphs)
{
    OXTExecContext ctxt(nil, nil, nil);
	
	OXTValueRef t_valueref;
    t_valueref = nil;
	OXTAutoArrayRef t_style_entry;   

	// Set foreground
    if (OXTArrayFetchValue(p_block_value, false, OXTNAME("style"), t_valueref) && !OXTValueIsEmpty(t_valueref))
	{
		OXTArrayRef t_array;
		if (ctxt . ConvertToArray(t_valueref, t_array))
            /* UNCHECKED */ OXTArrayCopyAndRelease(t_array, &t_style_entry);
	}
	// Get the metadata (if any)
	OXTAutoStringRef t_metadata;
	if (OXTArrayFetchValue(p_block_value, false, OXTNAME("metadata"), t_valueref) && !OXTValueIsEmpty(t_valueref))
	{
		OXTAutoStringRef t_string;
		if (ctxt . ConvertToString(t_valueref, &t_string))
            t_metadata = *t_string;
	}	
	// If there are no paragraphs yet, create one.
	OXTParagraph *t_paragraph;
	t_paragraph = x_paragraphs -> prev();
	
	// Now loop through each newline delimited chunk in the text.
	uint32_t t_text_length;
    uindex_t t_start_index;

	if (!OXTArrayFetchValue(p_block_value, false, OXTNAME("text"), t_valueref) || OXTValueIsEmpty(t_valueref))
		/* UNCKECKED */ OXTArrayFetchValue(p_block_value, false, OXTNAME("unicodeText"), t_valueref);
    
	// OXT-Beyond: a block with neither of the two has no text. It has no value
	//   here then, unless it has a style or metadata, and the engine ended.
	if (t_valueref == nil || OXTValueIsEmpty(t_valueref) || OXTValueGetTypeCode(t_valueref) == kOXTValueTypeCodeArray)
		return;
	
	OXTAutoStringRef t_temp;
	/* UNCHECKED */ ctxt . ConvertToString(t_valueref, &t_temp);
    
    t_start_index = 0;
	t_text_length = OXTStringGetLength(*t_temp);
	while(t_start_index < t_text_length)
	{
		bool t_add_paragraph;
		uindex_t t_text_initial_start_index;
		uindex_t t_text_end_index;
		t_text_initial_start_index = t_start_index;
        
		if (OXTStringFirstIndexOfChar(*t_temp, '\n', t_start_index, kOXTStringOptionCompareExact, t_text_end_index))
		{
			t_start_index = t_text_end_index + 1;
			t_add_paragraph = true;
		}
		else
		{
			t_start_index += t_text_length;
			t_text_end_index = t_start_index;
			t_add_paragraph = false;
		}

		// We now add the range initial...final as a block.
        OXTAutoStringRef t_substring;
        OXTStringCopySubstring(*t_temp, OXTRangeMakeMinMax(t_text_initial_start_index, t_text_end_index), &t_substring);
		parsestyledtextappendblock(t_paragraph, *t_style_entry, *t_substring, *t_metadata);

		// And, if we need a new paragraph, add it.
		if (t_add_paragraph)
			t_paragraph = parsestyledtextappendparagraph(nil, nil, true, x_paragraphs);
	}
}

void OXTField::parsestyledtextarray(OXTArrayRef p_styled_text, bool p_paragraph_break, OXTParagraph*& x_paragraphs)
{	
	OXTAutoArray<OXTStyledTextSequence> t_open;
	if (!t_open . Push({p_styled_text, 1, p_paragraph_break}))
		return;

	while(t_open . Size() > 0)
	{
		OXTStyledTextSequence& t_sequence = t_open[t_open . Size() - 1];
		if (t_sequence . next_index > OXTArrayGetCount(t_sequence . array))
		{
			// (The list keeps its room, which Shrink gives back each time.)
			OXTStyledTextSequence t_done;
			t_open . Pop(t_done);
			continue;
		}

		// Lookup the index - this shouldn't ever fail as its a sequence
		// but just continue gracefully if it does.
		OXTValueRef t_entry;
		if (!OXTArrayFetchValueAtIndex(t_sequence . array, t_sequence . next_index++, t_entry))
			continue;
		
		// If the entry isn't an array, just continue.
		if (!OXTValueIsArray(t_entry))
			continue;
			
		// If the array is a sequence, its elements come before the next one.
		if (OXTArrayIsSequence((OXTArrayRef)t_entry))
		{
			if (!t_open . Push({(OXTArrayRef)t_entry, 1, t_sequence . paragraph_break}))
				return;
			continue;
		}
		
		// Fetch the style array.
		OXTValueRef t_style_entry;
		if (!OXTArrayFetchValue((OXTArrayRef)t_entry, false, OXTN_style, t_style_entry))
			t_style_entry = nil;

		// MW-2012-11-13: [[ ParaMetadata ]] Fetch the metadata (if any)
        OXTAutoStringRef t_metadata;
		OXTValueRef t_metadata_val = nil;
		if (!OXTArrayFetchValue((OXTArrayRef)t_entry, false, OXTN_metadata, t_metadata_val))
			t_metadata_val = nil;
		if (t_metadata_val != nil)
        {
            OXTExecContext ctxt(nil, nil, nil);
            /* UNCHECKED */ ctxt . ConvertToString(t_metadata_val, &t_metadata);
		}

		// If the array looks like a paragraph array, then treat it as such.
		OXTValueRef t_runs_entry;
		if (!OXTArrayFetchValue((OXTArrayRef)t_entry, false, OXTN_runs, t_runs_entry))
			t_runs_entry = nil;

		if (t_runs_entry != nil)
		{
			// To continue, the value must either be a sequence-style array or
			// empty.
			OXTArrayRef t_runs_array;
			if (OXTValueIsArray(t_runs_entry))
			{
				t_runs_array = (OXTArrayRef)t_runs_entry;	
				if (!OXTArrayIsEmpty(t_runs_array) && !OXTArrayIsSequence(t_runs_array))
					continue;
			}
			else if (!OXTValueIsEmpty(t_runs_entry))
				continue;
			else
				t_runs_array = nil;
			
			// Begin paragraph with style
			if (t_style_entry != nil && OXTValueIsArray(t_style_entry))
				parsestyledtextappendparagraph((OXTArrayRef)t_style_entry, *t_metadata, false, x_paragraphs);
			else
				parsestyledtextappendparagraph(nil, *t_metadata, false, x_paragraphs);
					
			// Finally, we are a sequence so loop through all the elements.
			if (t_runs_array != nil)
				for(uint32_t j = 1; j <= OXTArrayGetCount(t_runs_array); j++)
				{
					OXTValueRef t_block_entry;
					if (!OXTArrayFetchValueAtIndex(t_runs_array, j, t_block_entry))
						continue;
					
					if (!OXTValueIsArray(t_block_entry))
						continue;

					parsestyledtextblockarray((OXTArrayRef)t_block_entry, x_paragraphs);
				}
			
			// End paragraph
			t_sequence . paragraph_break = true;
			
			continue;
		}
		
		// If we need a new paragraph, add one.
		if (t_sequence . paragraph_break)
		{
			t_sequence . paragraph_break = false;
			parsestyledtextappendparagraph(nil, nil, false, x_paragraphs);
		}
			
		// Finally, attempt to parse a block array.
		parsestyledtextblockarray((OXTArrayRef)t_entry, x_paragraphs);
	}
}

////////////////////////////////////////////////////////////////////////////////
