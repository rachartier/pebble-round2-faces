var settings = require('./common/settings');

var NIGHT_SKY = {
  type: 'toggle',
  messageKey: 'NIGHT_SKY',
  label: 'Mode nuit',
  description: 'Le ciel passe en bleu nuit entre le coucher et le lever du soleil.',
  defaultValue: true
};

module.exports = settings('Horizon', 'Couleur du ciel',
  ['0000FF', '005555', 'AA0000', 'FFAA00', '55FF55'], [NIGHT_SKY, settings.WORK_CALENDAR]);
