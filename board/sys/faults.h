#ifndef BOARD_SYS_FAULTS_H
#define BOARD_SYS_FAULTS_H

#include "board/sys/sys.h"

uint8_t fault_status = FAULT_STATUS_NONE;
uint32_t faults = 0U;

void fault_occurred(uint32_t fault) {
  bool new_fault = false;
  const bool permanent = (PERMANENT_FAULTS & fault) != 0U;
  ENTER_CRITICAL();
  if ((faults & fault) == 0U) {
    new_fault = true;
    fault_status = permanent ? FAULT_STATUS_PERMANENT :
                   (fault_status == FAULT_STATUS_PERMANENT ? FAULT_STATUS_PERMANENT : FAULT_STATUS_TEMPORARY);
  }
  faults |= fault;
  EXIT_CRITICAL();

  if (new_fault) {
    print(permanent ? "Permanent fault occurred: 0x" : "Temporary fault occurred: 0x"); puth(fault); print("\n");
    if (permanent) {
      fault_safe_state();
    }
  }
}

#define FAULT_SITES 32U

// printed once per call site
void fault_occurred_at(uint32_t fault, uint32_t value, const char *site) {
  static const char *sites[FAULT_SITES];
  static uint8_t site_cnt = 0U;
  bool seen = false;
  for (uint8_t i = 0U; i < site_cnt; i++) {
    seen = seen || (sites[i] == site);
  }
  if (!seen && (site_cnt < FAULT_SITES)) {
    sites[site_cnt] = site;
    site_cnt++;
    print("Fault 0x"); puth(fault); print(" at "); print(site); print(" value 0x"); puth(value); print("\n");
  }
  fault_occurred(fault);
}

void fault_recovered(uint32_t fault) {
  const bool permanent = (PERMANENT_FAULTS & fault) != 0U;
  ENTER_CRITICAL();
  if (!permanent) {
    faults &= ~fault;
  }
  EXIT_CRITICAL();
  if (permanent) {
    print("Cannot recover from a permanent fault!\n");
  }
}

bool fault_recovered_if_only(uint32_t recoverable_faults) {
  bool recovered = false;
  ENTER_CRITICAL();
  if ((fault_status == FAULT_STATUS_TEMPORARY) && ((faults & recoverable_faults) != 0U) &&
      ((faults & ~recoverable_faults) == 0U)) {
    faults &= ~recoverable_faults;
    if (faults == 0U) {
      fault_status = FAULT_STATUS_NONE;
    }
    recovered = true;
  }
  EXIT_CRITICAL();
  return recovered;
}

#endif  // BOARD_SYS_FAULTS_H
