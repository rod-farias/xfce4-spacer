/*
 * Copyright (C) 2026 Rodrigo
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

#ifndef __SPACER_H__
#define __SPACER_H__

#include <libxfce4panel/libxfce4panel.h>

G_BEGIN_DECLS

typedef enum
{
  SPACER_STYLE_TRANSPARENT = 0,
  SPACER_STYLE_LINE,
  SPACER_STYLE_HANDLE,
  SPACER_STYLE_DOTS,
  SPACER_STYLE_N
} SpacerStyle;

typedef enum
{
  SPACER_MODE_FIXED = 0, /* always exactly `width` pixels */
  SPACER_MODE_EXPAND,    /* fill free panel space, within [min_width, max_width] */
  SPACER_MODE_N
} SpacerMode;

#define SPACER_SIZE_MIN      1
#define SPACER_SIZE_MAX      4000
#define SPACER_WIDTH_DEFAULT 30
#define SPACER_MIN_DEFAULT   8
#define SPACER_MAX_DEFAULT   0 /* 0 = no maximum */

#define SPACER_TYPE_PLUGIN (spacer_plugin_get_type ())
G_DECLARE_FINAL_TYPE (SpacerPlugin, spacer_plugin, SPACER, PLUGIN, XfcePanelPlugin)

struct _SpacerPlugin
{
  XfcePanelPlugin __parent__;

  SpacerStyle style;
  SpacerMode mode;
  gint width;     /* fixed mode */
  gint min_width; /* expand mode */
  gint max_width; /* expand mode, 0 = unlimited */
};

void spacer_plugin_register_type (XfcePanelTypeModule *type_module);

/* re-applies the size settings and stores them on disk */
void spacer_plugin_apply (SpacerPlugin *plugin);

G_END_DECLS

#endif /* !__SPACER_H__ */
