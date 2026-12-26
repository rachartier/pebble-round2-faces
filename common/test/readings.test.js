process.env.TZ = 'Europe/Paris';

const test = require('node:test');
const assert = require('node:assert');
const readings = require('../js/readings');

const at = (iso) => new Date(iso).getTime() / 1000;
const now = new Date('2026-12-24T12:28:00+01:00');

function event(name, start, end, { allDay = false, calendar = 'Perso' } = {}) {
  return {
    properties: {
      name: { shortText: { text: name } },
      starts_at: { timestamp: { value: at(start) } },
      ends_at: { timestamp: { value: at(end) } },
      all_day: { boolean: { value: allDay } },
      calendar: { shortText: { text: calendar } }
    }
  };
}

const eventPayload = (instances, time) => readings.eventPayload(instances, time, 'Calendar');

// Reads the schedule the way the watch does.
function slotsOf(payload) {
  const bytes = Buffer.from(payload.SCHEDULE);
  return Array.from({ length: bytes.length / 12 }, (_, i) => ({
    start: bytes.readInt32LE(i * 12),
    end: bytes.readInt32LE(i * 12 + 4),
    isWork: bytes[i * 12 + 8] === 1,
    isShown: bytes[i * 12 + 9] === 1
  }));
}

const slot = ({ properties }, { isWork = false, isShown = false } = {}) => ({
  start: properties.starts_at.timestamp.value,
  end: properties.ends_at.timestamp.value,
  isWork,
  isShown
});

const christmasEve = event('La veille de Noël', '2026-12-24T00:00:00Z', '2026-12-25T00:00:00Z', { allDay: true });
const inProgress = event('Atelier', '2026-12-24T12:00:00+01:00', '2026-12-24T18:00:00+01:00');
const dentist = event('Dentiste', '2026-12-24T14:00:00+01:00', '2026-12-24T15:00:00+01:00');
const tomorrow = event('Repas', '2026-12-25T12:00:00+01:00', '2026-12-25T15:00:00+01:00');

test('the event in progress wins over the next one and an all-day one', () => {
  const { SCHEDULE, ...payload } = eventPayload([christmasEve, inProgress, dentist], now);
  assert.deepStrictEqual(slotsOf({ SCHEDULE }), [slot(inProgress, { isShown: true }), slot(dentist)]);
  assert.deepStrictEqual(payload, {
    EVENT_STATE: readings.EVENT_SET,
    EVENT_TITLE: 'Atelier',
    EVENT_START: at('2026-12-24T12:00:00+01:00'),
    EVENT_END: at('2026-12-24T18:00:00+01:00'),
    EVENT_ALL_DAY: 0,
    NEXT_TITLE: 'Dentiste',
    NEXT_START: at('2026-12-24T14:00:00+01:00')
  });
});

test('an all-day event alone gives no schedule', () => {
  assert.ok(!('SCHEDULE' in eventPayload([christmasEve], now)));
});

test('the schedule leaves out events that are over and those too far ahead', () => {
  const afterDentist = new Date('2026-12-24T15:00:00+01:00');
  const payload = eventPayload([inProgress, dentist, tomorrow], afterDentist);
  assert.deepStrictEqual(slotsOf(payload), [slot(inProgress, { isShown: true })]);
});

test('the schedule goes past midnight, unlike the event of the face', () => {
  const night = event('Train', '2026-12-25T00:30:00+01:00', '2026-12-25T02:00:00+01:00');
  const payload = eventPayload([night], new Date('2026-12-24T22:00:00+01:00'));
  assert.strictEqual(payload.EVENT_STATE, readings.EVENT_NONE);
  assert.deepStrictEqual(slotsOf(payload), [slot(night)]);
});

test('the schedule stops 11 hours ahead', () => {
  const start = dentist.properties.starts_at.timestamp.value;
  const before = (hours, seconds) => new Date((start - hours * 3600 + seconds) * 1000);
  assert.ok(!('SCHEDULE' in eventPayload([dentist], before(11, 0))));
  assert.ok('SCHEDULE' in eventPayload([dentist], before(11, 1)));
});

test('the schedule stops at the ten slots of the watch', () => {
  const payload = eventPayload(Array(12).fill(dentist), now);
  assert.strictEqual(slotsOf(payload).length, 10);
});

test('only the events of the work calendar are marked as work', () => {
  const from = (calendar) => event('Point', '2026-12-24T14:00:00+01:00', '2026-12-24T15:00:00+01:00', { calendar });
  const areWork = (workCalendar) => slotsOf(readings.eventPayload(
    [from('Calendar'), from('Samsung Calendar'), from('')], now, workCalendar)).map((s) => s.isWork);
  assert.deepStrictEqual(areWork('Calendar'), [true, false, false]);
  assert.deepStrictEqual(areWork(''), [false, false, false]);
});

test('of two events at the same time, only the one written is marked as shown', () => {
  const work = event('Point', '2026-12-24T14:00:00+01:00', '2026-12-24T15:00:00+01:00', { calendar: 'Calendar' });
  assert.deepStrictEqual(slotsOf(eventPayload([work, dentist], now)),
    [slot(work, { isWork: true, isShown: true }), slot(dentist)]);
});

