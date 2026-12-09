/*
 * Copyright (C) 2005-2007 Jasper Huijsmans <jasper@xfce.org>
 * Copyright (C) 2007-2010 Nick Schermer <nick@xfce.org>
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

/*
 * Spacer: a panel separator with a configurable length.
 *
 * Drawing is adapted from xfce4-panel's own separator plugin
 * (plugins/separator/separator.c).
 *
 * How the length works. The panel's item bar (panel/panel-itembar.c)
 * asks each plugin for its minimum and natural length, then:
 *   - non-expanding plugins get their natural length;
 *   - plugins with expand set share the remaining free space, each in
 *     proportion to its natural length;
 *   - if the panel is overfull, non-expanding plugins whose minimum is
 *     below their natural length are shrunk toward that minimum.
 * The modes map onto that:
 *   FIXED:            min = natural = width,      expand off
 *   EXPAND, no max:   min = natural = min_width,  expand on
 *   EXPAND, with max: min = min_width,
 *                     natural = max_width,        expand off
 * The last one takes max_width when the panel has room and shrinks
 * toward min_width when it does not. It needs the plugin to run inside
 * the panel process (X-XFCE-Internal=TRUE): out of process, the panel
 * sees an X11 socket that reports one fixed size and never shrinks.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfce4util/libxfce4util.h>

#include "spacer.h"
#include "spacer-dialog.h"

#define LINE_OFFSET (0.15)
#define DOTS_OFFSET (4)
#define DOTS_SIZE (3)
#define HANDLE_SIZE (4)

XFCE_PANEL_DEFINE_PLUGIN (SpacerPlugin, spacer_plugin)

static gboolean
is_horizontal (SpacerPlugin *plugin)
{
  return xfce_panel_plugin_get_orientation (XFCE_PANEL_PLUGIN (plugin)) == GTK_ORIENTATION_HORIZONTAL;
}

/* minimum and natural length along the panel */
static void
spacer_plugin_get_length (SpacerPlugin *plugin, gint *minimum, gint *natural)
{
  switch (plugin->mode)
    {
    case SPACER_MODE_EXPAND:
      *minimum = plugin->min_width;
      *natural = plugin->max_width > 0 ? MAX (plugin->max_width, plugin->min_width) : plugin->min_width;
      break;

    case SPACER_MODE_FIXED:
    default:
      *minimum = *natural = plugin->width;
      break;
    }
}

static void
spacer_plugin_get_size_for_axis (SpacerPlugin *plugin, gboolean along_panel, gint *minimum, gint *natural)
{
  gint min, nat;

  if (along_panel)
    {
      spacer_plugin_get_length (plugin, &min, &nat);
    }
  else
    {
      min = nat = xfce_panel_plugin_get_size (XFCE_PANEL_PLUGIN (plugin));
    }

  if (minimum != NULL)
    *minimum = min;
  if (natural != NULL)
    *natural = nat;
}

static void
spacer_plugin_get_preferred_width (GtkWidget *widget, gint *minimum, gint *natural)
{
  SpacerPlugin *plugin = SPACER_PLUGIN (widget);

  spacer_plugin_get_size_for_axis (plugin, is_horizontal (plugin), minimum, natural);
}

static void
spacer_plugin_get_preferred_height (GtkWidget *widget, gint *minimum, gint *natural)
{
  SpacerPlugin *plugin = SPACER_PLUGIN (widget);

  spacer_plugin_get_size_for_axis (plugin, !is_horizontal (plugin), minimum, natural);
}

static void
spacer_plugin_get_preferred_width_for_height (GtkWidget *widget, gint height, gint *minimum, gint *natural)
{
  spacer_plugin_get_preferred_width (widget, minimum, natural);
}

static void
spacer_plugin_get_preferred_height_for_width (GtkWidget *widget, gint width, gint *minimum, gint *natural)
{
  spacer_plugin_get_preferred_height (widget, minimum, natural);
}

