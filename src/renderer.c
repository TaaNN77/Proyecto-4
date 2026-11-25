/*
 * renderer.c - Renderizado de wireframe 3D con punto fijo Q16.16.
 *
 * Las operaciones matematicas NO se redefinen aqui:
 * add(), sub(), mult(), divide(), approx_sin() y approx_cos()
 * se implementan en math_ops.c y se declaran en math_ops.h.
 *
 * Diferencias frente al codigo original del profesor:
 * 1) Framebuffer fijo 128x64, monocromatico: 0=apagado, 1=encendido.
 * 2) No usamos malloc/free para el framebuffer ni los puntos proyectados.
 * 3) Los angulos llegan en RADIANES Q16.16, no double en grados.
 * 4) La proyeccion compara y calcula coordenadas en Q16.16;
 *    convierte a enteros solamente para pintar pixeles.
 * 5) Mantenemos Bresenham y la exportacion BMP/PPM para probar en Linux.
 */
#include "renderer.h"
#include <stdio.h>    /* fopen, fwrite, fprintf, fclose: pruebas en Linux */
#include <stdlib.h>   /* abs: algoritmo de Bresenham */
#include <string.h>   /* memset: limpiar framebuffer */
#include <stdint.h>

#ifndef BITSF
#error "math_ops.h debe definir BITSF = 16"
#endif
#if BITSF != 16
#error "Este renderizador espera el formato Q16.16 (BITSF = 16)"
#endif

/* Escala Q16.16: 1.0 se almacena como 65536. */
#define Q16_SCALE ((num_t)(1L << BITSF))

/* Maximo de vertices que procesamos sin reservar memoria dinamicamente.
 * El cubo del profesor tiene 8 vertices, por lo que 32 es suficiente. */
#define RENDER_MAX_VERTICES 32

/* ------------------------------------------------------------------
 * BLOQUE 1. ADMINISTRACION DEL FRAMEBUFFER
 * ------------------------------------------------------------------ */

/* Inicializa el framebuffer fijo. No reserva memoria con malloc().
 * En main.c se declara: static Framebuffer fb; fb_init(&fb); */
void fb_init(Framebuffer *fb) {
    if (!fb) return;
    fb->width = FB_WIDTH;
    fb->height = FB_HEIGHT;
    memset(fb->pixels, 0, sizeof(fb->pixels));  /* apagar todos */
}

/* Llena el framebuffer con un valor de encendido/apagado.
 * Usa bytes (no Q16.16), porque representa pixeles. */
void fb_clear(Framebuffer *fb, Color bg) {
    if (!fb) return;
    memset(fb->pixels, bg ? PIXEL_ON : PIXEL_OFF, sizeof(fb->pixels));
}

/* Dibuja un solo pixel si se encuentra dentro de la pantalla.
 * El arreglo es lineal: indice = y * ancho + x. */
void fb_set_pixel(Framebuffer *fb, int x, int y, Color color) {
    if (!fb) return;
    if (x < 0 || x >= fb->width || y < 0 || y >= fb->height) return;
    fb->pixels[y * fb->width + x] = color ? PIXEL_ON : PIXEL_OFF;
}

/* ------------------------------------------------------------------
 * BLOQUE 2. DIBUJO DE LINEAS EN 2D
 * ------------------------------------------------------------------ */

/* Bresenham conecta dos puntos usando SOLAMENTE coordenadas enteras.
 * No utiliza Q16.16: la conversion ya ocurrio en project_vertex(). */
