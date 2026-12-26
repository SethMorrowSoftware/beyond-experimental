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

// Opens and saves the file of a stack: what kind of file it is, its header, a
// stack that is only a script, and a save that keeps the file it replaces until
// the new one is written. What is in the stack is read and written by the other
// stackfile-*.cpp, and some of its values where they are defined: arrays of the
// older formats in foundation-legacy.cpp, gradients in gradient.cpp, shadows and
// glows in bitmapeffect.cpp and the table of fonts in fonttable.cpp.

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"

#include "dispatch.h"
#include "startup.h"
#include "files-settings.h"
#include "interface-settings.h"
#include "stack.h"
#include "currentstacks.h"
#include "card.h"
#include "hc.h"
#include "util.h"
#include "param.h"
#include "osspec.h"
#include "globals.h"
#include "mode.h"
#include "font.h"
#include "stacksecurity.h"
#include "scriptpt.h"
#include "parentscript.h"
#include "scriptresult.h"
#include "stackfileformat.h"

////////////////////////////////////////////////////////////////////////////////

static bool attempt_to_loadfile(IO_handle& r_stream, MCStringRef& r_path, const char *p_path_format, ...)
{
	MCAutoStringRef t_trial_path;

	va_list t_args;
	va_start(t_args, p_path_format);
	/* UNCHECKED */ MCStringFormatV(&t_trial_path, p_path_format, t_args);
	va_end(t_args);

	IO_handle t_trial_stream;
	t_trial_stream = MCS_open(*t_trial_path, kMCOpenFileModeRead, True, False, 0);

	if (t_trial_stream != nil)
	{
		r_path = (MCStringRef)MCValueRetain(*t_trial_path);
		r_stream = t_trial_stream;
		return true;
	}

	return false;
}

Boolean MCDispatch::openstartup(MCStringRef sname, MCStringRef& outpath, IO_handle &stream)
{
	if (enginedir == nil)
		return False;

	if (attempt_to_loadfile(stream, outpath, "%s/%@", startdir, sname))
		return True;

	if (attempt_to_loadfile(stream, outpath, "%s/%@", enginedir, sname))
		return True;

	return False;
}

Boolean MCDispatch::openenv(MCStringRef sname, MCStringRef env,
                            MCStringRef& outpath, IO_handle &stream, uint4 offset)
{

	MCAutoStringRef t_env;
	if (!MCS_getenv(env, &t_env))
		return False;

	bool t_found;
	t_found = false;

	MCStringRef t_rest_of_env;
	t_rest_of_env = MCValueRetain(env);
	while(!t_found && !MCStringIsEmpty(t_rest_of_env))
	{
		MCAutoStringRef t_env_path;
		MCStringRef t_next_rest_of_env;
		/* UNCHECKED */ MCStringDivideAtChar(t_rest_of_env, ENV_SEPARATOR, kMCStringOptionCompareExact, &t_env_path, t_next_rest_of_env);
		if (attempt_to_loadfile(stream, outpath, "%@/%@", *t_env_path, sname))
			t_found = true;

		MCValueRelease(t_rest_of_env);
		t_rest_of_env = t_next_rest_of_env;
	}

	MCValueRelease(t_rest_of_env);

	return t_found;
}

IO_stat readheader(IO_handle& stream, uint32_t& r_version)
{
	char tnewheader[kMCStackFileVersionStringLength + 1];
	if (IO_read(tnewheader, kMCStackFileVersionStringLength, stream) != IO_NORMAL)
		return IO_ERROR;
	tnewheader[kMCStackFileVersionStringLength] = '\0'; /* nul-terminate */
	
	// AL-2014-10-27: [[ Bug 12558 ]] Check for valid header prefix
	if (!MCStackFileParseVersionNumber(tnewheader, r_version))
	{
		char theader[kMCStackFileMetaCardVersionStringLength + 1];
		theader[kMCStackFileMetaCardVersionStringLength] = '\0';
		uint4 offset;
		strncpy(theader, tnewheader, kMCStackFileVersionStringLength);
		if (IO_read(theader + kMCStackFileVersionStringLength, kMCStackFileMetaCardVersionStringLength - kMCStackFileVersionStringLength, stream) == IO_NORMAL
			&& MCU_offset(kMCStackFileMetaCardSignature, theader, offset))
		{
			if (theader[offset - 1] != '\n' || theader[offset - 2] == '\r')
			{
				MCScriptResultSet("stack was corrupted by a non-binary file transfer");
				return IO_ERROR;
			}

			r_version = (theader[offset + kMCStackFileMetaCardSignatureLength] - '0') * 1000;
			r_version += (theader[offset + kMCStackFileMetaCardSignatureLength + 2] - '0') * 100;
		}
		else
			return IO_ERROR;
	}

	return IO_NORMAL;
}

bool MCDispatch::streamstackisscriptonly(IO_handle stream)
{
    uint32_t t_version;
    return readheader(stream, t_version) != IO_NORMAL;
}