static gboolean
spacer_plugin_draw (GtkWidget *widget, cairo_t *cr)
{
  SpacerPlugin *plugin = SPACER_PLUGIN (widget);
  gboolean horizontal = is_horizontal (plugin);
  GtkStyleContext *ctx;
  GtkAllocation alloc;
  GdkRGBA fg;
  gdouble x, y;
  guint dotcount, i;

  gtk_widget_get_allocation (widget, &alloc);

  ctx = gtk_widget_get_style_context (widget);
  gtk_style_context_get_color (ctx, gtk_widget_get_state_flags (widget), &fg);
  fg.alpha = 0.5;
  gdk_cairo_set_source_rgba (cr, &fg);

  switch (plugin->style)
    {
    case SPACER_STYLE_LINE:
      if (horizontal)
        gtk_render_line (ctx, cr,
                         (alloc.width - 1.0) / 2.0, alloc.height * LINE_OFFSET,
                         (alloc.width - 1.0) / 2.0, alloc.height * (1.0 - LINE_OFFSET));
      else
        gtk_render_line (ctx, cr,
                         alloc.width * LINE_OFFSET, (alloc.height - 1.0) / 2.0,
                         alloc.width * (1.0 - LINE_OFFSET), (alloc.height - 1.0) / 2.0);
      break;

    case SPACER_STYLE_HANDLE:
      x = (alloc.width - HANDLE_SIZE) / 2;
      y = (alloc.height - HANDLE_SIZE) / 2;
      cairo_set_line_width (cr, 1.5);
      for (i = 0; i < 3; i++)
        {
          if (horizontal)
            {
              cairo_move_to (cr, x, y + (i * HANDLE_SIZE) - (HANDLE_SIZE / 2));
              cairo_line_to (cr, x + HANDLE_SIZE, y + (i * HANDLE_SIZE) - (HANDLE_SIZE / 2));
            }
          else
            {
              cairo_move_to (cr, x + (i * HANDLE_SIZE) - (HANDLE_SIZE / 2), y);
              cairo_line_to (cr, x + (i * HANDLE_SIZE) - (HANDLE_SIZE / 2), y + HANDLE_SIZE);
            }
          cairo_stroke (cr);
        }
      break;

    case SPACER_STYLE_DOTS:
      x = (alloc.width - DOTS_SIZE) / 2;
      y = (alloc.height - DOTS_SIZE) / 2;
      if (horizontal)
        {
          dotcount = MAX (alloc.height / (DOTS_SIZE + DOTS_OFFSET), 1);
          y = (alloc.height / (gdouble) dotcount - DOTS_SIZE) / 2;
        }
      else
        {
          dotcount = MAX (alloc.width / (DOTS_SIZE + DOTS_OFFSET), 1);
          x = (alloc.width / (gdouble) dotcount - DOTS_SIZE) / 2;
        }

      for (i = 0; i < dotcount; i++)
        {
          if (horizontal)
            cairo_arc (cr, x, y + (i * (alloc.height / (gdouble) dotcount)) + (DOTS_SIZE / 2),
                       DOTS_SIZE / 2, 0, 2 * G_PI);
          else
            cairo_arc (cr, x + (i * (alloc.width / (gdouble) dotcount)) + (DOTS_SIZE / 2), y,
                       DOTS_SIZE / 2, 0, 2 * G_PI);
          cairo_fill (cr);
        }
      break;

    case SPACER_STYLE_TRANSPARENT:
    default:
      break;
    }

  return FALSE;
}

static void
spacer_plugin_save (XfcePanelPlugin *panel_plugin)
{
  SpacerPlugin *plugin = SPACER_PLUGIN (panel_plugin);
  gchar *file;
  XfceRc *rc;

  file = xfce_panel_plugin_save_location (panel_plugin, TRUE);
  if (file == NULL)
    return;

  rc = xfce_rc_simple_open (file, FALSE);
  g_free (file);
  if (rc == NULL)
    return;

  xfce_rc_write_int_entry (rc, "Style", plugin->style);
  xfce_rc_write_int_entry (rc, "Mode", plugin->mode);
  xfce_rc_write_int_entry (rc, "Width", plugin->width);
  xfce_rc_write_int_entry (rc, "MinWidth", plugin->min_width);
  xfce_rc_write_int_entry (rc, "MaxWidth", plugin->max_width);

  xfce_rc_close (rc);
}

