/* Exercise the actual IDF adapter without a board or private SDK sources. */
#include "terminal_ota.h"
#include "moto/sdk.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_timer.h"
#include <string.h>

static const esp_partition_t a = {0x10000, 65536, 4096}, b = {0x20000, 65536, 4096};
static const esp_partition_t *boot = &a;
static esp_ota_img_states_t current = ESP_OTA_IMG_VALID, other = ESP_OTA_IMG_UNDEFINED;
static esp_app_desc_t app = {"1.0.0", "panel"}, next = {"2.0.0", "panel"};
static moto_ota_storage io;
static int confirms, rollbacks, erases, reboots, reports, read_error, save_error;
static bool pending, measured;
static int64_t now;
static enum moto_ota_phase reported;
struct moto_ota_update { int unused; };
static moto_ota_update instance;
static uint8_t slot[65536];

const esp_partition_t *esp_ota_get_running_partition(void) { return &a; }
const esp_partition_t *esp_ota_get_boot_partition(void) { return boot; }
const esp_partition_t *esp_ota_get_next_update_partition(const esp_partition_t *p) {
    assert(!p); return &b;
}
const esp_app_desc_t *esp_app_get_description(void) { return &app; }
esp_err_t esp_ota_get_partition_description(const esp_partition_t *p, esp_app_desc_t *out) {
    assert(p == &b); *out = next; return ESP_OK;
}
esp_err_t esp_ota_get_state_partition(const esp_partition_t *p, esp_ota_img_states_t *out) {
    if (read_error) return -1;
    *out = p == &a ? current : other; return ESP_OK;
}
esp_err_t esp_ota_mark_app_valid_cancel_rollback(void) {
    assert(measured && current == ESP_OTA_IMG_PENDING_VERIFY);
    ++confirms; current = ESP_OTA_IMG_VALID; return ESP_OK;
}
esp_err_t esp_ota_mark_app_invalid_rollback_and_reboot(void) { ++rollbacks; return ESP_OK; }
esp_err_t esp_ota_begin(const esp_partition_t *p, size_t n, esp_ota_handle_t *h) {
    assert(p == &b && n == OTA_WITH_SEQUENTIAL_WRITES); *h = 42; return ESP_OK;
}
esp_err_t esp_ota_abort(esp_ota_handle_t h) { assert(h == 42); return ESP_OK; }
esp_err_t esp_ota_set_boot_partition(const esp_partition_t *p) { boot = p; return ESP_OK; }
int64_t esp_timer_get_time(void) { return now; }
void esp_restart(void) { ++reboots; }
esp_err_t esp_partition_erase_range(const esp_partition_t *p, size_t off, size_t n) {
    assert(p == &b && n == 4096 && off % n == 0 && off + n <= sizeof slot);
    ++erases; memset(slot + off, 0xff, n); return ESP_OK;
}
esp_err_t esp_partition_write(const esp_partition_t *p, size_t off, const void *buf, size_t n) {
    assert(p == &b && off + n <= sizeof slot); memcpy(slot + off, buf, n); return ESP_OK;
}
esp_err_t esp_partition_read(const esp_partition_t *p, size_t off, void *buf, size_t n) {
    assert(p == &b && off + n <= sizeof slot); memcpy(buf, slot + off, n); return ESP_OK;
}
esp_err_t nvs_open(const char *key, int mode, nvs_handle_t *h) {
    assert(!strcmp(key, "moto_ota") && mode == NVS_READWRITE); *h = 1; return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t h, const char *k, void *buf, size_t *n) {
    (void)buf; assert(h == 1 && !strcmp(k,"progress") && *n == MOTO_OTA_RECORD_SIZE);
    return read_error ? -1 : ESP_ERR_NVS_NOT_FOUND;
}
esp_err_t nvs_set_blob(nvs_handle_t h, const char *k, const void *buf, size_t n) {
    assert(h == 1 && !strcmp(k,"progress") && buf && n == MOTO_OTA_RECORD_SIZE); return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t h) { assert(h == 1); return save_error; }

