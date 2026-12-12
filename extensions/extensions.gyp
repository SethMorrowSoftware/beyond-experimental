# Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
# (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
# Seth Morrow (2026), Mark Wieder (2026) and Emily-Elizabeth Howard (2026);
# its Git history and CHANGELOG.md say what changed.

{
	'includes':
	[
		'../common.gypi',
	],

    'variables':
    {
        'conditions':
        [
            [
                'host_os == "linux"',
                {
                    'engine': '<(PRODUCT_DIR)/server-community',
                },
            ],
            [
                'host_os == "mac"',
                {
                    'engine': '<(PRODUCT_DIR)/server-community',
                },
            ],
            [
                'host_os == "win"',
                {
                    'engine': '<(PRODUCT_DIR)/server-community.exe',
                },
            ],
        ],
    },
    
	'targets':
	[
	    {
	        'target_name': 'extensions',
			'type': 'none',
			
			'dependencies':
			[
				'cross-platform-extension-dependencies',
			],
			
			'all_dependent_settings':
			{
				'variables':
				{
					'dist_aux_files':
					[
						# Gyp will only use a recursive xcopy on Windows if the path ends with '/'
						'<(PRODUCT_DIR)/packaged_extensions/',
					],
				},
			},
			
			'conditions':
			[
			    [
                    'mobile == 0',
                    {
						'dependencies':
                        [
							'lcs-extensions',
                            'lcb-extensions',
                        ],	 
                    },
                ],
			],
	    },	    
		{
			'target_name': 'lcs-extensions',
			'type': 'none',
			
			'sources':
			[
				'script-libraries/extension-utils/extension-utils.livecodescript',
							
				'script-libraries/oauth2/oauth2.livecodescript',
				'script-libraries/getopt/getopt.livecodescript',
				'script-libraries/mime/mime.livecodescript',
				'script-libraries/drawing/drawing.livecodescript',
				'script-libraries/dropbox/dropbox.livecodescript',
				'script-libraries/diff/diff.livecodescript',
				'script-libraries/messageauthentication/messageauthentication.livecodescript',
				'script-libraries/httpd/httpd.livecodescript',
				'script-libraries/qr/qr.livecodescript',
				'script-libraries/mobileweb/mobileweb.livecodescript',
				# OXT-Beyond: jsonDecode and jsonEncode, with JSON arrays and
				# objects kept apart through a shape.
				'script-libraries/jsoncodec/jsoncodec.livecodescript',
				# OXT-Beyond: workers, the engine started again without a
				# window to run a script's long handlers beside the stack.
				'script-libraries/worker/worker.livecodescript',
				# OXT-Beyond: database queries run by a worker that holds
				# the connection, beside revDB's own calls.
				'script-libraries/asyncdatabase/asyncdatabase.livecodescript',
				# OXT-Beyond: the stack client of Beyond Remote, calls to
				# handlers kept on a server (tools/remote/README.md).
				'script-libraries/remoteclient/remoteclient.livecodescript',
			],
			
			'dependencies':
		    [
        		# Requires a working LiveCode engine
		        '../engine/engine.gyp:server',
				'../revzip/revzip.gyp:external-revzip-server',
				'../revxml/revxml.gyp:external-revxml-server',		        
    		],
            
            'rules':
			[
				{
					'rule_name': 'build_script_extension',
					'extension': 'livecodescript',
					'message': 'Building script extension <(RULE_INPUT_NAME)',
										
					'outputs':
					[
						'<(PRODUCT_DIR)/packaged_extensions/com.livecode.library.<(RULE_INPUT_ROOT)/<(RULE_INPUT_ROOT).livecodescript',	
					],
					          
					'action':
					[
						'<(engine)',
						'script-libraries/extension-utils/resources/extension-utils.lc',
						'$(not_a_real_variable)buildextension',
						'dummy1',
						'dummy2',
						'dummy3',
						'../ide-support/revdocsparser.livecodescript',			
						'<(RULE_INPUT_DIRNAME)',
						'<(RULE_INPUT_ROOT).livecodescript',
						'<(PRODUCT_DIR)/packaged_extensions',
						'$(not_a_real_variable)false',
					],
				},
			],
		},
		
		{
			'target_name': 'lcb-extensions',
			'type': 'none',

			'dependencies':
			[
				'../toolchain/lc-compile/lc-compile.gyp:lc-compile',
				'../engine/lcb-modules.gyp:engine_lcb_modules',
				'../engine/engine.gyp:server',
				'../revzip/revzip.gyp:external-revzip-server',				
				'../revxml/revxml.gyp:external-revxml-server',				
			],

			'sources':
			[
				'modules/widget-utils/widget-utils.lcb',
				'modules/android-utils/android-utils.lcb',				
				'modules/scriptitems/scriptitems.lcb',

				'libraries/androidbgaudio/androidbgaudio.lcb',
				'libraries/androidaudiorecorder/androidaudiorecorder.lcb',
				'libraries/toast/toast.lcb',
				'libraries/canvas/canvas.lcb',
				'libraries/iconsvg/iconsvg.lcb',
				'libraries/json/json.lcb',
				'libraries/objectrepository/objectrepository.lcb',
				'libraries/ini/ini.lcb',
				'libraries/timezone/timezone.lcb',
				'libraries/macstatusmenu/macstatusmenu.lcb',
				'libraries/hxtcompat/hxtcompat.lcb',
				'libraries/async/async.lcb',
				'libraries/androiddocuments/androiddocuments.lcb',

				'widgets/androidbutton/androidbutton.lcb',
				'widgets/androidfield/androidfield.lcb',
				'widgets/html5button/html5button.lcb',
				'widgets/macbutton/macbutton.lcb',
				'widgets/mactextfield/mactextfield.lcb',
				'widgets/iosbutton/iosbutton.lcb',
				'widgets/browser/browser.lcb',
				#’widgets/chart/chart.lcb',
				#'widgets/checkbox/checkbox.lcb',
				'widgets/clock/clock.lcb',
				'widgets/graph/graph.lcb',
				'widgets/header/header.lcb',
				'widgets/iconpicker/iconpicker.lcb',
				#’widgets/list/list.lcb',
				#’widgets/multilist/multilist.lcb',
				'widgets/navbar/navbar.lcb',
				'widgets/paletteactions/paletteactions.lcb',
				#’widgets/pinkcircle/pinkcircle.lcb',
				#'widgets/progressbar/progressbar.lcb',
				#'widgets/pushbutton/pushbutton.lcb',
				#'widgets/radiobutton/radiobutton.lcb',
				'widgets/segmented/segmented.lcb',
				#'widgets/selector/selector.lcb',
				'widgets/svgpath/svgpath.lcb',
				'widgets/switchbutton/switchbutton.lcb',
				'widgets/treeview/treeview.lcb',
				'widgets/colorswatch/colorswatch.lcb',
				'widgets/gradientrampeditor/gradientrampeditor.lcb',
				'widgets/tile/tile.lcb',
				'widgets/spinner/spinner.lcb',
				'widgets/svgdrawing/svgdrawing.lcb',
			],

			'actions':
			[
				{
					'action_name': 'build_extensions',

					'inputs':
					[
						'script-libraries/extension-utils/resources/extension-utils.lc',
						'<@(_sources)',
					],

					# OXT-Beyond: two outputs. The stamp is a file the step really
					# writes (extension-utils.lc's "buildlcbextensionsstamped"), in
					# the build's own folders, so that Xcode, which records outputs
					# in _cache/mac, runs the step again into a wiped _build: with
					# only notarealfile.txt, which nobody writes, Xcode saw it
					# missing as it was last time and skipped the step. That file
					# stays so that Make and Visual Studio, which run a step whose
					# output is missing, still run it on every build as before: the
					# step reads more than its inputs list (an extension's docs,
					# support files and the packager's scripts).
					'outputs':
					[
						'<(SHARED_INTERMEDIATE_DIR)/lcb-extensions.stamp',
						# hack because gyp wants an output
						'notarealfile.txt',
					],

					'message': 'Building extensions',

					'action':
					[
						'<(engine)',
						'script-libraries/extension-utils/resources/extension-utils.lc',
						'$(not_a_real_variable)buildlcbextensionsstamped',
						'<(SHARED_INTERMEDIATE_DIR)/lcb-extensions.stamp',
												'../ide-support/revdocsparser.livecodescript',
						'<(PRODUCT_DIR)/packaged_extensions',
						'$(not_a_real_variable)false',
						'>(lc-compile_host)',
						'<(PRODUCT_DIR)/modules/lci',
						'$(not_a_real_variable)',
						'<@(_sources)',
					],
				},
			],
		},
		
		{
			'target_name': 'cross-platform-extension-dependencies',
			'type': 'none',

			'dependencies':
			[
				'libraries/ini/inih/inih.gyp:inih',
				'libraries/timezone/tz/tz.gyp:tz',
			],
		},
	],
}