// This method reads a stack from the given stream. The stack is set to
// have parent MCDispatch, and the path of the engine for its filename. It is designed to be used
// for embedded stacks/deployed stacks/revlet stacks.
IO_stat MCDispatch::readstartupstack(IO_handle stream, MCStack*& r_stack)
{
    MCAutoStringRef t_filename;
	// MM-2013-10-30: [[ Bug 11333 ]] Set the filename of android mainstack to apk/mainstack (previously was just apk).
	//   This solves relative file path referencing issues.
#ifdef TARGET_SUBPLATFORM_ANDROID
    /* UNCHECKED */ MCStringFormat(&t_filename, "%@/mainstack", MCStartupGetEnginePath());
#else
   	t_filename = MCStartupGetEnginePath();
#endif

    const char* t_result = nullptr;
    MCStack* t_stack = nullptr;
    if (trytoreadbinarystack(*t_filename, kMCEmptyString, stream, this,
                             t_stack, t_result) != IO_NORMAL ||
        t_stack == nullptr)
    {
        return IO_ERROR;
    }
    
    // We are reading the startup stack, so this becomes the root of the
    // stack list. This must happen prior to resolving parent scripts
    // because otherwise there are no mainstacks, which can cause a
    // crash when searching substacks.
    stacks = t_stack;
    
	// Mark the stack as needed parentscript resolution. This is done after
	// aux stacks have been loaded.
	if (s_loaded_parent_script_reference)
		t_stack -> setextendedstate(True, ECS_USES_PARENTSCRIPTS);
    
    r_stack = t_stack;
	return IO_NORMAL;
}

IO_stat MCDispatch::readscriptonlystartupstack(IO_handle stream, uindex_t p_length, MCStack*& r_stack)
{
    MCAutoStringRef t_filename;
    // MM-2013-10-30: [[ Bug 11333 ]] Set the filename of android mainstack to apk/mainstack (previously was just apk).
    //   This solves relative file path referencing issues.
#ifdef TARGET_SUBPLATFORM_ANDROID
    /* UNCHECKED */ MCStringFormat(&t_filename, "%@/mainstack", MCStartupGetEnginePath());
#else
   	t_filename = MCStartupGetEnginePath();
#endif
    
    const char* t_result = nullptr;
    MCStack* t_stack = nullptr;
    
    // Read a script-only stack from the stream
    if (trytoreadscriptonlystackofsize(*t_filename, stream,
                                       p_length, this,
                                       t_stack, t_result) != IO_NORMAL
        || t_stack == nullptr)
        return IO_ERROR;

    // We are reading the startup stack, so this becomes the root of the
    // stack list.
    stacks = t_stack;
    
    // Mark the stack as needed parentscript resolution. This is done after
    // aux stacks have been loaded.
    if (s_loaded_parent_script_reference)
        t_stack -> setextendedstate(True, ECS_USES_PARENTSCRIPTS);
    
    r_stack = t_stack;
    return IO_NORMAL;
}

// MW-2012-02-17: [[ LogFonts ]] Load a stack file, ensuring we clear up any
//   font table afterwards - regardless of errors.
IO_stat MCDispatch::readfile(MCStringRef p_openpath, MCStringRef p_name, IO_handle &stream, MCStack *&sptr)
{
	// Various places like to call this function with the first two parameters as NULL
	if (p_openpath == nil)
		p_openpath = kMCEmptyString;
	if (p_name == nil)
		p_name = kMCEmptyString;
	
	IO_stat stat;
	stat = doreadfile(p_openpath, p_name, stream, sptr);

	MCLogicalFontTableFinish();

	return stat;
}

IO_stat MCDispatch::trytoreadbinarystack(MCStringRef p_openpath,
                                         MCStringRef p_name,
                                         IO_handle &x_stream,
                                         MCObject* p_parent,
                                         MCStack* &r_stack,
                                         const char* &r_result)
{
    uint32_t t_version;
    if (readheader(x_stream, t_version) != IO_NORMAL)
    {
        return IO_NORMAL;
    }
    
    if (t_version > kMCStackFileFormatCurrentVersion)
    {
        r_result = "stack was produced by a newer version";
        return checkloadstat(IO_ERROR);
    }
    
    // MW-2008-10-20: [[ ParentScripts ]] Set the boolean flag that tells us whether
    //   parentscript resolution is required to false.
    s_loaded_parent_script_reference = false;
    
    // MW-2013-11-19: [[ UnicodeFileFormat ]] newsf is no longer used.
    uint1 charset, type;
    if (IO_read_uint1(&charset, x_stream) != IO_NORMAL
        || IO_read_uint1(&type, x_stream) != IO_NORMAL
        || IO_discard_cstring_legacy(x_stream, 2) != IO_NORMAL)
    {
        r_result = "stack is corrupted, check for ~ backup file";
        return checkloadstat(IO_ERROR);
    }

    IO_set_charset(charset);

    MCStack *t_stack;
    if (!MCStackSecurityCreateStack(t_stack))
    {
        r_result = "couldn't create stack";
        return checkloadstat(IO_ERROR);
    }
    
    if (p_parent != nullptr)
        t_stack -> setparent(p_parent);
    else if (stacks != nullptr)
        t_stack->setparent(stacks);
    else
        t_stack->setparent(this);

    t_stack->setfilename(p_openpath);
    
    if (MCModeCanLoadHome() && type == OT_HOME)
    {
        // MW-2013-11-19: [[ UnicodeFileFormat ]] These strings are never written out, so
        //   legacy.
        if (IO_discard_cstring_legacy(x_stream, 2) != IO_NORMAL
            || IO_discard_cstring_legacy(x_stream, 2) != IO_NORMAL)
        {
            r_result = "stack is corrupted, check for ~ backup file";
            return checkloadstat(IO_ERROR);
        }
    }
    
    if (IO_read_uint1(&type, x_stream) != IO_NORMAL
        || (type != OT_STACK && type != OT_ENCRYPT_STACK)
        || t_stack->load(x_stream, t_version, type) != IO_NORMAL)
    {
        r_result = "stack is corrupted, check for ~ backup file";
        destroystack(t_stack, False);
        return checkloadstat(IO_ERROR);
    }
    
    // MW-2011-08-09: [[ Groups ]] Make sure F_GROUP_SHARED is set
    //   appropriately.
    t_stack -> checksharedgroups();
    
    if (t_stack->load_substacks(x_stream, t_version) != IO_NORMAL
        || IO_read_uint1(&type, x_stream) != IO_NORMAL
        || type != OT_END)
    {
        r_result = "stack is corrupted, check for ~ backup file";
        destroystack(t_stack, False);
        return checkloadstat(IO_ERROR);
    }
    
    r_stack = t_stack;
    return IO_NORMAL;
}

