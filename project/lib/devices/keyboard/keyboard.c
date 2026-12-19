#include "keyboard.h"
#include "../kbc/KBC.h"
#include "../../utils/utils.h"

uint8_t scancode        = 0;
static int keyboard_hook_id = 1;

int (keyboard_subscribe_interrupts)(uint8_t *bit_no) {
  if (bit_no == NULL) {
    return 1;
  }
  *bit_no = keyboard_hook_id;
  if (sys_irqsetpolicy(IRQ_KEYBOARD, IRQ_REENABLE | IRQ_EXCLUSIVE, &keyboard_hook_id) != OK) {
    return 1;
  }
  return 0;
}

int (keyboard_unsubscribe_interrupts)(void) {
  return sys_irqrmpolicy(&keyboard_hook_id);
}

void (kbc_ih)(void) {
  uint8_t status = 0;
  if (util_sys_inb(KBC_STATUS_REG, &status) != 0) {
    return;
  }
  if ((status & KBC_OBF) == 0) {
    return;
  }
  if (util_sys_inb(KBC_DATA_PORT, &scancode) != 0) {
    return;
  }
}
