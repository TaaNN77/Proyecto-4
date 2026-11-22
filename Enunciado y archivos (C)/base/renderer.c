#include "renderer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

Framebuffer *fb_create(int width, int height) {
    Framebuffer *fb = (Framebuffer *)malloc(sizeof(Framebuffer));
    if (!fb) return NULL;

    fb->width = width;
    fb->height = height;
    fb->pixels = (Color *)malloc(sizeof(Color) * width * height);

    if (!fb->pixels) {
        free(fb);
        return NULL;
    }

    return fb;
}

void fb_free(Framebuffer *fb) {
    if (!fb) return;
    if (fb->pixels) free(fb->pixels);
    free(fb);
}

void fb_clear(Framebuffer *fb, Color bg) {
    if (!fb || !fb->pixels) return;
    int total = fb->width * fb->height;
    for (int i = 0; i < total; i++) {
        fb->pixels[i] = bg;
    }
}

void fb_set_pixel(Framebuffer *fb, int x, int y, Color color) {
    if (!fb || !fb->pixels) return;
    if (x < 0 || x >= fb->width || y < 0 || y >= fb->height) return;
    fb->pixels[y * fb->width + x] = color;
}

/* Bresenham's Line Algorithm */
void draw_line(Framebuffer *fb, int x0, int y0, int x1, int y1, Color color) {
    int dx = abs(x1 - x0);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -abs(y1 - y0);
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;

    while (1) {
        fb_set_pixel(fb, x0, y0, color);
        if (x0 == x1 && y0 == y1) break;

        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

/* Draw a small circular marker for each vertex */
void draw_vertex_marker(Framebuffer *fb, int cx, int cy, int radius, Color color) {
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            if (dx * dx + dy * dy <= radius * radius) {
                fb_set_pixel(fb, cx + dx, cy + dy, color);
            }
        }
    }
}

/*
 * ============================================================================
 * 3D Transformations Using Custom Visible Math Functions
 * ============================================================================
 */

/* Rotate vertex around X axis */
Vertex3D vertex_rotate_x(Vertex3D v, num_t cos_a, num_t sin_a) {
    Vertex3D out;
    out.x = v.x;
    /* y' = y * cos(a) - z * sin(a) */
    out.y = sub(mult(v.y, cos_a), mult(v.z, sin_a));
    /* z' = y * sin(a) + z * cos(a) */
    out.z = add(mult(v.y, sin_a), mult(v.z, cos_a));
    return out;
}

/* Rotate vertex around Y axis */
Vertex3D vertex_rotate_y(Vertex3D v, num_t cos_a, num_t sin_a) {
    Vertex3D out;
    /* x' = x * cos(a) + z * sin(a) */
    out.x = add(mult(v.x, cos_a), mult(v.z, sin_a));
    out.y = v.y;
    /* z' = z * cos(a) - x * sin(a) */
    out.z = sub(mult(v.z, cos_a), mult(v.x, sin_a));
    return out;
}

/* Rotate vertex around Z axis */
Vertex3D vertex_rotate_z(Vertex3D v, num_t cos_a, num_t sin_a) {
    Vertex3D out;
    /* x' = x * cos(a) - y * sin(a) */
    out.x = sub(mult(v.x, cos_a), mult(v.y, sin_a));
    /* y' = x * sin(a) + y * cos(a) */
    out.y = add(mult(v.x, sin_a), mult(v.y, cos_a));
    out.z = v.z;
    return out;
}

/*
 * Perspective Projection Function:
 * Projects 3D world vertex to 2D pixel space using visible arithmetic operations:
 * add(a, b), sub(a, b), mult(a, b), divide(a, b).
 */
Point2D project_vertex(Vertex3D v, int screen_w, int screen_h, num_t cam_dist, num_t focal_scale) {
    Point2D pt;

    /* Step 1: Camera offset along Z axis: z_cam = z + camera_dist */
    num_t z_cam = add(v.z, cam_dist);

    /* Near-plane clipping to prevent negative depth or division by zero */
    if (num_to_double(z_cam) <= 0.1) {
        pt.valid = 0;
        pt.x = 0;
        pt.y = 0;
        return pt;
    }

    /* Step 2: Perspective division: x_norm = x / z_cam, y_norm = y / z_cam */
    num_t x_norm = divide(v.x, z_cam);
    num_t y_norm = divide(v.y, z_cam);

    /* Step 3: Screen scaling: x_scaled = x_norm * focal_scale */
    num_t x_scaled = mult(x_norm, focal_scale);
    num_t y_scaled = mult(y_norm, focal_scale);

    /* Step 4: Screen center offsets: cx = screen_w / 2, cy = screen_h / 2 */
    num_t cx = num_from_double(screen_w / 2.0);
    num_t cy = num_from_double(screen_h / 2.0);

    /* Step 5: Screen coordinates:
     * screen_x = cx + x_scaled
     * screen_y = cy - y_scaled (inverting y for standard screen coordinates)
     */
    num_t screen_x = add(cx, x_scaled);
    num_t screen_y = sub(cy, y_scaled);

    pt.x = (int)num_to_double(screen_x);
    pt.y = (int)num_to_double(screen_y);
    pt.valid = 1;
    return pt;
}