test('what comes next starts after now and is not the event written', () => {
  const next = (...instances) => eventPayload(instances, now).NEXT_TITLE;
  const later = event('Train', '2026-12-24T16:00:00+01:00', '2026-12-24T17:00:00+01:00');
  assert.strictEqual(next(dentist, later), 'Train');
  assert.strictEqual(next(inProgress, inProgress, dentist), 'Dentiste');
  assert.strictEqual(next(christmasEve, dentist, tomorrow), undefined);
});

test('each calendar is named once', () => {
  const from = (calendar) => event('Point', '2026-12-24T14:00:00+01:00', '2026-12-24T15:00:00+01:00', { calendar });
  assert.deepStrictEqual(readings.calendarNames(['Pro', 'Perso', '', 'Pro'].map(from)), ['Pro', 'Perso']);
});

test('without one in progress, the next event wins over an all-day one', () => {
  assert.strictEqual(eventPayload([christmasEve, dentist], now).EVENT_TITLE, 'Dentiste');
});

test('the last event to start wins among those in progress', () => {
  const titleAt = (time) =>
    eventPayload([inProgress, dentist], new Date(`2026-12-24T${time}:00+01:00`)).EVENT_TITLE;
  assert.strictEqual(titleAt('13:59'), 'Atelier');
  assert.strictEqual(titleAt('14:00'), 'Dentiste');
  assert.strictEqual(titleAt('15:00'), 'Atelier');
});

test('an event in progress wins over an all-day one', () => {
  assert.strictEqual(eventPayload([christmasEve, inProgress], now).EVENT_TITLE, 'Atelier');
});

test('an all-day event covers its local day, not its UTC one', () => {
  const lastMinute = eventPayload([christmasEve], new Date('2026-12-24T23:59:00+01:00'));
  assert.strictEqual(lastMinute.EVENT_TITLE, 'La veille de Noël');
  assert.strictEqual(lastMinute.EVENT_END, at('2026-12-25T00:00:00+01:00'));
  const afterMidnight = eventPayload([christmasEve], new Date('2026-12-25T00:00:00+01:00'));
  assert.strictEqual(afterMidnight.EVENT_STATE, readings.EVENT_NONE);
});

test('events of another day are not shown', () => {
  assert.deepStrictEqual(eventPayload([tomorrow], now), { EVENT_STATE: readings.EVENT_NONE });
});

test('an event is over at its end time', () => {
  const end = new Date('2026-12-24T15:00:00+01:00');
  assert.strictEqual(eventPayload([dentist], end).EVENT_STATE, readings.EVENT_NONE);
});

test('events without times are skipped and untitled ones get a name', () => {
  const broken = { properties: { name: { shortText: { text: 'Cassé' } } } };
  const untitled = event('', '2026-12-24T16:00:00+01:00', '2026-12-24T17:00:00+01:00');
  assert.strictEqual(eventPayload([broken, untitled], now).EVENT_TITLE, 'Sans titre');
});

test('a long title is cut without leaving half an emoji', () => {
  const long = event('x'.repeat(59) + '🎄 fête', '2026-12-24T16:00:00+01:00', '2026-12-24T17:00:00+01:00');
  assert.strictEqual(eventPayload([long], now).EVENT_TITLE, 'x'.repeat(59));
});

function place(temperature, properties = {}) {
  return { properties: { temperature: { numericValue: temperature }, ...properties } };
}

test('weather comes from the first location, in Celsius', () => {
  const here = place({ value: 23, unit: '°F' }, {
    condition_code: { shortText: { text: 'heavy_snow' } },
    sunrise: { timestamp: { value: 100 } },
    sunset: { timestamp: { value: 200 } }
  });
  assert.deepStrictEqual(readings.weatherPayload([here, place({ value: 30, unit: '°C' })]), {
    WEATHER_CODE: 5, TEMPERATURE: -5, SUNRISE: 100, SUNSET: 200
  });
});

test('weather without a known condition or sun times still has a temperature', () => {
  assert.deepStrictEqual(readings.weatherPayload([place({ value: 5, unit: '°C' })]), {
    WEATHER_CODE: 0, TEMPERATURE: 5, SUNRISE: 0, SUNSET: 0
  });
});

test('no location or no temperature gives no weather', () => {
  assert.strictEqual(readings.weatherPayload([]), null);
  assert.strictEqual(readings.weatherPayload([{ properties: {} }]), null);
});

test('next refresh targets the earliest event transition, or null when none remains', () => {
  assert.strictEqual(readings.nextEventRefreshAt([], now), null);
  assert.strictEqual(readings.nextEventRefreshAt([inProgress], now), at('2026-12-24T18:00:00+01:00') * 1000);
  assert.strictEqual(readings.nextEventRefreshAt([inProgress, dentist], now), at('2026-12-24T14:00:00+01:00') * 1000);
  // Tomorrow's event at 12:00 enters the 11h schedule at 01:00, after midnight.
  assert.strictEqual(readings.nextEventRefreshAt([tomorrow], now), at('2026-12-25T00:00:00+01:00') * 1000);
  const late = event('Tard', '2026-12-25T10:00:00+01:00', '2026-12-25T11:00:00+01:00');
  assert.strictEqual(readings.nextEventRefreshAt([late], now), at('2026-12-24T23:00:00+01:00') * 1000);
});
