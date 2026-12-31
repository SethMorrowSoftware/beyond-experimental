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
//
//  Private Source File:
//    internal.cpp
//
//  Description:
//    This file contains the implementation of the internal engine command
//    syntax. Originally this was ide-only and hardcoded. It is now table-driven
//    with the verb table being specified per-mode.
//
//  Todo:
//    2009-06-29 MW Add support for generate_uuid for linux where libuuid is not
//                  available.
//
//  Changes:
//    2009-06-29 MW Added generate_uuid implementation for Linux based using
//                  libuuid.
//    2009-07-19 MW Added support for _internal sign command.
//    2010-05-09 MW Refactored into table-driven approach.
//                  Removed obsolete hooks and methods.
//
////////////////////////////////////////////////////////////////////////////////

#include "prefix.h"

#include "globdefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "filedefs.h"

#include "exec.h"
#include "scriptpt.h"
#include "oxterror.h"
#include "express.h"

#include "internal.h"

////////////////////////////////////////////////////////////////////////////////

extern OXTInternalVerbInfo OXTinternalverbs[];
extern OXTInternalVerbInfo OXTinternalverbs_base[];

OXTInternal::~OXTInternal(void)
{
	delete f_statement;
}

Parse_stat OXTInternal::parse(OXTScriptPoint& sp)
{
	Symbol_type t_type;
	
	initpoint(sp);

	if (sp . next(t_type) != PS_NORMAL || t_type != ST_ID)
	{
		sp.adderror(PE_INTERNAL_BADVERB);
		return PS_ERROR;
	}

	// Get the first token
    OXTAutoStringRef t_first_token;
    t_first_token = sp . gettoken_stringref();

	// Look for a match on the first token.
	for(uint32_t i = 0; OXTinternalverbs[i] . first_token != nil; i++)
        if (OXTStringIsEqualToCString(*t_first_token, OXTinternalverbs[i] . first_token, kOXTCompareExact))
		{
			// If the second token is non-nil then check for a match
			if (OXTinternalverbs[i] . second_token != nil)
			{
				// No next token means try the next entry
				if (sp . next(t_type) != PS_NORMAL)
					continue;
				
				// If the next token isn't an id, or doesn't match try
				// the next entry
				if (t_type != ST_ID ||
                    !OXTStringIsEqualToCString(sp . gettoken_stringref(), OXTinternalverbs[i] . second_token, kOXTCompareExact))
				{
					sp . backup();
					continue;
				}
			}

			// We've found a match, so construct the statement.
			f_statement = OXTinternalverbs[i] . factory();
		}

    if (f_statement == nullptr)
    {
        // Look for a match on the first token.
        for(uint32_t i = 0; OXTinternalverbs_base[i] . first_token != nil; i++)
            if (OXTStringIsEqualToCString(*t_first_token, OXTinternalverbs_base[i] . first_token, kOXTCompareExact))
            {
                // If the second token is non-nil then check for a match
                if (OXTinternalverbs_base[i] . second_token != nil)
                {
                    // No next token means try the next entry
                    if (sp . next(t_type) != PS_NORMAL)
                        continue;
                    
                    // If the next token isn't an id, or doesn't match try
                    // the next entry
                    if (t_type != ST_ID ||
                        !OXTStringIsEqualToCString(sp . gettoken_stringref(), OXTinternalverbs_base[i] . second_token, kOXTCompareExact))
                    {
                        sp . backup();
                        continue;
                    }
                }

                // We've found a match, so construct the statement.
                f_statement = OXTinternalverbs_base[i] . factory();
            }
    }
    
	if (f_statement == nil)
	{
		sp.adderror(PE_INTERNAL_BADVERB);
		return PS_ERROR;
	}

	if (f_statement -> parse(sp) != PS_NORMAL)
		return PS_ERROR;

	Parse_stat t_stat;
	t_stat = sp . next(t_type);
	if (t_stat != PS_EOF && t_stat != PS_EOL)
	{
		sp.adderror(PE_INTERNAL_BADEOS);
		return PS_ERROR;
	}

	return PS_NORMAL;
}

void OXTInternal::exec_ctxt(OXTExecContext &ctxt)
{
    f_statement -> exec_ctxt(ctxt);
    if (ctxt . GetExecStat() != ES_NORMAL)
        ctxt . Throw();
}

////////////////////////////////////////////////////////////////////////////////

#include "module-canvas.h"
#include "module-canvas-internal.h"

class OXTInternalVectorPathGetBBox: public OXTStatement
{
public:
	OXTInternalVectorPathGetBBox(void)
	{
		m_path_string = nil;
	}

	~OXTInternalVectorPathGetBBox(void)
	{
		delete m_path_string;
	}

	Parse_stat parse(OXTScriptPoint& sp)
	{
		if (sp . parseexp(False, True, &m_path_string) != PS_NORMAL)
		{
			sp.adderror(PE_PUT_BADEXP);
			return PS_ERROR;
		}

		return PS_NORMAL;
	}

    void exec_ctxt(OXTExecContext &ctxt)
    {
        OXTAutoStringRef t_path_string;
        if (!ctxt.EvalExprAsStringRef(m_path_string, EE_PROPERTY_NAS, &t_path_string))
            return;
        
        OXTCanvasPathRef t_canvas_path = nullptr;
        OXTCanvasPathMakeWithInstructionsAsString(*t_path_string, t_canvas_path);
        if (OXTErrorIsPending())
        {
            ctxt.Throw();
            return;
        }
        
        OXTGPathRef t_path = OXTCanvasPathGetOXTGPath(t_canvas_path);
        OXTGRectangle t_bbox;
        if (!OXTGPathGetBoundingBox(t_path, t_bbox))
        {
            ctxt.Throw();
            OXTValueRelease(t_canvas_path);
            return;
        }
        
        OXTValueRelease(t_canvas_path);
        
        OXTAutoStringRef t_bbox_string;
        if (!OXTStringFormat(&t_bbox_string, "%.10lf,%.10lf,%.10lf,%.10lf", t_bbox.origin.x, t_bbox.origin.y, t_bbox.origin.x+t_bbox.size.width, t_bbox.origin.y + t_bbox.size.height))
        {
            ctxt.Throw();
            return;
        }
        
        ctxt.SetTheResultToValue(*t_bbox_string);
    }
    
private:
    OXTExpression *m_path_string;
};

////////////////////////////////////////////////////////////////////////////////

template<class T> inline OXTStatement *class_factory(void)
{
	return new T;
}

OXTInternalVerbInfo OXTinternalverbs_base[] =
{
	{ "vectorpath", "getbbox", class_factory<OXTInternalVectorPathGetBBox> },
    { nullptr, nullptr, nullptr},
};

////////////////////////////////////////////////////////////////////////////////
