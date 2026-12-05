#include <assert.h>
#include <wayland-server-core.h>
#include <wlr/backend/headless.h>
#include <wlr/render/allocator.h>
#include <wlr/render/pixman.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_output_layout.h>

static struct wlr_output *create_output(struct wlr_backend *backend,
		struct wlr_allocator *allocator, struct wlr_renderer *renderer) {
	struct wlr_output *output =
		wlr_headless_add_output(backend, 1920, 1080);
	assert(output);
	assert(wlr_output_init_render(output, allocator, renderer));
	return output;
}

static size_t count_cursors(struct wlr_output *output) {
	return (size_t)wl_list_length(&output->cursors);
}

static struct wlr_output_cursor *first_cursor(struct wlr_output *output) {
	struct wlr_output_cursor *cursor =
		wl_container_of(output->cursors.next, cursor, link);
	return cursor;
}

int main(void) {
	struct wl_display *display = wl_display_create();
	struct wl_event_loop *loop = wl_display_get_event_loop(display);
	struct wlr_backend *backend = wlr_headless_backend_create(loop);
	struct wlr_renderer *renderer = wlr_pixman_renderer_create();
	struct wlr_allocator *allocator =
		wlr_allocator_autocreate(backend, renderer);
	assert(backend && renderer && allocator);

	struct wlr_output *panel = create_output(backend, allocator, renderer);
	struct wlr_output *mirror = create_output(backend, allocator, renderer);

	struct wlr_output_layout *layout = wlr_output_layout_create(display);
	wlr_output_layout_add(layout, panel, 100, 0);

	struct wlr_cursor *cursor = wlr_cursor_create();
	wlr_cursor_attach_output_layout(cursor, layout);
	assert(count_cursors(panel) == 1 && count_cursors(mirror) == 0);

	// The mirror output shows the layout from (100, 0) at scale 2
	mirror->scale = 2;
	wlr_cursor_add_mirror_output(cursor, mirror, 100, 0);
	assert(count_cursors(mirror) == 1);
	wlr_cursor_warp(cursor, NULL, 150, 20);
	struct wlr_output_cursor *oc = first_cursor(mirror);
	assert(oc->x == 100 && oc->y == 40);

	// The cursor stays inside the layout: the mirror adds no area
	assert(!wlr_cursor_warp(cursor, NULL, 50, 20));

	// Adding it again moves the origin
	wlr_cursor_add_mirror_output(cursor, mirror, 140, 10);
	assert(count_cursors(mirror) == 1);
	oc = first_cursor(mirror);
	assert(oc->x == 20 && oc->y == 20);

	// Removing a layout output as a mirror does nothing
	wlr_cursor_remove_mirror_output(cursor, panel);
	assert(count_cursors(panel) == 1);

	wlr_cursor_remove_mirror_output(cursor, mirror);
	assert(count_cursors(mirror) == 0);

	// Joining the layout replaces the mirror cursor
	wlr_cursor_add_mirror_output(cursor, mirror, 0, 0);
	wlr_output_layout_add(layout, mirror, 2020, 0);
	assert(count_cursors(mirror) == 1);
	wlr_cursor_remove_mirror_output(cursor, mirror);
	assert(count_cursors(mirror) == 1);
	wlr_output_layout_remove(layout, mirror);
	assert(count_cursors(mirror) == 0);

	// Destroying the output drops its mirror cursor
	wlr_cursor_add_mirror_output(cursor, mirror, 0, 0);
	wlr_output_destroy(mirror);

	wlr_cursor_destroy(cursor);
	wlr_output_layout_destroy(layout);
	wlr_backend_destroy(backend);
	wlr_allocator_destroy(allocator);
	wlr_renderer_destroy(renderer);
	wl_display_destroy(display);
	return 0;
}
