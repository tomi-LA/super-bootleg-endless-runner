#ifndef _RTC_H_
#define _RTC_H_

#include <stdint.h>

#define RTC_ADDR_REG  0x70
#define RTC_DATA_REG  0x71

#define RTC_SEC    0x00
#define RTC_MIN    0x02
#define RTC_HOUR   0x04
#define RTC_MDAY   0x07
#define RTC_MONTH  0x08
#define RTC_YEAR   0x09
#define RTC_REG_A  0x0A
#define RTC_REG_B  0x0B

#define RTC_UIP    BIT(7)  /* Update In Progress (register A) */
#define RTC_24H    BIT(1)  /* 24-hour mode (register B) */
#define RTC_BIN    BIT(2)  /* Binary mode — if clear, values are BCD (register B) */

int rtc_read_time(uint8_t *hours, uint8_t *minutes, uint8_t *seconds);
int rtc_read_date(uint8_t *year, uint8_t *month, uint8_t *day);

#endif
