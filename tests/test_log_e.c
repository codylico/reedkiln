/* SPDX-License-Identifier: Unlicense */
#include "../log.h"
#include <float.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
#  error This test requires the pre-C99 logging shim
#endif

/* Fail the radix length check on the requested conversion pass. */
static int fail_after;
static char* test_radix;
static struct lconv* test_localeconv(void) {
  static struct lconv bad;
  static char radix[MB_LEN_MAX+2];
  if (fail_after && --fail_after == 0) {
    memset(radix, '.', sizeof(radix)-1);
    bad.decimal_point = radix;
    return &bad;
  }
  if (test_radix) {
    bad.decimal_point = test_radix;
    return &bad;
  }
  return localeconv();
}

/* Inspect the bytes written by the public API without exporting the buffer. */
#define localeconv test_localeconv
#include "../reedkiln.c"
#undef localeconv

static int check(char const* expected, size_t written) {
  size_t const n = strlen(expected)+1;
  int const ok = written == n && !memcmp(reedkiln_logbuf_default, expected, n);
  if (!ok)
    fprintf(stderr, "Expected \"%s\" (%lu bytes), got \"%.*s\" (%lu bytes)\n",
      expected, (unsigned long)n, (int)reedkiln_log_size,
      (char*)reedkiln_logbuf_default, (unsigned long)written);
  reedkiln_log_reset();
  return ok;
}

static int test_failure(void) {
  size_t n;
  unsigned int i;
  int ok;
  /* Reuse a buffer with old diagnostics. Fail after writing the prefix. */
  reedkiln_log_printf("previous diagnostic");
  reedkiln_log_reset();
  fail_after = 2;
  n = reedkiln_log_printf("x%e", 1.25);
  ok = n == 0 && fail_after == 0;
  n = reedkiln_log_buffers[0].pos;
  for (i = 0; i < n; ++i)
    ok &= reedkiln_logbuf_default[i] == 0;
  ok &= reedkiln_log_printf("%.0e", 2.0) == sizeof("2e+00");
  ok &= !memcmp(reedkiln_logbuf_default+n, "2e+00", sizeof("2e+00"));
  if (!ok)
    fputs("Failed conversion left stale bytes or lost the next log\n", stderr);
  reedkiln_log_reset();
  return ok;
}

int main(void) {
  int ok = 1;
  unsigned int i;
  char expected[sizeof(reedkiln_logbuf_default)/2];
#if defined(NAN)
  double const nan_value = NAN;
#else
  double const nan_value = strtod("NAN", NULL);
#endif
  ok &= test_failure();
  test_radix = ",";
  ok &= check("1,25e+00 1E+00", reedkiln_log_printf("%.2e %.0E", 1.25, 1.0));
#if MB_LEN_MAX >= 2
  test_radix = "..";
  ok &= check("1..00e+01", reedkiln_log_printf("%.2e", 9.999));
#endif
  test_radix = NULL;
  ok &= check("1.250000e+00 -0.000000e+00 0E+00",
    reedkiln_log_printf("%e %e %.0E", 1.25, -0.0, 0.0));
  ok &= check("1.23e+00 1.24E+00 -1e+01",
    reedkiln_log_printf("%.2e %.2E %.e", 1.234, 1.236, -9.99));
  ok &= check("1.00e+02 1.00E-04 1.0e-10",
    reedkiln_log_printf("%.2e %.2E %.1le", 99.999, 0.000099999, 1e-10));
  ok &= check("2e+00 2.000000e+00 7",
    reedkiln_log_printf("%*.*e %.*e %i", 20, 0, 2.0, -1, 2.0, 7));
  ok &= check("ab 1.0e+00 7",
    reedkiln_log_printf("%.2s %.1e %.4i", "abc", 1.0, 7));
  ok &= check("1.375E+00/1.38e+00",
    reedkiln_log_printf("%+12.*lE/%.2e", 3, 1.375, 1.375));
  ok &= check("2e+00 4e+00 -2e+00 1e+01",
    reedkiln_log_printf("%.0e %.0e %.0e %.0e", 2.5, 3.5, -2.5, 9.5));
  ok &= check("2e+03 3e+03",
    reedkiln_log_printf("%.0e %.0e", 2500.0, 2501.0));
  ok &= check("1.2e+00 1.3e+00 1.2e+00",
    reedkiln_log_printf("%.1e %.1e %.1e",
      1.25, 1.25+DBL_EPSILON, 1.25-DBL_EPSILON));
  ok &= check("1.00e+02 1.00E-04 1.25e+00",
    reedkiln_log_printf("%.2Le %.2LE %.2e", 99.999L, 0.000099999L, 1.25));
  ok &= check("-0.0E+00", reedkiln_log_printf("%.1LE", -0.0L));
#if LDBL_MAX_EXP == 16384 && FLT_RADIX == 2
  ok &= check("1.189731e+4932 3.362103e-4932",
    reedkiln_log_printf("%Le %Le", LDBL_MAX, LDBL_MIN));
#  if LDBL_MANT_DIG == 64
  ok &= check("3.645200e-4951 1.00000000000000000011e+00",
    reedkiln_log_printf("%Le %.20Le", LDBL_MIN*LDBL_EPSILON, 1.0L+LDBL_EPSILON));
#  elif LDBL_MANT_DIG == 113
  ok &= check("6.475175e-4966 1.000000000000000000000000000000000193e+00",
    reedkiln_log_printf("%Le %.36Le", LDBL_MIN*LDBL_EPSILON, 1.0L+LDBL_EPSILON));
#  endif
#endif
#if DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024 && FLT_RADIX == 2
  ok &= check("1.00000000000000005551115123125783e-01",
    reedkiln_log_printf("%.32e", 0.1));
  ok &= check("1.797693e+308 2.225074e-308 4.940656e-324",
    reedkiln_log_printf("%e %e %e", DBL_MAX, DBL_MIN, DBL_MIN*DBL_EPSILON));
#endif
  if (HUGE_VAL > DBL_MAX)
    ok &= check("inf -INF", reedkiln_log_printf("%e %E", HUGE_VAL, -HUGE_VAL));
  else
    fputs("SKIP infinity: HUGE_VAL is finite\n", stderr);
  if (nan_value != nan_value)
    ok &= check("nan NAN", reedkiln_log_printf("%e %E", nan_value, nan_value));
  else
    fputs("SKIP NaN: no NAN macro or strtod support\n", stderr);
  /* Large precisions must neither wrap nor overwrite the next buffer. */
  memset(expected, '0', sizeof(expected));
  expected[0] = '1';
  expected[1] = '.';
  expected[sizeof(expected)-1] = '\0';
  memset(reedkiln_log_buffers[1].data, '?', reedkiln_log_size);
  ok &= check(expected, reedkiln_log_printf("%.128e", 1.0));
  ok &= check(expected, reedkiln_log_printf("%.*e", INT_MAX, 1.0));
  ok &= check(expected, reedkiln_log_printf("%.*Le", INT_MAX, 1.0L));
  /* A single byte left must hold just the terminator. */
  reedkiln_logbuf_default[sizeof(expected)-1] = '?';
  ok &= reedkiln_log_write(expected, sizeof(expected)-1) == sizeof(expected)-1;
  ok &= reedkiln_log_printf("%e", DBL_MAX) == 1;
  ok &= reedkiln_logbuf_default[sizeof(expected)-1] == '\0';
  ok &= reedkiln_log_printf("%e", 1.0) == 0;
  for (i = 0; i < reedkiln_log_size; ++i)
    ok &= reedkiln_log_buffers[1].data[i] == '?';
  return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
