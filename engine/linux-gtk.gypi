# What the engine's own code needs to be built for GTK 3 (linux_gtk in
# common.gypi). The GTK 2 build uses the headers in thirdparty/headers;
# GTK 3's come from the system's libgtk-3-dev, and go before those: a .gyp
# file includes this one before common.gypi.
{
	'conditions':
	[
		[
			'OS == "linux" and linux_gtk == 3',
			{
				'target_defaults':
				{
					'defines':
					[
						'_LINUX_GTK3',
					],

					'include_dirs':
					[
						# Not the folders of libpng and FreeType, which the
						# engine has copies of
						'<!@(${PKG_CONFIG:-pkg-config} --cflags-only-I gtk+-3.0 gtk+-unix-print-3.0 gdk-x11-3.0 | tr " " "\\n" | sed -n -e "s/^-I//" -e "/libpng/d" -e "/freetype/d" -e "/./p")',
					],
				},
			},
		],
	],
}
