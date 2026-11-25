# Proyecto 4
# Proyecto 4 — Renderizado 3D en ESP32-S3 con aritmética de punto fijo

**Curso:** EL3310 — Diseño de Sistemas Digitales  
**Institución:** Tecnológico de Costa Rica  
**Semestre:** II Semestre 2026

## 1. Descripción del proyecto

Este proyecto consiste en implementar un sistema de renderizado tridimensional en un microcontrolador ESP32-S3, utilizando aritmética de punto fijo Q16.16 y rutinas en lenguaje ensamblador Xtensa.

El sistema representa un cubo tridimensional mediante una malla de alambre (*wireframe*), aplica transformaciones geométricas y proyecta sus vértices sobre una pantalla OLED de 128 × 64 píxeles.

El cubo gira continuamente alrededor del eje Y, permitiendo visualizar su movimiento tridimensional directamente en la pantalla.

## 2. Hardware utilizado

- Microcontrolador ESP32-S3.
- Pantalla OLED GME12864-13 de 128 × 64 píxeles.
- Comunicación I²C.
- Protoboard y cables de conexión.
- Cable USB para programación y alimentación.

### Conexión de la pantalla OLED

| Pantalla OLED | ESP32-S3 |

          | GND | GND |
          | VCC | 3V3 |
          | SCL | GPIO5 |
          | SDA | GPIO4 |

La pantalla utiliza comunicación I²C y el programa comprueba las direcciones `0x3C` y `0x3D`.

Las conexiones deben realizarse con el microcontrolador desconectado de la alimentación.

## 3. Software utilizado

- Lenguaje C.
- Ensamblador Xtensa LX7.
- ESP-IDF 5.4.1.
- Visual Studio Code.
- GCC para las pruebas iniciales en computadora.
- Git y GitHub para el control de versiones.

Aunque el enunciado original del proyecto plantea utilizar RISC-V, se empleó la arquitectura Xtensa LX7 porque corresponde al microcontrolador ESP32-S3 utilizado. Esta adaptación fue autorizada por el profesor.

## 4. Organización del proyecto

El repositorio contiene dos implementaciones principales:

### Carpeta `src/`

Contiene la versión desarrollada en C para computadora.

Esta implementación permitió verificar inicialmente el funcionamiento del modelo, las operaciones matemáticas, las rotaciones y la proyección del cubo.

### Carpeta `esp32s3/`

Contiene la implementación destinada al microcontrolador ESP32-S3.

Sus archivos principales son:

| Archivo | Función |

| `main.c` | Inicialización y animación del cubo |
| `main.h` | Parámetros de configuración |
| `math_ops.c` | Operaciones matemáticas y aproximaciones trigonométricas |
| `math_ops.h` | Definiciones del formato Q16.16 |
| `fixed_point.S` | Rutinas aritméticas en ensamblador Xtensa |
| `model.c` | Vértices y aristas del cubo |
| `model.h` | Estructuras del modelo tridimensional |
| `renderer.c` | Rotaciones, proyección y dibujo |
| `renderer.h` | Definiciones del framebuffer |
| `oled.c` | Controlador y comunicación I²C con la pantalla |
| `oled.h` | Declaración de funciones de la pantalla |
| `CMakeLists.txt` | Configuración de compilación |

## 5. Aritmética de punto fijo Q16.16

Se utilizó el formato Q16.16 para realizar los cálculos sin depender de operaciones de punto flotante. Este formato emplea valores de 32 bits con signo, de los cuales 16 corresponden a la parte fraccionaria.

Para representar un número en Q16.16, se multiplica su valor por 65536 (2¹⁶). Por ejemplo, el valor 1,5 se representa internamente como 98304.

Las operaciones principales se implementaron en ensamblador Xtensa mediante las siguientes funciones:
- fx_add(): suma.
- fx_sub(): resta.
- fx_mult(): multiplicación, ajustando el resultado a la escala Q16.16.
- fx_div(): división, manteniendo la escala Q16.16.
Estas rutinas se utilizan desde el código en C a través de math_ops.c. Para calcular seno y coseno se emplearon aproximaciones mediante series de Taylor, evitando llamar directamente a las funciones trigonométricas de math.h durante el renderizado.

