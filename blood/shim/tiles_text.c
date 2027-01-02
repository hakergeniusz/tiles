/* Headerless C23 shim for Tiles: cached Pango text textures for the GPU board
 * scene. Each tile value is rendered once as a transparent cell-sized texture
 * so the slide / pop / spawn animation never lays out text per frame. */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef void cairo_t;
typedef void cairo_surface_t;
typedef struct _PangoLayout PangoLayout;
typedef struct _PangoFontDescription PangoFontDescription;
typedef void GObject;
typedef void GBytes;
typedef void GdkTexture;
typedef void *gpointer;
typedef unsigned long gsize;

#define CAIRO_FORMAT_ARGB32 0
#define PANGO_SCALE 1024
#define PANGO_WEIGHT_BOLD 700
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define TILES_GDK_MEMORY_DEFAULT 1
#else
#define TILES_GDK_MEMORY_DEFAULT 0
#endif

extern cairo_surface_t *cairo_image_surface_create(int format, int width, int height);
extern int cairo_surface_status(cairo_surface_t *surface);
extern void cairo_surface_destroy(cairo_surface_t *surface);
extern cairo_t *cairo_create(cairo_surface_t *surface);
extern void cairo_destroy(cairo_t *cr);
extern void cairo_set_source_rgb(cairo_t *cr, double red, double green, double blue);
extern void cairo_move_to(cairo_t *cr, double x, double y);
extern void cairo_surface_flush(cairo_surface_t *surface);
extern int cairo_image_surface_get_stride(cairo_surface_t *surface);
extern unsigned char *cairo_image_surface_get_data(cairo_surface_t *surface);

extern PangoLayout *pango_cairo_create_layout(cairo_t *cr);
extern void pango_layout_set_text(PangoLayout *layout, const char *text, int length);
extern PangoFontDescription *pango_font_description_new(void);
extern void pango_font_description_set_family(PangoFontDescription *desc, const char *family);
extern void pango_font_description_set_weight(PangoFontDescription *desc, int weight);
extern void pango_font_description_set_absolute_size(PangoFontDescription *desc, double size);
extern void pango_layout_set_font_description(PangoLayout *layout, const PangoFontDescription *desc);
extern void pango_font_description_free(PangoFontDescription *desc);
extern void pango_layout_get_pixel_size(PangoLayout *layout, int *width, int *height);
extern void pango_cairo_show_layout(cairo_t *cr, PangoLayout *layout);

extern void g_object_unref(gpointer object);
extern gpointer g_object_ref(gpointer object);
extern gpointer g_object_ref_sink(gpointer object);
extern GBytes *g_bytes_new(const void *data, gsize size);
extern void g_bytes_unref(GBytes *bytes);
extern GdkTexture *gdk_memory_texture_new(
    int width, int height, int format, GBytes *bytes, gsize stride);

