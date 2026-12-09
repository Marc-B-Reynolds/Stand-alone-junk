// -*- coding: utf-8 -*-
// Public Domain under http://unlicense.org, see link for details.
// Marc B. Reynolds, 2016-2026

// WIP: loaded with unconverted constants from f32_util. probably everything
// is even more broken.

#pragma once
#define F64_UTIL_H

#include <math.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#ifndef   INTOPS_H
#include "SFH/intops.h"
#endif

#define F64_PRAGMA(X) _Pragma(X)

#if defined(__x86_64__) || defined(__x86_64) || defined(_M_X64) || defined(_M_AMD64)
#define F64_INTEL

// evil temp hack
#if !defined(__X86INTRIN_H)
//#include <x86intrin.h>
#endif

#elif defined(__ARM_ARCH)
#define F64_ARM
#endif

// all a temp hack
#if defined(__clang__) && (__clang_major__ >= 13)
// future me note: GCC 12 is adding: __builtin_assoc_barrier
#define FP64_REASSOCIATE_ON()  F64_PRAGMA("clang fp reassociate(on)")
#define FP64_REASSOCIATE_OFF() F64_PRAGMA("clang fp reassociate(off)")
#define FP64_ASSOC_BARRIER(X)  (X)
#elif defined(__GNUC__) &&  (__GNUC__ >= 12)
#define FP64_REASSOCIATE_ON()
#define FP64_REASSOCIATE_OFF()
#define FP64_ASSOC_BARRIER(X)   __builtin_assoc_barrier(X)
#else
#define FP64_REASSOCIATE_ON()
#define FP64_REASSOCIATE_OFF()
#define FP64_ASSOC_BARRIER(X)
#endif


#if defined(__GNUC__) || defined(__clang__)
#define f64_expect_true(expr)  (__builtin_expect(!!(expr), 1))
#define f64_expect_false(expr) (__builtin_expect(!!(expr), 0))
#else
#define f64_expect_true(expr)  (expr)
#define f64_expect_false(expr) (expr)
#endif

#if defined(__GNUC__) || defined(__clang__)
#define f64_no_inline          __attribute__((__noinline__))
#elif  _MSC_VER
#define f64_no_inline          __declspec(noinline)
#else
#define f64_no_inline
#endif


// just say no
#if !(defined(__FAST_MATH__) || defined(__FINITE_MATH_ONLY__) || defined(__ASSOCIATIVE_MATH__) || defined(_M_FP_FAST))
#define FP64_LOL_NO
#endif

// wrap an intel intrinsic
#define F64_SSE_WRAP(F,X) _mm_cvtsd_f64(F(_mm_set_sd(X)))


// ulp(1.0)
static const double f64_ulp1         = 0x1.0p-52;
static const double f64_min_normal   = 0x1.0p-1022;
static const double f64_max_normal   = 0x1.fffffffffffffp+1023;
static const double f64_min_denormal = 0x1.0p-1074;
static const double f64_nan          = 0.0/0.0;
static const double f64_inf          = 1.0/0.0;

static const uint64_t f64_sign_bit_k = UINT64_C(1)<<63;

static const uint64_t f64_exp_bits_k = UINT64_C(0x7FF0000000000000);
static const uint64_t f64_nan_bits_k = UINT64_C(0x7FF8000000000000);
static const uint64_t f64_mag_bits_k = UINT64_C(0x000fffffffffffff);
static const uint64_t f64_one_bits_k = UINT64_C(0x3ff0000000000000);
static const uint64_t f64_exp_bias_k = UINT64_C(0x3ff);


// NOTES:
// u = round-off unit (2^-) = ulp(1)/2

typedef union {
  struct { double h,l; };
  struct { double x,y; };
  double d[2];
} f64_pair_t;

static inline f64_pair_t f64_pair(double x, double y)
{
  return (f64_pair_t){.x=x,.y=y};
}

// extended precision constants section
// SEE: https://marc-b-reynolds.github.io/math/2020/01/09/ConstAddMul.html (and references)

