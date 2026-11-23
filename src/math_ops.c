#include "math_ops.h"

#define PI      FIXED(3.14159265)
#define TWO_PI  FIXED(6.28318531)
#define HALF_PI FIXED(1.57079633)


// Implementación de las operaciones matemáticas
num_t add(num_t a, num_t b) {
    return a + b;
}

num_t sub(num_t a, num_t b) {
    return a - b;
}

num_t mult(num_t a, num_t b) {
    int64_t resultado = (int64_t)a * b; // Convertir a 64 bits para evitar overflow
    return (num_t)(resultado >> BITSF); // Ajuste para punto fijo
}

num_t divide(num_t a, num_t b) {
    if (b == 0) { // Evitar division por cero
        return 0;
    }
    int64_t numerador = (int64_t)a * ((int64_t)1 << BITSF); // Ajuste para punto fijo
    return (num_t)(numerador / b); // Convertir a 32 bits
    }

num_t negate_val(num_t a) {
    return sub(0, a);
}

/*
Aproximaciones trigonometricas (Taylor):

Se calculan las aproximaciones de las funciones seno y coseno
usando series de Taylor. Y funciones matemáticas primitivas.
*/

// SENO
num_t approx_sin(num_t rad) {
    
    // 1-Reducir el rango a [-PI, PI]
    while (rad > PI) {
        rad = sub(rad, TWO_PI);
    }
    while (rad < negate_val(PI)) { 
        rad = add(rad, TWO_PI);
    }
    
    // 2-Simetría de cuadrante: reducir el rango a [-PI/2, PI/2] (sin(PI - x) = sin(x))
    if (rad > HALF_PI) {
        rad = sub(PI, rad);
    } 
    else if (rad < negate_val(HALF_PI)) {
        rad = sub(negate_val(PI), rad);
    }

    // 3-Taylor para sin(x): x - x^3/3! + x^5/5! - x^7/7!
    num_t x2 = mult(rad, rad);
    num_t x3 = mult(rad, x2);
    num_t x5 = mult(x3, x2);
    num_t x7 = mult(x5, x2);

    num_t t2 = divide(x3, FIXED(6));
    num_t t3 = divide(x5, FIXED(120));
    num_t t4 = divide(x7, FIXED(5040));
        
    num_t res = sub(rad, t2);
    res = add(res, t3);
    res = sub(res, t4);

    return res;
}

// COSENO
num_t approx_cos(num_t rad) {

    // 1-Reducir el rango a [-PI, PI]
    while (rad > PI) {
        rad = sub(rad, TWO_PI);
    }
    while (rad < negate_val(PI)) {
        rad = add(rad, TWO_PI);
    }

    // 2-Simetría de cuadrante: Para |x| > PI/2 (cos(PI - |x|) = -cos(x))
    num_t signo = FIXED(1);
    if (rad > HALF_PI) {
        rad = sub(PI, rad);
        signo = FIXED(-1);
    }
    else if (rad < negate_val(HALF_PI)) {
        rad = sub(negate_val(PI), rad);
        signo = FIXED(-1);
    }

    // 3-Taylor para cos(x): 1 - x^2/2! + x^4/4! - x^6/6!
    num_t x2 = mult(rad, rad);
    num_t x4 = mult(x2, x2);
    num_t x6 = mult(x4, x2);

    num_t t1 = divide(x2, FIXED(2));
    num_t t2 = divide(x4, FIXED(24));
    num_t t3 = divide(x6, FIXED(720));

    num_t res = sub(FIXED(1), t1);
    res = add(res, t2);
    res = sub(res, t3);

    return mult(signo, res);
}