static MCStack* script_only_stack_from_bytes(uint8_t *p_bytes,
                                             uindex_t p_size,
                                             MCStringEncoding p_encoding)
{
    MCAutoStringRef t_raw_script_string, t_lc_script_string;
    MCStringLineEndingStyle t_line_encoding_style;
    
    if (!MCStringCreateWithBytes(p_bytes, p_size, p_encoding, false,
                                 &t_raw_script_string) ||
        !MCStringNormalizeLineEndings(*t_raw_script_string,
                                      kMCStringLineEndingStyleLF, 
                                      kMCStringLineEndingOptionNormalizePSToLineEnding |
                                      kMCStringLineEndingOptionNormalizeLSToVT,
                                      &t_lc_script_string,
                                      &t_line_encoding_style))
    {
        return nullptr;
    }
    
    // Now attempt to parse the header line:
    //   'script' <string>
    MCScriptPoint sp(*t_lc_script_string);
    
    // Parse 'script' token.
    if (sp . skip_token(SP_FACTOR, TT_PROPERTY, P_SCRIPT) != PS_NORMAL)
    {
        return nullptr;
    }
    
    // Parse <string> token.
    Symbol_type t_type;
    if (sp . next(t_type) != PS_NORMAL || t_type != ST_LIT)
    {
        return nullptr;
    }
    
    MCNewAutoNameRef t_script_name = sp.gettoken_nameref();
    
    // If 'with' is next then parse the behavior reference.
    MCNewAutoNameRef t_behavior_name;
    if (sp.skip_token(SP_REPEAT, TT_UNDEFINED, RF_WITH) == PS_NORMAL)
    {
        // Ensure 'behavior' is next 
        if (sp.skip_token(SP_FACTOR, TT_PROPERTY, P_PARENT_SCRIPT) != PS_NORMAL)
        {
            return nullptr;
        }
        
        // Read the behavior name
        if (sp.next(t_type) != PS_NORMAL || t_type != ST_LIT)
        {
            return nullptr;
        }
        
        t_behavior_name = sp.gettoken_nameref();
    }

    // Parse end of line.
    Parse_stat t_stat;
    t_stat = sp . next(t_type);
    if (t_stat != PS_EOL && t_stat != PS_EOF)
        return nullptr;
    
    // MW-2014-10-23: [[ Bug ]] Make sure we trim the correct number of lines.
    // SN-2014-10-16: [[ Merge-6.7.0-rc-3 ]] Update to StringRef
    // Now trim the ep down to the remainder of the script.
    // Trim the header.
    // OXT-Beyond: The header is one line, and one more for each line feed that
    //   a comment or a '\' put in it: those that the script point counted. The
    //   search for the next line feed began at the one just found, so it found
    //   that again, and the header's other lines became the start of the script.
    uint32_t t_lines = sp.getline() + 1;
    uindex_t t_index = 0;
    while (t_lines > 0)
    {
        uindex_t t_line_feed;
        if (!MCStringFirstIndexOfChar(*t_lc_script_string, '\n', t_index,
                                      kMCStringOptionCompareExact, t_line_feed))
        {
            // The file ends with the header, so there is no script. All of the
            //   header but its first letter became the script here.
            t_index = MCStringGetLength(*t_lc_script_string);
            break;
        }
        
        // The next line starts after the line feed.
        t_index = t_line_feed + 1;
        t_lines -= 1;
    }
    
    // t_index is now where the script starts
    MCAutoStringRef t_lc_script_body;
    
    // We copy the body of the stack script
    if (!MCStringCopySubstring(*t_lc_script_string,
                               MCRangeMake(t_index,
                                           MCStringGetLength(*t_lc_script_string)
                                           - t_index), &t_lc_script_body))
    {
        return nullptr;
    }
    
    // Create a stack.
    MCStack *t_stack;
    if (!MCStackSecurityCreateStack(t_stack))
        return nullptr;
    
    // Set it up as script only.
    t_stack -> setasscriptonly(*t_lc_script_body);
    
    // Set its name.
    t_stack -> setname(*t_script_name);
    
    // Save line endings from raw script string to restore when saving file.
    t_stack -> setlineencodingstyle(t_line_encoding_style);

    // If we parsed a behavior reference, then set it.
    if (*t_behavior_name != nullptr)
    {
        t_stack->setparentscript_onload(0, *t_behavior_name);
    }
    
    return t_stack;
}