/* Render the full wireframe model to the framebuffer */
void render_wireframe(Framebuffer *fb, const Model *model, const RenderConfig *cfg) {
    if (!fb || !model || !cfg) return;

    /* Compute trigonometric values using our custom Taylor-series approximations (no math.h) */
    num_t cos_x = approx_cos_deg(num_from_double(cfg->angle_x_deg));
    num_t sin_x = approx_sin_deg(num_from_double(cfg->angle_x_deg));

    num_t cos_y = approx_cos_deg(num_from_double(cfg->angle_y_deg));
    num_t sin_y = approx_sin_deg(num_from_double(cfg->angle_y_deg));

    num_t cos_z = approx_cos_deg(num_from_double(cfg->angle_z_deg));
    num_t sin_z = approx_sin_deg(num_from_double(cfg->angle_z_deg));

    /* Array to hold 2D projected coordinates for each vertex */
    Point2D *projected = (Point2D *)malloc(sizeof(Point2D) * model->vertex_count);
    if (!projected) {
        perror("Failed to allocate projection buffer");
        return;
    }

    /* Transform and project all vertices */
    for (int i = 0; i < model->vertex_count; i++) {
        Vertex3D v = model->vertices[i];

        /* Rotate in 3D using visible math functions */
        v = vertex_rotate_x(v, cos_x, sin_x);
        v = vertex_rotate_y(v, cos_y, sin_y);
        v = vertex_rotate_z(v, cos_z, sin_z);

        /* Project to 2D */
        projected[i] = project_vertex(v, fb->width, fb->height, cfg->camera_dist, cfg->focal_scale);
    }

    /* Rasterize wireframe edges connecting vertices */
    for (int i = 0; i < model->edge_count; i++) {
        int v0 = model->edges[i].v0;
        int v1 = model->edges[i].v1;

        if (v0 >= 0 && v0 < model->vertex_count &&
            v1 >= 0 && v1 < model->vertex_count) {
            if (projected[v0].valid && projected[v1].valid) {
                draw_line(fb,
                          projected[v0].x, projected[v0].y,
                          projected[v1].x, projected[v1].y,
                          cfg->edge_color);
            }
        }
    }

    /* Optionally draw prominent markers at vertex positions */
    if (cfg->draw_vertex_dots) {
        for (int i = 0; i < model->vertex_count; i++) {
            if (projected[i].valid) {
                draw_vertex_marker(fb, projected[i].x, projected[i].y, 4, cfg->vertex_color);
            }
        }
    }

    free(projected);
}

/* Save framebuffer as 24-bit uncompressed BMP image */
int save_bmp(const Framebuffer *fb, const char *filename) {
    if (!fb || !fb->pixels) return -1;

    FILE *f = fopen(filename, "wb");
    if (!f) {
        fprintf(stderr, "Error: Unable to open file '%s' for writing.\n", filename);
        return -1;
    }

    int width = fb->width;
    int height = fb->height;
    int row_bytes = width * 3;
    int padding = (4 - (row_bytes % 4)) % 4;
    int padded_row_size = row_bytes + padding;
    uint32_t image_size = padded_row_size * height;
    uint32_t file_size = 54 + image_size;

    unsigned char bmp_file_header[14] = {
        'B', 'M',
        (unsigned char)(file_size),
        (unsigned char)(file_size >> 8),
        (unsigned char)(file_size >> 16),
        (unsigned char)(file_size >> 24),
        0, 0, 0, 0,
        54, 0, 0, 0
    };

    unsigned char bmp_info_header[40] = {
        40, 0, 0, 0,
        (unsigned char)(width),
        (unsigned char)(width >> 8),
        (unsigned char)(width >> 16),
        (unsigned char)(width >> 24),
        (unsigned char)(height),
        (unsigned char)(height >> 8),
        (unsigned char)(height >> 16),
        (unsigned char)(height >> 24),
        1, 0,
        24, 0,
        0, 0, 0, 0,
        (unsigned char)(image_size),
        (unsigned char)(image_size >> 8),
        (unsigned char)(image_size >> 16),
        (unsigned char)(image_size >> 24),
        0x13, 0x0B, 0, 0, /* 2835 ppm */
        0x13, 0x0B, 0, 0, /* 2835 ppm */
        0, 0, 0, 0,
        0, 0, 0, 0
    };

    fwrite(bmp_file_header, 1, 14, f);
    fwrite(bmp_info_header, 1, 40, f);

    unsigned char pad_bytes[3] = {0, 0, 0};

    /* BMP stores pixel rows bottom-to-top, in BGR byte order */
    for (int y = height - 1; y >= 0; y--) {
        for (int x = 0; x < width; x++) {
            Color c = fb->pixels[y * width + x];
            unsigned char bgr[3] = { c.b, c.g, c.r };
            fwrite(bgr, 1, 3, f);
        }
        if (padding > 0) {
            fwrite(pad_bytes, 1, padding, f);
        }
    }

    fclose(f);
    return 0;
}

/* Save framebuffer as portable pixmap (PPM P6 format) */
int save_ppm(const Framebuffer *fb, const char *filename) {
    if (!fb || !fb->pixels) return -1;

    FILE *f = fopen(filename, "wb");
    if (!f) {
        fprintf(stderr, "Error: Unable to open file '%s' for writing.\n", filename);
        return -1;
    }

    fprintf(f, "P6\n%d %d\n255\n", fb->width, fb->height);
    for (int y = 0; y < fb->height; y++) {
        for (int x = 0; x < fb->width; x++) {
            Color c = fb->pixels[y * fb->width + x];
            unsigned char rgb[3] = { c.r, c.g, c.b };
            fwrite(rgb, 1, 3, f);
        }
    }

    fclose(f);
    return 0;
}
