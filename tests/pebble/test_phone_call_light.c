/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <clar.h>
#include <kernel/event_loop.h>
#include <pebble/services/light.h>
#include <popups/phone_call_light.h>

static bool s_accept;
static void (*s_during_vibe)(void);
static void (*s_callbacks[4])(void *);
static void *s_callback_data[4];
static int s_callback_count;
static int s_light_count;

bool vibe_score_do_vibe(VibeScore *score) {
  if (s_during_vibe) {
    s_during_vibe();
  }
  return s_accept;
}

void launcher_task_add_callback(void (*callback)(void *data), void *data) {
  s_callbacks[s_callback_count] = callback;
  s_callback_data[s_callback_count] = data;
  s_callback_count++;
}

void light_enable_interaction(void) {
  s_light_count++;
}

static void prv_run_main_task(void) {
  for (int i = 0; i < s_callback_count; i++) {
    s_callbacks[i](s_callback_data[i]);
  }
  s_callback_count = 0;
}

static void prv_ring(void) {
  phone_call_light_vibe(nullptr, phone_call_light_token());
}

static void prv_replace_call(void) {
  phone_call_light_stop();
  phone_call_light_start();
}

void test_phone_call_light__initialize(void) {
  s_accept = true;
  s_during_vibe = nullptr;
  s_callback_count = 0;
  s_light_count = 0;
  phone_call_light_start();
}

void test_phone_call_light__once_per_call_on_first_accepted_vibe(void) {
  s_accept = false;
  prv_ring();
  prv_run_main_task();
  cl_assert_equal_i(s_light_count, 0);

  s_accept = true;
  prv_ring();
  prv_ring();
  cl_assert_equal_i(s_light_count, 0);
  prv_run_main_task();
  prv_ring();
  prv_run_main_task();
  cl_assert_equal_i(s_light_count, 1);
}

void test_phone_call_light__stopped_before_delivery(void) {
  prv_ring();
  phone_call_light_stop();
  prv_run_main_task();
  prv_ring();
  prv_run_main_task();
  cl_assert_equal_i(s_light_count, 0);
}

void test_phone_call_light__stale_request_does_not_reach_new_call(void) {
  prv_ring();
  prv_replace_call();
  prv_run_main_task();
  cl_assert_equal_i(s_light_count, 0);

  s_during_vibe = prv_replace_call;
  prv_ring();
  prv_run_main_task();
  cl_assert_equal_i(s_light_count, 0);

  s_during_vibe = nullptr;
  prv_ring();
  prv_run_main_task();
  cl_assert_equal_i(s_light_count, 1);
}

void test_phone_call_light__call_replaced_before_vibe(void) {
  const uint32_t token = phone_call_light_token();
  prv_replace_call();
  phone_call_light_vibe(nullptr, token);
  prv_run_main_task();
  cl_assert_equal_i(s_light_count, 0);

  prv_ring();
  prv_run_main_task();
  cl_assert_equal_i(s_light_count, 1);
}
