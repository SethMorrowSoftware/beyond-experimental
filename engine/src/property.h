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

//
// OXTProperty class declarations
//
#ifndef	PROPERTY_H
#define	PROPERTY_H

#include "express.h"
#include "exec-property.h"

class OXTChunk;

struct OXTPropertyTable
{
	uindex_t size;
	OXTPropertyInfo *table;
};

class OXTProperty : public OXTExpression
{
	Chunk_term tocount;
	Chunk_term ptype;
	Properties which;
	OXTAutoPointer<OXTChunk> target;
	Functions function;
	OXTAutoPointer<OXTVarref> destvar;
	Boolean effective;
	OXTNewAutoNameRef customprop;
	OXTAutoPointer<OXTExpression> customindex;
public:
	OXTProperty();
	virtual ~OXTProperty();
	virtual Parse_stat parse(OXTScriptPoint &sp, Boolean the);
	//virtual Exec_stat set(OXTExecPoint &);
	//virtual Exec_stat eval(OXTExecPoint &);
    virtual void eval_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value);
    virtual void set(OXTExecContext& ctxt, OXTExecValue p_value);
    OXTObject *getobj(OXTExecContext &ctxt);
    
    const OXTPropertyTable *getmodepropertytable(void) const { return &kModePropertyTable; }

private:
    void eval_variable_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value);
    void eval_function_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value);
    void eval_global_property_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value);
    void eval_object_property_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value);
    void eval_count_ctxt(OXTExecContext& ctxt, OXTExecValue& r_value);
    void set_variable(OXTExecContext& ctxt, OXTExecValue p_value);
	void set_global_property(OXTExecContext& ctxt, OXTExecValue p_value);
	void set_object_property(OXTExecContext& ctxt, OXTExecValue p_value);

    bool resolveprop(OXTExecContext& ctxt, Properties& r_which, OXTNameRef& r_prop_name, OXTNameRef& r_index_name);

    static OXTPropertyInfo kModeProperties[];
	static OXTPropertyTable kModePropertyTable;
};
#endif
