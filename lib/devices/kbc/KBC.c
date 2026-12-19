#include "KBC.h"
#include "../../utils/utils.h"

int (kbc_write_command)(uint8_t cmd) {
  uint8_t status = 0;

  for (int i = 0; i < KBC_MAX_RETRIES; i++) {
    if (util_sys_inb(KBC_STATUS_REG, &status) != 0) {
      return 1;
    }
    if ((status & KBC_IBF) == 0) {
      return sys_outb(KBC_CMD_REG, cmd);
    }
    tickdelay(micros_to_ticks(KBC_DELAY_US));
  }
  return 1;
}

static int (kbc_write_argument)(uint8_t arg) {
  uint8_t status = 0;

  for (int i = 0; i < KBC_MAX_RETRIES; i++) {
    if (util_sys_inb(KBC_STATUS_REG, &status) != 0) {
      return 1;
    }
    if ((status & KBC_IBF) == 0) {
      return sys_outb(KBC_DATA_PORT, arg);
    }
    tickdelay(micros_to_ticks(KBC_DELAY_US));
  }
  return 1;
}

static int (kbc_read_mouse_byte)(uint8_t *byte) {
  if (byte == NULL) {
    return 1;
  }
  uint8_t status = 0;
  uint8_t data   = 0;

  for (int i = 0; i < KBC_MAX_RETRIES; i++) {
    if (util_sys_inb(KBC_STATUS_REG, &status) != 0) {
      return 1;
    }
    if (status & KBC_OBF) {
      if (util_sys_inb(KBC_DATA_PORT, &data) != 0) {
        return 1;
      }
      if ((status & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR)) != 0) {
        return 1;
      }
      if ((status & KBC_AUX) == 0) {
        return 1;
      }
      *byte = data;
      return 0;
    }
    tickdelay(micros_to_ticks(KBC_DELAY_US));
  }
  return 1;
}

int (mouse_send_command)(uint8_t cmd) {
  uint8_t response = 0;

  for (int attempt = 0; attempt < MOUSE_CMD_MAX_ATTEMPTS; attempt++) {
    if (kbc_write_command(KBC_WRITE_TO_MOUSE) != OK) {
      return 1;
    }
    if (kbc_write_argument(cmd) != OK) {
      return 1;
    }
    if (kbc_read_mouse_byte(&response) != 0) {
      continue;
    }
    if (response == MOUSE_ACK) {
      return 0;
    }
    if (response == MOUSE_NACK || response == MOUSE_ERROR) {
      continue;
    }
    return 1;
  }
  return 1;
}
