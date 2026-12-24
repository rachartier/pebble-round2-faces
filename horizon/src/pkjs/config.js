module.exports = [
  {
    type: 'heading',
    defaultValue: 'Horizon'
  },
  {
    type: 'section',
    items: [
      {
        type: 'color',
        messageKey: 'THEME_COLOR',
        label: 'Couleur du ciel',
        description: 'Teintes telles que la montre les affiche. La nuit, le ciel passe en bleu nuit.',
        defaultValue: '0000FF',
        sunlight: true,
        layout: [['0000FF', '005555', 'AA0000', 'FFAA00', '55FF55']]
      }
    ]
  },
  {
    type: 'text',
    defaultValue: 'La météo suit le premier lieu de la liste Météo de l\'app Pebble. ' +
      'L\'agenda suit les calendriers activés dans l\'app Pebble.'
  },
  {
    type: 'submit',
    defaultValue: 'Enregistrer'
  }
];