void draw_line(Framebuffer *fb, int x0, int y0, int x1, int y1, Color color) {
    int dx = abs(x1 - x0);             /* distancia horizontal */
    int sx = (x0 < x1) ? 1 : -1;       /* direccion horizontal */
    int dy = -abs(y1 - y0);            /* distancia vertical negativa */
    int sy = (y0 < y1) ? 1 : -1;       /* direccion vertical */
    int err = dx + dy;                /* error acumulado */

    while (1) {
        fb_set_pixel(fb, x0, y0, color);    /* encender/apagar pixel */
        if (x0 == x1 && y0 == y1) break;  /* llegamos al destino */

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

/* Marca los vertices con pequeños circulos llenos.
 * Radio y coordenadas son enteros (pixel), no Q16.16. */
void draw_vertex_marker(Framebuffer *fb, int cx, int cy, int radius, Color color) {
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            if (dx * dx + dy * dy <= radius * radius) {
                fb_set_pixel(fb, cx + dx, cy + dy, color);
            }
        }
    }
}

/* ------------------------------------------------------------------
 * BLOQUE 3. ROTACIONES 3D: MATEMATICA Q16.16 EN math_ops.c
 * ------------------------------------------------------------------ */

/* Rotacion en X:
 * x' = x
 * y' = y*cos(a) - z*sin(a)
 * z' = y*sin(a) + z*cos(a) */
Vertex3D vertex_rotate_x(Vertex3D v, num_t cos_a, num_t sin_a) {
    Vertex3D out;
    out.x = v.x;
    /* FUNCIONES DE math_ops.c: mult() multiplica en Q16.16;
       sub() resta los productos sin cambiar la escala. */
    out.y = sub(mult(v.y, cos_a), mult(v.z, sin_a));
    /* FUNCIONES DE math_ops.c: mult() y add(). */
    out.z = add(mult(v.y, sin_a), mult(v.z, cos_a));
    return out;
}

/* Rotacion en Y:
 * x' = x*cos(a) + z*sin(a)
 * y' = y
 * z' = z*cos(a) - x*sin(a) */
Vertex3D vertex_rotate_y(Vertex3D v, num_t cos_a, num_t sin_a) {
    Vertex3D out;
    /* FUNCIONES DE math_ops.c: mult() y add(). */
    out.x = add(mult(v.x, cos_a), mult(v.z, sin_a));
    out.y = v.y;
    /* FUNCIONES DE math_ops.c: mult() y sub(). */
    out.z = sub(mult(v.z, cos_a), mult(v.x, sin_a));
    return out;
}

/* Rotacion en Z:
 * x' = x*cos(a) - y*sin(a)
 * y' = x*sin(a) + y*cos(a)
 * z' = z */
Vertex3D vertex_rotate_z(Vertex3D v, num_t cos_a, num_t sin_a) {
    Vertex3D out;
    /* FUNCIONES DE math_ops.c: mult() y sub(). */
    out.x = sub(mult(v.x, cos_a), mult(v.y, sin_a));
    /* FUNCIONES DE math_ops.c: mult() y add(). */
    out.y = add(mult(v.x, sin_a), mult(v.y, cos_a));
    out.z = v.z;
    return out;
}

/* ------------------------------------------------------------------
 * BLOQUE 4. PROYECCION 3D -> 2D EN PUNTO FIJO
 * ------------------------------------------------------------------ */

