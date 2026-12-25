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

			# Folders of headers that go before the ones in thirdparty/headers
			# (engine/linux-gtk.gypi)
			'linux_first_include_dirs': [],
		},

		'includes':
		[
			'linux-settings.gypi',
		],
	},
}
