/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "phone_call_light.h"

#include <kernel/event_loop.h>
#include <pebble/services/light.h>

#define NO_CALL 0

static uint32_t s_last_call;
// Written only by KernelMain, but read by whichever task rings.
static _Atomic uint32_t s_eligible_call;

static void prv_light(void *call) {
  if ((uintptr_t)call == s_eligible_call) {
    s_eligible_call = NO_CALL;
    light_enable_interaction();
  }
}

void phone_call_light_start(void) {
  s_eligible_call = ++s_last_call;
}

void phone_call_light_stop(void) {
  s_eligible_call = NO_CALL;
}

uint32_t phone_call_light_token(void) {
  return s_eligible_call;
}

void phone_call_light_vibe(VibeScore *score, uint32_t token) {
  if (vibe_score_do_vibe(score) && token != NO_CALL) {
    launcher_task_add_callback(prv_light, (void *)(uintptr_t)token);
  }
}