## 6. Funcionamiento del renderizador
El renderizado se realiza siguiendo estos pasos:
1. Se define el cubo con ocho vértices y doce aristas.
2. Se calculan las aproximaciones de seno y coseno para los ángulos de rotación.
3. Se aplican las rotaciones tridimensionales a cada vértice.
4. Se utiliza una proyección en perspectiva para convertir las coordenadas 3D en coordenadas 2D.
5. Se dibujan las aristas en un framebuffer de 128 × 64 píxeles.
6. Se adapta el contenido del framebuffer al formato de la pantalla OLED.
7. Se envían los datos a la pantalla mediante I²C.
8. Se actualiza periódicamente el ángulo alrededor del eje Y para producir el movimiento.
También se ajustó la posición vertical de la imagen para mantener el cubo dentro de la zona azul de la pantalla utilizada.

## 7. Compilación del proyecto
Para compilar se necesita tener ESP-IDF instalado y configurado para el ESP32-S3. Las pruebas se realizaron en Ubuntu con ESP-IDF 5.4.1.

Primero se activa el entorno de ESP-IDF:
cd ~/esp/esp-idf
source export.sh
Luego se ingresa a la carpeta del proyecto:
cd ~/Proyecto-4/esp32s3
Para compilar se utilizó el siguiente comando:
IDF_SKIP_CHECK_SUBMODULES=1 idf.py -B build_minimo -DIDF_TARGET=esp32s3 build 
La variable IDF_SKIP_CHECK_SUBMODULES=1 se utilizó debido a la configuración local de ESP-IDF durante el desarrollo. En una instalación completa puede no ser necesaria.

Cuando la compilación finaliza correctamente, ESP-IDF muestra un mensaje como este:
Project build complete.
## 8. Carga y ejecución en el ESP32-S3
Después de conectar el microcontrolador por USB, se carga el programa y se abre el monitor serie con:
IDF_SKIP_CHECK_SUBMODULES=1 idf.py -B build_minimo -p /dev/ttyACM0 flash monitor
El puerto /dev/ttyACM0 fue el utilizado durante las pruebas, pero puede ser diferente en otra computadora.
## 9. Pruebas realizadas
Se realizaron pruebas de las operaciones matemáticas en ensamblador para comprobar sus resultados en casos positivos y negativos. Algunos de los resultados obtenidos fueron:
| Operación | Resultado |
| --- | ---: |
| 1.5 + 2.0 | 3.5000 |
| 1.5 − 2.0 | -0.5000 |
| 1.5 × 2.0 | 3.0000 |
| 1.5 ÷ 2.0 | 0.7500 |
| -1.5 × 2.0 | -3.0000 |
| -1.5 ÷ 2.0 | -0.7500 |
| -1.5 × -2.0 | 3.0000 |

En estos casos se obtuvieron los resultados esperados. Además, se comprobó que el programa ejecutara el renderizado en el ESP32-S3 y mostrara el cubo en la pantalla física.

Estas pruebas permitieron verificar el funcionamiento utilizado durante el desarrollo, aunque no representan una validación exhaustiva de todos los valores posibles en Q16.16.

## 10. Evidencia de funcionamiento

Se realizaron pruebas del proyecto utilizando el ESP32-S3 y la pantalla OLED, donde se comprobó el funcionamiento del renderizado y la rotación continua del cubo tridimensional.

Las fotografías y el video del funcionamiento se encuentran en la carpeta de evidencias del repositorio.

Ver carpeta de evidencias

## 11. Resultado final
Se logró implementar un sistema de renderizado 3D sencillo en el microcontrolador ESP32-S3. Se integraron operaciones matemáticas en punto fijo Q16.16, rutinas en ensamblador Xtensa, rotaciones tridimensionales y proyección en perspectiva para visualizar un cubo de alambre en una pantalla OLED.

El resultado fue un cubo que gira continuamente y que se muestra directamente en el dispositivo.
