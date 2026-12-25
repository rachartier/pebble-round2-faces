var DATA_SOURCES = 'La météo suit le premier lieu de la liste Météo de l\'app Pebble. ' +
  'L\'agenda suit les calendriers activés dans l\'app Pebble.';

/** Clay page of a face: its colour, picked among `colors`, then `extraItems`. */
function settings(faceName, colorLabel, colors, extraItems) {
  var color = {
    type: 'color',
    messageKey: 'THEME_COLOR',
    label: colorLabel,
    description: 'Teintes telles que la montre les affiche.',
    defaultValue: '0000FF',
    sunlight: true,
    layout: [colors]
  };
  return [
    { type: 'heading', defaultValue: faceName },
    { type: 'section', items: [color].concat(extraItems || []) },
    { type: 'text', defaultValue: DATA_SOURCES },
    { type: 'submit', defaultValue: 'Enregistrer' }
  ];
}

/** Lets the user hide the events around the screen, on the faces that show them there. */
settings.DAY_RING = {
  type: 'toggle',
  messageKey: 'DAY_RING',
  label: 'Agenda autour de l\'écran',
  description: 'Les rendez-vous des 11 prochaines heures, placés comme sur un cadran.',
  defaultValue: true
};

/** The calendar whose events have the colour of the theme. Read on the phone: the watch ignores it. */
settings.WORK_CALENDAR = {
  type: 'input',
  messageKey: 'WORK_CALENDAR',
  label: 'Calendrier professionnel',
  description: 'Son nom dans la liste des calendriers de l\'app Pebble. Ses rendez-vous ont ' +
    'la couleur choisie plus haut, les autres sont en orange ou en bleu. Le changement prend jusqu\'à une minute.',
  defaultValue: 'Calendar',
  attributes: { maxlength: 60 }
};

module.exports = settings;
