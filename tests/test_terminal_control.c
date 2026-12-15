#include <assert.h>
#include <string.h>
#include "terminal_control.h"
struct moto_sdk { unsigned calls; };
uint64_t moto_session_id(const moto_sdk *s) { (void)s; return 7; }
bool moto_authenticated(const moto_sdk *s) { return s != NULL; }
moto_result moto_complete_command(moto_sdk *s, uint64_t session, uint64_t id,
                                  enum moto_execution status, uint32_t reason) {
    assert(session == 7 && id == 42 && status == MOTO_FAILED && reason == (uint32_t)-MOTO_IO);
    return ++s->calls < 3 ? MOTO_FULL : MOTO_OK;
}
int main(void) {
    moto_sdk sdk = {0};
    control_effect response = {.generation=4, .session=7, .request=42, .deadline_ms=100};
    assert(terminal_control_complete(&sdk, 4, 96, &response) == MOTO_FULL);
    assert(terminal_control_complete(&sdk, 4, 97, &response) == MOTO_FULL);
    assert(terminal_control_complete(&sdk, 4, 98, &response) == MOTO_OK);
    assert(terminal_control_complete(&sdk, 5, 99, &response) == MOTO_STATE);
    assert(terminal_control_complete(&sdk, 4, 100, &response) == MOTO_EXPIRED);
    response.session = 8;
    assert(terminal_control_complete(&sdk, 4, 99, &response) == MOTO_STATE && sdk.calls == 3);
    moto_vehicle_state state = {0};
    state.values[MOTO_LOCK] = 1;
    state.values[MOTO_CHARGING] = 2;
    state.values[MOTO_MILEAGE] = 456;
    state.values[MOTO_RANGE_METRES] = 12000;
    control_effect effect = {.message=MOTO_POWER_SET, .value=1};
    terminal_control_apply(&state, &effect);
    assert(state.values[MOTO_POWER] == 1 && state.values[MOTO_LOCK] == 1);
    effect.value = 0; terminal_control_apply(&state, &effect);
    assert(state.values[MOTO_POWER] == 0 && state.values[MOTO_CHARGING] == 2);
    effect.message = MOTO_PROXIMITY_UNLOCK_TRIGGER; terminal_control_apply(&state, &effect);
    assert(state.values[MOTO_LOCK] == 0 && state.values[MOTO_MILEAGE] == 456 && state.values[MOTO_RANGE_METRES] == 12000);
    assert(terminal_control_name(MOTO_POWER_SET) && terminal_control_name(MOTO_PROXIMITY_UNLOCK_TRIGGER));
    assert(!terminal_control_name(MOTO_CONTROL_RESULT));
    moto_vehicle_state before = state;
    effect.message = MOTO_SEAT_OPEN; effect.value = 1;
    assert(terminal_control_name(effect.message));
    terminal_control_apply(&state, &effect);
    assert(memcmp(&before, &state, sizeof state) == 0);
    return 0;
}
