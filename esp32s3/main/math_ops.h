#ifndef MATH_OPS_H
#define MATH_OPS_H

#include <stdint.h>

#define BITSF 16 //Bits de la parte fraccionaria


//Se define num_t como entero de 32 bits con signo.
typedef int32_t num_t;

//Conversiones punto fijo a entero y viceversa
#define FIXED(x)        ((num_t)((x) * (1 << BITSF)))
#define FIXED_TO_INT(x) ((x) >> BITSF)


/* Operaciones matematicas para:

Transformaciones 3D
Aproximaciones trigonometricas
Proyecciones

*/
num_t add(num_t a, num_t b);
num_t sub(num_t a, num_t b);
num_t mult(num_t a, num_t b);
num_t divide(num_t a, num_t b);
num_t negate_val(num_t a);


/* Aproximaciones trigonometricas (Taylor):

Se aproximan las funciones seno y coseno usando 
series de Taylor (Solo valores en radianes).
*/
num_t approx_sin(num_t rad);
num_t approx_cos(num_t rad);
/*
 * Operaciones Q16.16 implementadas
 * en ensamblador Xtensa LX7.
 */

num_t fx_add(num_t a, num_t b);
num_t fx_sub(num_t a, num_t b);
num_t fx_mult(num_t a, num_t b);
num_t fx_div(num_t a, num_t b);
#endif // MATH_OPS_H