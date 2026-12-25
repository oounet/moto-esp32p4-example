#pragma once
#include <assert.h>
#define ESP_ERROR_CHECK(x) assert((x) == ESP_OK)
void esp_restart(void);