// extended precision multiplicative constants as unevaluate pairs: {RN(K) + RN(K-RN(K))}
// product: Kx = fma(H,x,L*x) -> f64_up_mul(K,x)
static const f64_pair_t f64_up_pi      = {.h = 0x1.921fb54442d18p1,  .l= 0x1.1a62633145c07p-53};
static const f64_pair_t f64_up_pi_i    = {.h = 0x1.45f306dc9c883p-2, .l=-0x1.6b01ec5417056p-56};
static const f64_pair_t f64_up_log2    = {.h = 0x1.62e42fefa39efp-1, .l= 0x1.abc9e3b39803fp-56};
static const f64_pair_t f64_up_log2_i  = {.h = 0x1.71547652b82fep0,  .l= 0x1.777d0ffda0d24p-56};
static const f64_pair_t f64_up_log10   = {.h = 0x1.26bb1bbb55516p1,  .l=-0x1.f48ad494ea3e9p-53};
static const f64_pair_t f64_up_log10_i = {.h = 0x1.bcb7b1526e50ep-2, .l= 0x1.95355baaafad3p-57};
static const f64_pair_t f64_up_e       = {.h = 0x1.5bf0a8b145769p1,  .l= 0x1.4d57ee2b1013ap-53};
static const f64_pair_t f64_up_e_i     = {.h = 0x1.78b56362cef38p-2, .l=-0x1.ca8a4270fadf5p-57};

// single word precision "helpers"
static const double f64_pi      = 0x1.921fb54442d18p1;
static const double f64_half_pi = 0.5*0x1.921fb54442d18p1;

// for addition (via fma) by π and any power-of-two multiple
// (error approximately 2.1657e-32 0x1.c1cdp-106)
static const f64_pair_t f64_mk_pi = {.h=0x1.67c3b983a36aa656536p75,.l=0x1.1e2452e4p-74};

// x+π  (FMA variant)
static inline double f64_add_pi(double x)
{
  const double pi_a = f64_mk_pi.h;
  const double pi_b = f64_mk_pi.l;

  return fma(pi_a, pi_b, x);
}

// x+π/2  (FMA variant)
static inline double f64_add_half_pi(double x)
{
  const double pi_a = 0.5*f64_mk_pi.h;
  const double pi_b = f64_mk_pi.l;

  return fma(pi_a, pi_b, x);
}

static inline uint64_t f64_to_bits(double x)
{
  uint64_t u; memcpy(&u, &x, 8); return u;
}

static inline double f64_from_bits(uint64_t x)
{
  double f; memcpy(&f, &x, 8); return f;
}

// convert inputs to IEEE bit pattern and XOR's them
static inline uint64_t f64_xor_to_bits(double a, double b)
{
  return f64_to_bits(a)^f64_to_bits(b);
}

static inline double f64_xor(double a, double b)
{
  return f64_from_bits(f64_xor_to_bits(a,b));
}

static inline double f64_mulsign(double v, uint64_t s)
{
  return f64_from_bits(f64_to_bits(v)^s);
}

static inline uint64_t f64_sign_bit(double a)
{
  return f64_to_bits(a) & f64_sign_bit_k;
}

static inline uint64_t f64_abs_bits(double a)
{
  return f64_to_bits(a) & (~f64_sign_bit_k);
}

// v * copysign(1.0, s)
static inline double f64_mul_by_sign(double v, double s)
{
  return f64_mulsign(v, f64_sign_bit(s));
}

static inline uint64_t f64_sign_mask(double x)
{
  return sgn_mask_u64(f64_to_bits(x));
}

static inline double f64_mask_select1(uint64_t m, double x)
{
  return f64_from_bits(m & f64_to_bits(x));
}

static inline double f64_mask_select(uint64_t m, double a, double b)
{
  uint64_t ua = f64_to_bits(a);
  uint64_t ub = f64_to_bits(b);
  
  return f64_from_bits((m & ua)|((~m) & ub));
}

// equivalent to: copysign(1.0,a) == copysign(1.0,b)
// but lowers better. Also note that !f32_same_sign
// should lower better yet.
static inline bool f64_same_sign(double a, double b)
{
  return (int64_t)f64_xor_to_bits(a,b) >= 0;
}

