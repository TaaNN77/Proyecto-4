#include "math_ops.h"
#include <stdio.h>

/* Global counters to track arithmetic operations */
static unsigned long g_count_add  = 0;
static unsigned long g_count_sub  = 0;
static unsigned long g_count_mult = 0;
static unsigned long g_count_div  = 0;

void math_ops_reset_counters(void) {
    g_count_add  = 0;
    g_count_sub  = 0;
    g_count_mult = 0;
    g_count_div  = 0;
}

unsigned long math_ops_get_add_count(void)  { return g_count_add; }
unsigned long math_ops_get_sub_count(void)  { return g_count_sub; }
unsigned long math_ops_get_mult_count(void) { return g_count_mult; }
unsigned long math_ops_get_div_count(void)  { return g_count_div; }

num_t add(num_t a, num_t b) {
    g_count_add++;
    return a + b;
}

num_t sub(num_t a, num_t b) {
    g_count_sub++;
    return a - b;
}

num_t mult(num_t a, num_t b) {
    g_count_mult++;
#if NUM_TYPE == 2
    /*
     * For integer / fixed-point (e.g. Q16.16 format):
     * return (num_t)(((long long)a * (long long)b) >> 16);
     */
    return a * b;
#else
    return a * b;
#endif
}

num_t divide(num_t a, num_t b) {
    g_count_div++;
#if NUM_TYPE == 2
    if (b == 0) {
        return 0; /* Division by zero guard */
    }
    /*
     * For fixed-point (e.g. Q16.16 format):
     * return (num_t)((((long long)a) << 16) / b);
     */
    return a / b;
#else
    if (b == 0.0) {
        return 0.0;
    }
    return a / b;
#endif
}

num_t negate_val(num_t a) {
    return sub((num_t)0, a);
}

num_t num_from_double(double val) {
#if NUM_TYPE == 2
    /*
     * For integer mode:
     * Round to nearest integer.
     * If using Q16.16 fixed-point, you can use: (num_t)(val * 65536.0);
     */
    return (num_t)(val >= 0.0 ? (val + 0.5) : (val - 0.5));
#else
    return (num_t)val;
#endif
}

double num_to_double(num_t val) {
#if NUM_TYPE == 2
    /*
     * If using Q16.16 fixed-point:
     * return ((double)val) / 65536.0;
     */
    return (double)val;
#else
    return (double)val;
#endif
}

/*
 * ============================================================================
 * Trigonometric Approximation Implementation (Taylor Series)
 * ============================================================================
 * These functions calculate sin and cos manually using only the custom
 * primitive math functions (add, sub, mult, divide).
 */

num_t deg_to_rad(num_t deg) {
    num_t pi = num_from_double(3.14159265358979323846);
    num_t deg180 = num_from_double(180.0);
    return divide(mult(deg, pi), deg180);
}

num_t approx_sin(num_t rad) {
    num_t pi = num_from_double(3.14159265358979323846);
    num_t two_pi = num_from_double(6.28318530717958647692);

    /* 1. Range reduction to [-PI, PI] */
    while (num_to_double(rad) > 3.14159265358979323846) {
        rad = sub(rad, two_pi);
    }
    while (num_to_double(rad) < -3.14159265358979323846) {
        rad = add(rad, two_pi);
    }

    /* 2. Quadrant symmetry: map to [-PI/2, PI/2] using sin(PI - x) = sin(x) */
    if (num_to_double(rad) > 1.57079632679489661923) {
        rad = sub(pi, rad);
    } else if (num_to_double(rad) < -1.57079632679489661923) {
        rad = sub(negate_val(pi), rad);
    }

    /*
     * 3. Taylor Series Expansion for sin(x):
     *    sin(x) = x - x^3/3! + x^5/5! - x^7/7! + x^9/9! - x^11/11!
     *
     * Factorials:
     *    3!  = 6
     *    5!  = 120
     *    7!  = 5040
     *    9!  = 362880
     *    11! = 39916800
     */
    num_t x2  = mult(rad, rad);
    num_t x3  = mult(rad, x2);
    num_t x5  = mult(x3, x2);
    num_t x7  = mult(x5, x2);
    num_t x9  = mult(x7, x2);
    num_t x11 = mult(x9, x2);

    num_t t1 = divide(x3,  num_from_double(6.0));
    num_t t2 = divide(x5,  num_from_double(120.0));
    num_t t3 = divide(x7,  num_from_double(5040.0));
    num_t t4 = divide(x9,  num_from_double(362880.0));
    num_t t5 = divide(x11, num_from_double(39916800.0));

    num_t res = sub(rad, t1);
    res = add(res, t2);
    res = sub(res, t3);
    res = add(res, t4);
    res = sub(res, t5);

    return res;
}

