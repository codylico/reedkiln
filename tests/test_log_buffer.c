/* SPDX-License-Identifier: Unlicense */
#include "../log.h"
#include <string.h>

static unsigned char user_log_buffer[1024];

static int test_custom_write(void* p) {
  char msg[700];
  reedkiln_size n;
  (void)p;
  memset(msg, 'A', sizeof(msg));
  n = reedkiln_log_write(msg, 300);
  reedkiln_assert(n == 300);
  n = reedkiln_log_write(msg, sizeof(msg));
  reedkiln_assert(n == 212);
  return Reedkiln_OK;
}

static int test_custom_printf(void* p) {
  char msg[301];
  reedkiln_size n;
  (void)p;
  memset(msg, 'B', 300);
  msg[300] = '\0';
  n = reedkiln_log_printf("%s", msg);
  reedkiln_assert(n == 301);
  return Reedkiln_OK;
}

static int test_invalid_buffer_args(void* p) {
  char tiny[1] = { 0 };
  char msg[200];
  reedkiln_size n;
  (void)p;
  reedkiln_assert(reedkiln_log_set_buffer(tiny, 0) == -1);
  reedkiln_assert(reedkiln_log_set_buffer(tiny, 1) == -1);
  /* Previous 1024-byte (2 x 512-byte) buffer must remain active. */
  memset(msg, 'C', sizeof(msg));
  n = reedkiln_log_write(msg, sizeof(msg));
  reedkiln_assert(n == 200);
  return Reedkiln_OK;
}

static int test_odd_buffer_size(void* p) {
  unsigned char odd[257];
  char msg[200];
  reedkiln_size n;
  (void)p;
  reedkiln_assert(reedkiln_log_set_buffer(odd, sizeof(odd)) == 0);
  memset(msg, 'D', sizeof(msg));
  n = reedkiln_log_write(msg, sizeof(msg));
  reedkiln_assert(n == 128);
  reedkiln_assert(reedkiln_log_set_buffer(user_log_buffer, sizeof(user_log_buffer)) == 0);
  return Reedkiln_OK;
}

static int test_reset_default_buffer(void* p) {
  char msg[200];
  reedkiln_size n;
  (void)p;
  reedkiln_assert(reedkiln_log_set_buffer(NULL, 0) == 0);
  memset(msg, 'E', sizeof(msg));
  n = reedkiln_log_write(msg, sizeof(msg));
  reedkiln_assert(n == 128);
  return Reedkiln_OK;
}

static struct reedkiln_entry const tests[] = {
  { "custom_write", test_custom_write, 0, NULL },
  { "custom_printf", test_custom_printf, 0, NULL },
  { "invalid_buffer_args", test_invalid_buffer_args, 0, NULL },
  { "odd_buffer_size", test_odd_buffer_size, 0, NULL },
  { "reset_default_buffer", test_reset_default_buffer, 0, NULL },
  { NULL, NULL, 0, NULL }
};

int main(int argc, char** argv) {
  if (reedkiln_log_set_buffer(user_log_buffer, sizeof(user_log_buffer)) != 0)
    return 1;
  return reedkiln_main(tests, argc, argv, NULL);
}
