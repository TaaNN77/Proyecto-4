#ifndef RENDERER_H
#define RENDERER_H

/*
 * renderer.h - Renderizador de un cubo 3D en punto fijo Q16.16.
 * Pantalla objetivo: 128 x 64, pixeles monocromaticos (0 o 1).
 *
 * math_ops.h declara num_t, FIXED(), BITSF y las funciones
 * add(), sub(), mult(), divide(), approx_sin() y approx_cos().
 * model.h define Vertex3D, Edge y Model.
 */
#include <stdint.h>
#include "math_ops.h"
#include "model.h"

/* Resolucion fija de la pantalla. */
#define FB_WIDTH  128
#define FB_HEIGHT 64

/* Por ahora: un byte por pixel para facilitar la prueba en C.
 * Memoria: 128 * 64 = 8192 bytes. NO es aun formato SSD1306 de 1 bit/pixel. */
typedef uint8_t Color;
#define PIXEL_OFF ((Color)0u)
#define PIXEL_ON  ((Color)1u)

/*
 * El arreglo esta DENTRO del framebuffer (no es un puntero a malloc).
 * Para no usar la pila del microcontrolador, crear el framebuffer
 * como variable global o 'static Framebuffer fb;' en main.c.
 */
typedef struct {
    int width;
    int height;
    Color pixels[FB_WIDTH * FB_HEIGHT];
} Framebuffer;

/* Punto 2D: coordenadas de pantalla enteras y bandera de validez. */
typedef struct {
    int x;
    int y;
    int valid;  /* 1: punto delante de la camara, 0: descartado */
} Point2D;

/* Configuracion del renderizado (la geometria usa Q16.16).
 * CORRECCION: estos campos son angle_x_rad, angle_y_rad y angle_z_rad,
 * NO angle_x_deg, etc. renderer.c utiliza estos mismos nombres. */
typedef struct {
    num_t angle_x_rad;  /* radianes Q16.16, giro alrededor de X */
    num_t angle_y_rad;  /* radianes Q16.16, giro alrededor de Y */
    num_t angle_z_rad;  /* radianes Q16.16, giro alrededor de Z */
    num_t camera_dist;  /* distancia a camara, Q16.16 */
    num_t focal_scale;  /* escala focal, Q16.16 */
    Color bg_color;     /* 0 = apagado, 1 = encendido */
    Color edge_color;   /* usualmente PIXEL_ON */
    Color vertex_color; /* usualmente PIXEL_ON */
    int draw_vertex_dots;
} RenderConfig;

/* BLOQUE 1: framebuffer fijo. No hay fb_create() ni fb_free(). */
void fb_init(Framebuffer *fb);
void fb_clear(Framebuffer *fb, Color bg);
void fb_set_pixel(Framebuffer *fb, int x, int y, Color color);

/* BLOQUE 2: dibujo en pixeles enteros (Bresenham). */
void draw_line(Framebuffer *fb, int x0, int y0, int x1, int y1, Color color);
void draw_vertex_marker(Framebuffer *fb, int cx, int cy, int radius, Color color);

/* BLOQUE 3: transformaciones en Q16.16 (usan math_ops.c). */
Vertex3D vertex_rotate_x(Vertex3D v, num_t cos_a, num_t sin_a);
Vertex3D vertex_rotate_y(Vertex3D v, num_t cos_a, num_t sin_a);
Vertex3D vertex_rotate_z(Vertex3D v, num_t cos_a, num_t sin_a);
Point2D project_vertex(Vertex3D v, int screen_w, int screen_h,
                       num_t cam_dist, num_t focal_scale);

/* BLOQUE 4: combina rotacion, proyeccion y trazado de aristas. */
void render_wireframe(Framebuffer *fb, const Model *model, const RenderConfig *cfg);

/* BLOQUE 5: exportadores para PRUEBAS EN LINUX.
 * Crean imagenes blanco/negro. No son el controlador de la pantalla OLED. */
int save_bmp(const Framebuffer *fb, const char *filename);
int save_ppm(const Framebuffer *fb, const char *filename);

#endif /* RENDERER_H */