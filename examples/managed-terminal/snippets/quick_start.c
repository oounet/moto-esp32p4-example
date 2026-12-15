#include "../main/board_driver.h"
#include "../main/terminal_app.h"
#include <stdio.h>

/* This is the startup used by main.c, not a second terminal instance. */
moto_result customer_terminal_start(moto_terminal **out) {
    moto_terminal_config config;
    moto_terminal_config_init(&config);
    board_fill_port(&config.port);
    config.network = board_network_port();
    config.hardware_revision = "YOUR-BOARD-REV";
    config.firmware_version = "1.0.0";
    config.width = 1024;
    config.height = 600; /* Replace with actual LCD dimensions. */
#if MOTO_DEMO_MJPEG
    config.mjpeg = (moto_terminal_video_limit){.enabled = true, .fps = 13, .bitrate = 12000000};
#endif
    /* Optional ports belong here, after their BSP implementations are ready:
     * config.advertising = board_advertising_port();
     * config.bulk = board_bulk_port();
     * config.wifi_advertising = true; */
    moto_terminal_error error;
    moto_result rc = moto_terminal_create(&config, out, &error);
    if (rc != MOTO_OK) {
        printf("SDK %s: %s (%s)\n", moto_terminal_stage_name(error.stage), error.detail,
               moto_terminal_result_name(error.code));
        return rc;
    }
    /* Configure optional audio/mirror here, before start; propagate setup errors. */
    rc = moto_terminal_start(*out);
    if (rc == MOTO_OK && board_start_connection(*out) != 0)
        rc = MOTO_IO;
    return rc; /* The caller cleans up *out after any failure. */
}

moto_result customer_terminal_stop(moto_terminal **terminal) {
    if (!*terminal)
        return MOTO_OK;
    /* These BSP operations join their workers and are safe to repeat. */
    customer_clear_receipts();
    board_stop_video();
    board_stop_bulk();
    board_stop_connection();
    board_clear_pin();
    moto_result rc = moto_terminal_stop(*terminal, 1000);
    if (rc != MOTO_OK)
        return rc;
    rc = moto_terminal_destroy(*terminal);
    if (rc == MOTO_OK)
        *terminal = NULL;
    return rc;
}
