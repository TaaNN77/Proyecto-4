#ifndef MAIN_H
#define MAIN_H

/*
 * Proyecto 4 - Renderizado 3D
 * ESP32-S3
 * Aritmetica de punto fijo Q16.16
 *
 * Este archivo contiene la configuracion
 * general del programa principal.
 */

// Archivos necesarios para el proyecto
#include "math_ops.h"
#include "model.h"
#include "renderer.h"

/*
 * BLOQUE 1: RESOLUCION DE PANTALLA
 *
 * Utilizamos las dimensiones definidas
 * en renderer.h para el framebuffer fijo.
 */

#define SCREEN_WIDTH  FB_WIDTH
#define SCREEN_HEIGHT FB_HEIGHT

/*
 * BLOQUE 2: ANGULOS DE ROTACION
 *
 * Los angulos se representan en radianes Q16.16.
 *
 * FIXED() convierte los valores al formato
 * utilizado en math_ops.c.
 */

// Rotacion en X: 25 grados
#define ANGLE_X FIXED(0.436332313)

// Rotacion en Y: 35 grados
#define ANGLE_Y FIXED(0.610865238)

// Rotacion en Z: 0 grados
#define ANGLE_Z FIXED(0.0)

/*
 * BLOQUE 3: CONFIGURACION DE CAMARA
 *
 * Estos parametros tambien se representan
 * en punto fijo Q16.16.
 */

// Distancia de la camara
#define CAMERA_DISTANCE FIXED(5.0)

// Factor de escala
#define FOCAL_SCALE FIXED(50.0)

#endif /* MAIN_H */