// -*- coding: utf-8 -*-
// Public Domain under http://unlicense.org, see link for details.
//
//

#if defined(__linux__) || defined(__unix__)
// for thread affinity
#define _GNU_SOURCE 
#endif

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <assert.h>

#include "internal/f32_math_common.h"
#include "util.h"


// testing test uniform range
#define SAMPLE_X0 -1.f  // meh
#define SAMPLE_X1  1.f  // meh


//────────────────────────────────────────────────────────────────────────────────────

float libm(float x) { return (float)tan(M_PI * (double)x); }


//────────────────────────────────────────────────────────────────────────────────────

#include "arm_source.h"

const static struct tanpif_data
{
  float tan_poly[6], cot_poly[4], pi, invpi;
} tanpif_data = {
  /* Coefficents for tan(pi * x).  */
  .tan_poly = {
    0x1.4abbc8p3,
    0x1.467284p5,
    0x1.44cf12p7,
    0x1.596b5p9,
    0x1.753858p10,
    0x1.76ff52p14,
  },
  /* Coefficents for cot(pi * x).  */
  .cot_poly = {
    -0x1.0c1522p0,
    -0x1.60ce32p-1,
    -0x1.49cd42p-1,
    -0x1.73f786p-1,
  },
  .pi = 0x1.921fb6p1f,
  .invpi = 0x1.45f308p-2f,
};

/* Single-precision scalar tanpi(x) implementation.
   Maximum error 2.56 ULP:
   tanpif(0x1.4bf948p-1) got -0x1.fcc9ep+0
			want -0x1.fcc9e6p+0.  */


#pragma GCC diagnostic ignored "-Wsign-conversion"

float
arm_tanpif(float x)
{
  uint32_t xabs_12 = asuint (x) >> 20 & 0x7f8;

  /* x >= 0x1p24f.  */
  if (unlikely (xabs_12 >= 0x4b1))
    {
      /* tanpif(+/-inf) and tanpif(+/-nan) = nan.  */
      if (unlikely (xabs_12 == 0x7f8))
	{
	  return __math_invalidf (x);
	}

      uint32_t x_sign = asuint (x) & 0x80000000;
      return asfloat (x_sign);
    }

  const struct tanpif_data *d = ptr_barrier (&tanpif_data);

  /* Prevent underflow exceptions. x <= 0x1p-31.  */
  if (unlikely (xabs_12 < 0x300))
    {
      return d->pi * x;
    }

  float rounded = roundf (x);
  if (unlikely (rounded == x))
    {
      /* If x == 0, return with sign.  */
      if (x == 0)
	{
	  return x;
	}
      /* Otherwise, return zero with alternating sign.  */
      int32_t m = (int32_t) rounded;
      if (x < 0)
	{
	  return m & 1 ? 0.0f : -0.0f;
	}
      else
	{
	  return m & 1 ? -0.0f : 0.0f;
	}
    }

  float x_reduced = x - rounded;
  float abs_x_reduced = 0.5f - asfloat (asuint (x_reduced) & 0x7fffffff);

  float result, offset, scale;

  /* Test  0.25 < abs_x < 0.5 independent from abs_x_reduced.  */
  float x2 = x + x;
  int32_t rounded_x2 = (int32_t) roundf (x2);
  if (rounded_x2 & 1)
    {
      float r_x = abs_x_reduced;

      float r_x2 = r_x * r_x;
      float r_x4 = r_x2 * r_x2;

      uint32_t sign = asuint (x_reduced) & 0x80000000;
      r_x = asfloat (asuint (r_x) ^ sign);

      // calculate sign for half-fractional inf values
      uint32_t is_finite = asuint (abs_x_reduced);
      uint32_t is_odd = (rounded_x2 & 2) << 30;
      uint32_t is_neg = rounded_x2 & 0x80000000;
      uint32_t keep_sign = is_finite | (is_odd ^ is_neg);
      offset = d->invpi / (keep_sign ? r_x : -r_x);
      scale = r_x;

      result = pairwise_poly_3_f32 (r_x2, r_x4, d->cot_poly);
    }
  else
    {
      float r_x = x_reduced;

      float r_x2 = r_x * r_x;
      float r_x4 = r_x2 * r_x2;

      offset = d->pi * r_x;
      scale = r_x * r_x2;

      result = pw_horner_5_f32 (r_x2, r_x4, d->tan_poly);
    }

  return fmaf (scale, result, offset);
}


