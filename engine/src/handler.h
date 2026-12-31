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
   Seth Morrow (2026), Mark Wieder (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */

#ifndef __OXT_HANDLER__
#define	__OXT_HANDLER__

struct OXTExecValue;

// A single variable definition. If 'init' is nil then it means the var should
// be created as a uql.
struct OXTHandlerVarInfo
{
	OXTNameRef name;
	OXTValueRef init;
};

struct OXTHandlerParamInfo
{
	OXTNameRef name;
	bool is_reference : 1;
};

struct OXTHandlerConstantInfo
{
	OXTNameRef name;
	OXTValueRef value;
};

class OXTHandler
{
	OXTHandlerlist *hlist;
	OXTStatement *statements;
	OXTVariable **vars;
	OXTVariable **globals;
	OXTContainer **params;
	OXTHandlerVarInfo *vinfo;
	OXTHandlerParamInfo *pinfo;
	OXTHandlerConstantInfo *cinfo;
	uindex_t nglobals;
	uindex_t npassedparams;
	uindex_t nparams;
	uindex_t nvnames;
	uindex_t npnames;
	uindex_t nconstants;
	uint2 executing;
	uint2 firstline;
	uint2 lastline;
	// MW-2011-06-22: [[ SERVER ]] This is the index of the file that this
	//   handler came from, it was loaded in server-script mode.
	uint2 fileindex;
	OXTNameRef name;
	Boolean prop;
	Boolean array;
	Boolean is_private;
	uint1 type;
	
	// MW-2013-11-08: [[ RefactorIt ]] The 'it' variable is now always defined
	//   and this varref is used by things that want to set it.
	OXTVarref *m_it;
	
	static Boolean gotpass;
public:
	OXTHandler(uint1 htype, bool p_is_private = false);
	~OXTHandler();

	OXTNameRef getname(void)
	{
		return name;
	}
	
	bool hasname(OXTNameRef other_name)
	{
		return OXTNameIsEqualToCaseless(name, other_name);
	}

	Parse_stat parse(OXTScriptPoint &sp, Boolean isprop);
    Exec_stat exec(OXTExecContext &, OXTParameter *);
	
    // OXT-Beyond: defined here, so that it costs no call: the fast paths of
    // the compile step (variable.h, OXTfastpaths) reach a local of the
    // handler's current call through it every time a statement runs.
    OXTVariable *getvar(uindex_t index, Boolean isparam)
    {
        return isparam ? nullptr : vars[index];
    }
    OXTContainer *getcontainer(uindex_t index, Boolean isparam);
    
	integer_t getnparams(void);
    OXTValueRef getparam(uindex_t p_index);
	Parse_stat findvar(OXTNameRef name, OXTVarref **);
	Parse_stat newvar(OXTNameRef name, OXTValueRef init, OXTVarref **);
	Parse_stat findconstant(OXTNameRef name, OXTExpression **);
	Parse_stat newconstant(OXTNameRef name, OXTValueRef value);
	void newglobal(OXTNameRef name);
	// OXT-Beyond: the counts of the variables, constants and globals the
	// handler declares, and taking back those declared since they were
	// got, with their variables while the handler runs (OXTNewSyntaxRetry)
	void getdeclarations(uindex_t r_counts[3]);
	void undeclare(const uindex_t p_counts[3]);
	bool getparamnames(OXTListRef& r_list);
	bool getparamnames_as_properlist(OXTProperListRef& r_list);
	bool getvariablenames(OXTListRef& r_list);
    bool getvariablenames_as_properlist(OXTProperListRef& r_list);
    bool getglobalnames(OXTListRef& r_list);
    bool getglobalnames_as_properlist(OXTProperListRef& r_list);
    bool getvarnames(bool p_all, OXTListRef& r_list);
    bool getconstantnames_as_properlist(OXTProperListRef& r_list);
    //Exec_stat eval(OXTExecPoint &);
    uint4 linecount();

	// Used by the externals API, this method returns the current incarnation of
	// the 'it' variable in this handler - if any.
	OXTVarref *getit(void);

	void clearpass()
	{
		gotpass = False;
	}
	Boolean getpass() const
	{
		return gotpass;
	}
	Handler_type gettype() const
	{
		return (Handler_type)type;
	}
	uint2 getstartline(void) const
	{
		return firstline;
	}
	uint2 getendline(void) const
	{
		return lastline;
	}
	void setfileindex(uint2 p_fileindex)
	{
		fileindex = p_fileindex;
	}
	uint2 getfileindex(void) const
	{
		return fileindex;
	}
	bool isprivate(void) const
	{
		return is_private == True;
	}

	void getvarlist(OXTVariable**& r_vars, uint32_t& r_var_count)
	{
		r_vars = vars;
		r_var_count = nvnames;
	}
	
	void getgloballist(OXTVariable**& r_vars, uint32_t& r_var_count)
	{
		r_vars = globals;
		r_var_count = nglobals;
	}
	
	void sethlist(OXTHandlerlist *p_list)
	{
		hlist = p_list;
	}

	// OK-2010-01-14: [[Bug 6506]] - These two methods needed to support global watchedVariables
	uindex_t getnglobals(void) const
	{
		return nglobals;
	}

	OXTVariable *getglobal(uindex_t p_index) const
	{
		return globals[p_index];
	}

private:
	Parse_stat newparam(OXTScriptPoint& sp);
};
#endif
