# Whoop Gates (`whoopgates`)

A [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) mod for DJI Goggles 3: virtual AR racing gates for
tiny whoops. Each gate has a printed AprilTag, which says what the gate looks like; put it up in the room, and the gate appears beside it in the goggles.

![Two gates beside their AprilTags, in the goggles' recording of a DJI O4 camera](docs/screenshots/gate.jpg)

**Status: beta.** Tested on DJI Goggles 3 (firmware `01.00.1600`) with a BETAFPV Air65 II Brushless Whoop - Freestyle, analog, and a BETAFPV Meteor65 Pro II Drone HD with DJI O4 Wide, digital: with both the lens was calibrated, and the gates are in the flight's recording. Still to be validated: see below.

**For the best results use a DJI O4 Wide.** Of these two drones the one with the O4 showed the gates sooner and more often: see [Flight results](#flight-results).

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

- `setup` and `calibrate` run while their screens are open, `fly` while Show gates is on. They add no code to the stock UI and hook nothing of DJI's.
- `calibrate` and `fly` read the display's video layer from memory (`/dev/mem`, opened for reading only), for digital and analog alike.
- `fly` draws on the overlay layer (GFX1). It stops DJI's AR service, which owns that layer, and starts it again when it ends, also after a crash. When `fly` is killed
  it cannot: then the next run of Show gates starts the service again when it ends, or a restart of the goggles does. A service that was off already stays off. DJI's menus and signs stay on top
  of the gates.
- `fly` finds new AprilTags by searching the whole picture with [NAPA](https://github.com/zwatx/NAPA), in a thread of its own, for at most about 40 % of one processor core, and follows the
  known ones in small parts of every picture it takes. An AprilTag that cannot be read, in a blurred picture for example, is followed for up to 0.7 s by what it looked like when it was read last; that is kept in memory only.
  A gate whose AprilTag is not found any more is drawn for up to 0.7 s longer, where it is guessed to be.
- To know what the display shows, `calibrate` and `fly` read `/proc/display/regcfg` and `/proc/display/plane`. For the overlay `fly` uses DJI's display library with
  `/dev/ion0` and `/dev/dji_display`; it stops and starts the AR service with the property `dji.arhome_service`.
- While the picture has another shape than the lens was calibrated for (a video from the Album, or another camera), `fly` shows no gates and waits; DJI's AR service stays stopped meanwhile.
- Switching Show gates off sends the running `fly` a SIGTERM.
- `calibrate` writes to the log what it asks for and the lens it finds.
- `fly` writes to the log when its state or the picture's size changes, when it stops or starts DJI's AR service, when the overlay first shows, and, when it closes, how many of its pictures the display showed and
  refused. A refused one is an error in the log only after 25 in a row.
- Every 10 s and at the end `fly` writes to the log how long each step took, how long following took at most, how much of that was work and in how many places and pixels, how many of the AprilTags it follows were read, how many searches found one, how many searched pictures held rows of
  two pictures, and how idle the processor is (from `/proc/stat`).
- It **saves only the calibrated lens**; the gates are not saved, the printed sheets are the gates. All it **writes**, besides its lines in the log:

  | File | |
  |---|---|
  | `lens`, in the mod's data folder (`TG_DATA_DIR`) | the calibrated lens, when Calibrate lens is done |
  | `gates-A4.pdf` or `gates-Letter.pdf`, in `DCIM/WhoopGates` on the microSD card | the sheets to print, only when you choose Send over Wi-Fi or Save to microSD |
  | `fly.state`, in the mod's run folder (`TG_RUN_DIR`) | that Show gates is on; gone when it is off |
  | `status`, in the same folder | what Home and the mod's page show while Show gates is on; it stays, with the reason, when Show gates ends because of a problem |
  | `launch-whoopgates-…`, in `menu` in tinkerglass's run folder (`TG_FILE_LAUNCH`) | the request to open the tinkerglass menu again, when you go back from the Gates or Calibrate lens screen; tinkerglass removes it when it opens the menu |

- It opens no network connection. AirDrop sends the files below the card's `DCIM` folder, over the connection of Network; this mod requires both.

## Flight results

Two flights with the analog drone and a short one with the digital one, on DJI Goggles 3, firmware `01.00.1600`, with the same build and two printed gates, indoors. From the goggles' own recordings, 30 pictures a second of them, and the mod's log.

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

With the analog camera small gates far away still shake now and then, and in a hard turn a gate trails behind its AprilTag for a moment.

## What is and is not validated

| | |
|---|---|
| The screens, the PDF and the card | host-tested (`test/`), also under ASan and UBSan |
| The AprilTags in the PDF | read back at their size, from pictures of the pages, by what `fly` finds AprilTags with (`src/see/find.c`); one is compared with AprilTag's own drawing of it |
| How far away an AprilTag is read | only in simulated pictures (`test/camera/view.c`, `test/camera/air.c`): no motion blur, no uneven light, no video compression. With an analog camera a gate is found from 2 m (`test/camera/follow.test.ts`) |
| Calibrating the lens, following an AprilTag, the gates drawn | host-tested in simulated pictures, the overlay against a stand-in for DJI's display library; **validated on hardware** with both drones: see Flight results |
| On DJI Goggles 3, firmware `01.00.1600`, with a BETAFPV Air65 II Brushless Whoop - Freestyle (analog) and printed sheets | **validated on hardware**: the gates over the video, also in the goggles' own recordings; 45 to 57 pictures a second in the log of the second flight |
| In the recordings of flights with that analog drone | first 12 approaches: a gate appeared about 1.3 s after its AprilTag could first be read, 3 times not at all, and stayed about 1 s after its AprilTag was last read. After changes, 31 approaches: about 1 s, 5 times not at all, and it stayed about 0.4 s, at most 0.75 s; its angle was still off now and then. After more changes, in the recording of a third flight with 16 approaches: about 0.75 s, 4 times not at all, and it stayed about 0.2 s, at most 0.7 s; a gate was shown in 51 % of the pictures in which its AprilTag could be read. In the recording of a fourth flight with 42 approaches: about 0.65 s, 5 times not at all, and it stayed about 0.4 s, at most 0.9 s; shown in 50 % of those pictures. Since then NAPA finds the AprilTags: see Flight results |
| Calibrating the lens with that analog drone | **validated on hardware**: before the third flight it took a wrong lens and said that it was done. Since then it refuses a lens that is less sure and asks to turn the drone, not to move the page. Before the fourth flight that took 6 pictures in 18 s, and the page's corners fitted the lens to 1.5 pixels, before to about 3.5. The distance between two AprilTags, worked out from that flight's recording, varied by 2.7 % with the new lens (8 of 10 pictures); with the wrong lens it had varied by 14 % in the third flight's |
| Calibrating the lens as it is now with the digital drone below | **validated on hardware**: see Flight results |
| On the same goggles, with a BETAFPV Meteor65 Pro II Drone HD w/ DJI O4 Wide (digital) | **validated on hardware**: calibrating the lens; the gates over the video, also in the goggles' own recording; 52 to 58 pictures a second in the log of the flight. In that recording, of a dim room, a gate was shown in 41 % of the pictures in which its AprilTag could be read, and in the recording of a later flight in 41 % too. The first look at a found AprilTag and the search take less work since: in the recording of the next flight a gate was shown in 71 % of those pictures, and appeared about 0.5 s after its AprilTag could first be read, before about 1.3 s; 3 of 30 times not at all, before 8 of 43. Since then NAPA finds the AprilTags: see Flight results |
| A flight of 1 minute 40 seconds with that digital drone, after calibrating the lens again | **validated on hardware**: 7 pictures in 16 s, the lens fits to 2.4 pixels; `fly` took 48 to 57 pictures a second in flight, and the display refused 2 of 2870 overlay pictures |
| DJI's quick menu and a DJI notice over the gates | **validated on hardware**: on top of the gates, seen in a recording |
| The same track for different drones | **validated on hardware**: the same two printed gates flown with both drones above, one after the other, each after calibrating the lens for its own camera |
| An AprilTag while the drone turns fast | is read less often. In the recordings of an earlier flight with each drone, read again as the mod reads now, from one reading to the next at most 0.4 s later: where it moves by more than 800 pixels a second it is read in 66 % of the pictures with the analog drone and in 86 % with the digital one, where it moves by less in 86 % and 95 %. In between it is followed by what it looked like: host-tested, and **validated on hardware** with both drones: see Flight results |
| An AprilTag under the crosshair in the middle of the picture | is read less often: the crosshair covers its squares. In the same recordings, with the build of those earlier flights, 60 to 120 pixels high: in 72 % of the pictures with the analog drone and in 41 % with the digital one, away from the crosshair in 98 % and 99 % |
| A video from the Album while Show gates is on | **validated on hardware** after gates over a DJI O4's picture, with Show gates switched off and on again in between: `fly` waited without gates, the goggles' buttons worked afterwards, and Show gates switched off |

## Planned

- A racing gate timer: the time from gate to gate and for the whole track, with lap times and the best lap in the goggles. The AprilTags already tell the gates apart.
- Steadier small gates with an analog camera.
- Gates that follow the picture more closely while the drone turns.

## Developing

Place the checkout under the platform's `mods-external/` (docs/dev.md, Local mod checkouts). The analog camera's tests also
need the Analog FPV mod's checkout there, as `analog`; without it they are skipped.

```sh
pnpm tg dev build --only=whoopgates     # compile for the goggles; regenerates gen/ from contract.json
export NODE_OPTIONS="--import $PWD/node_modules/tsx/dist/loader.mjs"   # only where node cannot run TypeScript itself
node --test "mods-external/whoopgates/test/**/*.test.ts"        # host tests (Linux, a C compiler)
TG_ASAN=1 node --test "mods-external/whoopgates/test/**/*.test.ts"  # the same under ASan and UBSan
node mods-external/whoopgates/test/camera/range.ts                    # how far each simulated camera reads a marker; takes over a minute
```

| Source | |
|---|---|
| `src/setup.c` | the program: the Gates screen |
| `src/calibrate.c` | the program: Calibrate lens |
| `src/fly.c` | the program: Show gates |
| `src/app.h` | the mod's name |
| `src/screens/gates.c` | the Gates screen's rows and keys, without its drawing |
| `src/screens/generate.c` | the Generate Gates screen |
| `src/screens/console.c` | opens the tinkerglass menu again |
| `src/screens/drone.c` | the drawing of the drone on the Calibrate lens screen |
| `src/screens/notice.c` | a message over the video while no screen of the mod is open |
| `src/screens/frame.c` | what the screens share: the card with rows under a title |
| `src/course/course.c` | the gates, and the number of the AprilTag that stands for each |
| `src/lens/` | the lens: its model, the calculation, the calibration, the saved file |
| `src/see/` | the picture on the panel, the AprilTags in it and how they stand |
| `src/fly/` | following the AprilTags, the gates' shapes and light, the overlay |
| `src/print/sheet.c` | the pages: gates and lens calibration |
| `src/print/tag.c` | what an AprilTag looks like |
| `src/print/pdf.c` | the PDF file |
| `src/print/card.c` | a file on the microSD card |
| `test/` | the same folders as `src/`, `camera/` for the simulated cameras and `support/` for what the tests share |
| `third_party/napa` | NAPA: finds the AprilTags in the picture, and has the codes of the printed ones; of its nine tag families only the one the gates use |
| `contract.json` | the mod's own values; `gen/` is generated from it |

## License

AGPL-3.0-or-later. See [LICENSE](LICENSE), [NOTICE](NOTICE) and [THIRD-PARTY-NOTICES](THIRD-PARTY-NOTICES).