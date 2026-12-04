#include "psu_app.h"
#include "psu_limits.h"
#include <assert.h>
#include <stdio.h>

static uint32_t get32(const uint8_t *p)
{
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/* Returns the current carried by the newest queued G4 LIMITS command. */
static uint32_t sent_limit_ma(uint32_t *mv)
{
  uint8_t f[120];
  int n;
  uint32_t ma = 0xFFFFFFFFu;
  while ((n = g4_pop_frame(psu_g4(), f, sizeof(f), 1)) > 0)
    if (f[3] == 1 && n == 15) { *mv = get32(f + 5); ma = get32(f + 9); }
  return ma;
}

int main(void)
{
  assert(psu_clamp_current_for_voltage(25000, 5000) == 5000);
  assert(psu_clamp_current_for_voltage(25001, 5000) == 4000);
  assert(psu_clamp_current_for_voltage(30000, 4500) == 4000);
  assert(psu_clamp_current_for_voltage(30000, 3000) == 3000);
  assert(psu_clamp_current_for_voltage(0, 5000) == 5000);
  puts("PASS current range: <=25 V keeps 5 A, >25 V caps at 4 A, lower requests pass unchanged");

  PsuSnapshot s;
  uint32_t mv = 0;
  psu_app_init();
  assert(psu_app_set_limits(30000, 5000, PSU_SRC_LCD));
  psu_snapshot(&s);
  assert(s.requested_mv == 30000 && s.requested_ma == 4000);
  assert(sent_limit_ma(&mv) == 4000 && mv == 30000);
  psu_app_init(); /* fresh transport: the first SET is still awaiting its ACK */
  assert(psu_app_set_limits(25000, 5000, PSU_SRC_LCD));
  psu_snapshot(&s);
  assert(s.requested_mv == 25000 && s.requested_ma == 5000);
  assert(sent_limit_ma(&mv) == 5000 && mv == 25000);
  puts("PASS set_limits: 30 V / 5 A is clamped to 4 A for the snapshot and the G4 command; 25 V / 5 A stays 5 A");
  return 0;
}