IO_stat MCDispatch::trytoreadscriptonlystackofsize(MCStringRef p_openpath,
                                                   IO_handle &x_stream,
                                                   uindex_t p_size,
                                                   MCObject* p_parent,
                                                   MCStack* &r_stack,
                                                   const char* &r_result)
{
    MCAutoPointer<byte_t[]> t_bytes = new byte_t[p_size];
    if (IO_read(*t_bytes, p_size, x_stream) == IO_ERROR)
    {
        return checkloadstat(IO_ERROR);
    }
    
    uindex_t t_bom_size = 0;
    MCFileEncodingType t_file_encoding =
        MCS_resolve_BOM_from_bytes(*t_bytes, p_size, t_bom_size);
    
    MCStringEncoding t_string_encoding;
    switch (t_file_encoding)
    {
        case kMCFileEncodingUTF8:
            t_string_encoding = kMCStringEncodingUTF8;
            break;
        case kMCFileEncodingUTF16:
            t_string_encoding = kMCStringEncodingUTF16;
            break;
        case kMCFileEncodingUTF16BE:
            t_string_encoding = kMCStringEncodingUTF16BE;
            break;
        case kMCFileEncodingUTF16LE:
            t_string_encoding = kMCStringEncodingUTF16LE;
            break;
        default:
            // Assume native
            t_string_encoding = kMCStringEncodingNative;
            break;
    }
    
    MCStack *t_stack = script_only_stack_from_bytes(*t_bytes + t_bom_size,
                                                    p_size - t_bom_size,
                                                    t_string_encoding);
    if (t_stack == nullptr)
        return IO_NORMAL;
    
    // Set its parent.
    if (p_parent != nullptr)
        t_stack -> setparent(p_parent);
    else if (stacks != nullptr)
        t_stack->setparent(stacks);
    else
        t_stack->setparent(this);
    
    // Set its filename.
    t_stack->setfilename(p_openpath);
    
    // Make it invisible
    t_stack -> setflag(False, F_VISIBLE);
    
    r_stack = t_stack;
    return IO_NORMAL;
}

IO_stat MCDispatch::trytoreadscriptonlystack(MCStringRef p_openpath,
                                             IO_handle &x_stream,
                                             MCObject* p_parent,
                                             MCStack* &r_stack,
                                             const char* &r_result)
{
    // Load the file into memory - we need to process a byteorder mark and any
    // line endings.
    uindex_t t_size = static_cast<uindex_t>(MCS_fsize(x_stream));
    
    if (trytoreadscriptonlystackofsize(p_openpath, x_stream, t_size,
                                       p_parent, r_stack, r_result)
        != IO_NORMAL)
    {
        r_result = "failed to load script only stack";
        return checkloadstat(IO_ERROR);
    }
    
    return IO_NORMAL;
}

void MCDispatch::processstack(MCStringRef p_openpath, MCStack* &x_stack)
{
    if (stacks != NULL)
    {
        MCStack *tstk = stacks;
        do
        {
            if (x_stack->hasname(tstk->getname()))
            {
                MCNewAutoNameRef t_stack_name = x_stack->getname();
                
                delete x_stack;
                x_stack = nullptr;
                
                
                if (MCStringIsEqualTo(tstk -> getfilename(), p_openpath, kMCStringOptionCompareCaseless))
                    x_stack = tstk;
                else
                {
                    MCDefaultStackGet()->getcard()->message_with_valueref_args(MCM_reload_stack, tstk->getname(), p_openpath);
                    tstk = stacks;
                    do
                    {
                        if (MCNameIsEqualToCaseless(*t_stack_name, tstk->getname()))
                        {
                            x_stack = tstk;
                            break;
                        }
                        tstk = (MCStack *)tstk->next();
                    }
                    while (tstk != stacks);
                }
                return;
            }
            tstk = (MCStack *)tstk->next();
        }
        while (tstk != stacks);
    }
    
    appendstack(x_stack);
    
    x_stack->extraopen(false);
    
    // MW-2008-10-28: [[ ParentScript ]]
    // We just loaded a stackfile, so check to see if parentScript resolution
    // is required and if so do it.
    // MW-2009-01-28: [[ Inherited parentScripts ]]
    // Resolving parentScripts may allocate memory, so 'resolveparentscripts'
    // will return false if it fails to allocate what it needs. At some point
    // this needs to be dealt with by deleting the stack and returning an error,
    // *However* at the time of writing, 'readfile' isn't designed to handle
    // this - so we just ignore the result for now (note that all the 'load'
    // methods *fail* to check for no-memory errors!).
    if (s_loaded_parent_script_reference)
    {
        x_stack -> resolveparentscripts();
        x_stack -> setextendedstate(True, ECS_USES_PARENTSCRIPTS);
    }
}

