const test = require('node:test');
const assert = require('node:assert');
const settings = require('../js/settings');

test('the page offers the calendars seen, and none', () => {
  const page = settings('Billet', ['0000FF']);
  settings.offerCalendars(page, ['Pro', 'Perso']);
  const items = page.flatMap((block) => block.items || []);
  const { options } = items.find((item) => item.messageKey === 'WORK_CALENDAR');
  assert.deepStrictEqual(options.map((option) => option.value), ['', 'Pro', 'Perso']);
});
