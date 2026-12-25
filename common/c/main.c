#include <pebble.h>

#include "clock.h"
#include "face_draw.h"
#include "face_state.h"

#define PERSIST_KEY_THEME_COLOR 1
#define PERSIST_KEY_WEATHER 2
#define PERSIST_KEY_EVENT 3
#define PERSIST_KEY_NIGHT_SKY 4
#define PERSIST_KEY_SCHEDULE 5
#define PERSIST_KEY_SHOW_AGENDA 6
#define PERSIST_KEY_BOTTOM_LINE 7
#define PERSIST_KEY_NEXT_EVENT 8

static Window *s_window;
static Layer *s_canvas;
static FaceState s_state;

static void prv_update_steps(void) {
  const time_t now = time(NULL);
  const HealthServiceAccessibilityMask access =
    health_service_metric_accessible(HealthMetricStepCount, time_start_of_today(), now);
  s_state.steps = access & HealthServiceAccessibilityMaskAvailable
                    ? (int)health_service_sum_today(HealthMetricStepCount)
                    : -1;
}

static void prv_request_update(void) {
  DictionaryIterator *message;
  const AppMessageResult result = app_message_outbox_begin(&message);
  if (result != APP_MSG_OK) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Update request not sent: %d", (int)result);
    return;
  }
  dict_write_uint8(message, MESSAGE_KEY_REQUEST_UPDATE, 1);
  app_message_outbox_send();
}

static void prv_handle_tick(struct tm *tick_time, TimeUnits units_changed) {
  prv_update_steps();
  // The phone pushes changes by itself: this only confirms that the weather is still current.
  if (units_changed & HOUR_UNIT) {
    prv_request_update();
  }
  layer_mark_dirty(s_canvas);
}

static void prv_handle_connection(bool connected) {
  s_state.phone_connected = connected;
  if (connected) {
    // What the phone sent while it was out of reach is lost.
    prv_request_update();
  }
  layer_mark_dirty(s_canvas);
}

static void prv_handle_covered_area(void *context) {
  Layer *root = window_get_root_layer(s_window);
  s_state.bottom_covered =
    layer_get_unobstructed_bounds(root).size.h < layer_get_bounds(root).size.h;
  layer_mark_dirty(s_canvas);
}

static void prv_handle_battery(BatteryChargeState charge) {
  s_state.battery_percent = charge.charge_percent;
  layer_mark_dirty(s_canvas);
}

static void prv_read_weather(DictionaryIterator *message) {
  const Tuple *temperature = dict_find(message, MESSAGE_KEY_TEMPERATURE);
  const Tuple *code = dict_find(message, MESSAGE_KEY_WEATHER_CODE);
  const Tuple *sunrise = dict_find(message, MESSAGE_KEY_SUNRISE);
  const Tuple *sunset = dict_find(message, MESSAGE_KEY_SUNSET);
  if (!temperature || !code || !sunrise || !sunset) {
    return;
  }
  s_state.weather = (Weather){
    .received_at = time(NULL),
    .code = (WeatherCode)code->value->int32,
    .temperature = temperature->value->int32,
    .sunrise = sunrise->value->int32,
    .sunset = sunset->value->int32,
  };
  persist_write_data(PERSIST_KEY_WEATHER, &s_state.weather, sizeof(s_state.weather));
}

static void prv_read_event(DictionaryIterator *message) {
  const Tuple *state = dict_find(message, MESSAGE_KEY_EVENT_STATE);
  if (!state) {
    return;
  }
  CalendarEvent event = {.state = (EventState)state->value->int32};
  if (event.state == EVENT_SET) {
    const Tuple *title = dict_find(message, MESSAGE_KEY_EVENT_TITLE);
    const Tuple *start = dict_find(message, MESSAGE_KEY_EVENT_START);
    const Tuple *end = dict_find(message, MESSAGE_KEY_EVENT_END);
    const Tuple *all_day = dict_find(message, MESSAGE_KEY_EVENT_ALL_DAY);
    if (!title || !start || !end || !all_day) {
      return;
    }
    snprintf(event.title, sizeof(event.title), "%s", title->value->cstring);
    event.start = start->value->int32;
    event.end = end->value->int32;
    event.all_day = all_day->value->int32 != 0;
  }
  s_state.event = event;
  persist_write_data(PERSIST_KEY_EVENT, &s_state.event, sizeof(s_state.event));

  // The phone leaves out what is empty.
  NextEvent next_event = {.start = 0};
  const Tuple *next_title = dict_find(message, MESSAGE_KEY_NEXT_TITLE);
  const Tuple *next_start = dict_find(message, MESSAGE_KEY_NEXT_START);
  if (next_title && next_start) {
    next_event.start = next_start->value->int32;
    snprintf(next_event.title, sizeof(next_event.title), "%s", next_title->value->cstring);
  }
  s_state.next_event = next_event;
  persist_write_data(PERSIST_KEY_NEXT_EVENT, &s_state.next_event, sizeof(s_state.next_event));

  Schedule schedule = {.count = 0};
  const Tuple *slots = dict_find(message, MESSAGE_KEY_SCHEDULE);
  if (slots) {
    const int count = slots->length / sizeof(TimeSlot);
    schedule.count = count < SCHEDULE_MAX_SLOTS ? count : SCHEDULE_MAX_SLOTS;
    memcpy(schedule.slots, slots->value->data, schedule.count * sizeof(TimeSlot));
  }
  s_state.schedule = schedule;
  persist_write_data(PERSIST_KEY_SCHEDULE, &s_state.schedule, sizeof(s_state.schedule));
}