// assumes ordered
static inline bool f64_both_negative(double a, double b)
{
  return (int64_t)(f64_to_bits(a) & f64_to_bits(b)) < 0;
}

// assumes ordered
static inline bool f64_both_positive(double a, double b)
{
  return (int64_t)(f64_to_bits(a) | f64_to_bits(b)) >= 0;
}

// returns true if all the explicit significand bits are zero
// This includes: x = 2^k, zeroes, infinites.
// denormals that are POT will return false
static inline bool f64_is_pot(double x)
{
  return (f64_to_bits(x) & f64_mag_bits_k) == 0 ;
}

// 53 - trailing zeros count of the explicit
// significand bits. 2^k, zeroes & infinites return 1.
// Normal in binary (and times some 2^k): 1.1 = 2,
// 1.01 = 3, etc. And odd number returns 53 (the number
// of binary digits in a double)

#if !defined(_MSC_VER)
static inline uint32_t f64_significant_digits(double x)
{
  static const uint64_t k = f64_exp_bits_k & (-f64_exp_bits_k);
  
  uint64_t u = (f64_to_bits(x) & f64_mag_bits_k) | k;
  
  return 53-ctz_64(u);
}
#endif

// return x with the lowest digit set
static inline double f64_make_odd(double x)
{
  return f64_from_bits(f64_to_bits(x) | 1);
}

// returns 'c' if 'cond' is negative. otherwise zero
static inline double f64_sign_select1(double c, double cond)
{
#if defined(F64_SIGN_SELECT_VIA_MASK)
  uint64_t m = f64_sign_mask(sx);
  return f64_from_bits(m & f64_to_bits(c));
#else
  return (cond < 0.0) ? c : 0.0;
#endif  
}

// 'a' if cond is less than zero, otherwise 'b'
static inline double f64_sign_select(double a, double b, double cond)
{
#if defined(F64_SIGN_SELECT_VIA_MASK)  
  uint64_t m  = f64_sign_mask(cond);
  uint64_t ia = f64_to_bits(a);
  uint64_t ib = f64_to_bits(b);
  uint64_t ir = (ia & m)|(ib & ~m);
  return f64_from_bits(ir);
#else
  return (cond < 0.0) ? a : b;
#endif  
}

// returns 2^e.
// equivalent to scalbn(1.0,e) for e on [-1022,1023]
// otherwise happily wraps: {in,out}
// { 1024,inf},{ 1025,  -0}, { 1026,-2^-1022}
// {-1023,0},  {-1024,-inf}, {-1025,-2^ 1023}
static inline double f64_ipow2(int e)
{
  return f64_from_bits((0x3ff+(uint64_t)e) << 52);
}

// returns x 2^e (with caveat of f64_ipow2)
static inline double f64_scalbn(double x, int e)
{
  return x * f64_ipow2(e);
}

// return |x| with the exponent set to zero
// • result is on [1,2)
// • zero & inf maps to 1
// • max denormal to 2-ulp(2)
static inline double f64_zero_exponent(double x)
{
  const uint64_t m = f64_mag_bits_k;
  
  uint64_t u = f64_to_bits(x);
  double   r = f64_from_bits(f64_one_bits_k|(u & m));
  return r;
}

// floor(log2(|x|)))  { as integer }
// ∙ zero and denormals return -1023
// ∙ inf and NaNs return 1024
static inline int32_t f64_ilog2(double x)
{
  return (int32_t)(((f64_to_bits(x) >> 52) & 0x7ff)-f64_exp_bias_k);
}

// ceil(log2(|x|))) { as integer }
static inline int32_t f64_ilog2_ceil(double x)
{
  uint64_t u = f64_to_bits(x);
  uint64_t i = (u & f64_mag_bits_k) != 0;
  
  return (int32_t)(((u >> 52) & 0x7ff)-f64_exp_bias_k+i);
}

#if defined(F64_UTIL_IMPLEMENTATION)
// slow-path: zeroes, infs, denormals & NaNs
static f64_no_inline int32_t f64_ilogb_slow(uint64_t u, int64_t b)
{
  u <<= 12;                             // discard sign & exp

  // is denormal or zero?
  if (!b) {
    if (u == 0)
      return (int32_t)0x80000000;

    // denormal
    return -0x3ff-(int32_t)(clz_64(u));
  }

  return u ? (int32_t)0x80000000 : 0x7fffffff;
}
#else
extern int32_t f64_ilogb_slow(uint64_t u, int64_t b);
#endif

