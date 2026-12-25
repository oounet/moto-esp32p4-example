#pragma once
#include "moto/ota_update.h"

bool terminal_ota_init(const moto_license *, const char *hardware, const char *version);
moto_ota_port terminal_ota_port(void);
bool terminal_ota_boot(bool healthy);
void terminal_ota_reject_trial(void);
void terminal_ota_poll(void);
