# The names that the engine's functions had until 0.2.10 (engine/old-names.txt),
# as second names of the same functions: a program that depends on one of these
# targets is linked with them.
{
	'includes':
	[
		'../common.gypi',
	],

	'targets':
	[
		{
			'target_name': 'engine-old-names',

			'variables':
			{
				'old_names_program': 'engine',
			},

			'includes':
			[
				'old-names.gypi',
			],
		},

		{
			'target_name': 'lc-run-old-names',

			'variables':
			{
				'old_names_program': 'lc-run',
			},

			'includes':
			[
				'old-names.gypi',
			],
		},
	],
}
