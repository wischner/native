//
// Resolves standard command artwork from the desktop's GTK icon theme,
// using freedesktop icon names and GTK's own SVG/PNG rendering.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include <native/graphics.h>
#include <native/standard_icon.h>

#include <gtk/gtk.h>

#include <array>
#include <cstdint>
#include <exception>
#include <string>

#include "globals.h"

namespace
{
    constexpr int icon_size = 24;

    // Return freedesktop names in preference order for one command; a
    // returned initializer_list would refer to an expired backing array.
    using icon_name_list = std::array<const char *, 2>;
    icon_name_list icon_names(native::standard_icon_id id) {
        using native::standard_icon_id;
        switch (id) {
        case standard_icon_id::file_new: return {"document-new", nullptr};
        case standard_icon_id::file_open: return {"document-open", nullptr};
        case standard_icon_id::file_save: return {"document-save", nullptr};
        case standard_icon_id::file_save_as: return {"document-save-as", nullptr};
        case standard_icon_id::file_close: return {"document-close", "window-close"};
        case standard_icon_id::cut: return {"edit-cut", nullptr};
        case standard_icon_id::copy: return {"edit-copy", nullptr};
        case standard_icon_id::paste: return {"edit-paste", nullptr};
        case standard_icon_id::undo: return {"edit-undo", nullptr};
        case standard_icon_id::redo: return {"edit-redo", nullptr};
        case standard_icon_id::print: return {"document-print", nullptr};
        case standard_icon_id::find: return {"edit-find", nullptr};
        }
        return {nullptr, nullptr};
    }

    // Return the first full-colour or symbolic name the theme provides.
    std::string available_name(GtkIconTheme *theme, native::standard_icon_id id) {
        for (const char *name : icon_names(id)) {
            if (!name) break;
            if (gtk_icon_theme_has_icon(theme, name)) return name;
            const std::string symbolic = std::string(name) + "-symbolic";
            if (gtk_icon_theme_has_icon(theme, symbolic.c_str())) return symbolic;
        }
        return {};
    }

    // Return the theme's current foreground colour for symbolic artwork.
    // Only a widget inside a toplevel receives the theme's CSS, and an
    // unmapped one is never restyled, so a fresh probe label is placed in a
    // window that is never shown and then destroyed.
    GdkRGBA foreground() {
        GtkWidget *window = gtk_window_new();
        GtkWidget *label = gtk_label_new(nullptr);
        gtk_window_set_child(GTK_WINDOW(window), label);
        GdkRGBA colour{0, 0, 0, 1};
        gtk_widget_get_color(label, &colour);
        gtk_window_destroy(GTK_WINDOW(window));
        return colour;
    }

    // Rasterize one theme icon into straight RGBA. Symbolic icons are
    // recoloured with the theme's foreground, as GTK draws them in widgets;
    // a plain snapshot would leave them black on a dark theme.
    std::shared_ptr<const native::img> render(GtkIconTheme *theme,
                                              const std::string &name) {
        GtkIconPaintable *icon = gtk_icon_theme_lookup_icon(
            theme, name.c_str(), nullptr, icon_size, 1, GTK_TEXT_DIR_NONE,
            GtkIconLookupFlags(0));
        if (!icon) return {};
        GtkSnapshot *snapshot = gtk_snapshot_new();
        if (gtk_icon_paintable_is_symbolic(icon)) {
            const GdkRGBA colours[] = {foreground()};
            gtk_symbolic_paintable_snapshot_symbolic(
                GTK_SYMBOLIC_PAINTABLE(icon), GDK_SNAPSHOT(snapshot),
                icon_size, icon_size, colours, 1);
        } else {
            gdk_paintable_snapshot(GDK_PAINTABLE(icon), GDK_SNAPSHOT(snapshot),
                                   icon_size, icon_size);
        }
        g_object_unref(icon);
        GskRenderNode *node = gtk_snapshot_free_to_node(snapshot);
        if (!node) return {};
        cairo_surface_t *surface = cairo_image_surface_create(
            CAIRO_FORMAT_ARGB32, icon_size, icon_size);
        cairo_t *context = cairo_create(surface);
        gsk_render_node_draw(node, context);
        gsk_render_node_unref(node);
        cairo_destroy(context);
        cairo_surface_flush(surface);
        auto image = std::make_shared<native::img>(icon_size, icon_size);
        const auto *pixels = reinterpret_cast<const std::uint32_t *>(
            cairo_image_surface_get_data(surface));
        const int stride = cairo_image_surface_get_stride(surface) / 4;
        bool visible = false;
        for (int y = 0; y < icon_size; ++y)
            for (int x = 0; x < icon_size; ++x) {
                const std::uint32_t value = pixels[y * stride + x];
                const unsigned alpha = value >> 24;
                // Cairo stores premultiplied native-endian ARGB.
                image->pixels()[y * icon_size + x] = alpha
                    ? native::rgba(((value >> 16) & 255) * 255 / alpha,
                                   ((value >> 8) & 255) * 255 / alpha,
                                   (value & 255) * 255 / alpha, alpha)
                    : native::rgba(0, 0, 0, 0);
                visible = visible || alpha != 0;
            }
        cairo_surface_destroy(surface);
        if (!visible) return {};
        return image;
    }
} // namespace

namespace native
{
    std::shared_ptr<const img> standard_icon(standard_icon_id id) {
        // The theme name is resolved once per command on the UI thread; the
        // artwork is rendered on each call so it follows theme and
        // light/dark changes.
        static std::array<std::string, 12> names;
        static std::array<bool, 12> resolved{};
        const auto index = static_cast<std::size_t>(id);
        if (index >= names.size()) return {};
        try {
            linux::wayland::initialize();
        } catch (const std::exception &) {
            return {};  // Without a desktop there is no theme artwork.
        }
        GdkDisplay *display = gdk_display_get_default();
        if (!display) return {};
        GtkIconTheme *theme = gtk_icon_theme_get_for_display(display);
        if (!resolved[index]) {
            names[index] = available_name(theme, id);
            resolved[index] = true;
        }
        return names[index].empty() ? nullptr : render(theme, names[index]);
    }
} // namespace native
