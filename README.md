# Minnty Mod Menu for GTA V

A small cheat menu for the story mode of GTA V Enhanced, made for playing with a
controller. It needs [Script Hook V](https://www.dev-c.com/gtav/scripthookv/),
which isn't included. Don't use it online.

## Installing

1. Install Script Hook V. Remove its `NativeTrainer.asi` from the game folder, as
   that answers to the same key.
2. Download the zip file from the
   [latest release](https://github.com/minntylabs/minnty-mod-menu/releases/latest), and
   copy `MinntyModMenu.asi` and `MinntyModMenu.ini` from it to the game folder.
3. Restart the game.

## Using it

With an Xbox controller, or one that Windows treats as one:

| Buttons | |
|---|---|
| Hold Start, press Back | open the menu, or close it from anywhere in it |
| D-pad up and down | move |
| A, or D-pad right | choose |
| B, or D-pad left | back. B also closes the main menu |
| Hold Start, press A | in a list of vehicles, preview the highlighted one |
| Hold Start, press D-pad right | next Self Radio track |
| Hold Start, press D-pad up or down | the game's volume, as in Windows' volume mixer |

While the menu is open the sticks and triggers still play the game, and the other
buttons do nothing.

On the keyboard:

| Key | |
|---|---|
| F4 | open the menu |
| F9 | close it, from anywhere in it |
| Number pad 8 and 2 | up and down |
| Number pad 5 or 6 | choose |
| Number pad 9 | in a list of vehicles, preview the highlighted one |
| Backspace, number pad 0 or 4 | back; does nothing in the main menu |

On a colour, a volume, an angle or the radio station, left and right change it instead.

## What is in it

| Page | Option | |
|---|---|---|
| PRESET RIDES | START | Five rides, each with its own vehicle, time and weather, such as a Bati 801 in the rain at 6 AM or 6 PM, whichever is sooner. Goes forward to the time, changes the weather, and spawns the vehicle if the player is on foot |
| | VEHICLE, TIME, WEATHER | Change the ride. Each can also be left out |
| PLAYER | INVINCIBLE | |
| | NEVER WANTED | The police never come after the player. Off at first, and best left off in missions about the police |
| | LOSE A WANTED STAR | One star fewer |
| | SUPER JUMP (X) | On foot, the jump button jumps very high, instead of the normal jump or climbing over things. Works in the air too, and again as soon as the player lands. Until landing the left stick steers and speeds up. B, or left Ctrl, comes straight down fast. Falling from such a jump does no harm, and the parachute is put away until landing. Off at first |
| | SUPER RUN (A) | Sprinting on foot is several times faster and never tires the player. The legs move only slightly faster than normal. Running into things or off edges does no harm. Off at first |
| WEAPON | ALWAYS HAVE ALL | Every two seconds, replaces any that are missing |
| | GIVE ALL NOW | Also fills up the ones the player has |
| | HELLBRINGER: LASER | The Unholy Hellbringer, a ray gun, fires the laser wherever the crosshair points, for as long as the trigger is held. Only on foot |
| | UP-N-ATOMIZER: LEVITATE | The Up-n-Atomizer, a ray pistol, throws the vehicle or person it hits through the air, away from the player but turned at random to either side and upwards. On foot it fires as fast as the trigger is pulled, or five times a second if held |
| | EQUIP LASER GUN, EQUIP LEVITATING GUN | Puts the Hellbringer or the Up-n-Atomizer in the player's hands. Only on foot |
| | LASER COLOUR, LASER VOLUME | The same as in VEHICLE, and for both lasers |
| VEHICLE | SPAWN A VEHICLE | By type, then by the name used in the game |
| | (preview) | Shows a vehicle turning on a black background, before spawning it or choosing it for a preset ride. The player is held still and can't be hurt meanwhile |
| | START IN DRIVER'S SEAT | Puts the player straight into a spawned vehicle |
| | INVINCIBLE | The vehicle the player is in |
| | SEAT BELT | The player can't be thrown out, or off a motorbike |
| | JUMP (D-PAD UP) | A long jump, as if off a ramp. Works in the air too, and the left stick steers until landing |
| | BOOST WITH A | Holding it goes well beyond the normal top speed |
| | KNOCK ASIDE | Other vehicles that are hit are thrown aside and dented, and the player loses little speed |
| | EXTRA CHAOS | Like KNOCK ASIDE, whether that is on or not, but they are thrown much harder and the player loses hardly any speed. Off at first |
| | LASER (HOLD D-PAD RIGHT) | Beams from the headlights that blow up any vehicle they touch, set fire to people, throw both backwards, and set fire to trees, bushes and wood. They are aimed at the nearest vehicle ahead when fired, and then only turn with the player's vehicle until the button is let go. A tap still switches the headlights, but a convertible's roof can't be moved while this is on |
| | LASER COLOUR | Orange, red, yellow, green, sky blue, blue, purple, pink or white. D-pad left and right, or number pad 4 and 6, change it |
| | LASER VOLUME | D-pad left and right, or number pad 4 and 6, change it |
| | NO BIKE HELMET | The player never wears a helmet on a motorbike |
| | BIKE VIEW ANGLE | How many degrees higher than normal the first-person view on motorbikes looks, up to 45; 0 is the game's own. D-pad left and right, or number pad 4 and 6, change it |
| TIME | HOUR FORWARD, HOUR BACK, STOP THE CLOCK | |
| WEATHER | KEEP THIS WEATHER | Stops the game from changing it |
| MISC | NEXT RADIO TRACK | For Self Radio. Presses `=`, the game's own key for it |
| | SELF RADIO FIRST | Every vehicle starts on Self Radio |
| | SKIP ADVERTS | Keeps adverts off Self Radio, when the game's Self Radio setting is Sequential or Random |
| | ALWAYS-ON RADIO | The radio also plays on foot, and in vehicles without one. It carries on with the station last heard in a vehicle, or Self Radio if there is none. Silent in cutscenes. Off at first |
| | STATION | The radio station, in a vehicle or with ALWAYS-ON RADIO on foot. D-pad left and right, or number pad 4 and 6, change it |
| | AUTO CAMERA | First person in vehicles, the closest third person view on foot |
| ALL CHEATS | | Off, nothing above that is on or off does anything, except START IN DRIVER'S SEAT, and the game plays normally. Each remembers its setting for when this is on again. Things done once, such as spawning a vehicle, still work |

Jump, boost, knock aside, extra chaos and the laser work in cars and on motorbikes. On the keyboard, jump
is the up arrow, boost is X and the laser is H. The super jump is the space bar, steered with W, A, S and D, and the super run is left Shift.

Switches and preset rides stay as they were left when the game restarts, in
`MinntyModMenuSwitches.ini`; delete that to go back to the normal ones. STOP THE CLOCK
and KEEP THIS WEATHER always start off.

How the jump, boost, knock aside and extra chaos feel, how far to the side the laser aims, how hard the Up-n-Atomizer throws, how high and fast the super jump goes, and how fast the super run is, are set in
`MinntyModMenu.ini`, which can be changed while playing.

## Building

`./build.sh` makes `MinntyModMenu.asi`. It needs MinGW (`x86_64-w64-mingw32-g++`).

`tests/run.sh` also tests it without the game, under Wine, against a stand-in for
Script Hook V with a small pretend world and no real physics. `tests/preview.py`
then draws the menu's pages as pictures.

| Path | |
|---|---|
| `src/controller/` | Which of the controller's buttons the game sees, and the game's volume |
| `src/menu/` | Keys, moving around, how it looks, and what is in it (`pages.cpp`) |
| `src/player/`, `src/vehicle/`, `src/world/` | What the options do |
| `src/laser/` | The laser: what it does, aiming from headlights, looks, light, fires and sound |
| `src/guns/` | The guns that fire the laser and levitate |
| `src/repairs/` | Mends faults in the game itself |
| `src/core/` | Script Hook V, the game's functions, switches and settings |
| `src/data/` | Vehicles and weapons, rebuilt by `tools/update_lists.py` |
| `tests/` | The tests |

To add an option that is on or off: add it to `switches.h` and to the list in
`switches.cpp`, put it on a page in `pages.cpp`, and check it with `active()` where it
matters, so that ALL CHEATS can turn it off.

Worth knowing:

- The menu steps in between the game and XInput, Windows' way of reading a controller,
  so a press meant for the menu never reaches the game. The game sees Start only once
  it is let go, as it may be part of a combination.
- A separate controller program can press these
  keys, without seeing whether the menu is open. So F4 must only
  open it, F9 must only close it, and Backspace must do nothing in the main menu.
- The game has no script function for a vehicle's mass, so `ramming.cpp` throws the
  other vehicle and gives the player's its speed back.
- The game brings adverts back to Self Radio when songs fail to start, and no script
  function stops that, so `adverts.cpp` changes one byte of the game's code in memory.
  A game update could move that code: then it changes nothing, and says so.
- `src/repairs/` mends two faults in the game by changing its code in memory, whatever is
  switched on or off. If a game update moves that code, it is left alone.
  - `startup_freeze.cpp`: the game sometimes froze for ever during the Rockstar startup
    video, as one thread could use up the signal from the graphics card that another was
    waiting for. `MinntyModMenu.log` says whether the repair is in use, and each time it
    has prevented a freeze.
  - `self_radio_rest.cpp`: while Self Radio plays, the game kept a whole processor core
    busy for nothing.
- The motorbike views are changed in memory too, by `bike_cameras.cpp`, which searches for
  them for some seconds after the game starts.
- The laser's sound is made by `laser_synth.cpp` and played through Windows, not by the
  game, so the game's own volume settings don't affect it. LASER VOLUME does, and so
  does Start with D-pad up or down.
- The lasers reach 5 km, but the game only has vehicles and people within a few hundred
  metres of the player. Aiming from headlights looks no further than 200 m.
- The boost is a push, not a set speed, so that hills still slow it.

## Licence

[MIT](LICENSE). The lists of vehicles, weapons and functions come from
ScriptHookVDotNet: see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). This
project isn't connected with Rockstar Games or Script Hook V.
