# pebble-round2-faces

Deux watchfaces pour la Pebble Round 2 (`gabbro`, écran rond 260 x 260), en français : heure, date, météo, prochain rendez-vous, pas et batterie.

## Faces

### Horizon

Le picto météo suit la course du soleil, puis de la lune, le long de l'arc. La ligne d'horizon est la jauge de batterie.

![Horizon, de jour et de nuit](docs/horizon.png)

### Billet

Fond blanc et heure en couleur. Le filet sous l'heure est la jauge de batterie.

![Billet, de jour et de nuit](docs/billet.png)

## Prérequis

- Une Pebble Round 2 et l'app Pebble 2.0.0 ou plus récente, qui fournit la météo et l'agenda
- [`pebble-tool`](https://developer.repebble.com/sdk/) avec le SDK 4.44
- Node.js et npm

> [!NOTE]
> `horizon/` et `billet/` partagent le code de `common/` par des liens symboliques. Sous Windows, clone le dépôt dans WSL.

## Installation

```sh
git clone https://github.com/rachartier/pebble-round2-faces.git
cd pebble-round2-faces/horizon   # ou billet
npm install
pebble build
```

Pour l'envoyer sur la montre, active la [connexion développeur](https://developer.repebble.com/guides/tools-and-resources/developer-connection/) en mode LAN dans l'app Pebble, puis lance :

```sh
pebble install --phone <IP_DU_TELEPHONE>
```

## Réglages

La couleur se choisit dans les réglages de la face, dans l'app Pebble.

| Face | Couleurs |
| --- | --- |
| Horizon | bleu (par défaut), sarcelle, brique, ambre, vert clair |
| Billet | bleu (par défaut), sarcelle, brique |

La météo suit le premier lieu de la liste Météo de l'app Pebble. L'agenda suit les calendriers activés dans l'app.

## Développement

Depuis la racine du dépôt, après `npm install` dans la face :

```sh
scripts/emu.sh horizon                           # compile et lance l'émulateur
scripts/emu.sh billet --screenshot /tmp/face.png # enregistre une capture
node --test common/test/*.test.js                # lance les tests
```

Si `pebble` n'est pas dans le `PATH`, indique son chemin avec `PEBBLE_BIN`.
