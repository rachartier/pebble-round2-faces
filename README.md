# pebble-round2-faces

Four watchfaces for the Pebble Round 2 (`gabbro`, 260 x 260 round display): time, date, weather, next calendar event, steps and battery. The text on the watch and in the settings is in French.

## Faces

### Horizon

The weather icon follows the sun, then the moon, along the arc. The horizon line is the battery gauge.

![Horizon by day and by night](docs/horizon.png)

### Billet

White background with the time in colour. The line under the time is the battery gauge.

![Billet by day and by night](docs/billet.png)

### Rappel

Black and white until an event is less than an hour away: the bottom then turns to the chosen colour and counts down the minutes. The line around the screen is the battery gauge.

![Rappel at rest and before an event](docs/rappel.png)

### Colonnes

The time in large digits on the left, the day on the right. The line between them is the battery gauge.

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
cd pebble-round2-faces/horizon   # or billet, rappel, colonnes
npm install
pebble build
```

To send it to the watch, enable the [developer connection](https://developer.repebble.com/guides/tools-and-resources/developer-connection/) in LAN mode in the Pebble app, then run:

```sh
pebble install --phone <PHONE_IP>
```

## Settings

Pick the colour in the settings of the face, in the Pebble app.

| Face | Colours |
| --- | --- |
| Horizon | blue (default), teal, brick, amber, light green |
| Billet, Rappel, Colonnes | blue (default), teal, brick |

Horizon also has a night mode (`Mode nuit`, on by default): the sky turns dark blue between sunset and sunrise.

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
