/*
 * Copyright (C) 2025 The Phosh Developers
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Author: Arun Mani J <arun.mani@tether.to>
 */

#define G_LOG_DOMAIN "phoc-toplevel-addons"

#include "phoc-config.h"
#include "server.h"
#include "toplevel-addons.h"
#include <phoc-toplevel-addons-protocol.h>

/**
 * PhocToplevelAddons:
 *
 * Additional information about a toplevel from Phoc.
 */

struct _PhocToplevelAddons {
  GObject *parent;

  guint32  version;
  struct wl_resource *resource;
  struct wl_global *global;
};

G_DEFINE_TYPE (PhocToplevelAddons, phoc_toplevel_addons, G_TYPE_OBJECT);

#define TOPLEVEL_ADDONS_VERSION 1


static void
toplevel_addons_handle_resource_destroy (struct wl_resource *resource)
{
  PhocToplevelAddons *self = wl_resource_get_user_data (resource);

  g_debug ("Destroying resource %p", resource);
  self->resource = NULL;
}


static void
handle_force_close (struct wl_client *client,
                    struct wl_resource *resource,
                    struct wl_resource *toplevel)
{
  PhocToplevelAddons *self = wl_resource_get_user_data (resource);
  struct wlr_foreign_toplevel_handle_v1 *toplevel_handle;
  PhocView *view;

  g_assert (PHOC_IS_TOPLEVEL_ADDONS (self));

  toplevel_handle = wl_resource_get_user_data (toplevel);
  view = toplevel_handle->data;

  if (!PHOC_IS_VIEW (view)) {
    g_warning ("Toplevel handle does not have a view: %p", toplevel_handle);
    return;
  }

  phoc_view_force_close (view);
}


static const struct phoc_toplevel_addons_interface toplevel_addons_impl = {
  handle_force_close,
};

static void
toplevel_addons_bind (struct wl_client *client, void *data, uint32_t version, uint32_t id)
{
  PhocToplevelAddons *self = data;
  struct wl_resource *resource = wl_resource_create (client,
                                                     &phoc_toplevel_addons_interface,
                                                     version, id);

  if (self->resource) {
    wl_resource_post_error (resource, WL_DISPLAY_ERROR_INVALID_OBJECT,
                            "Only a single client can bind to phoc_toplevel_addons protocol");
    return;
  }

  g_debug ("Binding client %d with version %d", id, version);
  wl_resource_set_implementation (resource,
                                  &toplevel_addons_impl,
                                  self,
                                  toplevel_addons_handle_resource_destroy);
  self->resource = resource;
  self->version = version;
}


static void
phoc_toplevel_addons_constructed (GObject *object)
{
  PhocToplevelAddons *self = PHOC_TOPLEVEL_ADDONS (object);
  struct wl_display *wl_display = phoc_server_get_wl_display (phoc_server_get_default ());

  G_OBJECT_CLASS (phoc_toplevel_addons_parent_class)->constructed (object);

  g_info ("Initialzing toplevel_addons interface");
  self->global = wl_global_create (wl_display, &phoc_toplevel_addons_interface,
                                   TOPLEVEL_ADDONS_VERSION, self, toplevel_addons_bind);
}


static void
phoc_toplevel_addons_finalize (GObject *object)
{
  PhocToplevelAddons *self = PHOC_TOPLEVEL_ADDONS (object);

  wl_global_destroy (self->global);

  G_OBJECT_CLASS (phoc_toplevel_addons_parent_class)->finalize (object);
}


static void
phoc_toplevel_addons_class_init (PhocToplevelAddonsClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->constructed = phoc_toplevel_addons_constructed;
  object_class->finalize = phoc_toplevel_addons_finalize;
}


static void
phoc_toplevel_addons_init (PhocToplevelAddons *self)
{
}


PhocToplevelAddons *
phoc_toplevel_addons_new (void)
{
  return g_object_new (PHOC_TYPE_TOPLEVEL_ADDONS, NULL);
}


void
phoc_toplevel_addons_notify_state (PhocToplevelAddons                    *self,
                                   struct wlr_foreign_toplevel_handle_v1 *toplevel,
                                   struct wl_array                       *state)
{
  struct wl_client *client;
  struct wl_resource *resource;

  g_assert (PHOC_IS_TOPLEVEL_ADDONS (self));

  if (!self->resource)
    return;

  if (self->version < 1)
    return;

  client = wl_resource_get_client (self->resource);

  wl_resource_for_each (resource, &toplevel->resources)
  {
    if (client != wl_resource_get_client (resource))
      continue;

    phoc_toplevel_addons_send_state (self->resource, resource, state);
  }
}
