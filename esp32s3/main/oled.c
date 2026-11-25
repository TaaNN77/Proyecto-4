/*
 * oled.c
 * Proyecto 4 - Renderizado 3D en ESP32-S3
 *
 * Controlador OLED SSD1306.
 *
 * Resolucion: 128 x 64
 * Comunicacion: I2C
 *
 * Conexiones:
 *
 * OLED GND -> ESP32-S3 GND
 * OLED VCC -> ESP32-S3 3V3
 * OLED SCL -> ESP32-S3 GPIO9
 * OLED SDA -> ESP32-S3 GPIO8
 */

#include "oled.h"

#include <stdint.h>
#include <stdio.h>

#include "driver/i2c_master.h"

/* Pines de comunicacion */
#define OLED_SDA_GPIO GPIO_NUM_4
#define OLED_SCL_GPIO GPIO_NUM_5

/* Configuracion I2C */
#define OLED_I2C_FREQ 100000
#define OLED_I2C_TIMEOUT 500

/* Dimensiones de la pantalla */
#define OLED_WIDTH 128
#define OLED_HEIGHT 64
#define OLED_PAGES (OLED_HEIGHT / 8)

/* Variables del controlador I2C */
static i2c_master_bus_handle_t oled_bus = NULL;
static i2c_master_dev_handle_t oled_device = NULL;


/*
 * Enviar un comando al SSD1306.
 *
 * El byte 0x00 indica que el siguiente
 * byte es un comando de configuracion.
 */
static esp_err_t oled_command(uint8_t command)
{
    uint8_t data[2] = {
        0x00,
        command
    };

    return i2c_master_transmit(
        oled_device,
        data,
        sizeof(data),
        OLED_I2C_TIMEOUT
    );
}


/*
 * Inicializacion de la pantalla OLED.
 */
esp_err_t oled_init(void)
{
    if (oled_device != NULL) {
        return ESP_OK;
    }

    printf("\n=== INICIALIZANDO OLED ===\n");

    /*
     * BLOQUE 1: Configurar el bus I2C.
     */
    i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .scl_io_num = OLED_SCL_GPIO,
        .sda_io_num = OLED_SDA_GPIO,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true
    };

    esp_err_t err = i2c_new_master_bus(
        &bus_config,
        &oled_bus
    );

    if (err != ESP_OK) {
        printf("Error al configurar I2C.\n");
        return err;
    }


    /*
     * BLOQUE 2: Detectar direccion OLED.
     *
     * Algunos modulos utilizan 0x3C
     * y otros utilizan 0x3D.
     */
    uint8_t address = 0;

    if (i2c_master_probe(oled_bus, 0x3C, 100) == ESP_OK) {

        address = 0x3C;

    } else if (i2c_master_probe(oled_bus, 0x3D, 100) == ESP_OK) {

        address = 0x3D;
    }

    if (address == 0) {

        printf("No se detecto la pantalla OLED.\n");

        i2c_del_master_bus(oled_bus);
        oled_bus = NULL;

        return ESP_ERR_NOT_FOUND;
    }

    printf("Pantalla detectada en 0x%02X\n", address);


    /*
     * BLOQUE 3: Registrar la pantalla
     * como dispositivo I2C.
     */
    i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = OLED_I2C_FREQ
    };

    err = i2c_master_bus_add_device(
        oled_bus,
        &device_config,
        &oled_device
    );

    if (err != ESP_OK) {

        printf("Error al registrar dispositivo OLED.\n");

        i2c_del_master_bus(oled_bus);
        oled_bus = NULL;

        return err;
    }


    /*
     * BLOQUE 4: Comandos de inicializacion
     * del controlador SSD1306.
     */
    static const uint8_t init_commands[] = {

        0xAE,       // Apagar pantalla temporalmente

        0xD5, 0x80, // Frecuencia del reloj

        0xA8, 0x3F, // Multiplexacion para 64 filas

        0xD3, 0x00, // Desplazamiento vertical

        0x40,       // Primera linea de pantalla

        0x8D, 0x14, // Activar bomba de carga

        0x20, 0x02, // Modo de direccionamiento por paginas

        0xA1,       // Orientacion horizontal

        0xC8,       // Orientacion vertical

        0xDA, 0x12, // Configuracion de pines COM

        0x81, 0x7F, // Contraste

        0xD9, 0xF1, // Periodo de precarga

        0xDB, 0x40, // Nivel VCOMH

        0x2E,       // Desactivar desplazamiento

        0xA4,       // Mostrar contenido de memoria

        0xA6,       // Modo normal: pixeles encendidos = blancos

        0xAF        // Encender pantalla
    };

    for (unsigned int i = 0;
         i < sizeof(init_commands);
         i++) {

        err = oled_command(init_commands[i]);

        if (err != ESP_OK) {

            printf("Error al inicializar SSD1306.\n");
            return err;
        }
    }

    printf("OLED inicializada correctamente.\n");

    return ESP_OK;
}


/*
 * Enviar el framebuffer a la pantalla.
 *
 * Nuestro framebuffer utiliza 1 byte por pixel.
 *
 * El SSD1306 almacena 8 pixeles verticales
 * en cada byte de memoria.
 *
 * Por eso convertimos el framebuffer al
 * formato de paginas utilizado por la OLED.
 */
esp_err_t oled_show(const Framebuffer *fb)
{
    if (oled_device == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    if (fb == NULL ||
        fb->width != OLED_WIDTH ||
        fb->height != OLED_HEIGHT) {

        return ESP_ERR_INVALID_ARG;
    }

    /*
     * La pantalla tiene 8 paginas.
     *
     * Cada pagina contiene 8 filas
     * y 128 columnas.
     */
    for (int page = 0; page < OLED_PAGES; page++) {

        /* Seleccionar pagina */
        esp_err_t err = oled_command(0xB0 + page);

        if (err != ESP_OK) {
            return err;
        }

        /* Columna inicial */
        err = oled_command(0x00);

        if (err != ESP_OK) {
            return err;
        }

        err = oled_command(0x10);

        if (err != ESP_OK) {
            return err;
        }

        /*
         * Primer byte: 0x40
         * Indica que los siguientes bytes
         * contienen datos de pixeles.
         */
        uint8_t data[OLED_WIDTH + 1] = {0};

        data[0] = 0x40;

        /*
         * Convertir pixeles del framebuffer
         * a bytes de 8 pixeles verticales.
         */
        for (int x = 0; x < OLED_WIDTH; x++) {

            uint8_t byte = 0;

            for (int bit = 0; bit < 8; bit++) {

                int y = page * 8 + bit;

                if (fb->pixels[y * fb->width + x] == PIXEL_ON) {

                    byte |= (uint8_t)(1U << bit);
                }
            }

            data[x + 1] = byte;
        }

        /*
         * Enviar la pagina completa
         * a la pantalla OLED.
         */
        err = i2c_master_transmit(
            oled_device,
            data,
            sizeof(data),
            OLED_I2C_TIMEOUT
        );

        if (err != ESP_OK) {

            printf("Error al enviar pagina %d.\n", page);

            return err;
        }
    }

    return ESP_OK;
}