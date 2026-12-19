#ifndef _I8042_H_
#define _I8042_H_

#include <lcom/lcf.h>

/* KBC ports */
#define KBC_DATA_PORT  0x60
#define KBC_STATUS_REG 0x64
#define KBC_CMD_REG    0x64

/* KBC status register bits */
#define KBC_OBF         BIT(0)
#define KBC_IBF         BIT(1)
#define KBC_AUX         BIT(5)
#define KBC_TIMEOUT_ERR BIT(6)
#define KBC_PARITY_ERR  BIT(7)

#define KBC_WRITE_TO_MOUSE 0xD4

/* IRQ lines */
#define IRQ_KEYBOARD 1
#define MOUSE_IRQ    12

/* Mouse responses */
#define MOUSE_ACK   0xFA
#define MOUSE_NACK  0xFE
#define MOUSE_ERROR 0xFC

/* Mouse commands */
#define MOUSE_DISABLE_DATA_REPORTING 0xF5
#define MOUSE_ENABLE_DATA_REPORTING  0xF4

#define MOUSE_PACKET_FIRST_BYTE BIT(3)

/* Keyboard */
#define BREAK_ESC  0x81
#define ENABLE_INT BIT(0)
#define KEY_UP_ARROW    0x48
#define KEY_DOWN_ARROW  0x50
#define KEY_ENTER       0x1C
#define KEY_ESC         0x01

#define KEY_LEFT_ARROW  0x4B
#define KEY_RIGHT_ARROW 0x4D
#define KEY_SPACE       0x39
#define KEY_W           0x11
#define KEY_A           0x1E
#define KEY_S           0x1F
#define KEY_D           0x20
/* Letter P (make code) */
#define KEY_P           0x19

/* KBC commands */
#define KBC_READ_CMD  0x20
#define KBC_WRITE_CMD 0x60

/* Retry / timing */
#define KBC_MAX_RETRIES        10
#define MOUSE_CMD_MAX_ATTEMPTS 5
#define KBC_DELAY_US           20000

#endif
