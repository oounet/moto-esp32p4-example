/* Public ESP-IDF adapter. The SDK owns the journal format, signatures, image
 * hashing and transfer state. Only the primary TCP session owns this port. */
#include "terminal_ota.h"
#include "moto/sdk.h"
#include "esp_ota_ops.h"
#include "esp_app_desc.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "nvs.h"
#include <string.h>

static moto_ota_update *update;
static const esp_partition_t *running, *inactive;
static nvs_handle_t journal;
static int64_t restart_at;

static bool trial(void) {
    esp_ota_img_states_t state;
    return esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
           state == ESP_OTA_IMG_PENDING_VERIFY;
}

void terminal_ota_reject_trial(void) {
    if (trial()) ESP_ERROR_CHECK(esp_ota_mark_app_invalid_rollback_and_reboot());
}

static int read_bytes(void *ctx, enum moto_ota_region area, uint32_t offset, uint8_t *out, size_t n) {
    (void)ctx;
    if (area == MOTO_OTA_RECORD) {
        if (offset || n != MOTO_OTA_RECORD_SIZE) return -1;
        size_t length = n;
        esp_err_t rc = nvs_get_blob(journal, "progress", out, &length);
        if (rc == ESP_ERR_NVS_NOT_FOUND) {
            memset(out, 0, n);
            return 0;
        }
        return rc == ESP_OK && length == n ? 0 : -1;
    }
    const esp_partition_t *part = area == MOTO_OTA_RUNNING ? running : inactive;
    return esp_partition_read(part, offset, out, n);
}

static int write_bytes(void *ctx, enum moto_ota_region area, uint32_t offset,
                       const uint8_t *data, size_t n) {
    (void)ctx;
    if (area == MOTO_OTA_RECORD) {
        if (offset || n != MOTO_OTA_RECORD_SIZE ||
            nvs_set_blob(journal, "progress", data, n) != ESP_OK) return -1;
        return nvs_commit(journal);
    }
    if (area != MOTO_OTA_INACTIVE || offset > inactive->size || n > inactive->size - offset)
        return -1;
    /* The SDK resumes power-loss checkpoints at 32 KiB boundaries. Erase only
     * on entering a sector, including when replaying unacknowledged pages. */
    while (n) {
        size_t sector = inactive->erase_size;
        size_t room = sector - offset % sector;
        size_t take = n < room ? n : room;
        if (room == sector && esp_partition_erase_range(inactive, offset, sector) != ESP_OK)
            return -1;
        if (esp_partition_write(inactive, offset, data, take) != ESP_OK) return -1;
        offset += take;
        data += take;
        n -= take;
    }
    return 0;
}

static int allow(void *ctx, enum moto_ota_action action) {
    (void)ctx;
    (void)action;
    /* Bench firmware only. Never infer parked / power-good from DEMO telemetry. */
#ifdef CONFIG_MOTO_BENCH_OTA
    return restart_at ? -1 : 0;
#else
    return -1;
#endif
}

static int prepare(void *ctx, uint32_t size) {
    (void)ctx;
    if (!size || size > inactive->size || trial() || esp_ota_get_boot_partition() != running)
        return -1;
    /* IDF invalidates stale trial metadata. Direct partition writes below
     * support reboot/resume without an in-memory esp_ota_handle_t. */
    esp_ota_handle_t handle;
    if (esp_ota_begin(inactive, OTA_WITH_SEQUENTIAL_WRITES, &handle) != ESP_OK) return -1;
    return esp_ota_abort(handle);
}

static int activate(void *ctx, const char *version, uint32_t size) {
    (void)ctx;
    esp_app_desc_t next;
    if (!size || size > inactive->size ||
        esp_ota_get_partition_description(inactive, &next) != ESP_OK ||
        !memchr(next.version, 0, sizeof next.version) || strcmp(next.version, version) ||
        strncmp(next.project_name, esp_app_get_description()->project_name, sizeof next.project_name) ||
        esp_ota_set_boot_partition(inactive) != ESP_OK) return -1;
    restart_at = esp_timer_get_time() + 500000;
    return 0;
}

bool terminal_ota_init(const moto_license *license, const char *hardware, const char *version) {
#ifndef CONFIG_MOTO_BENCH_OTA
    /* A build without an update port must not confirm an OTA trial.
     * Normal boots do not open or modify the progress journal. */
    return !trial();
#endif
    running = esp_ota_get_running_partition();
    inactive = esp_ota_get_next_update_partition(NULL);
    if (!running || !inactive || running->address == inactive->address ||
        running->size != inactive->size || !inactive->erase_size || 32768 % inactive->erase_size ||
        nvs_open("moto_ota", NVS_READWRITE, &journal) != ESP_OK) return false;
    const moto_ota_storage storage = {
        .capacity = inactive->size, .read = read_bytes, .write = write_bytes,
        .allow = allow, .prepare = prepare, .activate = activate,
    };
    update = moto_ota_update_create(&storage, license, hardware, version);
    return update != NULL;
}

moto_ota_port terminal_ota_port(void) {
#ifdef CONFIG_MOTO_BENCH_OTA
    return moto_ota_update_port(update);
#else
    return (moto_ota_port){0};
#endif
}

bool terminal_ota_boot(bool healthy) {
    if (!moto_ota_update_pending(update)) return !trial();
    moto_ota_state state;
    moto_ota_port port = moto_ota_update_port(update);
    if (moto_ota_snapshot(&port, &state) != MOTO_OK) return false;
    esp_ota_img_states_t current;
    if (esp_ota_get_state_partition(running, &current) != ESP_OK) return false;
    if (!strcmp(esp_app_get_description()->version, state.target_version)) {
        if (!healthy || moto_ota_update_check_running(update) != MOTO_OK) return false;
        if (current == ESP_OTA_IMG_PENDING_VERIFY) {
            if (esp_ota_mark_app_valid_cancel_rollback() != ESP_OK) return false;
        } else if (current != ESP_OTA_IMG_VALID) return false;
        /* Also handles a reset between bootloader commit and journal commit. */
        return moto_ota_update_boot(update, MOTO_OTA_COMPLETE) == MOTO_OK;
    }
    if (current != ESP_OTA_IMG_VALID || esp_ota_get_boot_partition() != running) return false;
    esp_ota_img_states_t other;
    esp_err_t rc = esp_ota_get_state_partition(inactive, &other);
    if (rc == ESP_OK && (other == ESP_OTA_IMG_ABORTED || other == ESP_OTA_IMG_INVALID))
        return moto_ota_update_boot(update, MOTO_OTA_ROLLED_BACK) == MOTO_OK;
    if (rc == ESP_ERR_NOT_FOUND || (rc == ESP_OK && other == ESP_OTA_IMG_UNDEFINED))
        return moto_ota_update_boot(update, MOTO_OTA_FAILED) == MOTO_OK;
    return false;
}

void terminal_ota_poll(void) {
    if (restart_at && esp_timer_get_time() >= restart_at) esp_restart();
}
