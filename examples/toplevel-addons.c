/*
 * Copyright (C) 2025 The Phosh Developers
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Author: Arun Mani J <arun.mani@tether.to>
 */

#define G_LOG_DOMAIN "phoc-toplevel-addons-example"

#include <glib.h>
#include <phoc-toplevel-addons-client-protocol.h>
#include <wlr-foreign-toplevel-management-unstable-v1-client-protocol.h>


typedef struct _Toplevel {
  struct zwlr_foreign_toplevel_handle_v1 *handle;
  char    *app_id;
  char    *title;
  gboolean new;
} Toplevel;


static struct wl_display *display;
static struct phoc_toplevel_addons *toplevel_addons;
static struct zwlr_foreign_toplevel_manager_v1 *toplevel_manager;
static GHashTable *toplevels;

static Toplevel *
toplevel_new (void)
{
  return g_new0 (Toplevel, 1);
}


static void
toplevel_destroy (Toplevel *toplevel)
{
  g_clear_pointer (&toplevel->title, g_free);
  g_clear_pointer (&toplevel->app_id, g_free);

  g_free (toplevel);
}


static void
print_toplevel (Toplevel *toplevel)
{
  g_print ("Toplevel %p: title: %s, app_id: %s\n",
           toplevel->handle,
           toplevel->title,
           toplevel->app_id);
}


static void
handle_state (void                                   *data,
              struct phoc_toplevel_addons            *toplevel_addons_,
              struct zwlr_foreign_toplevel_handle_v1 *toplevel_handle,
              struct wl_array                        *state)


{
  Toplevel *toplevel = g_hash_table_lookup (toplevels, toplevel_handle);
  uint32_t *val;
  gboolean responsive = TRUE;

  g_assert (toplevel);

  g_print ("State changed for toplevel %p - %s:\n",
           toplevel, toplevel->title);

  wl_array_for_each (val, state) {
    switch (*val) {
    case PHOC_TOPLEVEL_ADDONS_STATE_UNRESPONSIVE:
      responsive = FALSE;
      break;
    default:
      g_print ("\tUnknown state %d", *val);
    }
  }

  if (responsive)
      g_print ("\tResponsive");
  else
      g_print ("\tUnresponsive");

  g_print ("\n");
}


static const struct phoc_toplevel_addons_listener toplevel_addons_listener = {
  .state = handle_state,
};


static void
handle_title (void                                   *data,
              struct zwlr_foreign_toplevel_handle_v1 *toplevel_handle,
              const char                             *title)
{
  Toplevel *toplevel = data;

  toplevel->title = g_strdup (title);
}


static void
handle_app_id (void                                   *data,
               struct zwlr_foreign_toplevel_handle_v1 *toplevel_handle,
               const char                             *app_id)
{
  Toplevel *toplevel = data;

  toplevel->app_id = g_strdup (app_id);
}


static void
handle_output_enter (void                                   *data,
                     struct zwlr_foreign_toplevel_handle_v1 *zwlr_foreign_toplevel_handle_v1,
                     struct wl_output                       *output)
{
}


static void
handle_output_leave (void                                   *data,
                     struct zwlr_foreign_toplevel_handle_v1 *zwlr_foreign_toplevel_handle_v1,
                     struct wl_output                       *output)
{
}


static void
handle_state_ (void                                   *data,
               struct zwlr_foreign_toplevel_handle_v1 *zwlr_foreign_toplevel_handle_v1,
               struct wl_array                        *state)
{
}


static void
handle_done (void                                   *data,
             struct zwlr_foreign_toplevel_handle_v1 *toplevel_handle)
{
  Toplevel *toplevel = data;

  if (toplevel->new)
    print_toplevel (toplevel);
  toplevel->new = FALSE;
}


static void
handle_closed (void                                   *data,
               struct zwlr_foreign_toplevel_handle_v1 *toplevel_handle)
{
  Toplevel *toplevel = g_hash_table_lookup (toplevels, toplevel_handle);

  g_assert (toplevel);

  g_print ("Toplevel %p - %s closed\n", toplevel, toplevel->title);
  g_hash_table_remove (toplevels, toplevel_handle);
}

static void
handle_parent (void                                   *data,
               struct zwlr_foreign_toplevel_handle_v1 *zwlr_foreign_toplevel_handle_v1,
               struct zwlr_foreign_toplevel_handle_v1 *parent)
{
}


struct zwlr_foreign_toplevel_handle_v1_listener toplevel_handle_listener = {
  handle_title,
  handle_app_id,
  handle_output_enter,
  handle_output_leave,
  handle_state_,
  handle_done,
  handle_closed,
  handle_parent,
};


static void
handle_toplevel (void                                    *data,
                 struct zwlr_foreign_toplevel_manager_v1 *toplevel_manager_,
                 struct zwlr_foreign_toplevel_handle_v1  *toplevel_handle)
{
  Toplevel *toplevel = toplevel_new ();

  g_print ("New toplevel: %p\n", toplevel_handle);
  toplevel->handle = toplevel_handle;
  toplevel->new = TRUE;
  g_hash_table_insert (toplevels, toplevel->handle, toplevel);

  zwlr_foreign_toplevel_handle_v1_add_listener (toplevel->handle,
                                                &toplevel_handle_listener,
                                                toplevel);
}


static void
handle_finished (void                                    *data,
                 struct zwlr_foreign_toplevel_manager_v1 *toplevel_manager_)
{
}


struct zwlr_foreign_toplevel_manager_v1_listener toplevel_manager_listener = {
  .toplevel = handle_toplevel,
  .finished = handle_finished,
};


static void
handle_global (void               *data,
               struct wl_registry *registry,
               uint32_t            name,
               const char         *interface,
               uint32_t            version)
{
  if (g_str_equal (interface, phoc_toplevel_addons_interface.name)) {
    toplevel_addons = wl_registry_bind (registry, name,
                                        &phoc_toplevel_addons_interface, 1);
    phoc_toplevel_addons_add_listener (toplevel_addons,
                                       &toplevel_addons_listener,
                                       NULL);
  } else if (g_str_equal (interface, zwlr_foreign_toplevel_manager_v1_interface.name)) {
    toplevel_manager = wl_registry_bind (registry, name,
                                         &zwlr_foreign_toplevel_manager_v1_interface, 1);
    zwlr_foreign_toplevel_manager_v1_add_listener (toplevel_manager,
                                                   &toplevel_manager_listener,
                                                   NULL);
  }
}


static void
handle_global_remove (void *data, struct wl_registry *registry, uint32_t name)
{
}


static const struct wl_registry_listener registry_listener = {
  .global = handle_global,
  .global_remove = handle_global_remove,
};


int
main (int argc, char **argv)
{
  struct wl_registry *registry;

  display = wl_display_connect (NULL);
  if (display == NULL) {
    g_critical ("Failed to create display");
    return 1;
  }

  toplevels = g_hash_table_new_full (g_direct_hash,
                                     g_direct_equal,
                                     NULL,
                                     (GDestroyNotify)toplevel_destroy);
  registry = wl_display_get_registry (display);
  wl_registry_add_listener (registry, &registry_listener, NULL);
  wl_display_roundtrip (display);

  if (toplevel_addons == NULL) {
    g_critical ("phosh_toplevel_addons not available");
    return 1;
  }

  g_message ("Press CTRL-C to quit");
  wl_display_roundtrip (display);

  while (wl_display_dispatch (display)) {
    // This space intentionally left blank
  }

  return 0;
}
