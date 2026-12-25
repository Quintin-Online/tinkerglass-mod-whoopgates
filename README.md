# Whoop Gates (`whoopgates`)

A [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) mod for DJI Goggles 3: virtual AR racing gates for
tiny whoops. Each gate has a printed AprilTag, which says what the gate looks like; put it up in the room, and the gate appears beside it in the goggles.

![Two gates beside their AprilTags, in the goggles' recording of a DJI O4 camera](docs/screenshots/gate.jpg)

**Status: beta.** Flown on DJI Goggles 3 (firmware `01.00.1600`) with two drones: a BETAFPV Air65 II Brushless Whoop - Freestyle, analog, and a BETAFPV Meteor65 Pro II Drone HD with DJI O4 Wide, digital.

**For the best results use a DJI O4 Wide.** It showed the gates sooner and more often than analog: see [Flight results](#flight-results).

## Using it

1. **Gates**: choose how many, and each one's shape, size, colour and the side of its AprilTag it stands on.
   Nothing is saved: the printed sheets are the gates. BACK goes back one screen, and from Gates and Calibrate lens to the tinkerglass menu; holding BACK closes everything.
2. **Gates > Generate Gates**: choose A4 or Letter. The sheets are saved as `DCIM/WhoopGates/gates-A4.pdf` (or `gates-Letter.pdf`) on the
   microSD card.
   - **Send over Wi-Fi**: then switch Network on, then [AirDrop](https://github.com/Quintin-Online/tinkerglass-mod-airdrop), and download the file in a browser.
   - **Save to microSD**: then take the card out and print the file from a computer.
3. Print all pages at 100 % size. Each gate has a page; the last page is for calibrating the lens.
4. **Calibrate lens**: one lens is saved, so do it again when you change to another drone camera. Put the last page up flat, hold the drone in one place in
   front of it and only turn it, until the page was seen in all parts of the picture. The screen shows which parts are missing and, with a drawing of the drone, what to do
   (closer, back, nose left, nose up …), and says when the calibration is done.

   ![Calibrate lens over a simulated camera picture: the drawing of the drone says to move closer, then to turn the nose left; green frames where the page is still to be seen](docs/screenshots/calibrate.jpg)

5. Put each sheet up flat and upright, facing the drone. The sheet says what the gate looks like and on which side it appears; for
   another look print another sheet. Up to three gates can be exactly the same:
   shape, size, colour and side. Change any one of these and you can have three more, so three medium blue squares on the left of their AprilTags
   and three on the right make six.
6. **Show gates**: switch it on and fly. Without a calibrated lens it shows no gates and says so over the video. It cannot be on together with another mod that draws over the video (OverLap, PC Display).

### Racing together

The printed sheets are the gates, so several pilots can fly the same track. Each needs DJI Goggles 3 with this mod, and calibrates the lens for the camera of their own drone. Everyone then sees the same gates in the same places.

## What it does on the goggles

- It adds no code to the stock UI, hooks nothing of DJI's and opens no network connection. AirDrop, which this mod requires together with Network, sends the sheets.
- Calibrate lens and Show gates read the video layer from the display's memory (`/dev/mem`, opened for reading only), and what the display shows from `/proc/display`.
- Show gates draws on the overlay layer (GFX1), below DJI's menus and signs. DJI's AR service owns that layer: Show gates stops it, and starts it again when it ends, also after a crash.
  If the program is killed, the next run of Show gates or a restart of the goggles starts the service again.
- [NAPA](https://github.com/zwatx/NAPA) finds the AprilTags. A search of the whole picture finds new ones, and takes about 21 % of one processor core with analog and 30 % with the DJI O4 Wide (from the log of the flights below; it is limited to 40 %).
  Known ones are followed in a small part of every picture. One that cannot be read, in a blurred picture for example, is followed for up to 0.7 s by what it looked like.
- While the picture has another shape than the lens was calibrated for, a video from the Album for example, Show gates waits without gates.
- Every 10 s Show gates writes to the log how long its steps took and how many AprilTags it read.
- These are all the files it writes, besides the log:

  | File | |
  |---|---|
  | `lens`, in the mod's data folder | the calibrated lens |
  | `gates-A4.pdf` or `gates-Letter.pdf`, in `DCIM/WhoopGates` on the microSD card | the sheets to print |
  | `fly.state` and `status`, in the mod's run folder | whether Show gates is on, and what the mod's page shows |
  | `launch-whoopgates-…`, in tinkerglass's run folder | the request to open the tinkerglass menu again |

## Flight results

Two flights with the analog drone and a short one with the digital one, with the same build and two printed gates, indoors. From the goggles' own recordings and the mod's log.

| | DJI O4 Wide (digital) | Analog |
|---|---|---|
| Drone | BETAFPV Meteor65 Pro II Drone HD w/ DJI O4 Wide | BETAFPV Air65 II Brushless Whoop - Freestyle |
| Calibrating the lens | 6 pictures in 9 s, fits to 1.9 pixels | 6 pictures in 13 s, fits to 1.4 pixels |
| Approaches to a gate | 10 | 49 |
| Gate never shown | 0 | 0 |
| Gate appears after its AprilTag can first be read (median) | less than 0.1 s | 0.3 s |
| The same, at most | 0.6 s | 0.9 s |
| Gate shown, of the pictures in which its AprilTag can be read | 97 % | 85 % |
| Gate missing for a moment during an approach | never | never |
| Gate more than two widths of its AprilTag away from where it should be, of the pictures in which both are whole | 1 of 566 | 0 of 1479 |
| Pictures a second that `fly` took in flight | 53 to 57 | 41 to 54 |
| Overlay pictures the display refused | 1 of 1398 | 0 of 2099 |
| Search of the whole picture, of one processor core (average; at most, over 10 s) | 30 %; 31 % | 21 %; 24 % |

Also seen on the goggles: DJI's quick menu and a DJI notice on top of the gates, the same track flown with both drones, and a video from the Album played while Show gates was on.

What is not perfect yet:

- With an analog camera, small gates far away shake now and then.
- In a hard turn a gate trails behind its AprilTag for a moment, and the AprilTag is read less often.
- An AprilTag under the crosshair in the middle of the picture is read less often.

## Planned

- A lap timer.

## Developing

Place the checkout under the platform's `mods-external/` (docs/dev.md, Local mod checkouts). The analog camera's tests also
need the Analog FPV mod's checkout there, as `analog`; without it they are skipped.

```sh
pnpm tg dev build --only=whoopgates     # compile for the goggles; regenerates gen/ from contract.json
export NODE_OPTIONS="--import $PWD/node_modules/tsx/dist/loader.mjs"   # only where node cannot run TypeScript itself
node --test "mods-external/whoopgates/test/**/*.test.ts"        # host tests (Linux, a C compiler)
TG_ASAN=1 node --test "mods-external/whoopgates/test/**/*.test.ts"  # the same under ASan and UBSan
node mods-external/whoopgates/test/camera/range.ts                    # how far each simulated camera reads a marker; takes about a minute
```

| Source | |
|---|---|
| `src/setup.c`, `src/calibrate.c`, `src/fly.c` | the programs: the Gates screen, Calibrate lens, Show gates |
| `src/screens/` | what the screens share, their rows and messages |
| `src/course/` | the gates, and the number of the AprilTag that stands for each |
| `src/lens/` | the lens: its model, the calibration, the saved file |
| `src/see/` | the picture on the panel, the AprilTags in it and how they stand |
| `src/fly/` | following the AprilTags, drawing the gates, the overlay |
| `src/print/` | the sheets, as a PDF on the microSD card |
| `test/` | the tests, in the same folders; `camera/` simulates the cameras |
| `third_party/napa` | NAPA, with only the tag family the gates use |
| `contract.json` | the mod's own values; `gen/` is generated from it |

## License

AGPL-3.0-or-later. See [LICENSE](LICENSE), [NOTICE](NOTICE) and [THIRD-PARTY-NOTICES](THIRD-PARTY-NOTICES).
