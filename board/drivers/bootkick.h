#ifndef BOARD_DRIVERS_BOOTKICK_H
#define BOARD_DRIVERS_BOOTKICK_H

#include "board/drivers/drivers.h"

bool bootkick_reset_triggered = false;

#if defined(PANDA_KA2_USE_LDO)

// KA2 Kedua: bootkick presses the RK806 power key; keep each press bounded.
void bootkick_tick(bool ignition_line, bool ignition_can, bool recent_heartbeat) {
  static bool bootkick_ign_line_prev = false;
  static bool bootkick_ign_can_prev = false;
  static bool bootkick_inputs_initialised = false;
  static BootState boot_state = BOOT_BOOTKICK;
  static uint8_t bootkick_harness_status_prev = HARNESS_STATUS_NC;
  static uint8_t boot_counter = 0U;
  static uint8_t bootkick_ticks_remaining = 2U;
  static bool bootkick_pending = false;

  const uint8_t harness_status = harness.status;
  const bool harness_inserted = bootkick_inputs_initialised &&
                               (harness_status != bootkick_harness_status_prev) && (harness_status != HARNESS_STATUS_NC);
  // Baseline ignition and harness inputs before detecting bootkick edges.
  const bool ignition_rising = bootkick_inputs_initialised &&
                               ((ignition_line && !bootkick_ign_line_prev) || (ignition_can && !bootkick_ign_can_prev));
  const bool bootkick_event = ignition_rising || harness_inserted;
  bootkick_pending = !recent_heartbeat && (bootkick_pending || bootkick_event);
  boot_counter = (boot_counter < UINT8_MAX) ? (uint8_t)(boot_counter + 1U) : UINT8_MAX;

  if (recent_heartbeat) {
    // release the power key as soon as openpilot responds
    boot_state = BOOT_STANDBY;
    bootkick_ticks_remaining = 0U;
    bootkick_pending = false;
  } else if (bootkick_pending && (boot_counter > 25U)) {
    // service a wake event after the startup guard has elapsed
    boot_state = BOOT_BOOTKICK;
    bootkick_ticks_remaining = 2U;
    bootkick_pending = false;
  } else if (bootkick_ticks_remaining > 0U) {
    // startup begins with a one-second press; later presses last at most two seconds
    bootkick_ticks_remaining--;
    if (bootkick_ticks_remaining == 0U) {
      boot_state = BOOT_STANDBY;
    }
  }

  bootkick_ign_line_prev = ignition_line;
  bootkick_ign_can_prev = ignition_can;
  bootkick_inputs_initialised = true;
  bootkick_harness_status_prev = harness_status;
  current_board->set_bootkick(boot_state);
}

#else

// comma cuatro / tres: SOM QDL recovery bootkick
void bootkick_tick(bool ignition, bool recent_heartbeat) {
  static uint8_t waiting_to_boot_countdown = 0;
  static uint8_t boot_reset_countdown = 0;
  static uint8_t bootkick_harness_status_prev = HARNESS_STATUS_NC;
  static bool bootkick_ign_prev = false;
  static BootState boot_state = BOOT_BOOTKICK;
  BootState boot_state_prev = boot_state;
  const bool harness_inserted = (harness.status != bootkick_harness_status_prev) && (harness.status != HARNESS_STATUS_NC);

  if ((ignition && !bootkick_ign_prev) || harness_inserted) {
    boot_state = BOOT_BOOTKICK;
  } else if (recent_heartbeat) {
    boot_state = BOOT_STANDBY;
  } else {
  }

  if (!bootkick_reset_triggered && (boot_state == BOOT_BOOTKICK) && (boot_state_prev == BOOT_STANDBY)) {
    waiting_to_boot_countdown = 20U;
  }
  if (waiting_to_boot_countdown > 0U) {
    if (current_board->read_som_gpio() || (boot_state != BOOT_BOOTKICK)) {
      waiting_to_boot_countdown = 0U;
    } else {
      if (waiting_to_boot_countdown == 1U) {
        boot_reset_countdown = 5U;
      }
    }
  }

  if (boot_reset_countdown > 0U) {
    boot_state = BOOT_RESET;
    bootkick_reset_triggered = true;
  } else {
    if (boot_state == BOOT_RESET) {
      boot_state = BOOT_BOOTKICK;
    }
  }

  bootkick_ign_prev = ignition;
  bootkick_harness_status_prev = harness.status;
  if (waiting_to_boot_countdown > 0U) {
    waiting_to_boot_countdown--;
  }
  if (boot_reset_countdown > 0U) {
    boot_reset_countdown--;
  }
  current_board->set_bootkick(boot_state);
}

#endif

#endif  // BOARD_DRIVERS_BOOTKICK_H