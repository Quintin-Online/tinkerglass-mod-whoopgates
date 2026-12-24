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
