/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdint.h>

#include <pebble/services/vibes/vibe_score.h>

//! Allow one light request for a call which starts ringing. KernelMain only.
void phone_call_light_start(void);

//! Disallow any light request not yet delivered. KernelMain only.
void phone_call_light_stop(void);

//! Identify the call which is ringing now, from any task. Take it before anything which can block.
uint32_t phone_call_light_token(void);

//! Play one ring from any task. If the motor accepts it, KernelMain lights the display, unless the
//! call identified by @p token has stopped or was already lit.
void phone_call_light_vibe(VibeScore *score, uint32_t token);
