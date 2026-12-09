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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <libxfce4ui/libxfce4ui.h>

#include "spacer-dialog.h"

#define MAX_FALLBACK 200 /* shown in the max spin while no max is set */

typedef struct
{
  SpacerPlugin *plugin;
  GtkWidget *fixed_radio;
  GtkWidget *width_spin;
  GtkWidget *min_label;
  GtkWidget *min_spin;
  GtkWidget *max_check;
  GtkWidget *max_spin;
} SpacerDialog;

static void
update_sensitivity (SpacerDialog *sd)
{
  gboolean fixed = sd->plugin->mode == SPACER_MODE_FIXED;
  gboolean has_max = gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (sd->max_check));

  gtk_widget_set_sensitive (sd->width_spin, fixed);
  gtk_widget_set_sensitive (sd->min_label, !fixed);
  gtk_widget_set_sensitive (sd->min_spin, !fixed);
  gtk_widget_set_sensitive (sd->max_check, !fixed);
  gtk_widget_set_sensitive (sd->max_spin, !fixed && has_max);
}

/* reads every size control into the plugin and applies it */
static void
sizes_changed_cb (GtkWidget *widget, SpacerDialog *sd)
{
  SpacerPlugin *plugin = sd->plugin;
  gint min;

  plugin->mode = gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (sd->fixed_radio))
                   ? SPACER_MODE_FIXED
                   : SPACER_MODE_EXPAND;
  plugin->width = gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (sd->width_spin));

  /* the maximum can never go below the minimum */
  min = gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (sd->min_spin));
  plugin->min_width = min;
  gtk_spin_button_set_range (GTK_SPIN_BUTTON (sd->max_spin), min, SPACER_SIZE_MAX);

  plugin->max_width = gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (sd->max_check))
                        ? gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (sd->max_spin))
                        : 0;

  update_sensitivity (sd);
  spacer_plugin_apply (plugin);
}

static void
style_changed_cb (GtkComboBox *combo, SpacerDialog *sd)
{
  sd->plugin->style = gtk_combo_box_get_active (combo);
  spacer_plugin_apply (sd->plugin);
}

static void
response_cb (GtkWidget *dialog, gint response, SpacerDialog *sd)
{
  xfce_panel_plugin_unblock_menu (XFCE_PANEL_PLUGIN (sd->plugin));
  gtk_widget_destroy (dialog);
}

static GtkWidget *
new_spin (gint min, gint value)
{
  GtkWidget *spin = gtk_spin_button_new_with_range (min, SPACER_SIZE_MAX, 1);

  gtk_spin_button_set_value (GTK_SPIN_BUTTON (spin), value);
  gtk_widget_set_halign (spin, GTK_ALIGN_START);

  return spin;
}

static GtkWidget *
new_label (const gchar *text)
{
  GtkWidget *label = gtk_label_new_with_mnemonic (text);

  gtk_widget_set_halign (label, GTK_ALIGN_START);

  return label;
}

