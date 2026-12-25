process.env.TZ = 'Europe/Paris';

const test = require('node:test');
const assert = require('node:assert');
const readings = require('../js/readings');

const at = (iso) => new Date(iso).getTime() / 1000;
const now = new Date('2026-12-24T12:28:00+01:00');

function event(name, start, end, allDay = false) {
  return {
    properties: {
      name: { shortText: { text: name } },
      starts_at: { timestamp: { value: at(start) } },
      ends_at: { timestamp: { value: at(end) } },
      all_day: { boolean: { value: allDay } }
    }
  };
}

// What the watch reads: consecutive little-endian 32-bit times.
function packed(...events) {
  const times = events.flatMap(({ properties }) =>
    [properties.starts_at.timestamp.value, properties.ends_at.timestamp.value]);
  const buffer = Buffer.alloc(times.length * 4);
  times.forEach((time, i) => buffer.writeInt32LE(time, i * 4));
  return [...buffer];
}

const christmasEve = event('La veille de Noël', '2026-12-24T00:00:00Z', '2026-12-25T00:00:00Z', true);
const inProgress = event('Atelier', '2026-12-24T12:00:00+01:00', '2026-12-24T18:00:00+01:00');
const dentist = event('Dentiste', '2026-12-24T14:00:00+01:00', '2026-12-24T15:00:00+01:00');
const tomorrow = event('Repas', '2026-12-25T12:00:00+01:00', '2026-12-25T15:00:00+01:00');

test('the event in progress wins over the next one and an all-day one', () => {
  const payload = readings.eventPayload([christmasEve, inProgress, dentist], now);
  assert.deepStrictEqual(payload, {
    EVENT_STATE: readings.EVENT_SET,
    EVENT_TITLE: 'Atelier',
    EVENT_START: at('2026-12-24T12:00:00+01:00'),
    EVENT_END: at('2026-12-24T18:00:00+01:00'),
    EVENT_ALL_DAY: 0,
    SCHEDULE: packed(inProgress, dentist)
  });
});

test('an all-day event alone gives no schedule', () => {
  assert.ok(!('SCHEDULE' in readings.eventPayload([christmasEve], now)));
});

test('the schedule leaves out events that are over and those too far ahead', () => {
  const afterDentist = new Date('2026-12-24T15:00:00+01:00');
  const payload = readings.eventPayload([inProgress, dentist, tomorrow], afterDentist);
  assert.deepStrictEqual(payload.SCHEDULE, packed(inProgress));
});

test('the schedule goes past midnight, unlike the event of the face', () => {
  const night = event('Train', '2026-12-25T00:30:00+01:00', '2026-12-25T02:00:00+01:00');
  assert.deepStrictEqual(readings.eventPayload([night], new Date('2026-12-24T22:00:00+01:00')), {
    EVENT_STATE: readings.EVENT_NONE,
    SCHEDULE: packed(night)
  });
});

test('the schedule stops 11 hours ahead', () => {
  const start = dentist.properties.starts_at.timestamp.value;
  const before = (hours, seconds) => new Date((start - hours * 3600 + seconds) * 1000);
  assert.ok(!('SCHEDULE' in readings.eventPayload([dentist], before(11, 0))));
  assert.ok('SCHEDULE' in readings.eventPayload([dentist], before(11, 1)));
});

test('the schedule stops at the ten slots of the watch', () => {
  const payload = readings.eventPayload(Array(12).fill(dentist), now);
  assert.deepStrictEqual(payload.SCHEDULE, packed(...Array(10).fill(dentist)));
});

test('without one in progress, the next event wins over an all-day one', () => {
  assert.strictEqual(readings.eventPayload([christmasEve, dentist], now).EVENT_TITLE, 'Dentiste');
});

test('the last event to start wins among those in progress', () => {
  const titleAt = (time) =>
    readings.eventPayload([inProgress, dentist], new Date(`2026-12-24T${time}:00+01:00`)).EVENT_TITLE;
  assert.strictEqual(titleAt('13:59'), 'Atelier');
  assert.strictEqual(titleAt('14:00'), 'Dentiste');
  assert.strictEqual(titleAt('15:00'), 'Atelier');
});

test('an event in progress wins over an all-day one', () => {
  assert.strictEqual(readings.eventPayload([christmasEve, inProgress], now).EVENT_TITLE, 'Atelier');
});

test('an all-day event covers its local day, not its UTC one', () => {
  const lastMinute = readings.eventPayload([christmasEve], new Date('2026-12-24T23:59:00+01:00'));
  assert.strictEqual(lastMinute.EVENT_TITLE, 'La veille de Noël');
  assert.strictEqual(lastMinute.EVENT_END, at('2026-12-25T00:00:00+01:00'));
  const afterMidnight = readings.eventPayload([christmasEve], new Date('2026-12-25T00:00:00+01:00'));
  assert.strictEqual(afterMidnight.EVENT_STATE, readings.EVENT_NONE);
});

test('events of another day are not shown', () => {
  assert.deepStrictEqual(readings.eventPayload([tomorrow], now), { EVENT_STATE: readings.EVENT_NONE });
});

test('an event is over at its end time', () => {
  const end = new Date('2026-12-24T15:00:00+01:00');
  assert.strictEqual(readings.eventPayload([dentist], end).EVENT_STATE, readings.EVENT_NONE);
});

test('events without times are skipped and untitled ones get a name', () => {
  const broken = { properties: { name: { shortText: { text: 'Cassé' } } } };
  const untitled = event('', '2026-12-24T16:00:00+01:00', '2026-12-24T17:00:00+01:00');
  assert.strictEqual(readings.eventPayload([broken, untitled], now).EVENT_TITLE, 'Sans titre');
});

test('a long title is cut without leaving half an emoji', () => {
  const long = event('x'.repeat(59) + '🎄 fête', '2026-12-24T16:00:00+01:00', '2026-12-24T17:00:00+01:00');
  assert.strictEqual(readings.eventPayload([long], now).EVENT_TITLE, 'x'.repeat(59));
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
