/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <applib/fonts/fonts.h>
#include <applib/graphics/framebuffer.h>
#include <applib/graphics/graphics.h>
#include <applib/graphics/utf8.h>
#include <clar.h>
#include <fake_pfs.h>
#include <fake_spi_flash.h>
#include <fixtures/load_test_resources.h>
#include <popups/phone_caller_layout.h>

// Sized as the call window's buffer.
#define BUFFER_LENGTH 257
// Content width of the call window on Round 2.
#define WIDTH 180

static GContext s_ctx;
static FrameBuffer s_fb;
static PhoneCallerNameStyle s_style;
static char s_text[BUFFER_LENGTH];

GContext *graphics_context_get_current_context(void) {
  return &s_ctx;
}

// The fonts of the system theme, and the call window's Round 2 geometry, per content size.
static void prv_use_medium(void) {
  s_style = (PhoneCallerNameStyle){
    fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD), fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD),
    false, WIDTH, 51
  };
}

static void prv_use_large(void) {
  s_style = (PhoneCallerNameStyle){
    fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD), fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD),
    true, WIDTH, 56
  };
}

static void prv_use_extra_large(void) {
  s_style = (PhoneCallerNameStyle){
    fonts_get_system_font(FONT_KEY_GOTHIC_36_BOLD), fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD),
    true, WIDTH, 56
  };
}

void test_phone_caller_layout__initialize(void) {
  framebuffer_init(&s_fb, &(GSize){PBL_DISPLAY_WIDTH, PBL_DISPLAY_HEIGHT});
  graphics_context_init(&s_ctx, &s_fb, GContextInitializationMode_App);

  fake_spi_flash_init(0, 0x1000000);
  fake_pfs_mount();
  pbl_fs_format("/");
  load_resource_fixture_in_flash(RESOURCES_FIXTURE_PATH, SYSTEM_RESOURCES_FIXTURE_NAME, false);
  resource_init();

  prv_use_large();
}

static PhoneCallerNameLayout prv_layout(const char *name) {
  return phone_layout_caller_name(&s_ctx, name, &s_style, s_text, BUFFER_LENGTH);
}

// Lay the chosen text out as the call window draws it: in the box, and after it widens.
static void prv_check_drawn_whole(PhoneCallerNameLayout layout) {
  const int16_t line_height = fonts_get_font_height(layout.font);
  const int16_t lines = strchr(s_text, '\n') ? 2 : 1;
  cl_assert(lines * line_height <= s_style.max_height);
  const int16_t widths[] = {WIDTH, 250};
  for (size_t i = 0; i < 2; i++) {
    const GSize drawn = graphics_text_layout_get_max_used_size(
        &s_ctx, s_text, layout.font, GRect(0, 0, widths[i], 1000), GTextOverflowModeWordWrap,
        GTextAlignmentCenter, nullptr);
    cl_assert_equal_i(drawn.h, lines * line_height);
    cl_assert(drawn.w <= WIDTH);
  }
}

static void prv_check_shown(const char *name, const char *shown, const char *font_key) {
  const PhoneCallerNameLayout layout = prv_layout(name);
  cl_assert_equal_s(s_text, shown);
  cl_assert(layout.font == fonts_get_system_font(font_key));
  prv_check_drawn_whole(layout);
}

void test_phone_caller_layout__short_name_on_one_line(void) {
  prv_use_medium();
  PhoneCallerNameLayout layout = prv_layout("Ann Lee");
  cl_assert_equal_i(layout.lines, 1);
  cl_assert(layout.fits_one_line);

  prv_use_large();
  layout = prv_layout("Ann Lee");
  cl_assert_equal_i(layout.lines, 2);
  cl_assert(layout.fits_one_line);
}

void test_phone_caller_layout__normal_font_on_two_lines(void) {
  prv_check_shown("Katharine Claire Montgomery", "Katharine Claire\nMontgomery",
                  FONT_KEY_GOTHIC_28_BOLD);
  prv_use_medium();
  prv_check_shown("Katharine Claire Montgomery", "Katharine Claire\nMontgomery",
                  FONT_KEY_GOTHIC_24_BOLD);
}

void test_phone_caller_layout__extra_large_uses_smaller_font_for_two_lines(void) {
  prv_use_extra_large();
  prv_check_shown("Katharine Montgomery", "Katharine\nMontgomery", FONT_KEY_GOTHIC_28_BOLD);
}

void test_phone_caller_layout__breaks_after_natural_hyphen(void) {
  prv_check_shown("Alexandria-Montgomery Li", "Alexandria-\nMontgomery Li",
                  FONT_KEY_GOTHIC_28_BOLD);
  prv_use_extra_large();
  prv_check_shown("Alexandria-Montgomery Li", "Alexandria-\nMontgomery Li",
                  FONT_KEY_GOTHIC_28_BOLD);
}

void test_phone_caller_layout__wrapped_descenders(void) {
  prv_check_shown("Gwyneth Pippa Quigley-Jyggy", "Gwyneth Pippa\nQuigley-Jyggy",
                  FONT_KEY_GOTHIC_28_BOLD);
}

