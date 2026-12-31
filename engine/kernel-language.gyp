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

# The script language, without the rest of the engine: kernel-language is a part of
# kernel (kernel.gyp), and test-kernel-language a program that has this library, libFoundation
# and PCRE2 and nothing else. A file of the language that comes to need another one of the engine does
# not link there (docs/development/script-pipeline.md).
#
# The server engine sees the engine's headers in a way of its own, so it compiles
# these files itself (kernel-server.gyp).

{
	'variables':
	{
		'module_name': 'kernel-language',
		'module_test_dependencies':
		[
			'kernel-language',
			'../libfoundation/libfoundation.gyp:libFoundation',
		],
		'module_test_include_dirs':
		[
			'include',
			'src',
			'../libgraphics/include',
			'../libscript/include',
		],
		# Which words there are is not the same in the IDE and in a standalone, so
		# each kind of the engine compiles their table itself. Here it is a standalone's
		'module_test_defines': [ 'MODE_STANDALONE', 'TEST_LANGUAGE_ALONE', ],
		'module_test_sources':
		[
			'<@(engine_language_test_source_files)',
			'src/lextable.cpp',
			'<@(engine_security_source_files)',
		],
	},

	'includes':
	[
		'linux-gtk.gypi',
		'../common.gypi',
		'engine-sources.gypi',
		'../config/cpptest.gypi',
	],

	'targets':
	[
		{
			'target_name': 'kernel-language',
			'type': 'static_library',

			'dependencies':
			[
				'../libfoundation/libfoundation.gyp:libFoundation',
				'../prebuilt/thirdparty.gyp:thirdparty_prebuilt_pcre2',

				# (It writes the header with the engine's version, which oxtstring.cpp has a name for)
				'engine-common.gyp:encode_version',
			],

			# (The engine's headers name what is in these, and the language uses none of it)
			'include_dirs':
			[
				'include',
				'src',
				'../libgraphics/include',
				'../libscript/include',
			],

			'sources':
			[
				'<@(engine_language_source_files)',
			],

			'conditions':
			[
				[
					'OS == "linux"',
					{
						# The test program takes in all of the library, not only what a test
						# comes to need. (kernel has these too, but links nothing)
						'direct_dependent_settings':
						{
							'ldflags':
							[
								'-Wl,--whole-archive',
								'<(PRODUCT_DIR)/obj.target/engine/libkernel-language.a',
								'-Wl,--no-whole-archive',
							],
						},
					},
				],
			],
		},
	],
}
