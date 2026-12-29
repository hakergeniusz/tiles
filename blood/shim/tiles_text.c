/* Headerless C23 shim for Tiles: cached Pango text textures for the GPU board
 * scene. Each tile value is rendered once as a transparent cell-sized texture
 * so the slide / pop / spawn animation never lays out text per frame. */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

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
extern gpointer g_object_ref_sink(gpointer object);
extern GBytes *g_bytes_new(const void *data, gsize size);
extern void g_bytes_unref(GBytes *bytes);
extern GdkTexture *gdk_memory_texture_new(
    int width, int height, int format, GBytes *bytes, gsize stride);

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
