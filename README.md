# pebble-round2-faces

Three watchfaces for the Pebble Round 2 (`gabbro`, 260 x 260 round display): time, date, weather, next calendar event, steps and battery. The text on the watch and in the settings is in French.

Each block of the agenda is an event, as long as it lasts: in the colour of the face for the work calendar, in orange or blue for the others, vivid for the one written on the face (the one in progress, else the next) and pale for the rest. The small arc at the bottom of the screen is the battery.

On Billet and Colonnes, the agenda goes around the screen: the events of the next 11 hours are placed where the hour hand of a clock would point, and a black mark shows the current time. It can be turned off in the settings.

## Faces

### Horizon

The weather icon follows the sun, then the moon, along the arc. The events hang from the horizon, from 30 minutes ago to 3 h 30 ahead: the triangle marks the current time, and a small tick each full hour between the events.

![Horizon by day and by night](docs/horizon.png)

### Billet

White background with the time in colour, and the events around the screen.

![Billet by day and by night](docs/billet.png)

### Colonnes

The time in large digits on the left, the day on the right, and the events around the screen.

![Colonnes by day and by night](docs/colonnes.png)

## Requirements

- A Pebble Round 2 and the Pebble app 2.0.0 or later, which provides the weather and the calendar
- [`pebble-tool`](https://developer.repebble.com/sdk/) with SDK 4.44
- Node.js and npm

> [!NOTE]
> The faces share the code in `common/` through symbolic links. On Windows, clone the repository inside WSL.

## Installation

```sh
git clone https://github.com/rachartier/pebble-round2-faces.git
cd pebble-round2-faces/horizon   # or billet, colonnes
npm install
pebble build
```

To send it to the watch, enable the [developer connection](https://developer.repebble.com/guides/tools-and-resources/developer-connection/) in LAN mode in the Pebble app, then run:

```sh
pebble install --phone <PHONE_IP>
```

## Settings

Open the settings of the face in the Pebble app. Each face keeps its own.

| Face | Colours |
| --- | --- |
| Horizon | blue (default), teal, brick, amber, light green |
| Billet, Colonnes | blue (default), teal, brick |

The other settings, in the order of the page:

| Setting | Effect |
| --- | --- |
| `Mode nuit` | On Horizon only, on by default: the sky turns dark blue between sunset and sunrise. |
| `Ligne du bas` | The steps (default), the event after the one on the face, or nothing. Colonnes only has room for the time of that event. |
| `Afficher l'agenda` | On by default. Without the blocks, the current or next event stays written on the face. |
| `Calendrier professionnel` | The calendar whose events have the colour of the face, `Calendar` by default. A calendar appears in the list once one of its events is among the next ten. |

The weather comes from the first place in the Weather list of the Pebble app. Events come from the calendars enabled in the app.

## Development

From the root of the repository, after `npm install` in the face:

```sh
scripts/emu.sh horizon                           # build and start the emulator
scripts/emu.sh billet --screenshot /tmp/face.png # save a screenshot
node --test common/test/*.test.js                # run the tests
uv run scripts/make_digits.py                    # redraw the smoothed digits of the clock
```

If `pebble` is not in your `PATH`, set its location with `PEBBLE_BIN`.
