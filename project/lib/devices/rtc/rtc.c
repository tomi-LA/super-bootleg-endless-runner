#include <lcom/lcf.h>
#include "rtc.h"
#include "../../utils/utils.h"

static int rtc_read_reg(uint8_t reg, uint8_t *val) {
  if (sys_outb(RTC_ADDR_REG, reg) != OK) return 1;
  return util_sys_inb(RTC_DATA_REG, val);
}

static int rtc_wait_ready(void) {
  uint8_t a;
  for (int i = 0; i < 100; i++) {
    if (rtc_read_reg(RTC_REG_A, &a) != 0) return 1;
    if (!(a & RTC_UIP)) return 0;
    tickdelay(micros_to_ticks(100));
  }
  return 1;
}

static uint8_t bcd_to_bin(uint8_t bcd) {
  return ((bcd >> 4) & 0x0F) * 10 + (bcd & 0x0F);
}

int rtc_read_time(uint8_t *hours, uint8_t *minutes, uint8_t *seconds) {
  if (hours == NULL || minutes == NULL || seconds == NULL) return 1;
  if (rtc_wait_ready() != 0) return 1;

  uint8_t h, m, s, regb;
  if (rtc_read_reg(RTC_HOUR,  &h)    != 0) return 1;
  if (rtc_read_reg(RTC_MIN,   &m)    != 0) return 1;
  if (rtc_read_reg(RTC_SEC,   &s)    != 0) return 1;
  if (rtc_read_reg(RTC_REG_B, &regb) != 0) return 1;

  if (!(regb & RTC_BIN)) {
    h = bcd_to_bin(h);
    m = bcd_to_bin(m);
    s = bcd_to_bin(s);
  }

  *hours = h; *minutes = m; *seconds = s;
  return 0;
}

int rtc_read_date(uint8_t *year, uint8_t *month, uint8_t *day) {
  if (year == NULL || month == NULL || day == NULL) return 1;
  if (rtc_wait_ready() != 0) return 1;

  uint8_t y, mo, d, regb;
  if (rtc_read_reg(RTC_YEAR,  &y)    != 0) return 1;
  if (rtc_read_reg(RTC_MONTH, &mo)   != 0) return 1;
  if (rtc_read_reg(RTC_MDAY,  &d)    != 0) return 1;
  if (rtc_read_reg(RTC_REG_B, &regb) != 0) return 1;

  if (!(regb & RTC_BIN)) {
    y  = bcd_to_bin(y);
    mo = bcd_to_bin(mo);
    d  = bcd_to_bin(d);
  }

  *year = y; *month = mo; *day = d;
  return 0;
}
