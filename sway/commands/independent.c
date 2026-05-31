#include <string.h>
#include <strings.h>
#include "sway/commands.h"
#include "sway/tree/container.h"
#include "sway/tree/node.h"
#include "sway/tree/view.h"
#include "util.h"
#if WLR_HAS_XWAYLAND
#include <wlr/xwayland.h>
#endif

// `independent <enable|disable|toggle>` marks a container so that its floating
// position is taken from the client's own request (e.g. an X11 client's
// xsurface->x/y) rather than being centered by sway. Unlike
// `floating enable independent`, it does NOT force the container to float, so a
// tiled window (e.g. RuneLite) can stay in the tiling layout while the menu and
// dialog toplevels it spawns - which sway auto-floats - land at the
// app-computed coordinates instead of being re-centered.
struct cmd_results *cmd_independent(int argc, char **argv) {
	struct cmd_results *error = NULL;
	if ((error = checkarg(argc, "independent", EXPECTED_EQUAL_TO, 1))) {
		return error;
	}
	struct sway_container *container = config->handler_context.container;
	if (container == NULL) {
		return cmd_results_new(CMD_FAILURE, "No current container");
	}

	container->independent = parse_boolean(argv[0], container->independent);

	// If the container is already floating (e.g. an auto-floated popup matched
	// by a for_window rule), seed its position from the client's request right
	// away so it doesn't sit centered until the next configure event.
	if (container->independent && container_is_floating(container)) {
#if WLR_HAS_XWAYLAND
		struct sway_view *view = container->view;
		if (view && view->type == SWAY_VIEW_XWAYLAND) {
			struct wlr_xwayland_surface *xsurface = view->wlr_xwayland_surface;
			if (xsurface) {
				container->pending.x = xsurface->x;
				container->pending.y = xsurface->y;
				container->pending.content_x = xsurface->x;
				container->pending.content_y = xsurface->y;
				node_set_dirty(&container->node);
			}
		}
#endif
	}

	return cmd_results_new(CMD_SUCCESS, NULL);
}