Point2D project_vertex(Vertex3D v, int screen_w, int screen_h,
                       num_t cam_dist, num_t focal_scale) {
    Point2D pt = {0, 0, 0};  /* inicialmente invalido */

    /* PASO 1: alejar el objeto de la camara.
     * FUNCION DE math_ops.c: add(). */
    num_t z_cam = add(v.z, cam_dist);

    /* Clipping frontal: no dividir por cero ni proyectar puntos detras.
     * ANTES se comparaba con num_to_double(z_cam) <= 0.1.
     * AHORA FIXED(0.1) convierte el limite a Q16.16. */
    if (z_cam <= FIXED(0.1)) return pt;

    /* PASO 2: perspectiva x/z, y/z.
     * FUNCION DE math_ops.c: divide() mantiene Q16.16. */
    num_t x_norm = divide(v.x, z_cam);
    num_t y_norm = divide(v.y, z_cam);

    /* PASO 3: escala focal.
     * FUNCION DE math_ops.c: mult() mantiene Q16.16. */
    num_t x_scaled = mult(x_norm, focal_scale);
    num_t y_scaled = mult(y_norm, focal_scale);

    /* PASO 4: centro de pantalla convertido a Q16.16.
     * Se usan enteros de 64 bits intermedios y division entre 2
     * para conservar tambien el medio pixel en anchos impares. */
    num_t cx = (num_t)(((int64_t)screen_w * Q16_SCALE) / 2);
    num_t cy = (num_t)(((int64_t)screen_h * Q16_SCALE) / 2);

    /* PASO 5: coordenadas en pantalla todavia en Q16.16.
     * FUNCIONES DE math_ops.c: add() y sub().
     * En Y restamos porque los pixeles crecen hacia abajo. */
    num_t screen_x = add(cx, x_scaled);
    num_t screen_y = sub(cy, y_scaled);

    /* PASO 6: convertir Q16.16 a pixeles ENTEROS.
     * No se usa double: dividimos entre 65536 y truncamos. */
    pt.x = (int)(screen_x / Q16_SCALE);
    pt.y = (int)(screen_y / Q16_SCALE);
    pt.valid = 1;
    return pt;
}

/* ------------------------------------------------------------------
 * BLOQUE 5. RENDERIZAR EL CUBO COMPLETO
 * ------------------------------------------------------------------ */

void render_wireframe(Framebuffer *fb, const Model *model, const RenderConfig *cfg) {
    if (!fb || !model || !cfg || !model->vertices || !model->edges) return;
    if (model->vertex_count <= 0 || model->vertex_count > RENDER_MAX_VERTICES) return;

    /* FUNCIONES DE math_ops.c: approx_cos() y approx_sin().
     * Los angulos vienen de RenderConfig como radianes Q16.16.
     * CORRECCION: los nombres angle_x_rad/y_rad/z_rad SI estan en renderer.h. */
    num_t cos_x = approx_cos(cfg->angle_x_rad);
    num_t sin_x = approx_sin(cfg->angle_x_rad);
    num_t cos_y = approx_cos(cfg->angle_y_rad);
    num_t sin_y = approx_sin(cfg->angle_y_rad);
    num_t cos_z = approx_cos(cfg->angle_z_rad);
    num_t sin_z = approx_sin(cfg->angle_z_rad);

    /* Arreglo local fijo: evita malloc/free durante el renderizado.
     * El cubo tiene 8 vertices; admite hasta 32. */
    Point2D projected[RENDER_MAX_VERTICES];

    /* Para cada vertice: rotar X, Y, Z, luego proyectar a pantalla. */
    for (int i = 0; i < model->vertex_count; i++) {
        Vertex3D v = model->vertices[i];
        v = vertex_rotate_x(v, cos_x, sin_x);
        v = vertex_rotate_y(v, cos_y, sin_y);
        v = vertex_rotate_z(v, cos_z, sin_z);
        projected[i] = project_vertex(v, fb->width, fb->height,
                                      cfg->camera_dist, cfg->focal_scale);
    }

    /* Para cada arista: tomar dos vertices proyectados y dibujar la linea.
     * Aqui se usa Bresenham, con coordenadas ENTERAS de pixeles. */
    for (int i = 0; i < model->edge_count; i++) {
        int v0 = model->edges[i].v0;
        int v1 = model->edges[i].v1;
        if (v0 >= 0 && v0 < model->vertex_count &&
            v1 >= 0 && v1 < model->vertex_count &&
            projected[v0].valid && projected[v1].valid) {
            draw_line(fb, projected[v0].x, projected[v0].y,
                      projected[v1].x, projected[v1].y, cfg->edge_color);
        }
    }

    /* Opcional: dibujar puntos pequenos sobre los vertices visibles.
     * Radio 2 para que sean visibles sin tapar la figura en 128x64. */
    if (cfg->draw_vertex_dots) {
        for (int i = 0; i < model->vertex_count; i++) {
            if (projected[i].valid) {
                draw_vertex_marker(fb, projected[i].x, projected[i].y,
                                   2, cfg->vertex_color);
            }
        }
    }
}