// MW-2012-02-17: [[ LogFonts ]] Actually load the stack file (wrapped by readfile
//   to handle font table cleanup).
IO_stat MCDispatch::doreadfile(MCStringRef p_openpath, MCStringRef p_name, IO_handle &stream, MCStack* &r_stack)
{
    MCScriptResultClear();
    
    const char* t_result = nullptr;
    MCStack *t_stack = nullptr;
    
	if (trytoreadbinarystack(p_openpath, p_name, stream, nullptr,
                             t_stack, t_result) != IO_NORMAL)
    {
        /* UNCHECKED */ MCScriptResultSetValue(MCSTR(t_result));
        return IO_ERROR;
    }
    
    // If there was no IO error but it wasn't a binary stack then try as script-only
    if (t_stack == nullptr)
    {
        // Reset to position 0.
        MCS_seek_set(stream, 0);
    
        if (trytoreadscriptonlystack(p_openpath, stream, nullptr,
                                     t_stack, t_result) != IO_NORMAL)
        {
            /* UNCHECKED */ MCScriptResultSetValue(MCSTR(t_result));
            return IO_ERROR;
        }
    }
    
    // MW-2014-09-30: [[ ScriptOnlyStack ]] If we managed to load a stack as either binary
    //   or script, then do the normal processing.
    if (t_stack != nullptr)
    {
        processstack(p_openpath, t_stack);
        r_stack = t_stack;
        return IO_NORMAL;
    }
    
    // MW-2014-09-30: [[ ScriptOnlyStack ]] Finally attempt to load the script in legacy
    //   modes - either as a single script, or as a HyperCard conversion.
    MCS_seek_set(stream, 0);
    if (stacks == NULL)
    {
        MCStartupSetHasUI(false);
        MCScreenReplace(new (nothrow) MCUIDC);
        /* UNCHECKED */ MCStackSecurityCreateStack(stacks);
        MCDefaultStackSetForGood(stacks);
        stacks->setparent(this);
        stacks->setname_cstring("revScript");
        uint4 size = (uint4)MCS_fsize(stream);
        /* UNCHECKED */ MCAutoPointer<char[]> script = new (nothrow) char[size + 2];
        script[size] = '\n';
        script[size + 1] = '\0';
        if (IO_read(*script, size, stream) != IO_NORMAL)
            return IO_ERROR;
        MCAutoStringRef t_script_str;
        /* UNCHECKED */ MCStringCreateWithCString(*script, &t_script_str);
        if (!stacks -> setscript_from_commandline(*t_script_str))
            return IO_ERROR;
    }
    else
    {
        // MW-2008-06-12: [[ Bug 6476 ]] Media won't open HC stacks
        if (!MCdispatcher->cut(True) || hc_import(p_name, stream, t_stack) != IO_NORMAL)
        {
            MCScriptResultSet("file is not a stack");
            return IO_ERROR;
        }
        r_stack = t_stack;
	}
    
	return IO_NORMAL;
}

IO_stat MCDispatch::loadfile(MCStringRef p_name, MCStack *&sptr)
{
    IO_handle stream;
	MCAutoStringRef t_open_path;

	bool t_found;
	t_found = false;
	if (!t_found)
	{
		if ((stream = MCS_open(p_name, kMCOpenFileModeRead, True, False, 0)) != NULL)
        {
            // SN-20015-06-01: [[ Bug 15432 ]] We want to use MCS_resolvepath to
            //  keep consistency and let '~' be resolved as it is in MCS_open
            //  MCS_resolve_path leaves a backslash-delimited path on Windows,
            //  and MCS_get_canonical_path is made to cope with this.
            //  In 7.0, MCS_resolvepath does not return a native path.
            t_found = MCS_resolvepath(p_name, &t_open_path);
		}
	}
    
	if (!t_found)
    {
        // SN-2014-11-18: [[ Bug 14043 ]] If p_path is was not correct, we then use the leaf, and append it to different locations
        //  in all the next steps.
        MCAutoStringRef t_leaf_name;
		uindex_t t_leaf_index;
		if (MCStringLastIndexOfChar(p_name, PATH_SEPARATOR, UINDEX_MAX, kMCStringOptionCompareExact, t_leaf_index))
			/* UNCHECKED */ MCStringCopySubstring(p_name, MCRangeMakeMinMax(t_leaf_index + 1, MCStringGetLength(p_name)), &t_leaf_name);
		else
			t_leaf_name = p_name;
		if ((stream = MCS_open(*t_leaf_name, kMCOpenFileModeRead, True, False, 0)) != NULL)
        {
            t_found = MCS_resolvepath(*t_leaf_name, &t_open_path);
		}

        if (!t_found)
        {
            // SN-2014-11-18: [[ Bug 14043 ]] The whole path was appended, instead of only the leaf.
            if (openstartup(*t_leaf_name, &t_open_path, stream) ||
                openenv(*t_leaf_name, MCSTR("MCPATH"), &t_open_path, stream, 0) ||
                openenv(*t_leaf_name, MCSTR("PATH"), &t_open_path, stream, 0))
                t_found = true;
        }
        
        if (!t_found)
        {
            
            MCAutoStringRef t_homename;
            if (MCS_getenv(MCSTR("HOME"), &t_homename) && !MCStringIsEmpty(*t_homename))
            {
                MCAutoStringRef t_trimmed_homename;
                if (MCStringGetCharAtIndex(*t_homename, MCStringGetLength(*t_homename) - 1) == '/')
                /* UNCHECKED */ MCStringCopySubstring(*t_homename, MCRangeMake(0, MCStringGetLength(*t_homename) - 1), &t_trimmed_homename);
                else
                    t_trimmed_homename = *t_homename;
                
                // SN-2014-11-18: [[ Bug 14043 ]] The whole path was appended, instead of only the leaf.
                if (!t_found)
                    t_found = attempt_to_loadfile(stream, &t_open_path, "%@/%@", *t_trimmed_homename, *t_leaf_name);
                
                if (!t_found)
                    t_found = attempt_to_loadfile(stream, &t_open_path, "%@/stacks/%@", *t_trimmed_homename, *t_leaf_name);
                
                if (!t_found)
                    t_found = attempt_to_loadfile(stream, &t_open_path, "%@/components/%@", *t_trimmed_homename, *t_leaf_name);
            }
        }
    }


	if (stream == NULL)
	{
		return IO_ERROR;
	}
	IO_stat stat = readfile(*t_open_path, p_name, stream, sptr);
	MCS_close(stream);
	return stat;
}