num_t approx_cos(num_t rad) {
    num_t pi = num_from_double(3.14159265358979323846);
    num_t two_pi = num_from_double(6.28318530717958647692);

    /* 1. Range reduction to [-PI, PI] */
    while (num_to_double(rad) > 3.14159265358979323846) {
        rad = sub(rad, two_pi);
    }
    while (num_to_double(rad) < -3.14159265358979323846) {
        rad = add(rad, two_pi);
    }

    /*
     * 2. Quadrant symmetry:
     *    For |x| > PI/2: cos(x) = -cos(PI - |x|)
     */
    num_t sign = num_from_double(1.0);
    if (num_to_double(rad) > 1.57079632679489661923) {
        rad = sub(pi, rad);
        sign = num_from_double(-1.0);
    } else if (num_to_double(rad) < -1.57079632679489661923) {
        rad = sub(negate_val(pi), rad);
        sign = num_from_double(-1.0);
    }

    /*
     * 3. Taylor Series Expansion for cos(x):
     *    cos(x) = 1 - x^2/2! + x^4/4! - x^6/6! + x^8/8! - x^10/10!
     *
     * Factorials:
     *    2!  = 2
     *    4!  = 24
     *    6!  = 720
     *    8!  = 40320
     *    10! = 3628800
     */
    num_t x2  = mult(rad, rad);
    num_t x4  = mult(x2, x2);
    num_t x6  = mult(x4, x2);
    num_t x8  = mult(x6, x2);
    num_t x10 = mult(x8, x2);

    num_t t1 = divide(x2,  num_from_double(2.0));
    num_t t2 = divide(x4,  num_from_double(24.0));
    num_t t3 = divide(x6,  num_from_double(720.0));
    num_t t4 = divide(x8,  num_from_double(40320.0));
    num_t t5 = divide(x10, num_from_double(3628800.0));

    num_t res = sub(num_from_double(1.0), t1);
    res = add(res, t2);
    res = sub(res, t3);
    res = add(res, t4);
    res = sub(res, t5);

    return mult(sign, res);
}

num_t approx_sin_deg(num_t deg) {
    return approx_sin(deg_to_rad(deg));
}

num_t approx_cos_deg(num_t deg) {
    return approx_cos(deg_to_rad(deg));
}

void math_ops_print_stats(void) {
    unsigned long total = g_count_add + g_count_sub + g_count_mult + g_count_div;
    printf("\n========================================\n");
    printf("        ARITHMETIC OPERATIONS REPORT     \n");
    printf("========================================\n");
    printf("  Data Type:       %s\n", NUM_TYPE_NAME);
    printf("  add(a, b):       %lu\n", g_count_add);
    printf("  sub(a, b):       %lu\n", g_count_sub);
    printf("  mult(a, b):      %lu\n", g_count_mult);
    printf("  divide(a, b):    %lu\n", g_count_div);
    printf("  --------------------------------------\n");
    printf("  TOTAL MATH OPS:  %lu\n", total);
    printf("========================================\n\n");
}
