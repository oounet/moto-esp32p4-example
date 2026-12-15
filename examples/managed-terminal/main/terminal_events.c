#include "terminal_app.h"
#include "board_driver.h"
#include <stdio.h>
#include <string.h>

/* Single consumer. Keep only the data needed to retry a completion, never
 * execute hardware again. Space for 16 control slots, one AP and one decoder. */
typedef struct {
    uint64_t session, request, connection, deadline;
    uint32_t kind, purpose;
    bool success;
} receipt;
static receipt waiting[18];
static unsigned count;
static moto_terminal_hotspot hotspot;
static char task[65];

static void clear_hotspot(void) {
    volatile unsigned char *p = (volatile unsigned char *)&hotspot;
    for (size_t i = 0; i < sizeof hotspot; ++i) p[i] = 0;
    memset(task, 0, sizeof task);
}
void customer_clear_receipts(void) {
    count = 0;
    clear_hotspot();
}
static void cancel(uint32_t kind) {
    unsigned keep = 0;
    for (unsigned i = 0; i < count; ++i)
        if (waiting[i].kind != kind) waiting[keep++] = waiting[i];
    count = keep;
    if (kind == MOTO_EVENT_WIFI) clear_hotspot();
}
static moto_result submit(moto_terminal *t, const moto_terminal_event *e, bool success) {
    moto_result rc;
    if (e->kind == MOTO_EVENT_WIFI && success) {
        rc = e->data.wifi.purpose ? moto_terminal_bulk_ready(t, e, &hotspot)
                                  : moto_terminal_wifi_ready(t, e, &hotspot);
        if (rc != MOTO_FULL) {
            clear_hotspot();
            if (rc != MOTO_OK && e->data.wifi.purpose) board_stop_bulk();
        }
    } else {
        rc = moto_terminal_complete(t, e, success ? MOTO_SUCCEEDED : MOTO_FAILED, success ? 0 : 1);
        if (rc != MOTO_OK && rc != MOTO_FULL && e->kind == MOTO_EVENT_STREAM_PREPARE)
            board_stop_video();
    }
    return rc;
}
static moto_result complete(moto_terminal *t, const moto_terminal_event *e, bool success) {
    if (submit(t, e, success) != MOTO_FULL) return MOTO_OK;
    if (count == sizeof waiting / sizeof waiting[0]) return MOTO_FULL; /* fail closed */
    waiting[count++] = (receipt){e->session, e->request, e->connection, e->deadline_ms, e->kind,
                                 e->kind == MOTO_EVENT_WIFI ? e->data.wifi.purpose : 0, success};
    return MOTO_OK;
}
moto_result customer_terminal_step(moto_terminal *t) {
    moto_terminal_event e;
    /* One retry per step. Continue draining CLOSED, STOP and other events. */
    if (count) {
        receipt r = waiting[0];
        e = (moto_terminal_event){.session=r.session, .request=r.request, .connection=r.connection,
                                  .deadline_ms=r.deadline, .kind=r.kind};
        if (r.kind == MOTO_EVENT_WIFI) {
            e.data.wifi.purpose = r.purpose;
            memcpy(e.data.wifi.task, task, sizeof task);
        }
        if (submit(t, &e, r.success) != MOTO_FULL) {
            --count;
            memmove(waiting, waiting+1, count * sizeof *waiting);
        }
    }
    moto_result rc = moto_terminal_next_event(t, &e, count ? 10 : 100);
    if (rc != MOTO_OK) return rc;
    switch (e.kind) {
    case MOTO_EVENT_PAIRING_PIN:
        board_show_pin(e.value, e.target);
        break;
    case MOTO_EVENT_PAIRING_CLEARED:
        board_clear_pin();
        break;
    case MOTO_EVENT_PHONE_STATE:
        board_theme(e.data.phone.theme);
        break;
    case MOTO_EVENT_WIFI: {
        cancel(MOTO_EVENT_WIFI);
        bool ready = (e.data.wifi.purpose == 0 ? board_start_hotspot(&hotspot)
                                               : board_start_bulk_hotspot(&e, &hotspot)) == 0;
        if (!ready) {
            clear_hotspot();
            if (e.data.wifi.purpose) board_stop_bulk();
        } else memcpy(task, e.data.wifi.task, sizeof task);
        return complete(t, &e, ready);
    }
    case MOTO_EVENT_STREAM_PREPARE:
        cancel(MOTO_EVENT_STREAM_PREPARE);
        return complete(t, &e, board_prepare_video(t, &e) == 0);
    case MOTO_EVENT_STREAM_START:
        board_start_video(&e);
        break;
    case MOTO_EVENT_STREAM_STOP:
    case MOTO_EVENT_NAV_END:
        cancel(MOTO_EVENT_STREAM_PREPARE);
        board_stop_video();
        break;
    case MOTO_EVENT_WIFI_STOP:
        cancel(MOTO_EVENT_WIFI);
        board_stop_bulk(); /* Keep AP/discovery/control listener alive. */
        break;
    case MOTO_EVENT_CLOSED:
        customer_clear_receipts();
        board_stop_bulk();
        board_stop_video();
        board_clear_pin();
        /* Keep AP/discovery/control listener alive for the next session. */
        break;
    case MOTO_EVENT_VEHICLE_COMMAND:
        /* This demo has no CAN/GPIO control implementation: report real failure. */
        return complete(t, &e, false);
    case MOTO_TERMINAL_EVENT_ERROR:
        printf("SDK %s: %s\n", moto_terminal_stage_name(e.data.error.stage),
               moto_terminal_result_name(e.data.error.code));
        break;
    default:
        break;
    }
    return MOTO_OK;
}
