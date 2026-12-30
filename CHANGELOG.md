# 1.0.0

- Calibrate lens saves one lens for analog and one for digital, and Show gates uses the one for the drone that is flown.
- After the update calibrate the lens again, once with analog and once with digital: the lens saved by an earlier version is not used.
- The log says which lens is saved and used, and why one cannot be saved. What the user does, or is to do, is no longer told as a warning or an error.
- Three seconds after a game of Time Attack or Chase the Gates FLY GATE 1 TO RESTART is told over the picture for a second. From then on a flight through the first gate begins the next game, before from five seconds on. In Time Attack the first gate has its number from the same moment until the next game begins, also with Gate numbers off.
- Time Attack and Chase the Gates take 30, 60 or 90 seconds, as chosen in Time; 60 as before when nothing is chosen.
- The mod is no longer beta.
- A new picture for the marketplace and the README.
- 765 host tests, also run under ASan and UBSan, and those of the units with threads under ThreadSanitizer. They reach 99.9 % of the lines in `src/`.

# 0.2.6

- The mod can be installed on DJI Goggles N3 with firmware 01.00.0900 too.

# 0.2.5

- Racing: the goggles learn a track that is flown once, by themselves when a game is chosen and no track is saved, or with Learn track. LEARNING TRACK, and TRACK READY with the number of gates, are told over the picture for three seconds. Game times the laps over the track, Gate numbers shows each gate's place in it. A race of 3, 5 or 10 laps ends at the first gate, which then has chequered flags above it, with its whole time; Practice has no end.
- Two games against the clock, Time Attack and Chase the Gates: after the tinkerglass menu is closed 3, 2, 1, GO is called out, then 60 seconds run down. In Time Attack every gate of the track that is flown through counts, in Chase the Gates only the one that is told, chosen by chance. The time that is left turns amber at 10 seconds and red at 5, and at the end GAME OVER is told for a second. The most gates are kept as each game's record, until another track is learned. From five seconds after the end a flight through the first gate begins the next game. The last three games stay on the left with their gates; over a 16:9 picture only the last one.
- The mod's page in the web app says how to play.
- The status on the mod's page says how many gates the track has, that it is being learned, or that there is none yet when Gate numbers is on. For a picture of another shape than the lens was calibrated for it says what to do.
- The laps are shown in two boxes: the lap, its time and the next or a missed gate on the left; the last lap, the best one and the best three in a row on the right. When the next race starts, the last three races flown to the end stay below the lap with their whole time and best lap; over a 16:9 picture only the last one. A new best lap is told for three seconds. Times have two decimals. Beside a 4:3 picture the boxes with the times and the last races are drawn and copied to the display again only when they tell something else.
- The log says when the drone flew through a gate, or past it. With Debug log on, it also says where the drone was in the half second before, for a gate that was not told as flown through.
- Gates in the menu is now called Design gates, and Show gates comes first. When the gates cannot be shown the status is amber, no longer red.
- The printed sheets of the gates no longer have a number. Sheets printed with 0.2.4 can still be used.
- When the drone turns fast, the gates stay at their AprilTags, and when it turns away they leave the picture with them. In a flight with a DJI O4 Wide, replayed with and without this: when an AprilTag could be read again, its gate was up to 3.4° away from it nine times out of ten, before up to 18.5°.
- A gate no longer turns over because of one blurred picture of its AprilTag.
- The gates, their numbers and the words over the picture are no longer drawn over the open tinkerglass menu.
- With Debug log on, the log also says how long it takes to measure how the camera turned, and how often that is not known.
- Show gates and Calibrate lens only read a picture when all of it is in the goggles' memory. For another one there is no picture, and the log says where it was.
- Print gates has one row, Save to microSD, in place of Send over Wi-Fi and Save to microSD. The AirDrop mod can download the PDF as before.
- The mods AirDrop and Network are no longer required.
- LICENSE, NOTICE and THIRD-PARTY-NOTICES are in the mod's package.
- Some source files moved into folders of their own.
- 727 host tests, also run under ASan and UBSan, and those of the units with threads under ThreadSanitizer. They reach 99.9 % of the lines in `src/`. Of 6626 small changes [Mull](https://github.com/mull-project/mull) made to the code, one at a time, they noticed 82 %.

# 0.2.4

- The printed AprilTags are of the family tag36h10, before of tag36h11. Print the sheets and the calibration page again: those of earlier versions are not read.
- A gate can stand above or below its AprilTag too, besides left and right of it.
- Gates can be pink too.
- Following and drawing the gates runs in real time, before the goggles' ordinary programs and behind real-time ones of a higher priority.
- Two of three searches of the whole picture are at half its size.
- What cannot be seen of a gate's glow is no longer drawn, and only the lit parts are wiped and copied.
- A picture is looked for every 16 ms, before every 17.
- The log says how long everything took once a minute, before every 10 seconds, and also how long following and drawing waited for a core. The searches of the whole picture have a line of their own.
- The new setting Debug log, off by default, writes that every 10 seconds, and also how many pictures a second have a gate, how long they take, what the work on them went into, and which real-time threads of the goggles worked most.
- The source files that draw the gates' shapes and glow moved from `src/fly/draw/` to `src/draw/`.
- Calibrate lens, the lens's fit, the glow and the messages of Print gates are in smaller functions.
- The mod's page in the web app: choose the gates there too, and save their sheets to the goggles' microSD card.

# 0.2.3

- A gate takes its AprilTag's tilt sooner on the way in, and swings round less often just before the drone reaches it.
- The corners of an AprilTag are found with NAPA's corner alignment.
- Following an AprilTag that is too blurred to be read takes a fifth to a ninth of the time, measured on a computer.
- Show gates follows and draws the gates at a higher priority than the goggles' ordinary programs.
- Switched on a second time, Show gates no longer puts the gates at the place DJI's menus have among the display's layers.
- The log also says how long a picture took in all, and how much of that was work.
- The log also says where DJI's menus and the gates are among the display's layers, whenever that changes.
- A gate's page shows a picture of the gate beside its AprilTag.
- New gates each look different.
- Generate Gates is now called Print gates, and the message about gates that look the same is shorter.
- Calibrate lens has a new screen: the next frame is amber, a finished one gets a green tick, and bars show how many of the 12 are done and whether the drone is too far or too close.
- The Gates and Calibrate lens screens say that BACK goes to tinkerglass, and the message that the calibration is done says it of OK.
- The source files and their tests are sorted into subfolders.

# 0.2.2

- BACK from the Gates and Calibrate lens screens opens the tinkerglass menu again, and so does closing the message that the calibration is done. Holding BACK closes everything, as before.

# 0.2.1

- Built with tinkerglass SDK 1.6.0, before with 1.9.0.

# 0.2.0

- Beta: calibrating the lens and showing the gates work on Goggles 3, with an analog camera and with a DJI O4 Wide.
- NAPA finds the AprilTags instead of AprilTag's detector, in the whole picture and in every pixel of it.
- Calibrate lens shows with a drawing of the drone what to do, asks to turn the drone only, and refuses a lens that is less sure.
- Show gates says over the video when the lens is to be calibrated first.
- An AprilTag that cannot be read for a moment is followed by what it looked like, and its gate with it.
- AprilTags with up to three wrong cells are read, before with one.
- While an AprilTag is not seen, its gate no longer spins until it is seen from its edge.
- The log says how long finding and following the AprilTags takes. A picture the display refuses is an error in the log only when it goes on refusing.

# 0.1.0

- First version: set up the gates on the goggles and print their AprilTags, from the microSD card or with AirDrop over Wi-Fi; calibrate the lens; show the gates over the video.
