# Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
# (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
# Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

{
	'variables':
	{
		'variables':
		{
			# (target_os.gypi)
			'linux_gtk%': 2,
		},
		'linux_gtk%': '<(linux_gtk)',

		'conditions':
		[
			[
				'linux_gtk == 3',
				{ 'output_dir': '../linux-<(target_arch)-gtk3-bin', },
				{ 'output_dir': '../linux-<(target_arch)-bin', },
			],
		],
		
		# Capture the values of some build tool environment vars
		'objcopy': '<!(echo ${OBJCOPY:-objcopy})',
		'objdump': '<!(echo ${OBJDUMP:-objdump})',
		'strip':   '<!(echo ${STRIP:-strip})',
	},
	
	'target_defaults':
	{
		'variables':
		{
			'silence_warnings': 0,
		},

		'includes':
		[
			'linux-settings.gypi',
		],
	},
}
