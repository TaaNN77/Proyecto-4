/*
 * main.c
 * Proyecto 4 - Renderizado 3D en punto fijo Q16.16
 *
 * Plataforma: ESP32-S3
 *
 * Renderizado y animacion de un cubo 3D
 * utilizando operaciones en ensamblador Xtensa.
 *
 * Pantalla OLED SSD1306 de 128x64 pixeles.
 */

#include <stdio.h>

#include "main.h"
#include "oled.h"
#include "esp_err.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/*
 * CONFIGURACION DE LA ANIMACION
 *
 * El cubo girara 3 grados por fotograma.
 *
 * Todos los angulos se representan
 * en radianes Q16.16.
 */

#define PASO_ANGULO FIXED(0.157079633)
#define DOS_PI FIXED(6.283185307)

/*
 * La zona azul comienza aproximadamente
 * en la fila 16 de la pantalla.
 *
 * Dejamos un pixel adicional de margen.
 */

#define INICIO_ZONA_AZUL 17


/*
 * FUNCION: mover_cubo_zona_azul
 *
 * Busca el primer y ultimo pixel encendido.
 *
 * Si el cubo invade la zona amarilla,
 * desplaza su imagen hacia abajo.
 *
 * No modifica las coordenadas originales
 * del modelo ni las operaciones matematicas.
 */

static void mover_cubo_zona_azul(Framebuffer *fb)
{
    int min_y = FB_HEIGHT;
    int max_y = -1;

    /*
     * Buscar las filas ocupadas por el cubo.
     */

    for (int y = 0; y < FB_HEIGHT; y++) {

        for (int x = 0; x < FB_WIDTH; x++) {

            if (fb->pixels[y * FB_WIDTH + x] == PIXEL_ON) {

                if (y < min_y) {
                    min_y = y;
                }

                if (y > max_y) {
                    max_y = y;
                }
            }
        }
    }

    /*
     * Si no hay pixeles, no hacemos nada.
     */

    if (max_y < 0) {
        return;
    }

    /*
     * Calcular cuanto debemos bajar el cubo.
     */

    int desplazamiento = INICIO_ZONA_AZUL - min_y;

    if (desplazamiento < 0) {
        desplazamiento = 0;
    }

    /*
     * Evitar que el cubo salga
     * por la parte inferior.
     */

    int espacio_disponible = FB_HEIGHT - 1 - max_y;

    if (desplazamiento > espacio_disponible) {
        desplazamiento = espacio_disponible;
    }

    /*
     * Mover los pixeles hacia abajo.
     *
     * Recorremos desde abajo para evitar
     * sobrescribir los pixeles originales.
     */

    if (desplazamiento > 0) {

        for (int y = FB_HEIGHT - 1; y >= 0; y--) {

            for (int x = 0; x < FB_WIDTH; x++) {

                if (y >= desplazamiento) {

                    fb->pixels[y * FB_WIDTH + x] =
                        fb->pixels[
                            (y - desplazamiento) * FB_WIDTH + x
                        ];

                } else {

                    fb->pixels[y * FB_WIDTH + x] = PIXEL_OFF;
                }
            }
        }
    }

    /*
     * Mantener apagada la zona amarilla.
     */

    for (int y = 0; y < 16; y++) {

        for (int x = 0; x < FB_WIDTH; x++) {

            fb->pixels[y * FB_WIDTH + x] = PIXEL_OFF;
        }
    }
}


/*
 * PROGRAMA PRINCIPAL
 */

void app_main(void)
{
    /*
     * BLOQUE 1: FRAMEBUFFER
     */

    static Framebuffer fb;

    fb_init(&fb);


    /*
     * BLOQUE 2: CONFIGURACION DEL CUBO
     */

    RenderConfig cfg = {

        // Rotacion inicial alrededor de X.
        .angle_x_rad = ANGLE_X,

        // Rotacion inicial alrededor de Y.
        .angle_y_rad = ANGLE_Y,

        // Rotacion alrededor de Z.
        .angle_z_rad = ANGLE_Z,

        // Distancia del cubo.
        .camera_dist = CAMERA_DISTANCE,

        // Escala de proyeccion.
        .focal_scale = FOCAL_SCALE,

        // Pantalla monocromatica.
        .bg_color = PIXEL_OFF,

        .edge_color = PIXEL_ON,

        .vertex_color = PIXEL_ON,

        // Sin marcadores grandes en los vertices.
        .draw_vertex_dots = 0
    };


    /*
     * BLOQUE 3: INICIALIZAR OLED
     */

    printf("\n=== PROYECTO 4 - ESP32-S3 ===\n");

    printf("Inicializando pantalla OLED...\n");

    esp_err_t resultado = oled_init();

    if (resultado != ESP_OK) {

        printf("Error al iniciar OLED: %s\n",
               esp_err_to_name(resultado));

        return;
    }

    printf("OLED inicializada correctamente.\n");


    /*
     * BLOQUE 4: ANIMACION
     *
     * El ciclo se repite continuamente.
     */

    printf("Iniciando animacion del cubo...\n");

    while (1) {

        /*
         * Limpiar pantalla virtual.
         */

        fb_clear(&fb, cfg.bg_color);


        /*
         * Dibujar el cubo con los angulos actuales.
         *
         * Las operaciones Q16.16 utilizan
         * las funciones en ensamblador Xtensa.
         */

        render_wireframe(&fb, &cube_model, &cfg);


        /*
         * Mover el cubo hacia la zona azul.
         */

        mover_cubo_zona_azul(&fb);


        /*
         * Enviar imagen a la pantalla.
         */

        resultado = oled_show(&fb);

        if (resultado != ESP_OK) {

            printf("Error al actualizar OLED: %s\n",
                   esp_err_to_name(resultado));

            break;
        }


        /*
         * Aumentar el angulo Y en 3 grados.
         */

        cfg.angle_y_rad = add(
            cfg.angle_y_rad,
            PASO_ANGULO
        );


        /*
         * Reiniciar el angulo al completar
         * una vuelta de 360 grados.
         */

        if (cfg.angle_y_rad >= DOS_PI) {

            cfg.angle_y_rad = sub(
                cfg.angle_y_rad,
                DOS_PI
            );
        }


        /*
         * Pausa entre fotogramas.
         *
         * Evita actualizar continuamente
         * sin dar tiempo a otras tareas.
         */

        vTaskDelay(pdMS_TO_TICKS(80));
    }
}