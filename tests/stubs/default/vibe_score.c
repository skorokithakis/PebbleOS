/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/kernel/compiler.h>

#include <pebble/services/vibes/vibe_score.h>

PBL_WEAK VibeScore *vibe_score_create_with_resource_system(ResAppNum app_num,
                                                           uint32_t resource_id) {
  return nullptr;
}

PBL_WEAK bool vibe_score_do_vibe(VibeScore *score) {
  return false;
}

PBL_WEAK void vibe_score_destroy(VibeScore *score) {
}
