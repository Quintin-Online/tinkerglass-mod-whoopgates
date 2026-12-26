# Whoop Gates (`whoopgates`)

A [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) mod for DJI Goggles 3: virtual AR racing gates for
tiny whoops. Each gate has a printed AprilTag, which says what the gate looks like; put it up in the room, and the gate appears beside, above or below it in the goggles.

![Two gates beside their AprilTags, in the goggles' recording of a DJI O4 camera](docs/screenshots/gate.jpg)

**Status: beta.** Flown on DJI Goggles 3 (firmware `01.00.1600`) with a BETAFPV Air65 II Brushless Whoop - Freestyle (analog) and a BETAFPV Meteor65 Pro II Drone HD with DJI O4 Wide (digital).
The O4 Wide shows the gates sooner and more often: see [Flight results](#flight-results).

## Using it

1. Choose and print the gates: see [Choosing and printing gates](#choosing-and-printing-gates).
2. **Calibrate lens**: put the last page up flat and do what the screen says. One lens is saved, so do it again when you change to another drone camera.
3. Put the AprilTags up flat and upright, facing the drone, anywhere in the room.
4. **Show gates**: switch it on and fly. Without a calibrated lens it shows no gates and says so over the video.

BACK goes back one screen, and from Gates and Calibrate lens to tinkerglass. Holding BACK closes everything.

![Calibrate lens over a simulated camera picture: move closer, then turn the nose left; the next frame is amber, finished ones have a green tick](docs/screenshots/calibrate.jpg)

Several pilots can fly the same track: each needs this mod, and a lens calibrated for their own drone.

### Choosing and printing gates

![Gates: the list of gates, the page of a gate with its picture beside the AprilTag, and Print gates](docs/screenshots/gates.jpg)

1. Open **Gates** and set **Number of gates**.
2. Open a gate and choose its shape, size, colour and the side of the AprilTag it stands on: left, right, above or below. The picture shows how it will look. Up to three gates can be exactly the same; change the shape, size, colour or side and you can have three more.
3. Back in the list, open **Print gates** and choose the paper, A4 or Letter.
4. Get the PDF:
   - **Send over Wi-Fi**: switch Network on, then [AirDrop](https://github.com/Quintin-Online/tinkerglass-mod-airdrop), and download it in a browser.
   - **Save to microSD**: take the card out and open `DCIM/WhoopGates` on a computer.
5. Print all pages at 100 % size: one page for each gate, and a last page for calibrating the lens.

Or choose the gates in the tinkerglass web app, on the mod's page, with the goggles connected: **Save to goggles** puts the same PDF in `DCIM/WhoopGates` on the microSD card in the goggles. Get it from there as in step 4.

Neither the goggles nor the web app save the gates, the printed sheets are the gates. For another look, print another sheet.

## What it does on the goggles

- It adds **no code to the stock UI**, hooks nothing of DJI's and opens **no network connection**. AirDrop, which this mod requires together with Network, sends the PDF.
- Calibrate lens and Show gates **only read** the video, from the display's memory (`/dev/mem`, opened for reading only), and what the display shows, from `/proc/display`.
- Show gates (the program `fly`) draws on the overlay layer (GFX1) with DJI's display library (`/dev/ion0`, `/dev/dji_display`). DJI's AR service owns that layer: Show gates stops it (the property `dji.arhome_service`),
  and starts it again when it ends, also after a crash. If the program is killed, the next run of Show gates or a restart of the goggles does.
- DJI's menus are on top of the gates. Once Show gates has been switched off, DJI moves its menus down a layer; switched on again, the gates are then on top of the menus, until the goggles restart.
- While the picture has another shape than the lens was calibrated for, a video from the Album for example, Show gates waits without gates. DJI's AR service stays stopped meanwhile.
- It cannot be on together with another mod that draws over the video (OverLap, PC Display).
- [NAPA](https://github.com/zwatx/NAPA) finds the AprilTags. The search of the whole picture is limited to 40 % of one processor core; two of three searches are at half the picture's size, where AprilTags far away are not found. Known ones are followed in a small part of every picture; one that cannot be read, in a blurred picture for example, is followed for up to 0.7 s by what it looked like. Following and drawing run in real time (SCHED_FIFO at its least priority: before the goggles' ordinary programs, behind real-time ones of a higher priority), or at nice -10 where that is refused, and rest for 1 ms after every picture; the search of the whole picture does not.
- The log says what Calibrate lens asks for and the lens it finds, when Show gates starts, stops or changes state, where DJI's menus and the gates are among the display's layers whenever that changes, and once a minute how long its steps took, how many AprilTags it read, how idle the processor is (from `/proc/stat`), and how long following and drawing waited for a core (from `/proc/thread-self/schedstat`).
  With the setting **Debug log** on, it says so every 10 s, and also how many pictures a second have a gate, how long they take and what the work on them went into, and at the end which real-time threads of the goggles worked most meanwhile (from `/proc`). The setting counts from the next time Show gates is switched on.
- It **writes** only its log and these files:

  | File | What it is |
  |---|---|
  | `lens`, in the mod's data folder | the calibrated lens |
  | `gates-A4.pdf` or `gates-Letter.pdf`, in `DCIM/WhoopGates` on the microSD card | the sheets to print |
  | `fly.state` and `status`, in the mod's run folder | whether Show gates is on, and what the mod's page shows |
  | `ready` and `stream.sock`, in the mod's run folder | how the web app reaches the program that saves the sheets, until it has |
  | `launch-whoopgates-…`, in tinkerglass's run folder | the request to open the tinkerglass menu again |

## Flight results

Indoors, from the goggles' recordings and the mod's log. One flight with each drone and three printed gates, with AprilTags of the family tag36h11. The family the sheets have, tag36h10, has not been flown yet.

| Measured | DJI O4 Wide | Analog |
|---|---|---|
| Calibrating the lens | 7 pictures in 13 s, fits to 1.4 pixels | 4 pictures in 9 s, fits to 1.6 pixels |
| An AprilTag is read from as far as, by the calibrated lens | about 5 m | about 3 m |
| Pictures in which an AprilTag is read, gaps of over 0.5 s left out, while it moves by less than 800 pixels a second | 83 % | 80 % |
| The same, while it moves faster | 75 % | 75 % |
| Approaches to a gate | 63 | 62 |
| Gate never shown | 0 | 1, its AprilTag far away and in view for 0.8 s |
| Gate appears after its AprilTag can first be read (median) | 0.13 s | 0.35 s |
| The same, at most | 2.3 s, its AprilTag far away and read in every tenth picture | 1.9 s |
| Gate shown at its place and size, of the pictures in which its AprilTag can be read | 96 % | 78 % |
| Gate missing for 0.12 s or more while its AprilTag is in the picture, after it was shown | 3 times, for 0.2 to 0.6 s | once, for 0.4 s |
| Gate at a wrong tilt and too small for a moment during an approach, after it was right | 5 times, for 0.1 to 0.5 s | 5 times, for 0.2 to 0.5 s |
| Gate swings round just before the drone passes it, in the passes close by a gate, looked at every 0.12 s | 0 of 26 | 1 of 31 |
| Gate more than two widths of its AprilTag away from where it should be, of the pictures in which both are whole | 3 of 7296 | 26 of 3392 |
| Pictures a second that Show gates took in flight | 46 to 59 | 39 to 55 |
| Overlay pictures the display refused | 2 of 4771 | 0 of 2191 |
| Search for AprilTags, of one processor core | 30 % | 20 % |

What is not perfect yet is in the [Backlog](#backlog).

## What is and is not validated

| What | How far |
|---|---|
| The screens, the PDF and the card | host-tested (`test/`), also under ASan and UBSan; the screens and the PDF **validated on hardware**: the lenses were calibrated and the gates flown with the printed pages |
| The AprilTags in the PDF | read back at their size, from pictures of the pages, by what `fly` finds AprilTags with (`src/see/markers/find.c`); all are compared with AprilTag's own table |
| How far away an AprilTag is read | host-tested in simulated pictures; **validated on hardware** with both drones: see Flight results |
| Calibrating the lens, following an AprilTag, the gates drawn | host-tested in simulated pictures, the overlay against a stand-in for DJI's display library; **validated on hardware** with both drones: see Flight results |
| DJI's quick menu and a DJI notice over the gates | **validated on hardware** with DJI's menus at their usual place: on top of the gates, seen in a recording |
| The gates and DJI's menus never at the same place among the display's layers | host-tested; **validated on hardware**, also with Show gates switched off and on again |
| The same track for different drones | **validated on hardware**: the same three printed gates flown with both drones, one after the other, each after calibrating the lens for its own camera |
| A video from the Album while Show gates is on | **validated on hardware** after gates over a DJI O4's picture, with Show gates switched off and on again in between: `fly` waited without gates, the goggles' buttons worked afterwards, and Show gates switched off |
| The tilt of a gate on the way in | host-tested in simulated pictures of both cameras; **validated on hardware** with both drones: see Flight results |
| The Calibrate lens screen | host-tested; **validated on hardware** with both drones: see Flight results |
| The picture of a gate on its page, Print gates | host-tested; **validated on hardware**: the three gates and the calibration page of the flights in Flight results were set up and printed with it |
| Following and drawing in real time | host-tested; **validated on hardware** with a BETAFPV Air65 II Brushless Whoop - Freestyle (analog) |
| Two of three searches at half the picture's size | host-tested, also on two flight recordings; not flown yet |
| AprilTags of the family tag36h10, gates above and below their AprilTag, pink gates | host-tested; not flown yet |
| The mod's page in the web app | host-tested, with the program on the goggles behind it; **validated on hardware**: three gates chosen in Chrome, their PDF saved on the microSD card |

## Backlog

- A lap timer.
- A gate now and then takes a wrong tilt and looks too small for up to half a second, or is missing for a moment.
- On analog, small gates far away shake now and then.
- In a hard turn a gate trails behind its AprilTag for a moment.
- On analog, a gate stands still for 0.1 to 0.2 s when its AprilTag leaves the picture just before the drone flies through.
- An AprilTag under the crosshair is read less often.
- The corners of a blurred AprilTag: read more exactly in simulated pictures, not in the recordings of the flights.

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
node mods-external/whoopgates/test/camera/range.ts                    # how far each simulated camera reads a marker; takes about a minute
```

The host tests reach 99.9 % of the lines in `src/` (2135 of 2137, counted with gcov).

| Source | What it does |
|---|---|
| `src/setup.c`, `src/calibrate.c`, `src/fly.c`, `src/sheets.c` | the programs: the Gates screen, Calibrate lens, Show gates, and saving the sheets for the web app |
| `web/` | the mod's page in the web app |
| `src/screens/` | `gates/`: the Gates and Print gates screens; `lens/`: what Calibrate lens draws; `shared/`: messages, and the way back to the tinkerglass menu |
| `src/course/` | the gates, and the number of the AprilTag that stands for each |
| `src/lens/` | the lens: its model, the calibration, the saved file |
| `src/see/` | `picture/`: the picture on the panel; `markers/`: the AprilTags in it and how they stand |
| `src/draw/` | the gates' shapes and their glow |
| `src/fly/` | `follow/`: following the AprilTags; `display/`: the overlay and the gates on it; `run/`: its pace, its priority, its clocks, its cost and its switch |
| `src/print/` | the sheets, as a PDF on the microSD card |
| `test/` | the tests, in the same folders; `camera/` simulates the cameras |
| `third_party/napa` | NAPA, with only the tag family the gates use |
| `contract.json` | the mod's own values; `gen/` is generated from it |

## License

AGPL-3.0-or-later. See [LICENSE](LICENSE), [NOTICE](NOTICE) and [THIRD-PARTY-NOTICES](THIRD-PARTY-NOTICES).