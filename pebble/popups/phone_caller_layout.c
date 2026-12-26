/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include "phone_caller_layout.h"

#include <string.h>

#include <applib/fonts/codepoint.h>
#include <applib/fonts/fonts.h>
#include <applib/graphics/text_layout_private.h>
#include <applib/graphics/utf8.h>

//! Larger than any name, in either direction.
#define UNBOUNDED 10000

//! Invalid text measures as empty, so it does not count as fitting.
static bool prv_fits_line(GContext *ctx, const char *text, GFont font, int16_t width) {
  const GSize size = graphics_text_layout_get_max_used_size(
      ctx, text, font, GRect(0, 0, UNBOUNDED, UNBOUNDED), GTextOverflowModeWordWrap,
      GTextAlignmentLeft, nullptr);
  return (size.h == fonts_get_font_height(font)) && (size.w <= width);
}

//! Split `text` into two lines which both fit, filling the first as far as possible. A line may end
//! at whatever the renderer treats as a space, after a hyphen, or on either side of an ideograph.
static bool prv_split(GContext *ctx, char *text, size_t length, GFont font, int16_t width) {
  const size_t size = strlen(text);
  for (size_t at = size; at-- > 1;) {
    if (((uint8_t)text[at] & 0xc0) == 0x80) {
      continue;
    }
    utf8_t *next;
    utf8_t *unused;
    const Codepoint codepoint = utf8_peek_codepoint((utf8_t *)&text[at], &next);
    const Codepoint previous =
        utf8_peek_codepoint(utf8_get_previous((utf8_t *)text, (utf8_t *)&text[at]), &unused);
    const bool is_space = (codepoint != HYPHEN_CODEPOINT) && codepoint_is_end_of_word(codepoint);
    const bool can_break = is_space || (previous == HYPHEN_CODEPOINT) ||
                           codepoint_is_ideograph(codepoint) || codepoint_is_ideograph(previous);
    if (!can_break || (codepoint == WORD_JOINER_CODEPOINT) || (previous == WORD_JOINER_CODEPOINT)) {
      continue;
    }
    // A space gives way to the line break, anything else moves after it.
    const size_t second = is_space ? (size_t)((char *)next - text) : at;
    const char replaced = text[at];
    text[at] = '\0';
    const bool fits = prv_fits_line(ctx, text, font, width);
    text[at] = replaced;
    if (!fits || !prv_fits_line(ctx, &text[second], font, width) ||
        (second == at && size + 2 > length)) {
      continue;
    }
    memmove(&text[at + 1], &text[second], size - second + 1);
    text[at] = '\n';
    return true;
  }
  return false;
}

static bool prv_choose(GContext *ctx, char *text, size_t length, const PhoneCallerNameStyle *style,
                       PhoneCallerNameLayout *layout) {
  const GFont fonts[] = {style->name_font, style->small_font};
  for (size_t i = 0; i < 2; i++) {
    const GFont font = fonts[i];
    if (prv_fits_line(ctx, text, font, style->width)) {
      *layout = (PhoneCallerNameLayout){font, style->large ? 2 : 1, true};
      return true;
    }
    if ((2 * fonts_get_font_height(font) <= style->max_height) &&
        prv_split(ctx, text, length, font, style->width)) {
      *layout = (PhoneCallerNameLayout){font, 2, false};
      return true;
    }
  }
  return false;
}

//! Read the next character of `name` which can be shown, skipping malformed bytes. Line breaks
//! read as spaces, as they are only chosen here.
//! @return Its size in bytes, or 0 at the end of the name.
static size_t prv_next_character(const char **name, char character[static 5]) {
  while (**name) {
    memset(character, 0, 5);
    for (size_t size = 1; size <= 4 && (*name)[size - 1]; size++) {
      character[size - 1] = (*name)[size - 1];
      if (utf8_is_valid_string(character)) {
        *name += size;
        if (character[0] == '\n' || character[0] == '\r') {
          character[0] = ' ';
        }
        return size;
      }
    }
    (*name)++;
  }
  return 0;
}

//! @return Whether the whole name fits.
static bool prv_normalize(const char *name, char *destination, size_t length) {
  char character[5];
  size_t used = 0;
  bool whole = true;
  for (size_t size; (size = prv_next_character(&name, character));) {
    if (used + size >= length) {
      whole = false;
      break;
    }
    memcpy(&destination[used], character, size);
    used += size;
  }
  destination[used] = '\0';
  return whole;
}

//! Like phone_format_caller_name(), keeping the first word and the initials of the others, for as
//! long as `length` allows.
static void prv_abbreviate(const char *name, char *destination, size_t length) {
  char character[5];
  size_t used = 0;
  bool in_first_word = true;
  bool at_word_start = false;
  for (size_t size; (size = prv_next_character(&name, character));) {
    if (character[0] == ' ') {
      in_first_word = false;
      at_word_start = true;
    } else if (in_first_word) {
      if (used + size >= length) {
        break;
      }
      memcpy(&destination[used], character, size);
      used += size;
    } else if (at_word_start) {
      // The space and the period around the initial.
      if (used + size + 2 >= length) {
        break;
      }
      destination[used++] = ' ';
      memcpy(&destination[used], character, size);
      used += size;
      destination[used++] = '.';
      at_word_start = false;
    }
  }
  destination[used] = '\0';
}

PhoneCallerNameLayout phone_layout_caller_name(GContext *ctx, const char *name,
                                               const PhoneCallerNameStyle *style, char *destination,
                                               size_t length) {
  PhoneCallerNameLayout layout;
  if (prv_normalize(name, destination, length) &&
      prv_choose(ctx, destination, length, style, &layout)) {
    return layout;
  }
  prv_abbreviate(name, destination, length);
  if (prv_choose(ctx, destination, length, style, &layout)) {
    return layout;
  }
  return (PhoneCallerNameLayout){style->small_font, 2, false};
}