void MCDispatch::cleanup(IO_handle stream, MCStringRef linkname, MCStringRef bname)
{
	if (stream != NULL)
		MCS_close(stream);
	MCS_unlink(linkname);
	if (bname != NULL)
		MCS_unbackup(bname, linkname);
}

IO_stat MCDispatch::savestack(MCStack *sptr, const MCStringRef p_fname, uint32_t p_version)
{
    IO_stat stat;
    
    // MW-2014-09-30: [[ ScriptOnlyStack ]] If the stack is scriptOnly, then save
    //   it differently.
    if (sptr -> isscriptonly())
    {
        stat = dosavescriptonlystack(sptr, p_fname);
    }
    else
    {
		/* If no version was specified, assume that current format was requested */
		if (UINT32_MAX == p_version)
		{
			p_version = kMCStackFileFormatCurrentVersion;
		}

		/* If the stack doesn't contain any features requiring a more recent version, use 7.0 format. */
		if (p_version > kMCStackFileFormatVersion_7_0 && sptr->geteffectiveminimumstackfileversion() <= kMCStackFileFormatVersion_7_0)
			p_version = kMCStackFileFormatVersion_7_0;

        stat = dosavestack(sptr, p_fname, p_version);
        
        MCLogicalFontTableFinish();
    }
    
	return stat;
}

// OXT-Beyond: the whole of a file, through the engine's own file calls,
// none of which sets the result; false when it cannot all be read
static bool MCDispatchReadWholeFile(MCStringRef p_path, MCDataRef& r_data)
{
	IO_handle t_stream;
	t_stream = MCS_open(p_path, kMCOpenFileModeRead, False, False, 0);
	if (t_stream == NULL)
		return false;

	int64_t t_size;
	t_size = MCS_fsize(t_stream);
	bool t_success;
	t_success = t_size >= 0 && t_size <= UINT32_MAX;
	if (t_success && t_size == 0)
	{
		MCS_close(t_stream);
		r_data = MCValueRetain(kMCEmptyData);
		return true;
	}

	MCAutoByteArray t_buffer;
	if (t_success)
		t_success = t_buffer . New((uindex_t)t_size);
	if (t_success)
		t_success = MCS_readfixed(t_buffer . Bytes(), (uint32_t)t_size, t_stream) == IO_NORMAL;
	MCS_close(t_stream);
	if (t_success)
		t_success = t_buffer . CreateData(r_data);
	return t_success;
}

// OXT-Beyond: p_data as the whole of a file, flushed; false when any of
// it could not be written
static bool MCDispatchWriteWholeFile(MCStringRef p_path, MCDataRef p_data)
{
	IO_handle t_stream;
	t_stream = MCS_open(p_path, kMCOpenFileModeWrite, False, False, 0);
	if (t_stream == NULL)
		return false;

	bool t_success;
	t_success = true;
	if (MCDataGetLength(p_data) > 0)
		t_success = IO_write(MCDataGetBytePtr(p_data), 1, MCDataGetLength(p_data), t_stream) == IO_NORMAL;
	if (t_success)
		t_success = MCS_flush(t_stream) == IO_NORMAL;
	MCS_close(t_stream);
	return t_success;
}