// equivalent to stdc "ilogb" but explicitly fast/slow-path structured
// ∙ f64_ilog2 is limit range variant
static inline int32_t f64_ilogb(double x)
{
  uint64_t u = f64_to_bits(x);
  int64_t  b = (u >> 52) & 0x7ff;

  // if biased exponent is not 0x00 nor 0xff
  // i.e. finite but not zero nor denormal
  if (b != 0x000 && b != 0x7ff)
    return (int32_t)(b - 0x3ff);

  // handle: zero, denormals, inf & NaNs
  return f64_ilogb_slow(u,b);
}


// to cut some of the pain of math errno not being disabled
// (-fno-math-errno). But you really should do that. Unless
// your using visual-c. Then: I feel your pain.
static inline double f64_sqrt(double a)
{
#if defined(__NO_MATH_ERRNO__) || defined(_M_FP_FAST)
  return sqrt(a);
#elif defined(F64_INTEL)
  return _mm_cvtsd_f64(_mm_sqrt_pd(_mm_set_sd(a)));
#elif defined(F64_ARM)
  return __sqrt(a);
#else
  // do nothing for warning ATM
#endif  
}

// 1/sqrt(a) : lowest error "naive" version
static inline double f64_rsqrt(double a)
{
  return f64_sqrt(1.0/a);
}

// min/max : returns non-NaN result if one is NaN
static inline double f64_min(double a, double b)  { return fmin(a,b); }
static inline double f64_max(double a, double b)  { return fmax(a,b); }

// Intel: min/max ops returns second source if either are NaN.
// ARM:   

// only need one of these
// min/max : returns first if either are NaN
static inline double f64_min1(double a, double b) { return !(a > b) ? a : b; }
static inline double f64_max1(double a, double b) { return !(a < b) ? a : b; }

// min/max : returns second if either are NaN
static inline double f64_min2(double a, double b) { return  (a < b) ? a : b; }
static inline double f64_max2(double a, double b) { return  (a > b) ? a : b; }

// clamps 'x' to [min,max]. If 'x' is NaN then it is the result.
// if min and/or max is NaN then that side of the clamp is ignore.
static inline double f64_clamp(double x, double min, double max)
{
  return f64_max2(min,f64_min2(max,x));
}


// all seem fine on all modernish targets/compilers
static inline double f64_ceil(double x)     { return ceil(x);  }
static inline double f64_floor(double x)    { return floor(x); }
static inline double f64_trunc(double x)    { return trunc(x); }
static inline double f64_fract(double x)    { return x - f64_trunc(x); }

// intel doesn't have as a op. computed as
//   trunc(x + copysign(0.5-ulp(0.5), x))
static inline double f64_round(double x)    { return round(x); }

// directed rounding aliases
// cm=current mode, tz=toward zero, pi=positive inf, ni=negative inf
static inline double f64_round_cm(double x)  { return nearbyint(x);  }
static inline double f64_round_tz(double x)  { return f64_trunc(x);  }
static inline double f64_round_pi(double x)  { return f64_ceil(x);   }
static inline double f64_round_ni(double x)  { return f64_floor(x);  }
static inline double f64_round_na(double x)  { return f64_round(x);  }

// round to nearest (ties to even) aka banker's rounding. default mode
// so 'f64_round_cm' produces same if mode hasn't been changed.
#if defined(F64_INTEL) 
static inline double f64_round_ne(double x)
{
#if defined(F64_INTEL)
  __m128d v = _mm_set_sd(x);
  __m128d r = _mm_round_sd(v,v, _MM_FROUND_TO_NEAREST_INT|_MM_FROUND_NO_EXC);
  
  return _mm_cvtsd_f64(r);
#elif defined(__ARM_FEATURE_DIRECTED_ROUNDING)
  return __rintn(x);
#else  
  // do nothing for warning ATM
#endif
}
#endif