/* ------------------------------------------------------------------
 * BLOQUE 6. EXPORTAR IMAGENES EN LINUX (NO SON EL DRIVER OLED)
 * ------------------------------------------------------------------ */

/* Guarda un BMP de 24 bits blanco/negro, para VER el resultado en Ubuntu.
 * Aunque el BMP contiene tres bytes por pixel, el framebuffer solo guarda
 * valores de 0 o 1. Es un formato de archivo, no color de la pantalla. */
int save_bmp(const Framebuffer *fb, const char *filename) {
    if (!fb || !filename) return -1;
    FILE *f = fopen(filename, "wb");
    if (!f) return -1;

    int width = fb->width;
    int height = fb->height;
    int row_bytes = width * 3;
    int padding = (4 - (row_bytes % 4)) % 4;
    uint32_t image_size = (uint32_t)(row_bytes + padding) * (uint32_t)height;
    uint32_t file_size = image_size + 54u;

    unsigned char file_header[14] = {
        'B', 'M',
        (unsigned char)file_size, (unsigned char)(file_size >> 8),
        (unsigned char)(file_size >> 16), (unsigned char)(file_size >> 24),
        0, 0, 0, 0, 54, 0, 0, 0
    };
    unsigned char info_header[40] = {
        40, 0, 0, 0,
        (unsigned char)width, (unsigned char)(width >> 8),
        (unsigned char)(width >> 16), (unsigned char)(width >> 24),
        (unsigned char)height, (unsigned char)(height >> 8),
        (unsigned char)(height >> 16), (unsigned char)(height >> 24),
        1, 0, 24, 0,
        0, 0, 0, 0,
        (unsigned char)image_size, (unsigned char)(image_size >> 8),
        (unsigned char)(image_size >> 16), (unsigned char)(image_size >> 24),
        0x13, 0x0B, 0, 0, 0x13, 0x0B, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0
    };
    if (fwrite(file_header, 1, 14, f) != 14 ||
        fwrite(info_header, 1, 40, f) != 40) {
        fclose(f);
        return -1;
    }
    const unsigned char pad[3] = {0, 0, 0};
    for (int y = height - 1; y >= 0; y--) {
        for (int x = 0; x < width; x++) {
            unsigned char v = fb->pixels[y * width + x] ? 255u : 0u;
            unsigned char bgr[3] = {v, v, v};
            if (fwrite(bgr, 1, 3, f) != 3) {
                fclose(f);
                return -1;
            }
        }
        if (padding && fwrite(pad, 1, (size_t)padding, f) != (size_t)padding) {
            fclose(f);
            return -1;
        }
    }
    return fclose(f) == 0 ? 0 : -1;
}

/* Guarda un PPM P6 blanco/negro para comprobar la imagen en Ubuntu. */
int save_ppm(const Framebuffer *fb, const char *filename) {
    if (!fb || !filename) return -1;
    FILE *f = fopen(filename, "wb");
    if (!f) return -1;
    if (fprintf(f, "P6\n%d %d\n255\n", fb->width, fb->height) < 0) {
        fclose(f);
        return -1;
    }
    for (int y = 0; y < fb->height; y++) {
        for (int x = 0; x < fb->width; x++) {
            unsigned char v = fb->pixels[y * fb->width + x] ? 255u : 0u;
            unsigned char rgb[3] = {v, v, v};
            if (fwrite(rgb, 1, 3, f) != 3) {
                fclose(f);
                return -1;
            }
        }
    }
    return fclose(f) == 0 ? 0 : -1;
}
