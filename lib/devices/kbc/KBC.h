#ifndef _KBC_H_
#define _KBC_H_

#include <lcom/lcf.h>
#include "i8042.h"

int (kbc_write_command)(uint8_t cmd);
int (mouse_send_command)(uint8_t cmd);

#endif