// x >=0 ? 1.0 : -1.f
static inline double f64_sgn(double x) { return copysign(1.0,x); }

/** exact transform functions **/


// (1-t)a + tb
// should be two fma ops
static inline double f64_lerp(double a, double b, double t)
{
  return fma(t,b,-fma(t,a,-a));
}


// return RN(x*p) where p is unevaluated pair
static inline double f64_up_mul(const f64_pair_t p, double x) 
{
  return fma(x, p.h, x*p.l);
}

// compute a*b+c
static inline double f64_up_madd(const f64_pair_t a, double b, double c)
{
  return fma(a.h, b, fma(a.l, b, c));
}

static inline double f64_mul_pi(double x)
{
  return f64_up_mul(f64_up_pi,x);
}

// correctly rounded division by π
static inline double f64_div_pi(double x)
{
  return f64_up_mul(f64_up_pi_i,x);
}


// (a*b) exactly represented by unevaluated pair (h+l)
// ∙ |l| <= ulp(h)/2
// ∙ provided a+b does not overflow. 
static inline f64_pair_t f64_2mul(double a, double b)
{
  double x = a*b;
  double y = fma(a,b,-x);
  return f64_pair(x,y);
}

// checks if LSB is clear.
static inline uint64_t f64_is_even(double a)
{
  uint64_t u = f64_to_bits(a);
  return (u & 1);
}

// next representable FP away from zero
// ∙ ±0 are considered distint
// ∙ blindly walks past ±inf to NaN
static inline double f64_succ(double a)
{
  return f64_from_bits(f64_to_bits(a)+1);
}

// next representable FP toward zero
// (same range comments as f64_succ)
static inline double f64_pred(double a)
{
  return f64_from_bits(f64_to_bits(a)-1);
}

// walks 'd' ULP away from zero
// (same range comments as f64_succ)
static inline double f64_walk(double a, int64_t d)
{
  return f64_from_bits(f64_to_bits(a)+(uint64_t)d);
}

// rounding unit + lowest bit set
static const double f64_succ_pred_k = 0x1.0000000000001p-53;

// next representable FP away from zero
// ∙ a is normal and not zero
static inline double f64_nnz_succ(double a)
{
  const double s = f64_succ_pred_k; 
  return fma(a,s,a);
}

// next representable FP toward zero
// ∙ a is normal and not zero
static inline double f64_nnz_pred(double a)
{
  const double s = -f64_succ_pred_k;
  return fma(a,s,a);
}

// next representable FP toward +inf
// ∙ a is normal and not zero
static inline double f64_nnz_next(double a)
{
  const double s = f64_succ_pred_k; 
  return fma(fabs(a),s,a);
}

// next representable FP toward -inf
// ∙ a is normal and not zero
static inline double f64_nnz_prev(double a)
{
  const double s = -f64_succ_pred_k;
  return fma(fabs(a),s,a);
}

// ulp(a)
// ∙ |a| != flt_max
static inline double f64_ulp(double a)
{
  double t = fabs(a);
  return f64_succ(t)-t;
}

// ab+cd
// ∙ r within +/- 3/2 ulp
// ∙ r within +/-   1 ulp, if sign(ab) == sign(cd)
static inline double f64_mma(double a, double b, double c, double d)
{
  double t = c*d;
  double e = fma(c,d,-t);
  double f = fma(a,b, t);
  return f+e;
}

// ab+cd
// for cascading: result = returned + e
static inline double f64_mma_e(double a, double b, double c, double d, double* e)
{
  double t = c*d;
  double f = fma(a,b, t);
  *e = fma(c,d,-t);
  return f;
}

// ab-cd
// SEE: f64_mma for error bounds
static inline double f64_mms(double a, double b, double c, double d)
{
  double t = c*d;
  double e = fma(c,d,-t);
  double f = fma(a,b,-t);
  return f-e;
}

// ab-cd
// for cascading: result = returned + e
static inline double f64_mms_e(double a, double b, double c, double d, double* e)
{
  double t = c*d;
  double f = fma(a,b,-t);
  *e = -fma(c,d,-t);
  return f;
}

