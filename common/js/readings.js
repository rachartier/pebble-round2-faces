// Turns plugin readings into watch message payloads. No Pebble API here, so it runs under node.

// Mirrors WeatherCode in face_state.h.
var WEATHER_UNKNOWN = 0;
var WEATHER_CODES = {
  sun: 1,
  partly_cloudy: 2,
  cloudy: 3,
  light_rain: 4,
  heavy_rain: 4,
  light_snow: 5,
  heavy_snow: 5,
  rain_and_snow: 5
};

// Mirrors EventState in face_state.h.
var EVENT_UNAVAILABLE = 0;
var EVENT_NONE = 1;
var EVENT_SET = 2;

var MAX_TITLE_LENGTH = 60;
// On a single line of the watch.
var MAX_NEXT_TITLE_LENGTH = 30;

// Mirrors SCHEDULE_MAX_SLOTS in face_state.h.
var MAX_SLOTS = 10;

// Mirrors WINDOW_SECONDS in day_ring.c.
var SCHEDULE_HOURS = 11;

function shapeOf(instance, property, shape) {
  var shapes = instance.properties[property];
  return shapes && shapes[shape];
}

function textOf(instance, property) {
  var text = shapeOf(instance, property, 'longText') || shapeOf(instance, property, 'shortText');
  return text ? text.text : '';
}

function timestampOf(instance, property) {
  var stamp = shapeOf(instance, property, 'timestamp');
  return stamp ? stamp.value : null;
}

function toCelsius(reading) {
  return reading.unit === '°F' ? (reading.value - 32) * 5 / 9 : reading.value;
}

/** Payload for the user's first weather location, or null when it has no temperature. */
function weatherPayload(instances) {
  var here = instances[0];
  var temperature = here && shapeOf(here, 'temperature', 'numericValue');
  if (!temperature) {
    return null;
  }
  return {
    WEATHER_CODE: WEATHER_CODES[textOf(here, 'condition_code')] || WEATHER_UNKNOWN,
    TEMPERATURE: Math.round(toCelsius(temperature)),
    SUNRISE: timestampOf(here, 'sunrise') || 0,
    SUNSET: timestampOf(here, 'sunset') || 0
  };
}

// Android stores all-day events as midnight UTC of their dates, whatever the phone's timezone.
function utcDateAsLocalMidnight(seconds) {
  var utc = new Date(seconds * 1000);
  return new Date(utc.getUTCFullYear(), utc.getUTCMonth(), utc.getUTCDate()).getTime() / 1000;
}

function toEvent(instance) {
  var allDayShape = shapeOf(instance, 'all_day', 'boolean');
  var allDay = !!(allDayShape && allDayShape.value);
  var start = timestampOf(instance, 'starts_at');
  var end = timestampOf(instance, 'ends_at');
  if (start === null || end === null) {
    return null;
  }
  return {
    title: textOf(instance, 'name') || 'Sans titre',
    start: allDay ? utcDateAsLocalMidnight(start) : start,
    end: allDay ? utcDateAsLocalMidnight(end) : end,
    allDay: allDay,
    calendar: textOf(instance, 'calendar')
  };
}

function truncateTitle(title, length) {
  // The second pattern drops half an emoji left by the cut.
  return title.slice(0, length).replace(/[\uD800-\uDBFF]$/, '');
}

function toBytes(seconds) {
  return [seconds & 255, (seconds >> 8) & 255, (seconds >> 16) & 255, (seconds >> 24) & 255];
}

// Mirrors TimeSlot in face_state.h: little-endian 32-bit times, two flags and two unused bytes.
function packSlots(events, shown, workCalendar) {
  return events.slice(0, MAX_SLOTS).reduce(function(bytes, event) {
    var isWork = event.calendar !== '' && event.calendar === workCalendar;
    return bytes.concat(toBytes(event.start), toBytes(event.end),
      [isWork ? 1 : 0, event === shown ? 1 : 0, 0, 0]);
  }, []);
}

/**
 * Payload for the event worth showing today: the one in progress, else the next one to start,
 * else an all-day one. Among several in progress, the last to start.
 * NEXT_* is the event that starts after it, if any today.
 * SCHEDULE has the events of the next hours, past midnight too, except all-day ones. Those of the
 * calendar named `workCalendar` are marked as work.
 * Expects instances soonest first, as the calendar plugin serves them.
 */
function eventPayload(instances, now, workCalendar) {
  var nowSeconds = now.getTime() / 1000;
  var tomorrow = new Date(now.getFullYear(), now.getMonth(), now.getDate() + 1).getTime() / 1000;
  var upcoming = instances.map(toEvent).filter(function(event) {
    return event && event.end > nowSeconds;
  });
  var today = upcoming.filter(function(event) { return event.start < tomorrow; });

  var todayTimed = today.filter(function(e) { return !e.allDay; });
  var running = todayTimed.filter(function(e) { return e.start <= nowSeconds; });
  var event = running[running.length - 1] || todayTimed[0] || today[0];

  var payload = event ? {
    EVENT_STATE: EVENT_SET,
    EVENT_TITLE: truncateTitle(event.title, MAX_TITLE_LENGTH),
    EVENT_START: event.start,
    EVENT_END: event.end,
    EVENT_ALL_DAY: event.allDay ? 1 : 0
  } : { EVENT_STATE: EVENT_NONE };
  var next = todayTimed.filter(function(e) { return e.start > nowSeconds && e !== event; })[0];
  if (next) {
    payload.NEXT_TITLE = truncateTitle(next.title, MAX_NEXT_TITLE_LENGTH);
    payload.NEXT_START = next.start;
  }
  var scheduleEnd = nowSeconds + SCHEDULE_HOURS * 60 * 60;
  var timed = upcoming.filter(function(e) { return !e.allDay && e.start < scheduleEnd; });
  if (timed.length > 0) {
    payload.SCHEDULE = packSlots(timed, event, workCalendar);
  }
  return payload;
}

/**
 * Unix time in milliseconds when `eventPayload` can next change for `instances`, or null when no
 * future transition exists.
 */
function nextEventRefreshAt(instances, now) {
  var nowSeconds = now.getTime() / 1000;
  var tomorrow = new Date(now.getFullYear(), now.getMonth(), now.getDate() + 1).getTime() / 1000;
  var scheduleWindow = SCHEDULE_HOURS * 60 * 60;
  var earliest = null;

  function consider(seconds) {
    if (seconds > nowSeconds && (earliest === null || seconds < earliest)) {
      earliest = seconds;
    }
  }

  instances.map(toEvent).forEach(function(event) {
    if (!event || event.end <= nowSeconds) {
      return;
    }
    consider(event.end);
    consider(event.start);
    if (!event.allDay) {
      consider(event.start - scheduleWindow);
    }
    if (event.start >= tomorrow) {
      consider(tomorrow);
    }
  });
  return earliest === null ? null : Math.ceil(earliest * 1000);
}

/** Names of the calendars that the events come from, each once. */
function calendarNames(instances) {
  return instances.map(function(instance) {
    return textOf(instance, 'calendar');
  }).filter(function(name, i, names) {
    return name !== '' && names.indexOf(name) === i;
  });
}

module.exports = {
  EVENT_UNAVAILABLE: EVENT_UNAVAILABLE,
  EVENT_NONE: EVENT_NONE,
  EVENT_SET: EVENT_SET,
  weatherPayload: weatherPayload,
  eventPayload: eventPayload,
  nextEventRefreshAt: nextEventRefreshAt,
  calendarNames: calendarNames
};
