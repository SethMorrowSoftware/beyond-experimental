# Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
# (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
# Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

{
	'variables':
	{
		'module_test_dependencies%': '',
		'module_test_sources%': '',
		'module_test_include_dirs%': '',
		'module_test_defines%': '',
		# The C++ standard of the test program, such as 'c++17', where it
		# needs a later one than the build's own
		'module_test_cxx_standard%': '',
	},

	'targets': [
		{
			'target_name': 'test-<(module_name)',
			'type': 'executable',

			'dependencies':
			[
				'../libcpptest/libcpptest.gyp:libcpptest',
				'<@(module_test_dependencies)',
			],

			'sources':
			[
				'<@(module_test_sources)',
			],

			'include_dirs': [ '<@(module_test_include_dirs)', ],
			'defines': [ '<@(module_test_defines)', ],

			'msvs_settings':
			{
				'VCLinkerTool':
				{
					'SubSystem': '1',	# /SUBSYSTEM:CONSOLE
				},
			},

			'conditions':
			[
				[
					'module_test_cxx_standard != ""',
					{
						'cflags_cc':
						[
							'-std=<(module_test_cxx_standard)',
						],

						'xcode_settings':
						{
							'CLANG_CXX_LANGUAGE_STANDARD': '<(module_test_cxx_standard)',
						},

						'msvs_settings':
						{
							'VCCLCompilerTool':
							{
								'AdditionalOptions':
								[
									'/std:<(module_test_cxx_standard)',
								],
							},
						},
					},
				],
			],
		},

		{
			'target_name': 'run-test-<(module_name)',
			'type': 'none',

			'variables':
			{
				'javascriptify': '',
				'test_suffix': '',
				'exec_wrapper': '',
			},

			'dependencies': [ 'test-<(module_name)<(javascriptify)', ],

			'conditions':
			[
				[
					'OS == "emscripten"',
					{
						'variables':
						{
							'javascriptify': '-javascriptify',
							'test_suffix': '.js',
							'exec_wrapper': '<!(echo ${NODE_JS})',
						},
					},
				],
				[
					'OS == "win"',
					{
						'variables':
						{
							'test_suffix': '.exe',
						},
					},
				],
				[
					'OS == "android"',
					{
						# We can't run the tests on this platform so use `true`
						# as the wrapper
						'variables':
						{
							'exec_wrapper': 'true',
						},
					},
				],
			],

			'actions':
			[
				{
					'action_name': 'run-test-<(module_name)',
					'message': 'Running test-<(module_name)',

					'inputs': [ '<(PRODUCT_DIR)/test-<(module_name)<(test_suffix)', ],
					'outputs': [ '<(PRODUCT_DIR)/test-<(module_name).log' ],

					'action':
					[
						'<@(perl)',
						'../util/run-tests.pl',
						'<(exec_wrapper)',
						'<(PRODUCT_DIR)/test-<(module_name)<(test_suffix)',
						'<(PRODUCT_DIR)/test-<(module_name).log',
					],

				},
			],

		}
	],

	'conditions':
	[
		[
			'OS == "emscripten"',
			{
				'targets':
				[
					{
						'target_name': 'test-<(module_name)-javascriptify',
						'type': 'none',

						'dependencies':
						[
							'test-<(module_name)',
						],

						'actions':
						[
							{
								'action_name': 'test-<(module_name)-javascriptify',
								'message': 'Javascript-ifying test-<(module_name)',

								'inputs':
								[
									'../util/emscripten-javascriptify.py',
									'<(PRODUCT_DIR)/test-<(module_name).bc',
								],

								'outputs':
								[
									'<(PRODUCT_DIR)/test-<(module_name).js',
									'<(PRODUCT_DIR)/test-<(module_name).html',
									'<(PRODUCT_DIR)/test-<(module_name).html.mem',
								],

								'action':
								[
									'../util/emscripten-javascriptify.py',
									'--input',
									'<(PRODUCT_DIR)/test-<(module_name).bc',
									'--output',
									'<(PRODUCT_DIR)/test-<(module_name).html',
								],
							},
						],
					},
				],
			},
		],
	],
}
