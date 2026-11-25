/*
 * oled.h
 * Proyecto 4 - Renderizado 3D en ESP32-S3
 *
 * Control de pantalla OLED SSD1306
 * Resolucion: 128 x 64 pixeles
 * Comunicacion: I2C
 */

#ifndef OLED_H
#define OLED_H

#include "esp_err.h"
#include "renderer.h"

/*
 * Inicializa la comunicacion I2C
 * y configura la pantalla OLED.
 *
 * Detecta las direcciones 0x3C y 0x3D.
 */
esp_err_t oled_init(void);

/*
 * Envia el framebuffer generado por
 * el renderizador a la pantalla OLED.
 */
esp_err_t oled_show(const Framebuffer *fb);

#endif