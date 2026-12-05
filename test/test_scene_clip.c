#include <assert.h>
#include <drm_fourcc.h>
#include <stdint.h>
#include <wayland-server-core.h>
#include <wlr/backend/headless.h>
#include <wlr/interfaces/wlr_buffer.h>
#include <wlr/render/allocator.h>
#include <wlr/render/pixman.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_scene.h>

// Renders one frame and returns the pixel at (x, y) as 0xAARRGGBB
static uint32_t render_pixel(struct wlr_scene_output *scene_output, int x, int y) {
	struct wlr_output_state state;
	wlr_output_state_init(&state);
	assert(wlr_scene_output_build_state(scene_output, &state, NULL));
	assert(state.buffer);

	void *data;
	uint32_t format;
	size_t stride;
	assert(wlr_buffer_begin_data_ptr_access(state.buffer,
		WLR_BUFFER_DATA_PTR_ACCESS_READ, &data, &format, &stride));
	assert(format == DRM_FORMAT_XRGB8888 || format == DRM_FORMAT_ARGB8888);
	uint32_t pixel = *(uint32_t *)((char *)data + y * stride + x * 4);
	wlr_buffer_end_data_ptr_access(state.buffer);

	assert(wlr_output_commit_state(scene_output->output, &state));
	wlr_output_state_finish(&state);
	return pixel & 0xffffff;
}

int main(void) {
	struct wl_display *display = wl_display_create();
	struct wlr_backend *backend =
		wlr_headless_backend_create(wl_display_get_event_loop(display));
	struct wlr_renderer *renderer = wlr_pixman_renderer_create();
	struct wlr_allocator *allocator = wlr_allocator_autocreate(backend, renderer);
	assert(backend && renderer && allocator);

	struct wlr_output *output = wlr_headless_add_output(backend, 100, 100);
	assert(wlr_output_init_render(output, allocator, renderer));
	struct wlr_output_state state;
	wlr_output_state_init(&state);
	wlr_output_state_set_enabled(&state, true);
	wlr_output_state_set_render_format(&state, DRM_FORMAT_XRGB8888);
	assert(wlr_output_commit_state(output, &state));
	wlr_output_state_finish(&state);

	struct wlr_scene *scene = wlr_scene_create();
	struct wlr_scene_output *scene_output = wlr_scene_output_create(scene, output);
	wlr_scene_output_set_position(scene_output, 10, 0);

	// A white rect over the whole output
	wlr_scene_rect_create(&scene->tree, 200, 100, (float[4]){1, 1, 1, 1});
	assert(render_pixel(scene_output, 5, 50) == 0xffffff);
	assert(render_pixel(scene_output, 95, 50) == 0xffffff);

	// Clip to scene x 30..80: output x 20..70
	wlr_scene_output_set_clip(scene_output, &(struct wlr_box){30, 0, 50, 100});
	assert(render_pixel(scene_output, 19, 50) == 0);
	assert(render_pixel(scene_output, 20, 50) == 0xffffff);
	assert(render_pixel(scene_output, 69, 50) == 0xffffff);
	assert(render_pixel(scene_output, 70, 50) == 0);

	// A clip outside the output leaves it black
	wlr_scene_output_set_clip(scene_output, &(struct wlr_box){500, 0, 50, 100});
	assert(render_pixel(scene_output, 50, 50) == 0);

	wlr_scene_output_set_clip(scene_output, NULL);
	assert(render_pixel(scene_output, 5, 50) == 0xffffff);

	wlr_scene_node_destroy(&scene->tree.node);
	wlr_backend_destroy(backend);
	wlr_allocator_destroy(allocator);
	wlr_renderer_destroy(renderer);
	wl_display_destroy(display);
	return 0;
}