static void prv_handle_message(DictionaryIterator *message, void *context) {
  const Tuple *theme_color = dict_find(message, MESSAGE_KEY_THEME_COLOR);
  if (theme_color) {
    persist_write_int(PERSIST_KEY_THEME_COLOR, theme_color->value->int32);
    s_state.theme_color = GColorFromHEX(theme_color->value->int32);
  }
  const Tuple *night_sky = dict_find(message, MESSAGE_KEY_NIGHT_SKY);
  if (night_sky) {
    s_state.night_sky = night_sky->value->int32 != 0;
    persist_write_bool(PERSIST_KEY_NIGHT_SKY, s_state.night_sky);
  }
  const Tuple *show_agenda = dict_find(message, MESSAGE_KEY_SHOW_AGENDA);
  if (show_agenda) {
    s_state.show_agenda = show_agenda->value->int32 != 0;
    persist_write_bool(PERSIST_KEY_SHOW_AGENDA, s_state.show_agenda);
  }
  const Tuple *bottom_line = dict_find(message, MESSAGE_KEY_BOTTOM_LINE);
  if (bottom_line) {
    s_state.bottom_line = (BottomLine)bottom_line->value->int32;
    persist_write_int(PERSIST_KEY_BOTTOM_LINE, s_state.bottom_line);
  }
  prv_read_weather(message);
  prv_read_event(message);
  layer_mark_dirty(s_canvas);
}

static void prv_restore(uint32_t key, void *target, size_t size) {
  // Another size means another version of the struct: wait for the phone instead.
  if (persist_get_size(key) == (int)size) {
    persist_read_data(key, target, size);
  }
}

static void prv_restore_state(void) {
  s_state.theme_color = persist_exists(PERSIST_KEY_THEME_COLOR)
                        ? GColorFromHEX(persist_read_int(PERSIST_KEY_THEME_COLOR))
                        : GColorBlue;
  s_state.night_sky = !persist_exists(PERSIST_KEY_NIGHT_SKY) ||
                      persist_read_bool(PERSIST_KEY_NIGHT_SKY);
  s_state.show_agenda = !persist_exists(PERSIST_KEY_SHOW_AGENDA) ||
                     persist_read_bool(PERSIST_KEY_SHOW_AGENDA);
  // Reads as 0, the steps, before the first choice.
  s_state.bottom_line = (BottomLine)persist_read_int(PERSIST_KEY_BOTTOM_LINE);
  prv_restore(PERSIST_KEY_WEATHER, &s_state.weather, sizeof(s_state.weather));
  prv_restore(PERSIST_KEY_EVENT, &s_state.event, sizeof(s_state.event));
  prv_restore(PERSIST_KEY_NEXT_EVENT, &s_state.next_event, sizeof(s_state.next_event));
  prv_restore(PERSIST_KEY_SCHEDULE, &s_state.schedule, sizeof(s_state.schedule));
}

static void prv_draw_canvas(Layer *layer, GContext *ctx) {
  face_draw(ctx, &s_state, time(NULL));
}

static void prv_load_window(Window *window) {
  clock_load();

  Layer *root = window_get_root_layer(window);
  s_canvas = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas, prv_draw_canvas);
  layer_add_child(root, s_canvas);
}

static void prv_unload_window(Window *window) {
  layer_destroy(s_canvas);
  clock_unload();
}

static void prv_init(void) {
  prv_restore_state();
  prv_update_steps();

  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = prv_load_window,
    .unload = prv_unload_window,
  });
  window_stack_push(s_window, false);

  prv_handle_battery(battery_state_service_peek());
  battery_state_service_subscribe(prv_handle_battery);
  s_state.phone_connected = connection_service_peek_pebble_app_connection();
  connection_service_subscribe((ConnectionHandlers){
    .pebble_app_connection_handler = prv_handle_connection,
  });
  prv_handle_covered_area(NULL);
  unobstructed_area_service_subscribe((UnobstructedAreaHandlers){
    .did_change = prv_handle_covered_area,
  }, NULL);
  tick_timer_service_subscribe(MINUTE_UNIT, prv_handle_tick);

  app_message_register_inbox_received(prv_handle_message);
  app_message_open(640, 64);
}

static void prv_deinit(void) {
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  connection_service_unsubscribe();
  unobstructed_area_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