// ab+cd: this version returns same results if {a,b} and {c,d} are swapped. It
// does not improve the error bound.
static inline double f64_mma_c(double a, double b, double c, double d)
{
  FP64_REASSOCIATE_OFF();
  double p0 = a*b;
  double p1 = c*d;
  double e0 = fma(a,b,-p0);
  double e1 = fma(c,d,-p1);
  double r0 = p0+p1;
  double r1 = e0+e1;
  return r0+r1;
}

//
static inline uint64_t u64_abs(uint64_t x)
{
  return (int64_t)x >= 0 ? x : -x;
}


// ulp distance provided a & b are finite
// and have the same sign
static inline uint64_t f64_ulp_dist_ss(double a, double b)
{
  uint64_t ua = f64_to_bits(a);
  uint64_t ub = f64_to_bits(b);
  return u64_abs(ua-ub);
}

// ulp distance for finite a & b
static inline uint64_t f64_ulp_dist(double a, double b)
{
  uint64_t ua = f64_to_bits(a);
  uint64_t ub = f64_to_bits(b);

  if ((int64_t)(ub^ua) >= 0)
    return u64_abs(ua-ub);
  
  return ua+ub+f64_sign_bit_k;
}

// a & b are within 'd' ulp of each other
static inline uint64_t f64_within_ulp(double a, double b, uint64_t d)
{
  uint64_t ua = f64_to_bits(a);
  uint64_t ub = f64_to_bits(b);

  if ((int64_t)(ub^ua) >= 0)
    return ua-ub+d <= d+d;
  
  return ua+ub+f64_sign_bit_k <= d+d;
}

// filtered approximately equal:
static inline uint64_t f64_approx_eq(double a, double b, double absD, double relD)
{
  double d = fabs(a-b);
  
  if (d <= absD)
    return 1;
  
  a = fabs(a);
  b = fabs(b);
  
  double m = (b>a) ? b : a;
  
  if (d <= m * relD)
    return 1;
  
  return 0;
}

// returns true if neither are NaN
static inline bool f64_are_ordered(double a, double b)
{ 
#if !(defined(__ASSOCIATIVE_MATH__) || defined(_M_FP_FAST))
  return (a==a) && (b==b);
#else
#endif
}

// returns true if a >= b or neither are NaN
static inline bool f64_ge_or_unordered(double a, double b)
{
  FP64_REASSOCIATE_OFF();
  return !(a < b);
}

// returns true if a > b or neither are NaN
static inline bool f64_gt_or_unordered(double a, double b)
{
  FP64_REASSOCIATE_OFF();
  return !(a <= b);
}

// move to f64_pair.h
// (a+b) exactly represented by unevaluated pair (h+l)
// ∙ |l| <= ulp(h)/2
// ∙ provided a+b does not overflow
// ∙ fastmath breaks me
static inline void f64_2sum(f64_pair_t* p, double a, double b)
{
  FP64_REASSOCIATE_OFF();
  double x  = (a+b);
  double bp = (x-a);
  double ap = (x-bp);
  double eb = (b-bp);
  double ea = (a-ap);
  double y  = (ea+eb);
  p->h = x;
  p->l = y;
}

// (a+b) exactly represented by unevaluated pair (h+l)
// ∙ requires |a| >= |b|
// ∙ |l| <= ulp(h)/2
// ∙ provided a+b does not overflow
// ∙ fastmath breaks me
static inline void f64_fast2sum(f64_pair_t* p, double a, double b)
{
  FP64_REASSOCIATE_OFF();
  double x  = (a+b);
  double bp = (x-a);
  double y  = (b-bp);
  p->h = x;
  p->l = y;
}

