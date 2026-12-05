# Used to test internal symbols
lib_wlr_internal = static_library(
	versioned_name + '-internal',
	objects: lib_wlr.extract_all_objects(recursive: false),
	dependencies: wlr_deps,
	include_directories: [wlr_inc],
	install: false,
)

test(
	'box',
	executable('test-box', 'test_box.c', dependencies: wlroots),
)

if features.get('vulkan-renderer')
	test(
		'vulkan_stage_buffer',
		executable(
			'test-vulkan-stage-buffer',
			'test_vulkan_stage_buffer.c',
			link_with: lib_wlr_internal,
			dependencies: wlr_deps,
			include_directories: wlr_inc,
		),
	)
endif

test(
	'scene',
	executable(
		'test-scene',
		'test_scene.c',
		link_with: lib_wlr_internal,
		dependencies: wlr_deps,
		include_directories: wlr_inc,
	),
)

benchmark(
	'scene',
	executable('bench-scene', 'bench_scene.c', dependencies: wlroots),
	timeout: 30,
)

benchmark(
	'render-pass',
	executable('bench-render-pass', 'bench_render_pass.c', dependencies: wlroots),
	timeout: 30,
)

test(
	'cursor_mirror',
	executable('test-cursor-mirror', 'test_cursor_mirror.c', dependencies: wlroots),
)

test(
	'scene_passive',
	executable(
		'test-scene-passive',
		'test_scene_passive.c',
		link_with: lib_wlr_internal,
		dependencies: wlr_deps,
		include_directories: wlr_inc,
	),
)

test(
	'scene_clip',
	executable('test-scene-clip', 'test_scene_clip.c', dependencies: wlroots),
)
