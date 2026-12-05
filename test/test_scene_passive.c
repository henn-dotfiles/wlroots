#include <assert.h>
#include <drm_fourcc.h>
#include <types/wlr_buffer.h>
#include <wayland-server-core.h>
#include <wlr/backend/headless.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_scene.h>

static struct wlr_scene_output *create_scene_output(struct wlr_scene *scene,
		struct wlr_backend *backend) {
	struct wlr_output *output = wlr_headless_add_output(backend, 100, 100);
	assert(output);
	struct wlr_output_state state;
	wlr_output_state_init(&state);
	wlr_output_state_set_enabled(&state, true);
	assert(wlr_output_commit_state(output, &state));
	wlr_output_state_finish(&state);
	struct wlr_scene_output *scene_output = wlr_scene_output_create(scene, output);
	assert(scene_output);
	return scene_output;
}

int main(void) {
	struct wl_display *display = wl_display_create();
	struct wlr_backend *backend =
		wlr_headless_backend_create(wl_display_get_event_loop(display));
	assert(backend);

	struct wlr_scene *scene = wlr_scene_create();
	struct wlr_scene_output *source = create_scene_output(scene, backend);
	struct wlr_scene_output *mirror = create_scene_output(scene, backend);

	uint32_t pixels[50 * 50] = {0};
	struct wlr_readonly_data_buffer *data = readonly_data_buffer_create(
		DRM_FORMAT_ARGB8888, 50 * 4, 50, 50, pixels);
	assert(data);
	struct wlr_scene_buffer *buffer =
		wlr_scene_buffer_create(&scene->tree, &data->base);
	assert(buffer);

	// Both outputs cover the buffer: the later one wins the tie
	assert(buffer->primary_output == mirror);
	assert(__builtin_popcountll(buffer->active_outputs) == 2);

	// A passive output neither counts as active nor wins the tie
	wlr_scene_output_set_passive(mirror, true);
	assert(buffer->primary_output == source);
	assert(__builtin_popcountll(buffer->active_outputs) == 1);

	wlr_scene_output_set_passive(mirror, false);
	assert(buffer->primary_output == mirror);

	wlr_scene_node_destroy(&scene->tree.node);
	readonly_data_buffer_drop(data);
	wlr_backend_destroy(backend);
	wl_display_destroy(display);
	return 0;
}
