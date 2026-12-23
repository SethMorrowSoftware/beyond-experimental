# Copyright (C) 2026 OXT-Beyond contributors.
#
# This file is part of OXT-Beyond.
#
# OXT-Beyond is free software; you can redistribute it and/or modify it under
# the terms of the GNU General Public License v3 as published by the Free
# Software Foundation.
#
# OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
# WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
# FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
# details.
#
# You should have received a copy of the GNU General Public License
# along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.
"""A gyp generator that builds nothing: it writes, as JSON, the sources each
target of engine/ compiles once gyp has worked out every condition for a
platform. tools/ci/tests/engine_map.py runs it through config.py (gyp takes a
generator by path when its name ends in .py); the file it writes to is named
by OXT_ENGINE_MAP_OUT.
"""

import json
import os

import gyp.common

# the names gyp leaves in paths that only a build knows
generator_default_variables = dict((name, '<(%s)' % name) for name in (
    'CONFIGURATION_NAME', 'EXECUTABLE_PREFIX', 'EXECUTABLE_SUFFIX',
    'INTERMEDIATE_DIR', 'LIB_DIR', 'PRODUCT_DIR', 'RULE_INPUT_ROOT',
    'RULE_INPUT_DIRNAME', 'RULE_INPUT_EXT', 'RULE_INPUT_NAME',
    'RULE_INPUT_PATH', 'SHARED_INTERMEDIATE_DIR', 'SHARED_LIB_DIR',
    'SHARED_LIB_PREFIX', 'SHARED_LIB_SUFFIX', 'STATIC_LIB_PREFIX',
    'STATIC_LIB_SUFFIX'))
# As the generators the platforms really use: make's (Linux, Android, the web)
# has host targets of its own, Xcode's and Visual Studio's have not
generator_supports_multiple_toolsets = \
    os.environ['OXT_ENGINE_MAP_TOOLSETS'] == 'many'
generator_wants_static_library_dependencies_adjusted = False


def CalculateVariables(default_variables, params):
    default_variables.setdefault('OS', gyp.common.GetFlavor(params))


def GenerateOutput(target_list, target_dicts, data, params):
    targets = {}
    for qualified in target_list:
        build_file, name, toolset = gyp.common.ParseQualifiedTarget(qualified)
        folder = os.path.basename(os.path.dirname(os.path.abspath(build_file)))
        if folder != 'engine' or toolset != 'target':
            continue
        spec = target_dicts[qualified]
        targets[name] = {'type': spec.get('type', 'none'),
                         'sources': spec.get('sources', [])}
    with open(os.environ['OXT_ENGINE_MAP_OUT'], 'w') as f:
        json.dump(targets, f)
