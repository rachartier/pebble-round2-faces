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
        description: 'Teintes telles que la montre les affiche.',
        defaultValue: '0000FF',
        sunlight: true,
        layout: [['0000FF', '005555', 'AA0000', 'FFAA00', '55FF55']]
      },
      {
        type: 'toggle',
        messageKey: 'NIGHT_SKY',
        label: 'Mode nuit',
        description: 'Le ciel passe en bleu nuit entre le coucher et le lever du soleil.',
        defaultValue: true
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
