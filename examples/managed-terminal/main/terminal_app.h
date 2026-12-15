#ifndef CUSTOMER_TERMINAL_APP_H
#define CUSTOMER_TERMINAL_APP_H
#include <moto_freertos/terminal.h>

/* One application task owns startup, event consumption and shutdown.
 * Initialize storage first; pass an empty handle to start. Even on failure,
 * a non-NULL handle remains caller-owned and must be passed to stop. */
moto_result customer_terminal_start(moto_terminal **terminal);
void customer_clear_receipts(void);
moto_result customer_terminal_step(moto_terminal *terminal);
/* Quiesces BSP producers; AGAIN retains the handle for the next stop attempt.
 * Driver send/close contexts remain valid until destruction succeeds. */
moto_result customer_terminal_stop(moto_terminal **terminal);
#endif