/* GTK4 / GIO / GLib used for the overlay wrapper, header menu model and label ellipsizing. */
typedef void (*GCallback)(void);
extern gpointer gtk_window_get_toplevels(void);
extern unsigned int g_list_model_get_n_items(gpointer model);
extern gpointer g_list_model_get_item(gpointer model, unsigned int position);
extern gpointer gtk_window_get_application(gpointer window);
extern gpointer gtk_widget_get_first_child(gpointer widget);
extern gpointer gtk_widget_get_next_sibling(gpointer widget);
extern gpointer gtk_widget_get_prev_sibling(gpointer widget);
extern gpointer gtk_widget_get_parent(gpointer widget);
extern int gtk_widget_has_css_class(gpointer widget, const char *css_class);
extern gpointer gtk_overlay_new(void);
extern void gtk_overlay_set_child(gpointer overlay, gpointer child);
extern void gtk_overlay_add_overlay(gpointer overlay, gpointer child);
extern void gtk_box_remove(gpointer box, gpointer child);
extern void gtk_box_insert_child_after(gpointer box, gpointer child, gpointer sibling);
extern void gtk_menu_button_set_menu_model(gpointer button, gpointer menu_model);
extern void gtk_label_set_ellipsize(gpointer label, int mode);
extern void gtk_window_set_transient_for(gpointer window, gpointer parent);
extern void gtk_window_set_modal(gpointer window, int modal);
extern void gtk_window_set_hide_on_close(gpointer window, int hide);
extern void gtk_window_present(gpointer window);
extern gpointer adw_about_window_new(void);
extern void adw_about_window_set_application_name(gpointer self, const char *name);
extern void adw_about_window_set_application_icon(gpointer self, const char *icon);
extern void adw_about_window_set_version(gpointer self, const char *version);
extern void adw_about_window_set_developer_name(gpointer self, const char *name);
extern void adw_about_window_set_developers(gpointer self, const char * const *developers);
extern void adw_about_window_set_website(gpointer self, const char *website);
extern void adw_about_window_set_issue_url(gpointer self, const char *url);
extern void adw_about_window_set_copyright(gpointer self, const char *copyright);
extern void adw_about_window_set_license_type(gpointer self, int license_type);
extern void adw_about_window_set_license(gpointer self, const char *license);
extern gpointer g_menu_new(void);
extern gpointer g_menu_item_new(const char *label, const char *detailed_action);
extern void g_menu_item_set_action_and_target_value(gpointer item, const char *action, gpointer target);
extern void g_menu_append_item(gpointer menu, gpointer item);
extern void g_menu_append(gpointer menu, const char *label, const char *action);
extern void g_menu_append_section(gpointer menu, const char *label, gpointer section);
extern gpointer g_simple_action_new_stateful(const char *name, gpointer parameter_type, gpointer state);
extern void g_simple_action_set_state(gpointer action, gpointer value);
extern void g_action_map_add_action(gpointer action_map, gpointer action);
extern int g_action_group_activate_action(gpointer action_group, const char *action_name, gpointer parameter);
extern gpointer g_variant_new_string(const char *string);
extern const char *g_variant_get_string(gpointer value, gsize *length);
extern unsigned long g_signal_connect_data(gpointer instance, const char *detailed_signal,
    GCallback handler, gpointer data, gpointer destroy_data, int connect_flags);

#define TILE_TEX_PX 176

typedef struct {
    uint32_t value;
    uint64_t texture;
} TileTexture;

static TileTexture *g_cache = NULL;
static size_t g_count = 0;
static size_t g_capacity = 0;

static double font_factor(size_t digits) {
    if (digits <= 2u) return 0.45;
    if (digits == 3u) return 0.36;
    if (digits == 4u) return 0.29;
    return 0.24;
}

static uint64_t render_texture(uint32_t value) {
    char text[32];
    int len = snprintf(text, sizeof(text), "%u", (unsigned)value);
    if (len <= 0 || (size_t)len >= sizeof(text)) return 0u;

    int px = (int)((double)TILE_TEX_PX * font_factor((size_t)len) + 0.5);
    if (px < 4) px = 4;

    cairo_surface_t *surface = cairo_image_surface_create(
        CAIRO_FORMAT_ARGB32, TILE_TEX_PX, TILE_TEX_PX);
    if (cairo_surface_status(surface) != 0) {
        cairo_surface_destroy(surface);
        return 0u;
    }
    cairo_t *cr = cairo_create(surface);
    PangoLayout *layout = pango_cairo_create_layout(cr);
    pango_layout_set_text(layout, text, -1);

    PangoFontDescription *fd = pango_font_description_new();
    pango_font_description_set_family(fd, "Sans");
    pango_font_description_set_weight(fd, PANGO_WEIGHT_BOLD);
    pango_font_description_set_absolute_size(fd, (double)px * (double)PANGO_SCALE);
    pango_layout_set_font_description(layout, fd);
    pango_font_description_free(fd);

    int lw = 0;
    int lh = 0;
    pango_layout_get_pixel_size(layout, &lw, &lh);

    double r = 249.0 / 255.0;
    double g = 246.0 / 255.0;
    double b = 242.0 / 255.0;
    if (value == 2u || value == 4u) {
        r = 119.0 / 255.0;
        g = 110.0 / 255.0;
        b = 101.0 / 255.0;
    }
    cairo_set_source_rgb(cr, r, g, b);
    cairo_move_to(cr, ((double)TILE_TEX_PX - (double)lw) / 2.0,
                  ((double)TILE_TEX_PX - (double)lh) / 2.0);
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
    cairo_destroy(cr);
    cairo_surface_flush(surface);

    int stride = cairo_image_surface_get_stride(surface);
    unsigned char *data = cairo_image_surface_get_data(surface);
    if (!data) {
        cairo_surface_destroy(surface);
        return 0u;
    }
    GBytes *bytes = g_bytes_new(data, (gsize)stride * (gsize)TILE_TEX_PX);
    GdkTexture *texture = gdk_memory_texture_new(
        TILE_TEX_PX, TILE_TEX_PX, TILES_GDK_MEMORY_DEFAULT, bytes, (gsize)stride);
    g_bytes_unref(bytes);
    cairo_surface_destroy(surface);
    if (!texture) return 0u;
    return (uint64_t)(uintptr_t)g_object_ref_sink(texture);
}

