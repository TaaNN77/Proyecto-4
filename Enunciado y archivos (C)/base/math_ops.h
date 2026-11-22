#ifndef MATH_OPS_H
#define MATH_OPS_H

#include <stddef.h>

/*
 * ============================================================================
 * Flexible Arithmetic Configuration
 * ============================================================================
 * You can select the underlying data type by setting NUM_TYPE:
 *   - 0: double (64-bit IEEE double float - default)
 *   - 1: float  (32-bit IEEE single float)
 *   - 2: int    (integer / fixed-point operations)
 *
 * It can also be overridden at compile-time: e.g., gcc -DNUM_TYPE=2 ...
 */
#ifndef NUM_TYPE
#define NUM_TYPE 0
#endif

#if NUM_TYPE == 0
    typedef double num_t;
    #define NUM_TYPE_NAME "double (64-bit floating point)"
    #define NUM_FMT "%.4f"
#elif NUM_TYPE == 1
    typedef float num_t;
    #define NUM_TYPE_NAME "float (32-bit floating point)"
    #define NUM_FMT "%.4f"
#elif NUM_TYPE == 2
    typedef int num_t;
    #define NUM_TYPE_NAME "int (integer / fixed-point)"
    #define NUM_FMT "%d"
#else
    #error "Unknown NUM_TYPE. Choose 0 (double), 1 (float), or 2 (int)."
#endif

/*
 * ============================================================================
 * Visible Math Operation Functions
 * ============================================================================
 * All arithmetic operations across 3D transformations, trigonometric
 * approximations, and projections use these functions.
 */
num_t add(num_t a, num_t b);
num_t sub(num_t a, num_t b);
num_t mult(num_t a, num_t b);
num_t divide(num_t a, num_t b);
num_t negate_val(num_t a);

/* Conversion helper functions between double and num_t */
num_t num_from_double(double val);
double num_to_double(num_t val);

/*
 * ============================================================================
 * Custom Trigonometric Approximations (Taylor Series)
 * ============================================================================
 * Computes sine and cosine manually using polynomial Taylor expansions and
 * quadrant reduction without calling standard C library <math.h> sin()/cos().
 * Implemented using only add(), sub(), mult(), and divide().
 */
num_t deg_to_rad(num_t deg);
num_t approx_sin(num_t rad);
num_t approx_cos(num_t rad);
num_t approx_sin_deg(num_t deg);
num_t approx_cos_deg(num_t deg);

/*
 * Operation tracking counters.
 * Allows measuring how many additions, subtractions, multiplications,
 * and divisions were performed during rendering (useful for digital design).
 */
void math_ops_reset_counters(void);
unsigned long math_ops_get_add_count(void);
unsigned long math_ops_get_sub_count(void);
unsigned long math_ops_get_mult_count(void);
unsigned long math_ops_get_div_count(void);
void math_ops_print_stats(void);

#endif /* MATH_OPS_H */
