var DATA_SOURCES = 'La météo suit le premier lieu de la liste Météo de l\'app Pebble. ' +
  'L\'agenda suit les calendriers activés dans l\'app Pebble.';

var DEFAULT_WORK_CALENDAR = 'Calendar';

function color(colors) {
  return {
    type: 'color',
    messageKey: 'THEME_COLOR',
    label: 'Couleur de la face',
    description: 'Teintes telles que la montre les affiche.',
    defaultValue: '0000FF',
    sunlight: true,
    layout: [colors]
  };
}

var BOTTOM_LINE = {
  type: 'select',
  messageKey: 'BOTTOM_LINE',
  label: 'Ligne du bas',
  description: 'Sans rendez-vous suivant, elle affiche les pas.',
  defaultValue: '0',
  serializeValueAs: 'integer',
  // Mirrors BottomLine in face_state.h.
  options: [
    { label: 'Pas', value: '0' },
    { label: 'Rendez-vous suivant', value: '1' },
    { label: 'Rien', value: '2' }
  ]
};

var SHOW_AGENDA = {
  type: 'toggle',
  messageKey: 'SHOW_AGENDA',
  label: 'Afficher l\'agenda',
  description: 'Un bloc par rendez-vous des prochaines heures.',
  defaultValue: true
};

// Read on the phone: the watch ignores it.
var WORK_CALENDAR = {
  type: 'select',
  messageKey: 'WORK_CALENDAR',
  label: 'Calendrier professionnel',
  description: 'À la couleur de la face, les autres en orange ou en bleu.',
  defaultValue: DEFAULT_WORK_CALENDAR,
  options: calendarOptions([DEFAULT_WORK_CALENDAR])
};

function calendarOptions(names) {
  return [{ label: 'Aucun', value: '' }].concat(names.map(function(name) {
    return { label: name, value: name };
  }));
}

/** Clay page of a face: its colour, picked among `colors`, then `lookItems` and the agenda. */
function settings(faceName, colors, lookItems) {
  return [
    { type: 'heading', defaultValue: faceName },
    {
      type: 'section',
      items: [{ type: 'heading', defaultValue: 'Apparence' }, color(colors)]
        .concat(lookItems || [], BOTTOM_LINE)
    },
    {
      type: 'section',
      items: [{ type: 'heading', defaultValue: 'Agenda' }, SHOW_AGENDA, WORK_CALENDAR]
    },
    { type: 'text', defaultValue: DATA_SOURCES },
    { type: 'submit', defaultValue: 'Enregistrer' }
  ];
}

settings.DEFAULT_WORK_CALENDAR = DEFAULT_WORK_CALENDAR;

/** Lists `names` as the choices for the work calendar, in the page `config`. */
settings.offerCalendars = function(config, names) {
  config.forEach(function(section) {
    (section.items || []).forEach(function(item) {
      if (item.messageKey === WORK_CALENDAR.messageKey) {
        item.options = calendarOptions(names);
      }
    });
  });
};

module.exports = settings;
