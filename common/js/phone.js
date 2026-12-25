var readings = require('./readings');
var settings = require('./settings');

var EVENT_REFRESH_MS = 60 * 1000;

var weather = null;
var calendarInstances = null;
var event = { EVENT_STATE: readings.EVENT_UNAVAILABLE };
var sending = false;
var pending = false;

function send() {
  if (sending) {
    pending = true;
    return;
  }
  sending = true;

  function done() {
    sending = false;
    if (pending) {
      pending = false;
      send();
    }
  }
  Pebble.sendAppMessage(Object.assign({}, weather, event), done, function(err) {
    console.log('AppMessage send failed: ' + JSON.stringify(err));
    done();
  });
}

function load(key, fallback) {
  return JSON.parse(localStorage.getItem(key) || 'null') || fallback;
}

function workCalendar() {
  // Where Clay keeps the settings, once the user has saved them.
  var saved = load('clay-settings', {});
  return 'WORK_CALENDAR' in saved ? saved.WORK_CALENDAR : settings.DEFAULT_WORK_CALENDAR;
}

// The app only gives the calendars of the next events, so the phone remembers those it has seen.
function rememberCalendars(instances) {
  var known = load('calendars', []);
  var names = readings.calendarNames(instances).filter(function(name) {
    return known.indexOf(name) === -1;
  });
  if (names.length > 0) {
    localStorage.setItem('calendars', JSON.stringify(known.concat(names)));
  }
}

function offerCalendars(clay) {
  var names = load('calendars', []);
  var chosen = workCalendar();
  // Otherwise the page would show, then save, another choice.
  var missing = chosen !== '' && names.indexOf(chosen) === -1;
  settings.offerCalendars(clay.config, missing ? names.concat(chosen) : names);
}

// Which event to show depends on the time as well as on the calendar.
function refreshEvent() {
  if (!calendarInstances) {
    return;
  }
  var next = readings.eventPayload(calendarInstances, new Date(), workCalendar());
  if (JSON.stringify(next) !== JSON.stringify(event)) {
    event = next;
    send();
  }
}

// On the minute, when events start and end, so that the watch does not show one that is over.
function refreshEventEveryMinute() {
  refreshEvent();
  setTimeout(refreshEventEveryMinute, EVENT_REFRESH_MS - Date.now() % EVENT_REFRESH_MS);
}

function subscribeToWeather() {
  Pebble.subscribeToSource({
    category: 'weather',
    item: 'location',
    properties: ['temperature', 'condition_code', 'sunrise', 'sunset'],
    limit: 1,
    onData: function(update) {
      var next = readings.weatherPayload(update.instances);
      if (next) {
        weather = next;
        send();
      }
    },
    onError: function(err) {
      console.log('Weather unavailable: ' + err.code + ' ' + err.message);
    }
  });
}

function subscribeToCalendar(clay) {
  Pebble.subscribeToSource({
    category: 'calendar',
    item: 'event',
    properties: ['name', 'starts_at', 'ends_at', 'all_day', 'calendar'],
    onData: function(update) {
      calendarInstances = update.instances;
      rememberCalendars(calendarInstances);
      offerCalendars(clay);
      refreshEvent();
    },
    onError: function(err) {
      console.log('Calendar unavailable: ' + err.code + ' ' + err.message);
      if (err.code === 'PERMISSION_DENIED' || err.code === 'PLUGIN_UNAVAILABLE') {
        calendarInstances = null;
        event = { EVENT_STATE: readings.EVENT_UNAVAILABLE };
        send();
      }
    }
  });
}

/** Keeps the watch up to date with the weather and the calendar, and the settings page of `clay`. */
function start(clay) {
  offerCalendars(clay);
  Pebble.addEventListener('ready', function() {
    if (!Pebble.subscribeToSource) {
      console.log('Plugins need the Pebble app 2.0.0 or later');
      send();
      return;
    }
    subscribeToWeather();
    subscribeToCalendar(clay);
    refreshEventEveryMinute();
  });

  Pebble.addEventListener('appmessage', function(e) {
    if (e.payload.REQUEST_UPDATE) {
      send();
    }
  });
}

module.exports = { start: start };