// Table of f64_map_s64 & f64_map_u64 total order mappings
//
// The first maps a double precision bit representation to an
// integer with signed ordering and the second to unsigned.
// Both are bijections (no information is lost). The signed
// conversion is an involution: f64_map_s64 maps to and
// from float. Unsigned has a forward and inverse function.
//
// Note that changing between signed and unsigned ordering
// for integers is simply flipping (XOR) the top bit (an
// operation that performed with undefined behavior where 
// that's a thing).
//
//          name   f64_map_s64   ↔   IEEE bits    →  f64_fmap_u64
//          -inf 800fffffffffffff fff0000000000000 000fffffffffffff
//   -max_normal 8010000000000000 ffefffffffffffff 0010000000000000
//   -min_normal ffefffffffffffff 8010000000000000 7fefffffffffffff
// -min_denormal fffffffffffffffe 8000000000000001 7ffffffffffffffe
//            -0 ffffffffffffffff 8000000000000000 7fffffffffffffff
//             0 0000000000000000 0000000000000000 8000000000000000
//  min_denormal 0000000000000001 0000000000000001 8000000000000001
//    min_normal 0010000000000000 0010000000000000 8010000000000000
//    max_normal 7fefffffffffffff 7fefffffffffffff ffefffffffffffff
//           inf 7ff0000000000000 7ff0000000000000 fff0000000000000
//                                                ←  f64_imap_u64

// mapping to and from signed integer ordering
static inline uint64_t f64_map_s64(uint64_t i)
{
  return i ^ (sgn_mask_u64(i) >> 1);
}

// mapping to unsigned integer ordering
static inline uint64_t f64_fmap_u64(uint64_t u)
{
  //return f64_map_s64(u) ^ f64_sign_bit_k;
  return (u | f64_sign_bit_k) ^ sgn_mask_u64(u);
}

// mapping from unsigned integer ordering
static inline uint64_t f64_imap_u64(uint64_t u)
{
  //return f64_map_s64(u ^ f64_sign_bit_k);
  return (u & (f64_sign_bit_k-1)) ^ sgn_mask_u64(~u);
}


// wrappers of f64_map_s64 with type conversion
static inline int64_t f64_map_si(double x)   { return (int64_t)f64_map_s64(f64_to_bits(x));    }
static inline double  f64_imap_si(int64_t x) { return f64_from_bits(f64_map_s64((uint64_t)x)); }

// wrappers of f64_map_u64 with type conversion
static inline uint64_t f64_map_ui(double x)    { return f64_fmap_u64(f64_to_bits(x));   }
static inline double   f64_imap_ui(uint64_t u) { return f64_from_bits(f64_imap_u64(u)); }

// next representable FP toward +inf
// (same range comments as f64_succ)
static inline double f64_next(double x)
{
  return f64_imap_si(f64_map_si(x)+1);
}

// next representable FP toward -inf
// (same range comments as f64_succ)
static inline double f64_prev(double x)
{
  return f64_imap_si(f64_map_si(x)-1);
}


// find the floating-point number halfway (in terms of
// representable numbers) between the inputs.
// With the logical factorization:
//    a = fa * 2^e     (fa & fb on [1,2) )
//    b = fb * 2^(e+d)  
// then:
//    fp_bisect(a,b) ≈ 2^(e-1)*(fa + fb 2^d)
// when the exponents are close then this
// behaves close to (a+b)/2
// any rounding happens in the (fa+fb) term.

// rounds down (toward -∞)
static inline double f64_fp_bisect_rd(double a, double b)
{
  // map (a,b) to unsigned integers (ua,ub)
  // average without overflow (u) and map
  // back to binary64. 
  uint64_t ua = f64_map_ui(a);
  uint64_t ub = f64_map_ui(b);
  uint64_t u  = (ua & ub) + ((ua ^ ub) >> 1);

  return f64_imap_ui(u);
}

// IMPORTANT: NaN payload functions currently all assume
// the quiet bit is the highest of the fractional part
// and set when the NaN is quiet. (Intel and ARM follow this)

// non-zero 'v' creates a qNaN with payload of the 
// bottom 51 bits of v. (also passes through the sign
// bit). If bottom 51 bits are zero then it's an infinity.
// 51 because we're avoiding the bit that distinguishes
// quiet and signalling NaNs
static inline double f64_set_payload(uint64_t v)
{
  return f64_from_bits(v | f64_nan_bits_k);
}

// retrieves the payload. raw function. a more general
// version should check if NaN and return zero if not.
static inline uint64_t f64_get_payload(double v)
{
  return f64_to_bits(v) & (~f64_nan_bits_k);
}