moto_ota_update *moto_ota_update_create(const moto_ota_storage *s, const moto_license *l,
                                        const char *hw, const char *ver) {
    assert(l && hw && ver); io = *s; return &instance;
}
bool moto_ota_update_pending(const moto_ota_update *u) { return u && pending; }
int moto_ota_update_check_running(moto_ota_update *u) {
    assert(u == &instance); return measured ? MOTO_OK : MOTO_AUTH;
}
moto_ota_port moto_ota_update_port(moto_ota_update *u) { return (moto_ota_port){.user=u}; }
int moto_ota_snapshot(const moto_ota_port *port, moto_ota_state *s) {
    assert(port->user == &instance); strcpy(s->target_version,"2.0.0"); return MOTO_OK;
}
int moto_ota_update_boot(moto_ota_update *u, enum moto_ota_phase result) {
    assert(u == &instance && pending && current == ESP_OTA_IMG_VALID);
    if (save_error) return MOTO_IO;
    ++reports; reported = result; return MOTO_OK;
}

int main(void) {
    moto_license license = {0};
    assert(terminal_ota_init(&license, "hw", "1.0.0"));
    assert(terminal_ota_port().user == &instance && terminal_ota_boot(true));
    uint8_t buf[1024] = {1}, record[MOTO_OTA_RECORD_SIZE] = {1};
    assert(!io.read(NULL,MOTO_OTA_RECORD,0,record,sizeof record) && !record[0]);
    read_error = 1;
    assert(io.read(NULL,MOTO_OTA_RECORD,0,record,sizeof record));
    read_error = 0;
    save_error = 1;
    assert(io.write(NULL,MOTO_OTA_RECORD,0,record,sizeof record));
    save_error = 0;
    assert(io.prepare(NULL,io.capacity+1) && !io.prepare(NULL,io.capacity));
    assert(io.write(NULL,MOTO_OTA_RUNNING,0,buf,sizeof buf));
    assert(io.write(NULL,MOTO_OTA_INACTIVE,io.capacity-1,buf,sizeof buf));
    assert(!io.write(NULL,MOTO_OTA_INACTIVE,0,buf,sizeof buf));
    assert(!io.write(NULL,MOTO_OTA_INACTIVE,3584,buf,sizeof buf));
    assert(erases == 2 && slot[0] == 1 && slot[3584] == 1 && slot[4096] == 0);
    assert(io.activate(NULL,"3.0.0",4096) && boot == &a);
    strcpy(next.project_name,"another");
    assert(io.activate(NULL,"2.0.0",4096) && boot == &a);
    strcpy(next.project_name,"panel");
    assert(!io.activate(NULL,"2.0.0",4096) && boot == &b);
    assert(io.allow(NULL,MOTO_OTA_BEGIN));
    terminal_ota_poll(); assert(!reboots);
    now = 500000; terminal_ota_poll(); assert(reboots == 1);

    pending = true;
    assert(!terminal_ota_boot(true) && !reports); /* Boot selection still armed. */
    boot = &a; other = ESP_OTA_IMG_NEW;
    assert(!terminal_ota_boot(true) && !reports);
    other = ESP_OTA_IMG_ABORTED;
    assert(terminal_ota_boot(true) && reported == MOTO_OTA_ROLLED_BACK);
    other = ESP_OTA_IMG_UNDEFINED;
    assert(terminal_ota_boot(true) && reported == MOTO_OTA_FAILED);
    current = ESP_OTA_IMG_PENDING_VERIFY; app = next;
    pending = false; assert(!terminal_ota_boot(true));
    pending = true; assert(!terminal_ota_boot(true) && !confirms); /* Wrong running image. */
    measured = true; assert(!terminal_ota_boot(false) && !confirms);
    terminal_ota_reject_trial(); assert(rollbacks == 1);
    save_error = 1;
    assert(!terminal_ota_boot(true) && confirms == 1 && reports == 2);
    save_error = 0; /* Reset after IDF commit but before saving the result. */
    assert(terminal_ota_boot(true) && confirms == 1 && reports == 3 && reported == MOTO_OTA_COMPLETE);
    return 0;
}
