#include "mouse.h"
#include "../kbc/KBC.h"
#include "../kbc/i8042.h"
#include "../../utils/utils.h"

static int     mouse_hook_id           = MOUSE_IRQ;
static uint8_t mouse_bytes[3];
static uint8_t packet_index            = 0;
static uint8_t latest_byte             = 0;
static bool    latest_byte_valid       = false;

struct packet mouse_pkt;

int (mouse_subscribe_int)(uint8_t *bit_no) {
  if (bit_no == NULL) {
    return 1;
  }
  packet_index       = 0;
  latest_byte_valid  = false;
  *bit_no = (uint8_t) mouse_hook_id;
  if (sys_irqsetpolicy(MOUSE_IRQ, IRQ_REENABLE | IRQ_EXCLUSIVE, &mouse_hook_id) != OK) {
    return 1;
  }
  return 0;
}

int (mouse_unsubscribe_int)(void) {
  return sys_irqrmpolicy(&mouse_hook_id);
}

int (mouse_enable_stream_data_reporting)(void) {
  return mouse_send_command(MOUSE_ENABLE_DATA_REPORTING);
}

int (mouse_disable_stream_data_reporting)(void) {
  return mouse_send_command(MOUSE_DISABLE_DATA_REPORTING);
}

void (mouse_ih)(void) {
  uint8_t status = 0;
  uint8_t data   = 0;

  latest_byte_valid = false;

  if (util_sys_inb(KBC_STATUS_REG, &status) != 0) {
    return;
  }
  if ((status & KBC_OBF) == 0) {
    return;
  }
  if (util_sys_inb(KBC_DATA_PORT, &data) != 0) {
    return;
  }
  if ((status & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR)) != 0) {
    return;
  }
  if ((status & KBC_AUX) == 0) {
    return;
  }
  latest_byte       = data;
  latest_byte_valid = true;
}

bool (mouse_byte_ready)(void) {
  return latest_byte_valid;
}

uint8_t (mouse_get_byte)(void) {
  latest_byte_valid = false;
  return latest_byte;
}

bool (mouse_build_packet)(struct packet *pp, uint8_t byte) {
  if (pp == NULL) {
    return false;
  }
  if (packet_index == 0 && (byte & MOUSE_PACKET_FIRST_BYTE) == 0) {
    return false;
  }
  mouse_bytes[packet_index] = byte;
  packet_index++;

  if (packet_index < 3) {
    return false;
  }

  pp->bytes[0] = mouse_bytes[0];
  pp->bytes[1] = mouse_bytes[1];
  pp->bytes[2] = mouse_bytes[2];
  pp->lb       = mouse_bytes[0] & BIT(0);
  pp->rb       = mouse_bytes[0] & BIT(1);
  pp->mb       = mouse_bytes[0] & BIT(2);
  pp->x_ov     = mouse_bytes[0] & BIT(6);
  pp->y_ov     = mouse_bytes[0] & BIT(7);
  pp->delta_x  = (mouse_bytes[0] & BIT(4)) ? (int16_t)(mouse_bytes[1] | 0xFF00) : (int16_t) mouse_bytes[1];
  pp->delta_y  = (mouse_bytes[0] & BIT(5)) ? (int16_t)(mouse_bytes[2] | 0xFF00) : (int16_t) mouse_bytes[2];

  packet_index = 0;
  return true;
}