const static struct tanpif_data_mod
{
  float tan_poly[6], cot_poly[4], pi, invpi;
} tanpif_data_mod = {
  /* Coefficents for tan(pi * x).  */
  .tan_poly = {
#if 0    
    0x1.4abbc8p3,
    0x1.467284p5,
    0x1.44cf12p7,
    0x1.596b5p9,
    0x1.753858p10,
    0x1.76ff52p14,
#else
    0x1.4abac4p3,
    0x1.46a8fep5,
    0x1.40ca6ep7,
    0x1.7aea92p9,
    0x1.df465cp8,
    0x1.cfdc56p14,

//0x1.4abb5cp3,
//    0x1.468df8p5,
//    0x1.42a3acp7,
//    0x1.6c17b6p9,
//    0x1.cb4fb8p9,
//    0x1.a9c214p14,
#endif    
  },
  /* Coefficents for cot(pi * x).  */
  .cot_poly = {
    -0x1.0c1522p0,
    -0x1.60ce32p-1,
    -0x1.49cd42p-1,
    -0x1.73f786p-1,
  },
  .pi = 0x1.921fb6p1f,
  .invpi = 0x1.45f308p-2f,
};

float
arm_mod(float x)
{
  uint32_t xabs_12 = asuint (x) >> 20 & 0x7f8;

  /* x >= 0x1p24f.  */
  if (unlikely (xabs_12 >= 0x4b1))
    {
      /* tanpif(+/-inf) and tanpif(+/-nan) = nan.  */
      if (unlikely (xabs_12 == 0x7f8))
	{
	  return __math_invalidf (x);
	}

      uint32_t x_sign = asuint (x) & 0x80000000;
      return asfloat (x_sign);
    }

  const struct tanpif_data_mod *d = ptr_barrier (&tanpif_data_mod);

  /* Prevent underflow exceptions. x <= 0x1p-31.  */
  if (unlikely (xabs_12 < 0x300))
    {
      return d->pi * x;
    }

  float rounded = roundf (x);
  if (unlikely (rounded == x))
    {
      /* If x == 0, return with sign.  */
      if (x == 0)
	{
	  return x;
	}
      /* Otherwise, return zero with alternating sign.  */
      int32_t m = (int32_t) rounded;
      if (x < 0)
	{
	  return m & 1 ? 0.0f : -0.0f;
	}
      else
	{
	  return m & 1 ? -0.0f : 0.0f;
	}
    }

  float x_reduced = x - rounded;
  float abs_x_reduced = 0.5f - asfloat (asuint (x_reduced) & 0x7fffffff);

  float result, offset, scale;

  /* Test  0.25 < abs_x < 0.5 independent from abs_x_reduced.  */
  float x2 = x + x;
  int32_t rounded_x2 = (int32_t) roundf (x2);
  if (rounded_x2 & 1)
    {
      float r_x = abs_x_reduced;

      float r_x2 = r_x * r_x;
      float r_x4 = r_x2 * r_x2;

      uint32_t sign = asuint (x_reduced) & 0x80000000;
      r_x = asfloat (asuint (r_x) ^ sign);

      // calculate sign for half-fractional inf values
      uint32_t is_finite = asuint (abs_x_reduced);
      uint32_t is_odd = (rounded_x2 & 2) << 30;
      uint32_t is_neg = rounded_x2 & 0x80000000;
      uint32_t keep_sign = is_finite | (is_odd ^ is_neg);
      offset = d->invpi / (keep_sign ? r_x : -r_x);
      scale = r_x;

      result = pairwise_poly_3_f32 (r_x2, r_x4, d->cot_poly);
    }
  else
    {
      float r_x = x_reduced;

      float r_x2 = r_x * r_x;
      float r_x4 = r_x2 * r_x2;

      offset = d->pi * r_x;
      scale = r_x * r_x2;

      result = pw_horner_5_f32 (r_x2, r_x4, d->tan_poly);
    }

  return fmaf (scale, result, offset);
}



//────────────────────────────────────────────────────────────────────────────────────
// SEE: https://core-math.gitlabpages.inria.fr for licence

#include "core_math_expand.h"

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wunknown-pragmas"
#endif

#pragma STDC FENV_ACCESS ON

/* __builtin_roundeven was introduced in gcc 10:
   https://gcc.gnu.org/gcc-10/changes.html,
   and in clang 17 */
#if ((defined(__GNUC__) && __GNUC__ >= 10) || (defined(__clang__) && __clang_major__ >= 17)) && !defined(_MSC_VER) && (defined(__aarch64__) || defined(__x86_64__) || defined(__i386__))
# define roundevenf_finite(x) __builtin_roundevenf (x)
#else
/* round x to nearest integer, breaking ties to even */
static float
roundevenf_finite (float x)
{
  float ix;
# if (defined(__GNUC__) || defined(__clang__)) && (defined(__AVX__) || defined(__SSE4_1__) || (__ARM_ARCH >= 8))
#  if defined __AVX__
   __asm__("vroundss $0x8,%1,%1,%0":"=x"(ix):"x"(x));
#  elif __ARM_ARCH >= 8
   __asm__ ("frintn %s0, %s1":"=w"(ix):"w"(x));
#  else /* __SSE4_1__ */
   __asm__("roundss $0x8,%1,%0":"=x"(ix):"x"(x));
#  endif
# else
  ix = __builtin_roundf (x); /* nearest, away from 0 */
  if (__builtin_fabsf (ix - x) == 0.5)
  {
    /* if ix is odd, we should return ix-1 if x>0, and ix+1 if x<0 */
    union { float f; uint32_t n; } u, v;
    u.f = ix;
    v.f = ix - __builtin_copysign (1.0, x);
    if (__builtin_ctz (v.n) > __builtin_ctz (u.n))
      ix = v.f;
  }
# endif
  return ix;
}
#endif

