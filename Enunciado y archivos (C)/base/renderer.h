#ifndef RENDERER_H
#define RENDERER_H

#include "math_ops.h"
#include "model.h"

/* RGB Color representation */
typedef struct {
    unsigned char r;
    unsigned char g;
    unsigned char b;
} Color;

/* Framebuffer holding pixel data */
typedef struct {
    int width;
    int height;
    Color *pixels;
} Framebuffer;

/* 2D Screen point */
typedef struct {
    int x;
    int y;
    int valid; /* 1 if projected in front of camera, 0 if clipped */
} Point2D;

/* Camera and rendering configuration */
typedef struct {
    double angle_x_deg;   /* Pitch rotation in degrees */
    double angle_y_deg;   /* Yaw rotation in degrees */
    double angle_z_deg;   /* Roll rotation in degrees */
    num_t camera_dist;    /* Distance along Z axis from camera */
    num_t focal_scale;    /* Screen projection scale factor */

    Color bg_color;       /* Background color */
    Color edge_color;     /* Wireframe edge line color */
    Color vertex_color;   /* Vertex marker dot color */
    int draw_vertex_dots; /* 1 to draw dots at vertices, 0 otherwise */
} RenderConfig;

/* Framebuffer management */
Framebuffer *fb_create(int width, int height);
void fb_free(Framebuffer *fb);
void fb_clear(Framebuffer *fb, Color bg);
void fb_set_pixel(Framebuffer *fb, int x, int y, Color color);

/* 2D Line and shape rasterization */
void draw_line(Framebuffer *fb, int x0, int y0, int x1, int y1, Color color);
void draw_vertex_marker(Framebuffer *fb, int cx, int cy, int radius, Color color);

/* 3D Coordinate transformations (using custom math functions) */
Vertex3D vertex_rotate_x(Vertex3D v, num_t cos_a, num_t sin_a);
Vertex3D vertex_rotate_y(Vertex3D v, num_t cos_a, num_t sin_a);
Vertex3D vertex_rotate_z(Vertex3D v, num_t cos_a, num_t sin_a);
Point2D project_vertex(Vertex3D v, int screen_w, int screen_h, num_t cam_dist, num_t focal_scale);

/* Full wireframe rendering pipeline */
void render_wireframe(Framebuffer *fb, const Model *model, const RenderConfig *cfg);

/* Image exporter functions */
int save_bmp(const Framebuffer *fb, const char *filename);
int save_ppm(const Framebuffer *fb, const char *filename);

#endif /* RENDERER_H */
