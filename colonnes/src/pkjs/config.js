module.exports = [
  {
    type: 'heading',
    defaultValue: 'Colonnes'
  },
  {
    type: 'section',
    items: [
      {
        type: 'color',
        messageKey: 'THEME_COLOR',
        label: 'Couleur de l\'heure',
        description: 'Teintes telles que la montre les affiche.',
        defaultValue: '0000FF',
        sunlight: true,
        layout: [['0000FF', '005555', 'AA0000']]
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