uint64_t tiles_text_texture(uint32_t value) {
    if (value == 0u) return 0u;
    for (size_t i = 0; i < g_count; i++) {
        if (g_cache[i].value == value) return g_cache[i].texture;
    }
    uint64_t texture = render_texture(value);
    if (texture == 0u) return 0u;
    if (g_count == g_capacity) {
        size_t next = g_capacity ? g_capacity * 2u : 16u;
        TileTexture *grown = (TileTexture *)realloc(g_cache, next * sizeof(TileTexture));
        if (!grown) {
            g_object_unref((gpointer)(uintptr_t)texture);
            return 0u;
        }
        g_cache = grown;
        g_capacity = next;
    }
    g_cache[g_count].value = value;
    g_cache[g_count].texture = texture;
    g_count++;
    return texture;
}


/* ---- UI polish hooks: overlay panel, header menu, ellipsized hint ---- */

typedef struct {
    gpointer app;
} ThemeActionCtx;

static void on_theme_action_activate(gpointer action, gpointer parameter, gpointer user_data) {
    ThemeActionCtx *ctx = (ThemeActionCtx *)user_data;
    if (!ctx || !parameter) return;
    const char *value = g_variant_get_string(parameter, NULL);
    if (!value) return;
    g_simple_action_set_state(action, parameter);
    const char *target = "theme_sepia";
    if (strcmp(value, "light") == 0) target = "theme_light";
    else if (strcmp(value, "dark") == 0) target = "theme_dark";
    (void)g_action_group_activate_action(ctx->app, target, NULL);
}

static gpointer g_main_window = NULL;
static gpointer g_about_window = NULL;

static gpointer find_widget_by_class(gpointer widget, const char *css_class) {
    if (!widget) return NULL;
    if (gtk_widget_has_css_class(widget, css_class)) return widget;
    gpointer child = gtk_widget_get_first_child(widget);
    while (child) {
        gpointer found = find_widget_by_class(child, css_class);
        if (found) return found;
        child = gtk_widget_get_next_sibling(child);
    }
    return NULL;
}

static gpointer find_window_with_layer(gpointer *out_layer) {
    gpointer windows = gtk_window_get_toplevels();
    if (!windows) return NULL;
    unsigned int n = g_list_model_get_n_items(windows);
    for (unsigned int i = 0; i < n; i++) {
        gpointer win = g_list_model_get_item(windows, i);
        if (!win) continue;
        gpointer layer = find_widget_by_class(win, "tiles-board-layer");
        if (layer) {
            *out_layer = layer;
            return win;
        }
    }
    return NULL;
}

static int wrap_board_overlay(gpointer layer) {
    gpointer parent = gtk_widget_get_parent(layer);
    if (!parent) return 0;
    gpointer main_child = NULL;
    gpointer panel = NULL;
    gpointer child = gtk_widget_get_first_child(layer);
    while (child) {
        if (gtk_widget_has_css_class(child, "tiles-overlay-panel")) panel = child;
        else if (!main_child) main_child = child;
        child = gtk_widget_get_next_sibling(child);
    }
    if (!main_child || !panel) return 0;
    gpointer prev = gtk_widget_get_prev_sibling(layer);
    gpointer overlay = g_object_ref_sink(gtk_overlay_new());
    if (!overlay) return 0;
    g_object_ref(main_child);
    g_object_ref(panel);
    gtk_box_remove(layer, main_child);
    gtk_box_remove(layer, panel);
    gtk_overlay_set_child(overlay, main_child);
    gtk_overlay_add_overlay(overlay, panel);
    gtk_box_insert_child_after(parent, overlay, prev);
    gtk_box_remove(parent, layer);
    return 1;
}

