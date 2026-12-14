# OXT-Beyond Server on an older Linux: a target that includes this is
# linked so that its calls of exp, exp2, log, log2 and pow go to the
# versions every glibc has, not to those glibc 2.29 added, and so starts
# on glibc 2.28 (the Linux of most shared web hosts). The reason and the
# way are in config/linux-glibc-floor.c; the files are held to it by
# tools/ci/check_elf_floor.py in .github/workflows/build-linux.yml.
#
# For the files of the server zip only (the server engine, and those of
# its externals and database drivers that call these functions). The
# target's own .gyp file must be one folder below the top, as this file
# is, for the path of the source to be right.
{
	'conditions':
	[
		[
			'OS == "linux"',
			{
				'sources':
				[
					'../config/linux-glibc-floor.c',
				],

				'ldflags':
				[
					'-Wl,--wrap=exp',
					'-Wl,--wrap=exp2',
					'-Wl,--wrap=log',
					'-Wl,--wrap=log2',
					'-Wl,--wrap=pow',
				],
			},
		],
	],
}