void test_phone_caller_layout__ideographs_wrap_without_spaces(void) {
  // Twenty copies of one ideograph.
  char name[61] = "";
  for (int i = 0; i < 20; i++) {
    strcat(name, "\xe4\xb8\xad");
  }

  const PhoneCallerNameLayout layout = prv_layout(name);
  cl_assert(utf8_is_valid_string(s_text));
  cl_assert_equal_i(strlen(s_text), strlen(name) + 1);
  prv_check_drawn_whole(layout);
}

void test_phone_caller_layout__name_longer_than_32_bytes_in_full(void) {
  prv_check_shown("Aoife Ni Bhriain Mac an tSaoi Lee", "Aoife Ni Bhriain\nMac an tSaoi Lee",
                  FONT_KEY_GOTHIC_28_BOLD);
}

void test_phone_caller_layout__oversized_name_is_abbreviated(void) {
  prv_check_shown("Katharine Claire Elizabeth Margaret Berry Montgomery",
                  "Katharine C. E. M. B.\nM.", FONT_KEY_GOTHIC_28_BOLD);
}

void test_phone_caller_layout__one_letter_words_grow_in_place(void) {
  prv_layout("Ann B C D  \xc3\x89 Fitzgerald Montgomery Worthington Harrington G H I");
  cl_assert_equal_s(s_text, "Ann B. C. D. \xc3\x89. F. M.\nW. H. G. H. I.");
}

void test_phone_caller_layout__abbreviation_stays_within_the_buffer(void) {
  char name[BUFFER_LENGTH] = "Ann";
  while (strlen(name) + 2 < BUFFER_LENGTH) {
    strcat(name, " B");
  }

  // Exactly sized, so that writing past the end faults.
  char *destination = malloc(BUFFER_LENGTH);
  phone_layout_caller_name(&s_ctx, name, &s_style, destination, BUFFER_LENGTH);
  cl_assert(strlen(destination) < BUFFER_LENGTH);
  cl_assert(strlen(destination) + 3 >= BUFFER_LENGTH);
  cl_assert_equal_i(strncmp(destination, "Ann B. B.", 9), 0);
  cl_assert_equal_s(&destination[strlen(destination) - 3], " B.");
  free(destination);
}

void test_phone_caller_layout__initial_after_a_very_long_word_is_kept(void) {
  char name[BUFFER_LENGTH] = "Ann B C D ";
  memset(&name[10], 'X', 243);
  strcpy(&name[253], " Z");

  prv_check_shown(name, "Ann B. C. D. X. Z.", FONT_KEY_GOTHIC_28_BOLD);
}

void test_phone_caller_layout__word_too_wide_is_not_split(void) {
  prv_check_shown("Jo Wolfeschlegelsteinhausen", "Jo W.", FONT_KEY_GOTHIC_28_BOLD);
}

void test_phone_caller_layout__oversized_multibyte_name_stays_valid(void) {
  // An odd offset, so that the buffer ends in the middle of a letter.
  char name[3 * BUFFER_LENGTH] = "A";
  for (int i = 0; i < BUFFER_LENGTH; i++) {
    strcat(name, "\xc3\x89");
  }

  prv_layout(name);
  cl_assert(utf8_is_valid_string(s_text));
  cl_assert_equal_i(strlen(s_text), BUFFER_LENGTH - 2);
}

void test_phone_caller_layout__embedded_line_break(void) {
  const PhoneCallerNameLayout layout = prv_layout("Ann\nLee");
  cl_assert_equal_s(s_text, "Ann Lee");
  cl_assert(layout.fits_one_line);
}

void test_phone_caller_layout__breaks_at_other_spaces(void) {
  // An em space.
  prv_check_shown("Alexandria\xe2\x80\x83Montgomery Li", "Alexandria\nMontgomery Li",
                  FONT_KEY_GOTHIC_28_BOLD);
}

void test_phone_caller_layout__word_joiner_is_not_broken(void) {
  prv_check_shown("Katharine Alexandria-\xe2\x81\xa0Montgomery",
                  "Katharine\nAlexandria-\xe2\x81\xa0Montgomery", FONT_KEY_GOTHIC_24_BOLD);
}

void test_phone_caller_layout__malformed_bytes_are_dropped(void) {
  const char *names[] = {
    "Ann\xc3", "Ann \xc3", "A\xffnn",
    "\x80"
    "Ann",
    "Ann\xe2\x80"
  };
  for (size_t i = 0; i < 5; i++) {
    const PhoneCallerNameLayout layout = prv_layout(names[i]);
    cl_assert(utf8_is_valid_string(s_text));
    cl_assert_equal_i(strncmp(s_text, "Ann", 3), 0);
    cl_assert(layout.fits_one_line);
  }
}

void test_phone_caller_layout__line_break_is_a_space_when_abbreviating(void) {
  prv_check_shown("Jo\nWolfeschlegelsteinhausen", "Jo W.", FONT_KEY_GOTHIC_28_BOLD);
}
