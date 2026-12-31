# A target of engine/old-names.gyp: util/old_names.py writes what the system's
# linker takes for the program old_names_program, and what depends on the
# target is linked with it. Not on the web, where nothing finds a function by
# its name but the few of engine/src/em-externals.cpp, nor on iOS, where an
# extension is linked into the app.
{
	'type': 'none',

	'toolsets': ['host', 'target'],

	'variables':
	{
		'conditions':
		[
			[
				# As in prebuilt/libicu.gyp
				'host_os == "win"',
				{
					'old_names_python': 'python',
				},
				{
					'old_names_python': 'python3',
				},
			],
		],

		'old_names_file': '<(SHARED_INTERMEDIATE_DIR)/old-names/<(old_names_program)',
	},

	'conditions':
	[
		[
			'OS == "linux" or OS == "android" or OS == "mac" or OS == "win"',
			{
				'actions':
				[
					{
						'action_name': 'old_names',
						'message': 'Writing the old names of the functions of <(old_names_program)',

						'inputs':
						[
							'../util/old_names.py',
							'old-names.txt',
						],

						'outputs':
						[
							'<(old_names_file).def',
						],

						'action':
						[
							'<(old_names_python)',
							'../util/old_names.py',
							'--program=<(old_names_program)',
							'--system=<(OS)',
							'old-names.txt',
							'<(old_names_file).def',
						],
					},
				],
			},
		],
	],

	# (A program for this machine that a build for another system makes and
	# runs has no use for them)
	'direct_dependent_settings':
	{
		'target_conditions':
		[
			[
				'_toolset == "target" and (OS == "linux" or OS == "android")',
				{
					'ldflags':
					[
						'<(old_names_file).def',
					],
				},
			],
			[
				'_toolset == "target" and OS == "mac"',
				{
					'xcode_settings':
					{
						'OTHER_LDFLAGS':
						[
							'-Wl,-alias_list,<(old_names_file).def',
						],
					},
				},
			],
			[
				'_toolset == "target" and OS == "win"',
				{
					'msvs_settings':
					{
						'VCLinkerTool':
						{
							'ModuleDefinitionFile': '<(old_names_file).def',
						},
					},
				},
			],
		],
	},
}
