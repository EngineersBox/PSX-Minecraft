#include <stdio.h>
#include <stdint.h>

typedef uint8_t u8;
typedef int8_t i8;

typedef uint16_t u16;
typedef int16_t i16;

typedef uint32_t u32;
typedef int32_t i32;

typedef uint64_t u64;
typedef int64_t i64;

typedef u8 fixedu8;
typedef i8 fixedi8;

typedef u16 fixedu16;
typedef i16 fixedi16;

typedef u32 fixedu32;
typedef i32 fixedi32;

typedef u64 fixedu64;
typedef i64 fixedi64;

/**
 * @brief Compute the maximum of two numbers
 * @param a - first number
 * @param b - second number
 * @return a if a > b, otherwise b
 */
#define max(a,b) ({ \
    __typeof__(a) _a = (a); \
    __typeof__(b) _b = (b); \
    _a > _b ? _a : _b; \
})

/**
 * @brief Compute the minimum of two numbers
 * @param a - first number
 * @param b - second number
 * @return a if a < b, otherwise b
 */
#define min(a,b) ({ \
    __typeof__(a) _a = (a); \
    __typeof__(b) _b = (b); \
    _a < _b ? _a : _b; \
})

#define absMinBound(value, bound, minimum) ({ \
    __typeof__(value) _value = (value); \
    (absv(_value) <= (bound) ? (minimum) : _value); \
})

#define quadIntersectLiteral(cursor, base_x, base_y, dim_x, dim_y) ( \
    (cursor)->vx >= (base_x) \
    && (cursor)->vy >= (base_y) \
    && (cursor)->vx < (base_x) + (dim_x) \
    && (cursor)->vy < (base_y) + (dim_y) \
)
#define quadIntersect(cursor, base, dim) quadIntersectLiteral( \
    cursor, \
    (base)->vx, \
    (base)->vy, \
    (dim)->vx, \
    (dim)->vy \
)

/**
 * @brief Compute the second power of v as v^2 or v * v
 * @param v - Value to square
 * @return v * v
 */
#define pow2(v) ({ \
    __typeof__(v) _v = (v); \
    _v * _v; \
})

#define ceilDiv(a, b) ({ \
    __typeof__(a) _a = (a); \
    __typeof__(b) _b = (b); \
    (i32)((_a + _b - 1) / _b); \
})

#define floorDiv(a, b) ({ \
    __typeof__(a) _a = (a); \
    __typeof__(b) _b = (b); \
    const i32 d = _a / _b; \
    const i32 r = _a % _b; \
    (r ? (d - ((_a < 0) ^ (_b < 0))) : d); \
})

#define squareDistance(v1, v2) (pow2((v2)->vx - (v1)->vx) + pow2((v2)->vy - (v1)->vy) + pow2((v2)->vz - (v1)->vz))

/**
 * @brief Clamp a value between an upper and lower bound
 * @param x - value
 * @param lower - lower bound on value
 * @param upper - upper bound on value
 * @return x if lower <= x <= upper, lower if x < lower, higher if x > higher
 */
#define clamp(x, lower, upper) (min(upper, max(x, lower)))

/**
 * @brief Compare two numbers and return an integer indicating larger value
 * @param a - first number
 * @param b - second number
 * @return 0 if a == b, 1 if b > a, -1 if b < a
 */
#define cmp(a, b) ({ \
    __typeof__(a) _a = (a); \
    __typeof__(b) _b = (b); \
    (_b > _a) - (_b < _a); \
})

/**
 * @brief Retrieve the sign (1 for positive, 0 for zero and -1 for negative) of a number
 * @param v - number to apply to
 * @return 1 if v > 0, -1 if v < 0, otherwise 0
 */
#define sign(v) cmp(0, v)

/**
 * @brief Absolute value of an number
 * @param v - number to apply to
 * @return -v if v < 0, otherwise v
 */
#define absv(v) ({ \
    __typeof__(v) _v = (v); \
    _v * sign(_v); \
})

inline static u32 positiveModulo(const i32 value, const u32 m) {
    i32 mod = value % (i32) m;
    if (mod < 0) mod += m;
    return mod;
}


