/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <applib/graphics/gtypes.h>
#include <applib/graphics/text.h>

typedef struct {
  GFont name_font;
  GFont small_font;
  //! Short names get a two line box too.
  bool large;
  int16_t width;
  //! Height between the top of the name and the call status text.
  int16_t max_height;
} PhoneCallerNameStyle;

typedef struct {
  GFont font;
  //! Height of the text box, in lines.
  int lines;
  bool fits_one_line;
} PhoneCallerNameLayout;

//! Choose the text and font for a caller name, keeping it whole if it fits in at most two lines
//! without splitting a word, and abbreviating it otherwise. Wrapped text gets an explicit newline,
//! so that it stays put if the text box widens.
//! @param destination Receives the text to show.
//! @param length Size of @p destination, one byte more than the longest name to keep whole.
PhoneCallerNameLayout phone_layout_caller_name(GContext *ctx, const char *name,
                                               const PhoneCallerNameStyle *style, char *destination,
                                               size_t length);
