plugindir = $(libdir)/xfce4/panel/plugins

plugin_LTLIBRARIES = libspacer.la

libspacer_la_SOURCES = \
	spacer.c \
	spacer.h \
	spacer-dialog.c \
	spacer-dialog.h

libspacer_la_CFLAGS = \
	$(GTK_CFLAGS) \
	$(GLIB_CFLAGS) \
	$(LIBXFCE4PANEL_CFLAGS) \
	$(LIBXFCE4UI_CFLAGS) \
	$(LIBXFCE4UTIL_CFLAGS) \
	-DG_LOG_DOMAIN=\"spacer\"

libspacer_la_LDFLAGS = \
	-avoid-version \
	-module \
	-no-undefined \
	-export-symbols-regex '^xfce_panel_module_(init|construct)$$'

libspacer_la_LIBADD = \
	$(GTK_LIBS) \
	$(GLIB_LIBS) \
	$(LIBXFCE4PANEL_LIBS) \
	$(LIBXFCE4UI_LIBS) \
	$(LIBXFCE4UTIL_LIBS)