#define _isPowerOf2(x) (((_x) & ((_x) - 1)) == 0)
#define isPowerOf2(x) ({ \
    __typeof__(x) _x = (x); \
    _isPowerOf2(_x); \
})

// Convert degrees to unit range accepted by trig functions
// E.g. degToUnitRange(45) = 512
#define degToUnitRange(deg) (((deg) << FIXED_POINT_SHIFT) / 360)
#define unitRangeToDeg(unit) (((unit) * 360) >> FIXED_POINT_SHIFT)

/**
 * @brief Factor to shift left/right to convert int to/from fixed-point format
 */
#define FIXED_POINT_SHIFT 12
#define TRIG_5TH_ORDER_REDUCTION 9
#define FIXED_PI 16384

// Fixed point

#define FIXED_MASK_FRACTIONAL 0xFFF
#define FIXED_MASK_WHOLE (~FIXED_MASK_FRACTIONAL)
#define FIXED_POINT_MAX FIXED_MASK_WHOLE

#define fixedGetFractional(value) ((value) & FIXED_MASK_FRACTIONAL)
#define fixedGetWhole(value) ((value) >> FIXED_POINT_SHIFT)

/**
 * @brief Divides two fixed point int16_t numbers as x / y
 * @param x Dividend (number being divided)
 * @param y Divisor (number performing division)
 * @return Result of division x / y
 */
#define fixedDiv(x, y) ((((x) << FIXED_POINT_SHIFT) / (y)) >> FIXED_POINT_SHIFT)

/**
 * @brief Divides a fixed point number by an integer as x / y
 * @param x Dividend (fixed-point number being divided)
 * @param y Divisor (integer number performing division)
 * @return Result of division x / y
 */
#define fixedIntDiv(x, y) (((fixedi32) (x)) / ((i32) (y)))

/**
 * @brief Divides two fixed point numbers as x / y
 * @param x Dividend (number being divided)
 * @param y Divisor (number performing division)
 * @return Result of division x / y
 */
#define fixedFixedDiv(x, y) ((((fixedi64) (x)) << FIXED_POINT_SHIFT) / ((fixedi32) (y)))

/**
 * @brief Multiply two fixed point numbers as x_w.x_f * y_w.w_f:
 *        For example 0.7 * 0.2 = 0.14 <=> (2867 * 819) >> FIXED_POINT_SHIFT = 573
 * @param x fractional number
 * @param y fractional number
 * @return Result of multiplication
 */
#define fixedMul(x, y) ((fixedi32)(((fixedi64)(x) * (fixedi64)(y)) >> FIXED_POINT_SHIFT))

#define FIXED_1_2 (fixedDiv(ONE, 2))
#define FIXED_1_4 (fixedDiv(ONE, 4))
#define FIXED_1_8 (fixedDiv(ONE, 8))
#define FIXED_1_16 (fixedDiv(ONE, 16))
#define FIXED_1_32 (fixedDiv(ONE, 32))
#define FIXED_1_64 (fixedDiv(ONE, 64))
#define FIXED_1_128 (fixedDiv(ONE, 128))
#define FIXED_1_256 (fixedDiv(ONE, 256))
#define FIXED_1_512 (fixedDiv(ONE, 512))
#define FIXED_1_1024 (fixedDiv(ONE, 1024))
#define FIXED_1_2048 (fixedDiv(ONE, 2048))
#define FIXED_1_4096 (fixedDiv(ONE, ONE))

#define fixedFloor(v, factor) ({ \
    typeof(v) v_ = (v); \
    typeof(v) pm_ = positiveModulo(v_, (factor)); \
    (v_) - pm_; \
})

#define ONE_BLOCK (70 << FIXED_POINT_SHIFT)

int main() {
    const i32 value = -344064;
    const i32 pos_mod = positiveModulo(value, ONE_BLOCK);
    const i32 diff = value - pos_mod;
    const i32 result = diff / ONE_BLOCK;
    const i32 alt_result = fixedFloor(value, ONE_BLOCK) / ONE_BLOCK;
    printf("Value: %d Pos mod: %d Diff: %d Result: %d\n", value, pos_mod, diff, result);
    printf("Alt result: %d\n", alt_result);
    return 0;
}
