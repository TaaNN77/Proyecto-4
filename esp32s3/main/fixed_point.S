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
    xor a8, a2, a3

    /* Obtener magnitudes */
    abs a4, a2
    abs a5, a3

    /* Cociente y residuo iniciales */
    quou a6, a4, a5
    remu a7, a4, a5

    /* Calcular 16 bits fraccionarios */
    movi a9, 16

.Ldiv_loop:

    /* Conservar el bit alto del residuo */
    srli a10, a7, 31

    /* Desplazar residuo y cociente */
    slli a7, a7, 1
    slli a6, a6, 1

    /* Comparar con el divisor */
    bnez a10, .Ldiv_subtract
    bltu a7, a5, .Ldiv_skip

.Ldiv_subtract:

    sub a7, a7, a5
    addi a6, a6, 1

.Ldiv_skip:

    addi a9, a9, -1
    bnez a9, .Ldiv_loop

    /* Restaurar signo del resultado */
    bgez a8, .Ldiv_done

    neg a6, a6

.Ldiv_done:

    mov a2, a6
    retw

.Ldiv_zero:

    movi a2, 0
    retw