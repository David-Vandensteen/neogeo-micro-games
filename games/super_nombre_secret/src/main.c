/*
  Super Nombre Secret - Amstrad BASIC port to NeoGeo CD (C89)
  Description: Secret number guessing game, adapted for NeoGeo CD.
*/

#include "neocore.h"
#include <stdlib.h>


#define INPUT_DIGITS_LEN 2

typedef enum {
  STATUS_NONE = 0,
  STATUS_HIGHER = 1,
  STATUS_LOWER = 2,
  STATUS_FOUND = 3
} StatusHint;

static BOOL handle_status(StatusHint status, WORD attempts) {
  switch (status) {
    case STATUS_NONE:
      // Clear previous status message
      nc_log_info("            ");
      break;
    case STATUS_HIGHER:
      nc_log_info_line("It's higher!");
      break;
    case STATUS_LOWER:
      nc_log_info_line("It's lower!");
      break;
    case STATUS_FOUND:
      nc_log_info_line("Congratulations! Found in %d tries.", attempts);
      nc_log_info_line("Press START to play again.");
      // Wait for START to restart
      while (1) {
        nc_gpu_update();
        nc_joypad_update(0);
        if (nc_joypad_is_start(0)) {
          return true; // Restart game
        }
      }
      break;
    default:
      break;
  }
  return false;
}

static BOOL has_changed(const WORD *input_digits, const WORD *prev_digits, WORD len) {
  WORD i;
  for (i = 0; i < len; i++) {
    if (input_digits[i] != prev_digits[i]) {
      return true;
    }
  }

  return false;
}

static BOOL handle_joypad_input(WORD *input_pos, WORD *input_digits) {
  if (nc_joypad_is_left(0)) {
    *input_pos = (*input_pos + 1) % INPUT_DIGITS_LEN;
  }
  if (nc_joypad_is_right(0)) {
    *input_pos = (*input_pos + 1) % INPUT_DIGITS_LEN;
  }
  if (nc_joypad_is_up(0)) {
    input_digits[*input_pos] = (input_digits[*input_pos] + 1) % 10;
  }
  if (nc_joypad_is_down(0)) {
    input_digits[*input_pos] = (input_digits[*input_pos] + 9) % 10;
  }
  if (nc_joypad_is_start(0)) {
    return true;
  }

  return false;
}

static void init(void) {
  nc_log_init();
  nc_log_info_line("Secret Number Game");
  nc_log_next_line();
  nc_log_info_line("Guess the secret number");
  nc_log_info_line ("        between 1 and 100.");
  nc_log_next_line();
}

int main(void) {
  int secret = 0;
  int guess = 0;
  WORD attempts = 0;
  WORD input_pos = 0; // 0: tens, 1: units
  WORD input_digits[INPUT_DIGITS_LEN] = {0, 0};
  WORD i;
  StatusHint status = STATUS_NONE;

  // Edge mode: only one event per press
  nc_joypad_set_edge_mode(1);
  nc_log_init();

  nc_log_info_line("Press START to start the game.");

  while (1) {
    nc_gpu_update();
    nc_joypad_update(0);
    // Wait for START press to seed randomness with user timing
    if (nc_joypad_is_start(0)) {
      srand(nc_gpu_get_frame_number());
      nc_log_init();
      break;
    }
  }

  secret = (nc_math_random(100) + 1);

  init();

  while (1) {
    BOOL validated;
    static WORD prev_digits[INPUT_DIGITS_LEN] = {0, 0};
    nc_gpu_update();
    nc_joypad_update(0);

    validated = handle_joypad_input(&input_pos, input_digits);
    if (validated) {
      guess = input_digits[0] * 10 + input_digits[1];
      attempts++;
      for (i = 0; i < INPUT_DIGITS_LEN; i++) {
        prev_digits[i] = input_digits[i];
      }
      if (guess < secret) {
        status = STATUS_HIGHER;
      } else if (guess > secret) {
        status = STATUS_LOWER;
      } else {
        status = STATUS_FOUND;
      }
    }

    nc_log_set_position(0, 5);
    nc_log_info("Guess : ");
    for (i = 0; i < 2; i++) {
      if (i == input_pos) {
        nc_log_info("[%d]", input_digits[i]);
      } else {
        nc_log_info(" %d ", input_digits[i]);
      }
    }

    nc_log_next_line();
    if (has_changed(input_digits, prev_digits, INPUT_DIGITS_LEN)) {
      status = STATUS_NONE;
    } 
    if (handle_status(status, attempts)) {
      // Restart game
      attempts = 0;
      input_pos = 0;
      input_digits[0] = 0;
      input_digits[1] = 0;
      status = STATUS_NONE;
      // Generate new secret
      secret = (nc_math_random(100) + 1);
      init();
    }
  }

  return 0;
}