static void
spacer_plugin_load (SpacerPlugin *plugin)
{
  gchar *file;
  XfceRc *rc;

  file = xfce_panel_plugin_lookup_rc_file (XFCE_PANEL_PLUGIN (plugin));
  if (file == NULL)
    return;

  rc = xfce_rc_simple_open (file, TRUE);
  g_free (file);
  if (rc == NULL)
    return;

  plugin->style = CLAMP (xfce_rc_read_int_entry (rc, "Style", SPACER_STYLE_TRANSPARENT), 0, SPACER_STYLE_N - 1);
  plugin->mode = CLAMP (xfce_rc_read_int_entry (rc, "Mode", SPACER_MODE_FIXED), 0, SPACER_MODE_N - 1);
  plugin->width = CLAMP (xfce_rc_read_int_entry (rc, "Width", SPACER_WIDTH_DEFAULT),
                         SPACER_SIZE_MIN, SPACER_SIZE_MAX);
  plugin->min_width = CLAMP (xfce_rc_read_int_entry (rc, "MinWidth", SPACER_MIN_DEFAULT),
                             SPACER_SIZE_MIN, SPACER_SIZE_MAX);
  plugin->max_width = CLAMP (xfce_rc_read_int_entry (rc, "MaxWidth", SPACER_MAX_DEFAULT),
                             0, SPACER_SIZE_MAX);

  xfce_rc_close (rc);
}

void
spacer_plugin_apply (SpacerPlugin *plugin)
{
  XfcePanelPlugin *panel_plugin = XFCE_PANEL_PLUGIN (plugin);

  /* only the unbounded expand mode uses the panel's expand option; the
   * bounded one relies on min < natural alone (the item bar shrinks any
   * such plugin, whatever its shrink option says) */
  xfce_panel_plugin_set_expand (panel_plugin,
                                plugin->mode == SPACER_MODE_EXPAND && plugin->max_width == 0);

  gtk_widget_queue_resize (GTK_WIDGET (plugin));
  gtk_widget_queue_draw (GTK_WIDGET (plugin));

  spacer_plugin_save (panel_plugin);
}

static void
spacer_plugin_construct (XfcePanelPlugin *panel_plugin)
{
  SpacerPlugin *plugin = SPACER_PLUGIN (panel_plugin);

  spacer_plugin_load (plugin);

  xfce_panel_plugin_menu_show_configure (panel_plugin);
  spacer_plugin_apply (plugin);
}

static gboolean
spacer_plugin_size_changed (XfcePanelPlugin *panel_plugin, gint size)
{
  gtk_widget_queue_resize (GTK_WIDGET (panel_plugin));
  return TRUE;
}

static void
spacer_plugin_orientation_changed (XfcePanelPlugin *panel_plugin, GtkOrientation orientation)
{
  gtk_widget_queue_resize (GTK_WIDGET (panel_plugin));
}

static void
spacer_plugin_configure_plugin (XfcePanelPlugin *panel_plugin)
{
  spacer_dialog_show (SPACER_PLUGIN (panel_plugin));
}

static void
spacer_plugin_class_init (SpacerPluginClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);
  XfcePanelPluginClass *plugin_class = XFCE_PANEL_PLUGIN_CLASS (klass);

  widget_class->draw = spacer_plugin_draw;
  widget_class->get_preferred_width = spacer_plugin_get_preferred_width;
  widget_class->get_preferred_height = spacer_plugin_get_preferred_height;
  widget_class->get_preferred_width_for_height = spacer_plugin_get_preferred_width_for_height;
  widget_class->get_preferred_height_for_width = spacer_plugin_get_preferred_height_for_width;

  plugin_class->construct = spacer_plugin_construct;
  plugin_class->save = spacer_plugin_save;
  plugin_class->size_changed = spacer_plugin_size_changed;
  plugin_class->orientation_changed = spacer_plugin_orientation_changed;
  plugin_class->configure_plugin = spacer_plugin_configure_plugin;
}

static void
spacer_plugin_init (SpacerPlugin *plugin)
{
  plugin->style = SPACER_STYLE_TRANSPARENT;
  plugin->mode = SPACER_MODE_FIXED;
  plugin->width = SPACER_WIDTH_DEFAULT;
  plugin->min_width = SPACER_MIN_DEFAULT;
  plugin->max_width = SPACER_MAX_DEFAULT;
}
