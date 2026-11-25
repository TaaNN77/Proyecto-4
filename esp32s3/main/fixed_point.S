/*
 * fixed_point.S
 * Proyecto 4 - ESP32-S3
 *
 * Operaciones Q16.16 en ensamblador Xtensa LX7.
 *
 * Convencion de llamada: windowed ABI.
 *
 * a2 = primer argumento
 * a3 = segundo argumento
 * a2 = resultado
 */

    .text

/* ==========================================
 * SUMA Q16.16
 * resultado = a + b
 * ========================================== */

    .align 4
    .global fx_add
    .type fx_add, @function

fx_add:
    entry a1, 16

    add a2, a2, a3

    retw


/* ==========================================
 * RESTA Q16.16
 * resultado = a - b
 * ========================================== */

    .align 4
    .global fx_sub
    .type fx_sub, @function

fx_sub:
    entry a1, 16

    sub a2, a2, a3

    retw


/* ==========================================
 * MULTIPLICACION Q16.16
 *
 * resultado = (a * b) >> 16
 *
 * Se utiliza un producto de 64 bits:
 * MULSH obtiene la parte alta.
 * MULL obtiene la parte baja.
 * ========================================== */

    .align 4
    .global fx_mult
    .type fx_mult, @function

fx_mult:
    entry a1, 16

    mull  a4, a2, a3
    mulsh a5, a2, a3

    srli a4, a4, 16
    slli a5, a5, 16

    or a2, a4, a5

    retw


/* ==========================================
 * DIVISION Q16.16
 *
 * resultado = (a * 65536) / b
 *
 * Se obtiene primero el cociente entero
 * y despues se calculan 16 bits
 * fraccionarios mediante division binaria.
 *
 * Si b = 0, retorna 0.
 * ========================================== */

    .align 4
    .global fx_div
    .type fx_div, @function

fx_div:
    entry a1, 16

    /* Evitar division entre cero */
    beqz a3, .Ldiv_zero

    /* Determinar el signo */
    xor a8, a2, a3  // Comparar signos: el bit más significativo indica si son distintos

    /* Obtener magnitudes */
    abs a4, a2  // Dividendo
    abs a5, a3  // Divisor

    /* Cociente y residuo iniciales */
    quou a6, a4, a5 // Cociente entero
    remu a7, a4, a5 // Residuo entero

    /* Calcular 16 bits fraccionarios */
    movi a9, 16 // Inicializar contador para calcular 16 bits fraccionarios

.Ldiv_loop:

    /* Conservar el bit alto del residuo */
    srli a10, a7, 31    // Se guarda para detectar si el desplazamiento produce desbordamiento

    /* Desplazar residuo y cociente */
    slli a7, a7, 1
    slli a6, a6, 1

    /* Comparar con el divisor */
    bnez a10, .Ldiv_subtract    // Si el residuo tenía el bit 31 en 1, realizar la resta
    bltu a7, a5, .Ldiv_skip     // Si el residuo es menor que el divisor, no se realiza la resta

.Ldiv_subtract:

    sub a7, a7, a5  // Restar el divisor al residuo
    addi a6, a6, 1  // Colocar un 1 en el nuevo bit del cociente

.Ldiv_skip:

    addi a9, a9, -1 // Decrementar el contador de iteraciones
    bnez a9, .Ldiv_loop // Si faltan iteraciones, repetir el proceso

    /* Restaurar signo del resultado */
    bgez a8, .Ldiv_done // Si los operandos tenían el mismo signo, conservar el signo positivo

    neg a6, a6  // Si tenían signos diferentes, negar el resultado

.Ldiv_done:

    mov a2, a6
    retw

.Ldiv_zero:

    movi a2, 0
    retw