// MW-2014-09-30: [[ ScriptOnlyStack ]] Script only stacks get saved as a text file.
//   Everything but the stack script is lost.
IO_stat MCDispatch::dosavescriptonlystack(MCStack *sptr, const MCStringRef p_fname)
{
    if (MCModeCheckSaveStack(sptr, p_fname) != IO_NORMAL)
		return IO_ERROR;
	
    MCAutoStringRef linkname;
    if (!MCStringIsEmpty(p_fname))
        linkname = p_fname;
	else if (!MCStringIsEmpty(sptr -> getfilename()))
		linkname = sptr -> getfilename();
    else
    {
        MCScriptResultSet("stack does not have a filename");
        return IO_ERROR;
    }

    if (*linkname == NULL)
	{
		MCScriptResultSet("can't open stack script file, bad path");
		return IO_ERROR;
	}
	if (MCS_noperm(*linkname))
	{
		MCScriptResultSet("can't open stack script file, no permission");
		return IO_ERROR;
	}
    
    // Compute the body of the script file.
	MCAutoStringRef t_converted;

	// MW-2014-10-24: [[ Bug 13791 ]] We need to post-process the generated string on some
	//   platforms for line-ending conversion so temporarily need a stringref - hence we
	//   put the processing in its own block.
	{
		MCAutoStringRef t_script_body;

        // Ensure script isn't encrypted if a password was removed in session
        sptr -> unsecurescript(sptr);
        
        // Write out the standard script stack header with behavior reference 
        // (if applicable) and then the script itself
        MCParentScript *t_parent_script = sptr->getparentscript();
        if (t_parent_script != nullptr &&
            t_parent_script->GetObjectId() == 0)
        {
            MCStringFormat(&t_script_body,
                           "script \"%@\" with behavior \"%@\"\n%@",
                           sptr->getname(),
                           t_parent_script->GetObjectStack(),
                           sptr->_getscript());
        }
        else
        {
            MCStringFormat(&t_script_body, "script \"%@\"\n%@", sptr -> getname(), sptr->_getscript());
        }

        MCStringNormalizeLineEndings(*t_script_body, 
                                     sptr -> getlineencodingstyle(), 
                                     false,
                                     &t_converted, 
                                     nullptr);
	}
    
    // OXT-Beyond: the file is written in place, which keeps its links, its
    // permissions and its owner; so a write that stopped part way (a full
    // disk, a crash, a power cut) left it cut short, the script lost (seth's
    // decision 6A, 2026-10-31). A copy of the file as it was is made first,
    // at "<file>~" as a binary stack's save keeps one: it is put back over
    // the file when the write fails, and deleted once the new text is
    // written, so after a crash or a power cut it is still there. A "~" file
    // that is there already (an editor's backup, perhaps) is left alone, and
    // then, as when no copy can be made (a folder no file can be made in),
    // the save goes on without one, as it always did.
    MCAutoStringRef t_backup;
    MCAutoDataRef t_old_contents;
    bool t_have_backup;
    t_have_backup = false;
    if (MCStringFormat(&t_backup, "%@~", *linkname) &&
        MCS_exists(*linkname, True) &&
        !MCS_exists(*t_backup, True) && !MCS_exists(*t_backup, False) &&
        MCDispatchReadWholeFile(*linkname, &t_old_contents))
    {
        if (MCDispatchWriteWholeFile(*t_backup, *t_old_contents))
            t_have_backup = true;
        else
            MCS_unlink(*t_backup);
    }

    // Open the output stream.
	IO_handle stream;
    if ((stream = MCS_open(*linkname, kMCOpenFileModeWrite, True, False, 0)) == NULL)
	{
        // (the file is as it was)
        if (t_have_backup)
            MCS_unlink(*t_backup);
		MCScriptResultSet("can't open stack script file");
        return IO_ERROR;
    }

    // Convert the output string to UTF-8
    MCAutoStringRefAsUTF8String t_utf8_script;
    t_utf8_script .Lock(*t_converted);

    // Write out the byte-order mark, followed by the script body.
    // OXT-Beyond: and flush it, so that a write the system had held back
    // and then could not make is an error here too, not a file cut short
    // while the save said it had worked
    if (IO_write("\xEF\xBB\xBF", 1, 3, stream) != IO_NORMAL ||
        IO_write(*t_utf8_script, 1, t_utf8_script . Size(), stream) != IO_NORMAL ||
        MCS_flush(stream) != IO_NORMAL)
    {
        MCScriptResultSet("error writing stack script file");
        MCS_close(stream);
        // OXT-Beyond: the file as it was is put back, and its copy deleted;
        // when it cannot be put back, the copy stays
        if (t_have_backup && MCDispatchWriteWholeFile(*linkname, *t_old_contents))
            MCS_unlink(*t_backup);
        return IO_ERROR;
    }

    // Close the stream.
    MCS_close(stream);

    // OXT-Beyond: the new text is written: the copy goes
    if (t_have_backup)
        MCS_unlink(*t_backup);

    // Set the filename.
    sptr->setfilename(*linkname);
    
    return IO_NORMAL;
}

