# Whoop Gates (`whoopgates`)

A [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) mod for DJI Goggles 3 and Goggles N3: virtual AR racing gates for
whoops. Each gate has a printed AprilTag, which says what the gate looks like; put it up in the room, and the gate appears beside, above or below it in the goggles.

![Two gates beside their AprilTags, in the goggles' recording of a DJI O4 camera](docs/screenshots/gate.jpg)

**Status: stable.** Flown on DJI Goggles 3 (firmware `01.00.1600`) with a BETAFPV Air65 II Brushless Whoop - Freestyle (analog) and a BETAFPV Meteor65 Pro II Drone HD with DJI O4 Wide (digital).
Validated on DJI Goggles N3 (firmware `01.00.0900`) with both analog and digital: the same Air65 II and a Flywoo FlyLens 85 with DJI O4 Wide. See [What is and is not validated](#what-is-and-is-not-validated).
The O4 Wide shows the gates sooner and more often: see [Flight results](#flight-results).

## Using it

1. Choose and print the gates: see [Choosing and printing gates](#choosing-and-printing-gates).
2. **Calibrate lens**: put the last page up flat and do what the screen says. One lens is saved for analog and one for digital. Do it again when you change to another camera of the same kind.
3. Put the AprilTags up flat and upright, facing the drone, anywhere in the room.
4. **Show gates**: switch it on and fly. Without a calibrated lens it shows no gates and says so over the video.

BACK goes back one screen, and from Design gates and Calibrate lens to tinkerglass. Holding BACK closes everything.

![Calibrate lens over a simulated camera picture: move closer, then turn the nose left; the next frame is amber, finished ones have a green tick](docs/screenshots/calibrate.jpg)

### Racing

With Show gates on, choose a **Game** in the menu, for a race also how many **Laps**, for Time Attack and Chase the Gates the **Time**, and close the menu.

![The menu of Whoop Gates: Game on Race with its Laps, on Time Attack with its Time, and on Chase the Gates with Time, Gate numbers and Learn track below](docs/screenshots/menu.jpg)

| Game | How it starts | What ends it | To play again |
|---|---|---|---|
| **Race** | through the first gate | its last lap | through the first gate: the clock runs at once |
| **Practice** | through the first gate | nothing | the laps go on |
| **Time Attack** | 3, 2, 1, GO when the menu is closed | 30, 60 or 90 seconds | through the first gate, from three seconds after the end: 3, 2, 1, GO |
| **Chase the Gates** | 3, 2, 1, GO when the menu is closed | 30, 60 or 90 seconds | the same as Time Attack |

When the drone crashes or its picture is lost, the clock of Time Attack and Chase the Gates runs on. A race without a gate for 30 seconds is over; in Practice only that lap is dropped. Then the first gate begins anew.

Without a saved track the goggles learn it first. LEARNING TRACK is told for three seconds: fly through all gates once, and then through the first one again. Then TRACK READY is told for three seconds with the number of gates, and the track is saved: the game can begin.
When the picture is lost while a track is learned, begin again at the first gate.
For another track, for example after moving the gates, switch **Learn track** on: it tells you the same, and switches itself off. Until the new track is complete the old one stays saved.
The status on the mod's page says how many gates the track has, that it is being learned, or, with **Gate numbers** on, that there is none yet.

- A race ends at the first gate: the clock stops at the whole time.
- When the first gate is the finish, two chequered flags stand above it instead of its number, also with Gate numbers off.
- Beside the picture you see the lap, its time and the next gate, your last lap, the best one and the best three in a row. In a 16:9 picture they are over its edges.
- A new best lap is told below them for three seconds.
- When the next race starts, the races flown to the end stay below the lap, each with its whole time and best lap: the last three beside a 4:3 picture, the last one over a 16:9 picture. They start at race 1 again with another track or number of laps, or after another Game was chosen or Show gates was off.
- **Gate numbers** shows each gate's place in the track above it, also with Game off. In Time Attack the first gate has its number also with Gate numbers off, from three seconds after the end until the next game begins. The printed sheets have no numbers: the order you fly them in is what counts.
- A missed gate is told, and is to be flown before the race goes on: go back, or start a new lap at the first gate.
- **Time Attack**: fly through as many gates of the track as you can, in any order. On the left is the time that is left, on the right your gates and the record.
- **Chase the Gates** is the same, but only the gate that is told on the left counts, and its number is bright. Below it is the one after it. The goggles choose them by chance, never the same one twice in a row.
- In both games:
  - A gate flown before the time is up counts, also when it is told only just after.
  - The time that is left turns amber at 10 seconds and red at 5. When it is up, GAME OVER is told over the picture for a second. Three seconds after the end FLY GATE 1 TO RESTART is told for a second: from then on a flight through the first gate begins the next game. The result stays until the next game.
  - Your last three games stay on the left, each with its gates, the best of them in green; over a 16:9 picture only the last one. They start at game 1 again with another game, time or track, or after Show gates was off.
  - Opening the menu ends a game, and closing it begins the next one. So does any other window of tinkerglass, such as the quick bar of the Analog mod. A game that is not played to the end is not in the list.
  - A new record is told for three seconds and kept, one for each game, whatever its time. They are gone when you learn another track.
- A lap is timed from 1.2 m before the first gate's AprilTag.
- Every gate of a track needs an AprilTag of its own: print them in one go, or make them look different.

Several pilots can fly the same track: each needs this mod, and a lens calibrated for their own drone.

### Choosing and printing gates

![Design gates: the list of gates, the page of a gate with its picture beside the AprilTag, and Print gates](docs/screenshots/gates.jpg)

1. Open **Design gates** and set **Number of gates**.
2. Open a gate and choose its shape, size, colour and the side of the AprilTag it stands on: left, right, above or below. The picture shows how it will look. Up to three gates can be exactly the same; change the shape, size, colour or side and you can have three more.
3. Back in the list, open **Print gates** and choose the paper, A4 or Letter.
4. Choose **Save to microSD**. Then take the card out and open `DCIM/WhoopGates` on a computer, or download the PDF with the [AirDrop](https://github.com/Quintin-Online/tinkerglass-mod-airdrop) mod.
5. Print all pages at 100 % size: one page for each gate, and a last page for calibrating the lens.

Or choose the gates in the tinkerglass web app, on the mod's page, with the goggles connected: **Save to goggles** puts the same PDF in `DCIM/WhoopGates` on the microSD card in the goggles. Get it from there as in step 4.

Neither the goggles nor the web app save the gates, the printed sheets are the gates. For another look, print another sheet.

## What it does on the goggles

- It adds **no code to the stock UI**, hooks nothing of DJI's and opens **no network connection**.
- Calibrate lens and Show gates **only read** the video, from the display's memory (`/dev/mem`, opened for reading only), and what the display shows, from `/proc/display`. A picture is only read when all of it is in the goggles' memory, as `/proc/iomem` has it.
- Show gates looks ten times a second at the mod's settings, and in tinkerglass's own file whether one of its windows is open, and where.
- Show gates (the program `fly`) draws on the overlay layer (GFX1) with DJI's display library (`/dev/ion0`, `/dev/dji_display`). DJI's AR service owns that layer: Show gates stops it (the property `dji.arhome_service`),
  and starts it again when it ends, also when the program itself crashes. If the program is killed, the next run of Show gates or a restart of the goggles does.
- DJI's menus are on top of the gates. Once Show gates has been switched off, DJI moves its menus down a layer; switched on again, the gates are then on top of the menus, until the goggles restart. Over an open window of tinkerglass, its menu for example, no gates, numbers or words are drawn, only the boxes with the times, which are beside the menu.
- While the picture has another shape than the lens was calibrated for, a video from the Album for example, Show gates waits without gates. DJI's AR service stays stopped meanwhile.
- It cannot be on together with another mod that draws over the video (OverLap, PC Display).
- [NAPA](https://github.com/zwatx/NAPA) finds the AprilTags. The search of the whole picture is limited to 40 % of one processor core; two of three searches are at half the picture's size, where AprilTags far away are not found. Known ones are followed in a small part of every picture; one that cannot be read, in a blurred picture for example, is followed for up to 0.7 s by what it looked like. How the camera turned is measured from the whole picture, and the gates, and where their AprilTags are looked for, turn with it. Following and drawing run in real time (SCHED_FIFO at its least priority: before the goggles' ordinary programs, behind real-time ones of a higher priority), or at nice -10 where that is refused, and rest for 1 ms after every picture; the search of the whole picture does not.
- The log says what Calibrate lens asks for and the lens it finds, when Show gates starts, stops or changes state, when a track is learned, whether the drone flew through a gate or past it when its AprilTag went out of view near it, where DJI's menus and the gates are among the display's layers whenever that changes, and once a minute how long its steps took, how many AprilTags it read, how idle the processor is (from `/proc/stat`), and how long following and drawing waited for a core (from `/proc/thread-self/schedstat`).
  With the setting **Debug log** on, it says so every 10 s, and also how many pictures a second have a gate, how long they take, what the work on them went into, in how many pictures it is not known how the camera turned, and of a gate not told as flown through where the drone was in the half second before, and at the end which real-time threads of the goggles worked most meanwhile (from `/proc`). The setting counts from the next time Show gates is switched on.
- It **writes** only its log and these files:

  | File | What it is |
  |---|---|
  | `lens`, in the mod's data folder | the calibrated lenses, one for analog and one for digital |
  | `track`, there too | the race track: its gates in the order they are flown |
  | `records`, there too | the most gates flown in Time Attack and in Chase the Gates |
  | the mod's settings | Learn track, which goes off by itself |
  | `gates-A4.pdf` or `gates-Letter.pdf`, in `DCIM/WhoopGates` on the microSD card | the sheets to print |
  | `fly.state` and `status`, in the mod's run folder | whether Show gates is on, and what Home shows |
  | `ready` and `stream.sock`, in the mod's run folder | how the web app reaches the program that saves the sheets, until it has |
  | `launch-whoopgates-…`, in tinkerglass's run folder | the request to open the tinkerglass menu again |

## Flight results

Proved on DJI Goggles 3 with both drones, analog and digital: one flight with each, indoors, four races of three laps over the same three small gates above their AprilTags, with the times on show. Measured from the goggles' recordings, the pictures a second and the search from the mod's log.

| Measured in one flight each | DJI O4 Wide | Analog |
|---|---|---|
| Gate behind the picture, typical | 0 ms | 11 ms |
| Gate behind the picture, in one picture of ten more than | 16 ms | 38 ms |
| Pictures a second that Show gates took, in the races | 49 | 45 |
| Pictures in which the gate had not moved with its AprilTag | 23 % | 39 % |
| Gate appears after its AprilTag can first be read, typical | 0.10 s | 0.15 s |
| Search for AprilTags, of one processor core | 24 % | 10 % |

What is not perfect yet is in the [Backlog](#backlog).

## What is and is not validated

On DJI Goggles 3, except where Goggles N3 is named.

| What | How far |
|---|---|
| The screens, the PDF and the card | host-tested (`test/`), also under ASan and UBSan; the screens and the PDF **validated on hardware**: the lenses were calibrated and the gates flown with the printed pages |
| The AprilTags in the PDF | read back at their size, from pictures of the pages, by what `fly` finds AprilTags with (`src/see/markers/find.c`); all are compared with AprilTag's own table |
| How far away an AprilTag is read | host-tested in simulated pictures; **validated on hardware** with both drones |
| Calibrating the lens, following an AprilTag, the gates drawn | host-tested in simulated pictures, the overlay against a stand-in for DJI's display library; **validated on hardware** with both drones: see Flight results |
| DJI's quick menu and a DJI notice over the gates | **validated on hardware** with DJI's menus at their usual place: on top of the gates, seen in a recording |
| The gates and DJI's menus never at the same place among the display's layers | host-tested; **validated on hardware**, also with Show gates switched off and on again |
| The same track for different drones | **validated on hardware**: the same three printed gates flown with both drones, one after the other, each after calibrating the lens for its own camera |
| A video from the Album while Show gates is on | **validated on hardware** after gates over a DJI O4's picture, with Show gates switched off and on again in between: `fly` waited without gates, the goggles' buttons worked afterwards, and Show gates switched off |
| The tilt of a gate on the way in | host-tested in simulated pictures of both cameras; **validated on hardware** with both drones |
| The Calibrate lens screen | host-tested; **validated on hardware** with both drones |
| A lens for analog and one for digital, and Show gates using the one for the drone that is flown | host-tested; **validated on hardware** with both analog and digital: each calibrated once; digital was refused until it was calibrated, and back on analog the gates were shown without calibrating again |
| The picture of a gate on its page, Print gates | host-tested; **validated on hardware**: the three gates and the calibration page of the flights in Flight results were set up and printed with it |
| Following and drawing in real time, two of three searches at half the picture's size | host-tested; **validated on hardware** with both drones: see Flight results |
| AprilTags of the family tag36h10 | host-tested; **validated on hardware** with both drones: see Flight results |
| Learning a track, laps, their times, the finish and the gates' numbers | host-tested; **validated on hardware** with both drones: with each, four races of three laps over three gates, and with a DJI O4 Wide one of ten laps |
| Whether the drone flew through a gate or past it | host-tested; its limits were chosen on two flight recordings, with small gates above their AprilTag; **validated on hardware** with both drones: with a DJI O4 Wide, of 125 passes in two flights 107 were told as flown through, 2 as flown past and 16 as not known, at least one of which was flown through; with analog, of 67 passes in one flight 55 as flown through and 12 as not known. A gate counts also when the drone flies up to 39 cm outside its opening; near it, the log can also say that it is not known |
| The last three races below the lap, the number of gates in the status on the mod's page | host-tested; **validated on hardware**: the races with both drones, the status with analog |
| Time Attack and Chase the Gates with their countdown and records, playing again through the first gate, the last games on the left, a new best lap being told, LEARNING TRACK and TRACK READY | host-tested; **validated on hardware** with both drones: with each, three games of Time Attack one after the other, and three of Chase the Gates; in Time Attack 17, 20 and 19 gates were counted with analog, 13, 12 and 16 with a DJI O4 Wide, as many as the log says were flown through |
| The time in amber and red, and GAME OVER | host-tested; **validated on hardware** with a DJI O4 Wide: in a recording of three games of Chase the Gates the time turns amber at 10 seconds and red at 5, and GAME OVER is there for a second |
| Time: games of 30, 60 and 90 seconds | host-tested; **validated on hardware** with analog: in a recording four games of Time Attack and five of Chase the Gates, each of 30 seconds; games of 60 seconds were flown with both drones. 90 seconds not seen on the goggles yet |
| FLY GATE 1 TO RESTART, and the first gate's number after a game of Time Attack | host-tested; **validated on hardware** with analog: in the same recording it is told after each of the nine games, three seconds after the end, and seven times the first gate began the next game; with Gate numbers off the first gate had its number from then on until the next game |
| Learning that begins by itself when a game is chosen and no track is saved | host-tested; **validated on hardware** on DJI Goggles N3 with analog: it began when a game was chosen, and the track of three gates was learned |
| The gates, their numbers and the words over the picture behind the open tinkerglass menu | host-tested; **validated on hardware** with a DJI O4 Wide: in a recording nothing of them is drawn where the menu is, up to the picture in which the mod sees that it is closed |
| Only the last race over a 16:9 picture, refusing a picture outside the goggles' memory | host-tested; not seen on the goggles yet |
| DJI Goggles N3 | **validated on hardware** with both analog and digital: the lens calibrated and three gates drawn above their AprilTags; with analog also a track learned, two races of three laps, one game of Time Attack and one of Chase the Gates |
| The mod's page in the web app | host-tested, with the program on the goggles behind it; **validated on hardware**: three gates chosen in Chrome, their PDF saved on the microSD card |

## Backlog

- A gate now and then has a wrong tilt for a moment: in 1.7 % of the pictures of a flight with a DJI O4 Wide, for up to 0.4 s.
- On analog, small gates far away shake now and then.
- A gate that was flown through is now and then not told as such. When it is the first gate, neither the lap that ends there nor the one that starts there is a best one.
- A missed gate is not always told.

## Developing

Place the checkout under the platform's `mods-external/` (docs/dev.md, Local mod checkouts). The analog camera's tests also
need the Analog FPV mod's checkout there, as `analog`; without it they are skipped.

```sh
git clone https://github.com/tinkerglass-org/tinkerglass
git clone https://github.com/Quintin-Online/tinkerglass-mod-whoopgates tinkerglass/mods-external/whoopgates
cd tinkerglass && pnpm install
pnpm tg dev build --only=whoopgates     # compile for the goggles; regenerates gen/ from contract.json
export NODE_OPTIONS="--import $PWD/node_modules/tsx/dist/loader.mjs"   # only where node cannot run TypeScript itself
node --test "mods-external/whoopgates/test/**/*.test.ts"        # host tests (Linux, a C compiler)
TG_ASAN=1 node --test "mods-external/whoopgates/test/**/*.test.ts"  # the same under ASan and UBSan
TG_TSAN=1 node --test "mods-external/whoopgates/test/fly/{run,follow}/*.test.ts"  # the units with threads, under ThreadSanitizer
node mods-external/whoopgates/test/camera/range.ts                    # how far each simulated camera reads a marker; takes about a minute
```

The host tests reach 99.9 % of the lines in `src/` (3715 of 3717, counted with gcov). [Mull](https://github.com/mull-project/mull) changes the code in small ways to see whether the tests notice.

| Source | What it does |
|---|---|
| `src/setup.c`, `src/calibrate.c`, `src/fly.c`, `src/sheets.c` | the programs: the Design gates screen, Calibrate lens, Show gates, and saving the sheets for the web app |
| `web/` | the mod's page in the web app |
| `src/screens/` | `gates/`: the Design gates and Print gates screens; `lens/`: what Calibrate lens draws; `shared/`: messages, whether the tinkerglass menu is open, and the way back to it |
| `src/course/` | the gates, and the number of the AprilTag that stands for each |
| `src/lens/` | the lens: its model, the calibration, the saved file |
| `src/see/` | `picture/`: the picture on the panel; `markers/`: the AprilTags in it and how they stand; `swing/`: how the camera turned, from the whole picture |
| `src/draw/` | what is drawn on, and where something is on it; the gates' shapes and their glow, characters and words, the finish's flags |
| `src/fly/` | `follow/`: following the AprilTags; `display/`: the overlay, `layer/` it is on, and what is `drawn/`: the gates, their numbers, the times and a countdown; `run/`: its pace, its priority, its clocks, its cost, its status and its switch |
| `src/race/` | the race, its switches and what is told of it; `passes/`: whether and when the drone flew through a gate, from where it was before its AprilTag went out of view; `track/`: the race track and its file; `laps/`: the laps over it and their times; `games/`: which game was chosen, and the games against the clock with their records |
| `src/store/` | files of numbers in the mod's data folder: the track and the records |
| `src/log/` | what the mod writes to the goggles' log |
| `src/text/` | writing a text into its place, and reading a number from one |
| `src/print/` | the sheets, as a PDF on the microSD card |
| `test/` | the tests, in the same folders; `camera/` simulates the cameras |
| `third_party/napa` | NAPA, with only the tag family the gates use |
| `contract.json` | the mod's own values; `gen/` is generated from it |

## License

AGPL-3.0-or-later. See [LICENSE](LICENSE), [NOTICE](NOTICE) and [THIRD-PARTY-NOTICES](THIRD-PARTY-NOTICES).
