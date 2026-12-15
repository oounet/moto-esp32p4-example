#include "terminal_app.h"
#include <nvs_flash.h>
#include <stdio.h>

void app_main(void) {
    /* Storage failure must not erase provisioned License/owner data. */
    if (nvs_flash_init() != ESP_OK) {
        puts("NVS initialization failed; preserve provisioned data");
        return;
    }
    static moto_terminal *terminal;
    moto_result rc = customer_terminal_start(&terminal);
    if (rc == MOTO_OK) {
        do {
            rc = customer_terminal_step(terminal);
        } while (rc == MOTO_OK || rc == MOTO_AGAIN);
    }
    printf("Terminal stopped: %s\n", moto_terminal_result_name(rc));
    do {
        rc = customer_terminal_stop(&terminal);
    } while (rc == MOTO_AGAIN);
    if (rc != MOTO_OK)
        printf("Terminal cleanup incomplete: %s\n", moto_terminal_result_name(rc));
}