void
spacer_dialog_show (SpacerPlugin *plugin)
{
  XfcePanelPlugin *panel_plugin = XFCE_PANEL_PLUGIN (plugin);
  SpacerDialog *sd;
  GtkWidget *dialog, *grid, *combo, *expand_radio, *label;
  gint row = 0;

  xfce_panel_plugin_block_menu (panel_plugin);

  sd = g_new0 (SpacerDialog, 1);
  sd->plugin = plugin;

  dialog = xfce_titled_dialog_new_with_mixed_buttons ("Spacer",
                                                      GTK_WINDOW (gtk_widget_get_toplevel (GTK_WIDGET (plugin))),
                                                      GTK_DIALOG_DESTROY_WITH_PARENT,
                                                      "window-close", "_Close", GTK_RESPONSE_CLOSE,
                                                      NULL);
  gtk_window_set_icon_name (GTK_WINDOW (dialog), "org.xfce.panel.separator");
  xfce_titled_dialog_set_subtitle (XFCE_TITLED_DIALOG (dialog), "Separator with a configurable length");
  g_object_set_data_full (G_OBJECT (dialog), "spacer-dialog", sd, g_free);

  grid = gtk_grid_new ();
  gtk_grid_set_row_spacing (GTK_GRID (grid), 6);
  gtk_grid_set_column_spacing (GTK_GRID (grid), 12);
  gtk_container_set_border_width (GTK_CONTAINER (grid), 12);
  gtk_box_pack_start (GTK_BOX (gtk_dialog_get_content_area (GTK_DIALOG (dialog))), grid, TRUE, TRUE, 0);

  /* style */
  label = new_label ("_Style:");
  gtk_grid_attach (GTK_GRID (grid), label, 0, row, 1, 1);
  combo = gtk_combo_box_text_new ();
  gtk_combo_box_text_append_text (GTK_COMBO_BOX_TEXT (combo), "Transparent");
  gtk_combo_box_text_append_text (GTK_COMBO_BOX_TEXT (combo), "Separator");
  gtk_combo_box_text_append_text (GTK_COMBO_BOX_TEXT (combo), "Handle");
  gtk_combo_box_text_append_text (GTK_COMBO_BOX_TEXT (combo), "Dots");
  gtk_combo_box_set_active (GTK_COMBO_BOX (combo), plugin->style);
  gtk_label_set_mnemonic_widget (GTK_LABEL (label), combo);
  gtk_grid_attach (GTK_GRID (grid), combo, 1, row++, 2, 1);

  /* fixed length */
  sd->fixed_radio = gtk_radio_button_new_with_mnemonic (NULL, "_Fixed length:");
  gtk_grid_attach (GTK_GRID (grid), sd->fixed_radio, 0, row, 1, 1);
  sd->width_spin = new_spin (SPACER_SIZE_MIN, plugin->width);
  gtk_grid_attach (GTK_GRID (grid), sd->width_spin, 1, row, 1, 1);
  gtk_grid_attach (GTK_GRID (grid), new_label ("px"), 2, row++, 1, 1);

  /* fill free space, within limits */
  expand_radio = gtk_radio_button_new_with_mnemonic_from_widget (GTK_RADIO_BUTTON (sd->fixed_radio),
                                                                 "Fill _free space");
  gtk_grid_attach (GTK_GRID (grid), expand_radio, 0, row++, 3, 1);

  sd->min_label = new_label ("_Minimum:");
  gtk_widget_set_margin_start (sd->min_label, 24);
  gtk_grid_attach (GTK_GRID (grid), sd->min_label, 0, row, 1, 1);
  sd->min_spin = new_spin (SPACER_SIZE_MIN, plugin->min_width);
  gtk_label_set_mnemonic_widget (GTK_LABEL (sd->min_label), sd->min_spin);
  gtk_grid_attach (GTK_GRID (grid), sd->min_spin, 1, row, 1, 1);
  gtk_grid_attach (GTK_GRID (grid), new_label ("px"), 2, row++, 1, 1);

  sd->max_check = gtk_check_button_new_with_mnemonic ("M_aximum:");
  gtk_widget_set_margin_start (sd->max_check, 24);
  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (sd->max_check), plugin->max_width > 0);
  gtk_grid_attach (GTK_GRID (grid), sd->max_check, 0, row, 1, 1);
  sd->max_spin = new_spin (plugin->min_width,
                           plugin->max_width > 0 ? plugin->max_width : MAX (MAX_FALLBACK, plugin->min_width));
  gtk_grid_attach (GTK_GRID (grid), sd->max_spin, 1, row, 1, 1);
  gtk_grid_attach (GTK_GRID (grid), new_label ("px"), 2, row++, 1, 1);

  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (plugin->mode == SPACER_MODE_FIXED ? sd->fixed_radio : expand_radio),
                                TRUE);
  update_sensitivity (sd);

  g_signal_connect (combo, "changed", G_CALLBACK (style_changed_cb), sd);
  g_signal_connect (sd->fixed_radio, "toggled", G_CALLBACK (sizes_changed_cb), sd);
  g_signal_connect (sd->width_spin, "value-changed", G_CALLBACK (sizes_changed_cb), sd);
  g_signal_connect (sd->min_spin, "value-changed", G_CALLBACK (sizes_changed_cb), sd);
  g_signal_connect (sd->max_check, "toggled", G_CALLBACK (sizes_changed_cb), sd);
  g_signal_connect (sd->max_spin, "value-changed", G_CALLBACK (sizes_changed_cb), sd);
  g_signal_connect (dialog, "response", G_CALLBACK (response_cb), sd);

  gtk_widget_show_all (dialog);
}