static gpointer make_theme_item(const char *label, const char *value) {
    gpointer item = g_menu_item_new(label, NULL);
    if (!item) return NULL;
    g_menu_item_set_action_and_target_value(item, "app.theme", g_variant_new_string(value));
    return item;
}

static void install_header_menu(gpointer win, gpointer menu_button, const char *theme_name) {
    gpointer app = gtk_window_get_application(win);
    if (!app) return;
    gpointer state = g_variant_new_string(theme_name ? theme_name : "sepia");
    gpointer action = g_simple_action_new_stateful("theme", (gpointer)"s", state);
    if (action) {
        ThemeActionCtx *ctx = (ThemeActionCtx *)malloc(sizeof(ThemeActionCtx));
        if (ctx) {
            ctx->app = app;
            (void)g_signal_connect_data(action, "activate", (GCallback)on_theme_action_activate,
                ctx, NULL, 0);
            g_action_map_add_action(app, action);
        }
    }
    gpointer theme_section = g_menu_new();
    if (theme_section) {
        gpointer light = make_theme_item("Light", "light");
        gpointer sepia = make_theme_item("Sepia", "sepia");
        gpointer dark = make_theme_item("Dark", "dark");
        if (light) g_menu_append_item(theme_section, light);
        if (sepia) g_menu_append_item(theme_section, sepia);
        if (dark) g_menu_append_item(theme_section, dark);
    }
    gpointer about_section = g_menu_new();
    if (about_section) g_menu_append(about_section, "About Tiles", "app.about");
    gpointer menu = g_menu_new();
    if (menu) {
        if (theme_section) g_menu_append_section(menu, "Color Mode", theme_section);
        if (about_section) g_menu_append_section(menu, NULL, about_section);
        gtk_menu_button_set_menu_model(menu_button, menu);
    }
}

int32_t tiles_ui_setup(const char *theme_name) {
    static int32_t done = 0;
    if (done) return 1;
    gpointer layer = NULL;
    gpointer win = find_window_with_layer(&layer);
    if (!win || !layer) return 0;
    gpointer menu_button = find_widget_by_class(win, "tiles-main-menu");
    gpointer hint = find_widget_by_class(win, "hint");
    if (!menu_button) return 0;
    g_main_window = win;
    if (!wrap_board_overlay(layer)) return 0;
    install_header_menu(win, menu_button, theme_name);
    if (hint) gtk_label_set_ellipsize(hint, 3 /* PANGO_ELLIPSIZE_END */);
    done = 1;
    return 1;
}


int32_t tiles_show_about(void) {
    if (!g_about_window) {
        g_about_window = adw_about_window_new();
        if (!g_about_window) return 0;
        g_object_ref_sink(g_about_window);
        if (g_main_window) gtk_window_set_transient_for(g_about_window, g_main_window);
        gtk_window_set_modal(g_about_window, 1);
        gtk_window_set_hide_on_close(g_about_window, 1);
        adw_about_window_set_application_name(g_about_window, "Tiles");
        adw_about_window_set_application_icon(g_about_window,
            "io.github.hakergeniusz.Tiles");
        adw_about_window_set_version(g_about_window, "51.0.0");
        adw_about_window_set_developer_name(g_about_window, "hakergeniusz");
        const char *developers[] = { "hakergeniusz", NULL };
        adw_about_window_set_developers(g_about_window, developers);
        adw_about_window_set_website(g_about_window, "https://github.com/hakergeniusz/tiles");
        adw_about_window_set_issue_url(g_about_window,
            "https://github.com/hakergeniusz/tiles/issues");
        adw_about_window_set_copyright(g_about_window, "© 2026-latest hakergeniusz");
        adw_about_window_set_license_type(g_about_window, 1 /* GTK_LICENSE_CUSTOM */);
        adw_about_window_set_license(g_about_window,
            "MITNC-1.0-Contributor (MIT + NO CLAUDE)\n\nOriginal MIT notices preserved in NOTICE and LICENSES/.");
    }
    gtk_window_present(g_about_window);
    return 1;
}
