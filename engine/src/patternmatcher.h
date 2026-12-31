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

#include "regex.h"

////////////////////////////////////////////////////////////////////////////////

// JS-2013-07-01: [[ EnhancedFilter ]] Utility class and descendents handling the
//   regex and wildcard style pattern matchers.
class OXTPatternMatcher
{
protected:
    OXTStringRef m_pattern;
    OXTStringRef m_string_source;
    OXTArrayRef m_array_source;
    OXTStringOptions m_options;
public:
    OXTPatternMatcher(OXTStringRef p_pattern, OXTStringRef p_string, OXTStringOptions p_options);
    OXTPatternMatcher(OXTStringRef p_pattern, OXTArrayRef p_array, OXTStringOptions p_options);
    virtual ~OXTPatternMatcher();
    virtual bool compile(OXTStringRef& r_error) = 0;
    virtual bool match(OXTExecContext& ctxt, OXTRange p_range) = 0;
    virtual bool match(OXTExecContext& ctxt, OXTNameRef p_key, bool p_match_key) = 0;
    OXTStringRef getstringsource()
    {
        return m_string_source;
    }
};

class OXTRegexMatcher : public OXTPatternMatcher
{
protected:
    regexp *m_compiled;
public:
    OXTRegexMatcher(OXTStringRef p_pattern, OXTStringRef p_string, OXTStringOptions p_options);
    OXTRegexMatcher(OXTStringRef p_pattern, OXTArrayRef p_array, OXTStringOptions p_options);
    virtual ~OXTRegexMatcher();
    virtual bool compile(OXTStringRef& r_error);
    virtual bool match(OXTExecContext& ctxt, OXTRange p_range);
    virtual bool match(OXTExecContext& ctxt, OXTNameRef p_key, bool p_match_key);
};

class OXTWildcardMatcher : public OXTPatternMatcher
{
    bool m_native;
public:
    OXTWildcardMatcher(OXTStringRef p_pattern, OXTStringRef p_string, OXTStringOptions p_options);
    OXTWildcardMatcher(OXTStringRef p_pattern, OXTArrayRef p_array, OXTStringOptions p_options);
    virtual ~OXTWildcardMatcher();
    virtual bool compile(OXTStringRef& r_error);
    virtual bool match(OXTExecContext& ctxt, OXTRange p_range);
    virtual bool match(OXTExecContext& ctxt, OXTNameRef p_key, bool p_match_key);
protected:
    static bool match(const char *s, const char *p, Boolean cs);
};

class OXTExpressionMatcher : public OXTPatternMatcher
{
    OXTExpression * m_expression;
public:
    OXTExpressionMatcher(OXTExpression* p_expression, OXTStringRef p_string, OXTStringOptions p_options);
    OXTExpressionMatcher(OXTExpression* p_expression, OXTArrayRef p_array, OXTStringOptions p_options);
    virtual ~OXTExpressionMatcher();
    virtual bool compile(OXTStringRef& r_error);
    virtual bool match(OXTExecContext& ctxt, OXTRange p_range);
    virtual bool match(OXTExecContext& ctxt, OXTNameRef p_key, bool p_match_key);
protected:
    static bool match(const char *s, const char *p, Boolean cs);
};