IO_stat MCDispatch::dosavestack(MCStack *sptr, const MCStringRef p_fname, uint32_t p_version)
{
	if (MCModeCheckSaveStack(sptr, p_fname) != IO_NORMAL)
		return IO_ERROR;
	
	MCAutoStringRef t_linkname;

	if (!MCStringIsEmpty(p_fname))
		t_linkname = p_fname;
	else if (!MCStringIsEmpty(sptr -> getfilename()))
		t_linkname = sptr -> getfilename();
	else
	{
		MCScriptResultSet("stack does not have a filename");
		return IO_ERROR;
	}
	
	if (MCS_noperm(*t_linkname))
	{
		MCScriptResultSet("can't open stack file, no permission");
		return IO_ERROR;
	}

	// The stack's file is made with the stackFileType
	MCFilesFileTypeOverride t_file_type(MCInterfaceFormatSettings() . stack_file_type);
	
	MCAutoStringRef t_backup;
	/* UNCHECKED */ MCStringFormat(&t_backup, "%@~", *t_linkname); 

	// OXT-Beyond: the file itself, when the name is a symbolic link's. It is
	// worked out before the file is moved aside: from then on the link points
	// nowhere, and macOS' engine opens no such link. The save failed there,
	// and the next one deleted the copy that had been moved aside, the only
	// one left; and a file that could not be written was put back in the
	// link's place. (Windows' engine replaces the link, as it did.)
	MCAutoStringRef t_path;
#ifndef _WIN32
	if (!MCS_exists(*t_linkname, True) || !MCS_resolvepath(*t_linkname, &t_path))
#endif
		t_path = *t_linkname;

	// OXT-Beyond: a "~" file is deleted here only when the file it is a copy
	// of is there, to be moved in its place. When it is not, the "~" file may
	// be all that is left of the stack (of a save that a crash stopped), so
	// it goes only once this save has worked.
	bool t_have_backup;
	t_have_backup = MCS_exists(*t_path, True);
	if (t_have_backup)
	{
		MCS_unlink(*t_backup);
		bool t_moved;
		t_moved = MCS_backup(*t_path, *t_backup);

		// OXT-Beyond: a file is not moved from one disk to another. When the
		// link is not on the file's, the copy goes beside the file itself,
		// unless there is something of that name already.
		if (!t_moved && !MCStringIsEqualTo(*t_path, *t_linkname, kMCStringOptionCompareExact))
		{
			MCAutoStringRef t_beside;
			if (MCStringFormat(&t_beside, "%@~", *t_path) &&
			    !MCS_exists(*t_beside, True) && !MCS_exists(*t_beside, False) &&
			    MCS_backup(*t_path, *t_beside))
			{
				t_backup . Reset(*t_beside);
				t_moved = true;
			}
		}

		if (!t_moved)
		{
			MCScriptResultSet("can't open stack backup file");
			return IO_ERROR;
		}
	}
	MCStringRef t_restore;
	t_restore = t_have_backup ? *t_backup : NULL;

	IO_handle stream;

	if ((stream = MCS_open(*t_path, kMCOpenFileModeWrite, True, False, 0)) == NULL)
	{
		MCScriptResultSet("can't open stack file");
		cleanup(stream, *t_path, t_restore);
		return IO_ERROR;
	}
	t_file_type . Restore();
	MCString errstring = "Error writing stack (disk full?)";
    
	// MW-2012-03-04: [[ StackFile5500 ]] Work out what header to emit, and the size.
	const char *t_header;
	uint32_t t_header_size;
	MCStackFileGetHeaderForVersion(p_version, t_header, t_header_size);
	
	if (IO_write(t_header, sizeof(char), t_header_size, stream) != IO_NORMAL
	        || IO_write_uint1(CHARSET, stream) != IO_NORMAL)
	{
		MCScriptResultSet(errstring);
		cleanup(stream, *t_path, t_restore);
		return IO_ERROR;
	}
	
	// MW-2013-11-19: [[ UnicodeFileFormat ]] Writing out for backwards-compatibility,
	//   so legacy.
	if (IO_write_uint1(OT_NOTHOME, stream) != IO_NORMAL
	        || IO_write_cstring_legacy(NULL, stream, 2) != IO_NORMAL)
	{ // was stackfiles
		MCScriptResultSet(errstring);
		cleanup(stream, *t_path, t_restore);
		return IO_ERROR;
	}
	
	// MW-2012-02-22; [[ NoScrollSave ]] Adjust the rect by the current group offset.
	MCGroupSaveOffset t_offset;
	
	// OXT-Beyond: and flush it, so that a write the system had held back and
	// then could not make is an error too. The end of the file was cut off on
	// a full disk, while the save said it had worked and deleted the copy
	MCScriptResultClear();
	if (sptr->save(stream, 0, false, p_version) != IO_NORMAL
	        || IO_write_uint1(OT_END, stream) != IO_NORMAL
	        || MCS_endwriting(stream) != IO_NORMAL)
	{
		if (MCScriptResultIsClear())
			MCScriptResultSet(errstring);
		cleanup(stream, *t_path, t_restore);
		return IO_ERROR;
	}
	MCS_close(stream);
	uint2 oldmask = MCS_getumask();
	uint2 newmask = ~oldmask & 00777;
	if (oldmask & 00400)
		newmask &= ~00100;
	if (oldmask & 00040)
		newmask &= ~00010;
	if (oldmask & 00004)
		newmask &= ~00001;
	MCS_setumask(oldmask);
	
	MCS_chmod(*t_linkname, newmask);
	
	if (!MCStringIsEmpty(sptr -> getfilename()) && !MCStringIsEqualTo(sptr -> getfilename(), *t_linkname, kMCCompareExact))
		MCS_copyresourcefork(sptr -> getfilename(), *t_linkname);
	else if (!MCStringIsEmpty(sptr -> getfilename()))
		MCS_copyresourcefork(*t_backup, *t_linkname);

	sptr->setfilename(*t_linkname);
	MCS_unlink(*t_backup);
	return IO_NORMAL;
}

////////////////////////////////////////////////////////////////////////////////

IO_stat MCStack::saveas(const MCStringRef p_fname, uint32_t p_version)
{
	// OXT-Beyond: a stack with no card is not saved: the templateStack is
	//   the only one (a stack file's stacks are given one when they are
	//   read, and a new stack when it is made), and it is no stack file's
	//   stack. This sent saveStackRequest to no card, and the engine
	//   crashed ("save the templateStack as ...").
	if (curcard == nil)
	{
		MCScriptResultSet("stack does not have a card");
		return IO_ERROR;
	}

	Exec_stat stat = curcard->message(MCM_save_stack_request);
	if (stat == ES_NOT_HANDLED || stat == ES_PASS)
	{
		MCStack *sptr = this;
		if (!MCdispatcher->ismainstack(sptr))
			sptr = sptr->parent.GetAs<MCStack>();
		return MCdispatcher->savestack(sptr, p_fname, p_version);
	}
	return IO_NORMAL;
}
