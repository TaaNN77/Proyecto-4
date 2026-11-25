/*
 * main.c
 * Proyecto 4 - Renderizado 3D en punto fijo Q16.16.
 *
 * Primera etapa:
 * Probar el funcionamiento del cubo utilizando C.
 *
 * Pantalla objetivo: 128 x 64 pixeles monocromatica.
 */

#include <stdio.h>
#include <stdlib.h>

#include "main.h"

int main(void) {

    /*
     * BLOQUE 1: FRAMEBUFFER
     *
     * Creamos el framebuffer como variable estatica.
     * Ya no utilizamos malloc() ni fb_create().
     */

    static Framebuffer fb;

    // Inicializamos el framebuffer de 128 x 64.
    fb_init(&fb);


    /*
     * BLOQUE 2: CONFIGURACION DEL RENDERIZADO
     *
     * Los angulos, la distancia y la escala
     * se representan en punto fijo Q16.16.
     */

    RenderConfig cfg = {

        // Rotacion alrededor del eje X: 25 grados.
        // 25 grados = 0.436332313 radianes.
        .angle_x_rad = ANGLE_X,

        // Rotacion alrededor del eje Y: 35 grados.
        .angle_y_rad = ANGLE_Y,

        // Rotacion alrededor del eje Z: 0 grados.
        .angle_z_rad = ANGLE_Z,

        // Distancia del objeto respecto a la camara.
        .camera_dist = CAMERA_DISTANCE,
        // Factor de escala para ajustar el cubo
        // a la pantalla de 128 x 64 pixeles.
        .focal_scale = FOCAL_SCALE,

        // Pantalla monocromatica.
        .bg_color = PIXEL_OFF,

        // Encendemos los pixeles de las aristas.
        .edge_color = PIXEL_ON,

        // Encendemos los pixeles de los vertices.
        .vertex_color = PIXEL_ON,

        // Habilitamos los marcadores de vertices.
        .draw_vertex_dots = 0
    };
/*
 * PRUEBA DE FUNCIONES TRIGONOMETRICAS Q16.16
 *
 * Se utilizan las funciones definidas en math_ops.c.
 * La conversion a double es solamente para imprimir
 * los resultados durante la prueba en Ubuntu.
 */

printf("\n=== PRUEBA DE SENO Y COSENO ===\n");

// Angulo de 25 grados en radianes Q16.16
num_t angulo_25 = FIXED(0.436332313);

// Angulo de 35 grados en radianes Q16.16
num_t angulo_35 = FIXED(0.610865238);

// Calcular seno y coseno
num_t sin_25 = approx_sin(angulo_25);
num_t cos_25 = approx_cos(angulo_25);

num_t sin_35 = approx_sin(angulo_35);
num_t cos_35 = approx_cos(angulo_35);

// Mostrar los resultados en formato decimal
printf("sin(25) = %.6f\n", (double)sin_25 / 65536.0);
printf("cos(25) = %.6f\n", (double)cos_25 / 65536.0);

printf("sin(35) = %.6f\n", (double)sin_35 / 65536.0);
printf("cos(35) = %.6f\n", (double)cos_35 / 65536.0);
    /*
     * BLOQUE 3: LIMPIAR EL FRAMEBUFFER
     *
     * Apagamos todos los pixeles antes
     * de comenzar a dibujar.
     */

    fb_clear(&fb, cfg.bg_color);


    /*
     * BLOQUE 4: RENDERIZADO DEL CUBO
     *
     * Utilizamos cube_model, que esta definido
     * en model.c.
     *
     * render_wireframe() realiza:
     *
     * 1. Calculo de seno y coseno.
     * 2. Rotaciones X, Y y Z.
     * 3. Proyeccion de 3D a 2D.
     * 4. Dibujo de las aristas.
     *
     * Las operaciones matematicas utilizan
     * las funciones definidas en math_ops.c.
     */

    render_wireframe(&fb, &cube_model, &cfg);


    /*
     * BLOQUE 5: COMPROBAR EL RESULTADO
     *
     * Contamos cuantos pixeles quedaron encendidos.
     */

    int pixels_on = 0;

    for (int i = 0; i < FB_WIDTH * FB_HEIGHT; i++) {

        if (fb.pixels[i] == PIXEL_ON) {
            pixels_on++;
        }
    }

    printf("Cubo: %d vertices, %d aristas\n",
           cube_model.vertex_count,
           cube_model.edge_count);

    printf("Framebuffer: %dx%d, pixeles encendidos: %d\n",
           fb.width, fb.height, pixels_on);


    /*
     * BLOQUE 6: GUARDAR LAS IMAGENES
     *
     * Estas funciones se utilizan solamente
     * para probar el programa en Ubuntu.
     *
     * Posteriormente enviaremos el framebuffer
     * a la pantalla OLED.
     */

    if (save_bmp(&fb, "cubo.bmp") != 0 ||
        save_ppm(&fb, "cubo.ppm") != 0) {

        fprintf(stderr, "Error al guardar las imagenes.\n");

        return EXIT_FAILURE;
    }


    /*
     * Verificamos que realmente se haya
     * dibujado alguna parte de la figura.
     */

    if (pixels_on == 0) {

        fprintf(stderr, "Error: no se dibujo ningun pixel.\n");

        return EXIT_FAILURE;
    }


    /*
     * Ya no necesitamos fb_free(),
     * porque el framebuffer es estatico.
     *
     * Tampoco necesitamos model_free(),
     * porque los vertices y aristas son estaticos.
     */

    printf("Listo: se generaron cubo.bmp y cubo.ppm.\n");

    return EXIT_SUCCESS;
}