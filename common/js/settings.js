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

module.exports = settings;
