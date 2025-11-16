/*
 * Copyright (C) 2025 The Phosh Developers
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <glib-object.h>
#include <wlr/types/wlr_foreign_toplevel_management_v1.h>

G_BEGIN_DECLS

#define PHOC_TYPE_TOPLEVEL_ADDONS phoc_toplevel_addons_get_type ()

G_DECLARE_FINAL_TYPE (PhocToplevelAddons, phoc_toplevel_addons, PHOC, TOPLEVEL_ADDONS, GObject)

PhocToplevelAddons *phoc_toplevel_addons_new (void);
void phoc_toplevel_addons_notify_state (PhocToplevelAddons *self,
                                        struct wlr_foreign_toplevel_handle_v1 *toplevel,
                                        struct wl_array *state);

G_END_DECLS