typedef union {float f; uint32_t u;} b32u32_u;

float cr_tanpif(float x){
  b32u32_u ix = {.f = x};
  uint32_t e = ix.u&(0xff<<23);
  if(__builtin_expect(e > (150<<23), 0)){ // |x| > 2^23
    if(e==(0xff<<23)){ // x = nan or inf
      if(!(ix.u << 9)){ // x = inf
#ifdef CORE_MATH_SUPPORT_ERRNO
	errno = EDOM;
#endif
	//feraiseexcept (FE_INVALID);  // MBR: don't care
	return __builtin_nanf("inf");
      }
      return x + x; // x = nan
    }
    return __builtin_copysign(0.0f, x);
  }
  float x4 = 4.0f*x, nx4 = roundevenf_finite(x4), dx4 = x4-nx4;
  float ni = roundevenf_finite(x), zf = x-ni;
  if(__builtin_expect(dx4 == 0.0f, 0)){ // 4*x integer
    int k = x4;
    if(k&1) return __builtin_copysignf(1.0f,zf); // x = 1/4 mod 1/2
    k &= 6;
    if(k==0) return  __builtin_copysignf(0.0f,x); // x = 0 mod 2
    if(k==4) return  -__builtin_copysignf(0.0f,x); // x = 1 mod 2
#ifdef CORE_MATH_SUPPORT_ERRNO
    errno = ERANGE;
#endif
    if(k==2) return  1.0f/0.0f; // x = 1/2 mod 2
    // now necessarily k=6
    return -1.0f/0.0f; // x = -1/2 mod 2
  }

#ifdef CORE_MATH_SUPPORT_ERRNO
  /* For |x| <= 0x1.45f3p-128, tanpi(x) underflows whatever the rounding mode,
     and for |x| >= nextabove(0x1.45f3p-128) = 0x1.45f308p-128, tanpi(x) does
     not underflow whatever the rounding mode. */
  if (__builtin_fabsf (x) <= 0x1.45f3p-128f)
    errno = ERANGE; // underflow
#endif

  ix.f = zf;
  uint32_t a = ix.u&(~0u>>1);
  // x=0x1.267004p-2 is not correctly rounded for RNDZ/RNDD by the code below
  if(__builtin_expect(a == 0x3e933802u, 0)) return  __builtin_copysignf(0x1.44cfbap+0f,zf) + __builtin_copysignf(0x1p-25f,zf);
  // x=-0x1.e4cd0ap-14 is not correctly rounded for RNDU by the code below
  if(__builtin_expect(a == 0x38f26685u, 0)) return  __builtin_copysignf(0x1.7cc304p-12,zf) + __builtin_copysignf(0x1p-37f,zf);
  double z = zf, z2 = z*z;

  static const double cn[] = {0x1.921fb54442d19p-1, -0x1.1f458b3e1f8d6p-2, 0x1.68a34bd0b8f6ap-6, -0x1.e4866f7a25f99p-13};
  static const double cd[] = {0x1p+0, -0x1.4b4b98d2df3a7p-1, 0x1.8e9926d2bb901p-4, -0x1.a6f77fd847eep-9};
  double z4 = z2*z2, r = (z-z*z2)*((cn[0]+z2*cn[1])+z4*(cn[2]+z2*cn[3]))/(((cd[0]+z2*cd[1])+z4*(cd[2]+z2*cd[3]))*(0.25-z2));
  return r;
}

#pragma GCC diagnostic pop
//────────────────────────────────────────────────────────────────────────────────────


func_entry_t func_table[] =
{
  ENTRY(libm),
  ENTRY(arm_tanpif),
  ENTRY(arm_mod),
};

const char* func_name = "tanpi";

float cr_func(float x) { return cr_tanpif(x); }

#include "common.h"


//────────────────────────────────────────────────────────────────────────────────────

// move to common.h

void test_spot(void)
{
  // whatever
  test_1pot(1.f/32.f);
  test_1pot(1.f/16.f);
  test_1pot(1.f/ 8.f);
}

void test_all(void)
{
}

void test_sanity(void)
{
}

int main(int argc, char** argv)
{
  printf("empty stub\n");
  return test_run(argc, argv);
}
