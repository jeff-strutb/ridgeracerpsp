# Ridge Racer (PSP) decompilation

A decompilation of *Ridge Racer* for the PSP (USA, `BOOT.BIN`) to C and C++ that compiles
back to the original bytes, and the native game made from it for macOS, Windows, Linux, iPhone, iPad and Android.

## Bring your classic game to a new generation

**Jeffrey Wilbur, Strut B, LLC** ·
[retro@strutb.com](mailto:retro@strutb.com)

If you hold the rights to a classic game, I would love to help it live
again. This repository shows what I do: I take a shipped game back
to readable, commented source that rebuilds the original program byte for
byte, prove every routine behaves exactly as the original did, and then
run that source natively on today's hardware, with no emulation of any
processor. From there the game can grow: 60 frames a second, widescreen,
3D drawn at full resolution on the GPU, new terrain, new camera views, and
builds for macOS, Windows, Linux, iPhone, iPad and Android, all without
losing the game your players remember.

- **Preserve** it: source you own and can read, maintain and build on,
  recovered from the code that shipped, checked against the original at
  every step.
- **Remaster** it: modern frame rates, screens and controls, on the
  platforms your audience plays on today, with the feel of the original
  intact.
- **Reach new players**, and give your longtime fans the version they
  always pictured.

If you have a game you would like to see again, write to me at
[retro@strutb.com](mailto:retro@strutb.com).

## License, and no claim to the game

**I claim no ownership whatsoever of the decompiled source code.** *Ridge
Racer*, its code and its assets belong to its rights holders. The C and C++ in
this repository are a reconstruction of their work, recovered so that they
compile back to the original bytes, and the native game's C is made from it.
It is not mine to own, license or give away, and nothing here says otherwise.
No game data ships in this repository: every build starts from your own copy
of the disc.

This project exists for preservation and for love of this game, so that the
racer Namco made for the PSP's American launch in 2005 can still be read,
studied, built and played long after the discs and hardware it shipped on are
gone.

The work that is my own (the tools, the test harness, the builder and the
native game's platform code) is dedicated to the public domain under
[CC0 1.0 Universal](LICENSE). Anyone may use it for any purpose, with no
permission or credit needed.

**Why CC0.** A preservation project should claim as little as possible. CC0
asserts nothing over the reconstructed game, and it gives everything that is
mine to the public domain, with a fallback licence for countries where
copyright cannot be waived outright. That fallback is why CC0 was chosen over
the Unlicense, which has the same intent but no fallback.

## The native game: Ridge Racer Remastered

https://github.com/user-attachments/assets/40bfc1ac-fbbb-4723-a52d-684def222e12

[`native/`](native/PORT.md) is the whole game as a native 64-bit program: races, menus, World Tours, replays,
movies, music and saves, in about 143,000 lines of C ported from the decompiled source. No processor instructions
run, and there is no imitated memory, graphics chip or system software. The game's own logic is the original's;
everything below is added round it.

| ![The Ridge Racer title](docs/native/shots/title.png)<br>The title | ![A red car on the machine selection screen](docs/native/shots/machines.png)<br>Machine selection |
|---|---|
| ![Racing past palm trees and huts under an orange sky](docs/native/shots/sunset-drive.png)<br>Sunset Drive | ![Side by side with a green car on a boulevard in an old town](docs/native/shots/union-hill.png)<br>Union Hill District |
| ![Racing toward a bridge and a skyline at night](docs/native/shots/rave-city.png)<br>Downtown Rave City | ![The pause menu over a race, with every control and its key](docs/native/shots/controls.png)<br>The pause menu |

The window's shape sets how much of the game is seen. This is 21:9:

![Crystal Coast Highway in a very wide window, the sea on one side and cliffs on the other](docs/native/shots/ultrawide.png)

*Pictures the native game drew on Metal, run without a window on December 22, 2026: 16:9 at 1280 x 720, the last at
2560 x 1080 and scaled down. The races were started at their course, and the car steered, by a test entry to the same
code.*

On a phone it is played with the thumbs, held either way:

![A race on a phone held sideways: a steering wheel under the right thumb, boost and brake at the left](docs/native/shots/phone.png)

![The same phone held upright: the main menu, the choice of a car, a race and the pause menu](docs/native/shots/phone-portrait.png)

### What it adds

- **A true 60 Hz tick.** The game steps exactly 60 times a second, whatever the display does.
- **Pictures at the display's refresh rate.** Each is blended between the last two ticks: cars, cameras, particles and
  the menus' animations. There is no other limit.
- **The window's own pixels.** Everything is drawn at the window's resolution, not at the console's 480 x 272.
- **Any window, any shape, any field of view.** A wider or taller window shows more of the course, and the race display
  moves out with the window's edges. `[` and `]` narrow and widen the lens, `\` puts it back.
- **A race display that fits the screen.** Small windows and phones show it as large as the PSP did. On a larger screen
  the position, times, course map, mirror and speedometer take up less of the picture, down to a little over half.
- **High-resolution lettering.** The menus' two fonts are drawn anew, fitted to the original's shapes, weights and
  widths, on true baselines, in all five languages.
- **Controllers.** Xbox, PlayStation and Switch controllers, with gas and brake on the triggers. The one used last
  plays, and the game's texts name its buttons, or the keys when the keyboard was used last.
- **Vibration,** which the PSP does not have: hits, landings, drifts, nitro, rough ground and the wheels spinning at the
  start, in the controller, or in the phone itself when it is played with fingers. The pause menu turns it off.
- **Cars in full detail at any distance.** The original draws opponents with far fewer triangles from 20 metres on, and
  again from 30.
- **A pause menu** over anything the game shows, with the game blurred behind it: every control by what it does, to be
  given another key or button; the usual ones again; full screen; a counter of the pictures a second; vibration; the way back to
  the title. In a race it also restarts or quits the race.
- **The original movies.** Their H.264 pictures are the disc's own, bit for bit. Music, voices and sounds are converted
  without loss.
- **Touch controls.** A steering wheel under the right thumb, which holds the gas as well, and boost and
  brake under the left. Menus take a tap on
  any entry and swipes, names are typed on the phone's keyboard, "press a button" reads "tap", and menus that can go
  back have a back button in the corner. The controls are drawn like the game's own displays: the boost
  is a nitrous bottle that shows what is in it. Portrait and landscape both work, each with menus and a race
  display arranged for it, and the phone can be turned at any time.
- **Network races.** NETWORK BATTLE takes the place of the PSP's wireless battle: two to four players on one local
  network, any of the five systems together, each with the whole screen. iPhones, iPads and Android phones near each
  other need no network: they also play by direct Wi-Fi, Apple's with each other and Android with each other, and by
  Bluetooth in any mix, without being paired. The game takes the fastest way there is by itself, and when the Wi-Fi
  drops in a race it goes on over Bluetooth. Host a race or search for one, and meet in a lobby where each player picks
  a car by its maker's emblem, and the host the course, the class allowed and a handicap. The race can start once every
  player, the host too, has chosen Ready. After the race everybody is back in the lobby. The host can also
  quit a race, which takes everybody back there. Every machine drives the whole
  race itself and goes back to correct it when another player's controls arrive late, so your own car answers as it does
  alone.
- **macOS, iPhone and iPad (Metal), Windows (Direct3D 12, or Direct3D 11 without it), Linux and Android (Vulkan)**
  from one source.

### Not done

- **Testing by hand.** The game has been run by machine: the menus, all 24 courses, and a World Tour race to its replay
  and results. It has not been played through, and the credits have not been looked at.
- **Controllers** are written but have not been tried with a real one, nor has the vibration, in a controller or a phone.
- **Sound** has not yet been listened to through speakers.
- **Network races** have run between copies of the game on one Mac only, with a slow and lossy network imitated: not yet
  between two machines, nor over real Wi-Fi.
- **Races without a network,** by direct Wi-Fi and by Bluetooth, are written for iPhone and Android but have not been tried
  between two real phones. Four programs on one Mac have raced through them, over an imitated link as slow as Bluetooth and
  over Apple's direct Wi-Fi part, though not over the air; the race went on when the Wi-Fi was cut in the middle of it. The
  Android part has only been built. Computers do not take part: they need the network.
- **Saves from a PSP** have not been tried.
- **Linux.** The game has run on a Linux machine without a window only (Vulkan, on a Radeon RX 6950 XT in a virtual
  machine); its window, sound and controllers there are untried. The game and the builder for 64-bit ARM are built, but
  have not been run on an ARM computer yet.
- **Phones.** The game has run in the iPhone simulator and an Android emulator only, not on a real phone, and its speed
  there has not been measured. On the iPad only the start
  has been seen.
- **Races between iPhones** look for each other only among the 254 nearest addresses of the network: finding others by
  broadcast needs a permission from Apple.
- **Smoothness on Windows.** In a virtual machine with a 64 Hz display the game kept its 60 ticks a second, but showed
  about 57 pictures a second and many came late. It has not been measured on a PC of its own.
- **Lettering:** the logos and the race display are still the disc's own pictures.
- **The builder's .ipa and .apk** have been checked with Apple's and Google's tools but not yet installed on a device.

### Getting it: Ridge Racer Builder

**[Download Ridge Racer Builder](https://github.com/jeff-strutb/ridgeracerpsp/releases/latest).** It makes the game from your
own disc image, with nothing else to install ([how it works](builder/README.md)).

| It runs on | and builds for |
|---|---|
| macOS 12 or later | the Mac, iPhone and iPad (an .ipa), Android (an .apk) |
| Windows 10 or later, 64-bit | Windows, Android |
| Linux on x86-64, glibc 2.31 or later (an AppImage) | Linux on x86-64 or ARM, Android |
| Linux on 64-bit ARM, glibc 2.35 or later (an AppImage) | the same |

The .apk is one file for 64-bit ARM and x86-64 devices, whichever computer makes it.

It needs a plain `.iso` of Ridge Racer (USA) (En,Fr,De,Es,It), ULUS-10001, MD5 `ef89c58442f1c17ca3d060f0077d67b0`, and
up to 4 GB of room; a build takes about a minute on a fast computer. The .ipa is signed with your Xcode signing when the
Mac has it, else you sign it yourself. No download has any of the disc's data in it, which
`builder/check_payload.py` proves for every one.

### Building it from source

The build takes the game's data from your own disc image of Ridge Racer (USA) and puts it in `rrdata.bin`, about 2 GB,
beside the program. The image is not needed after that, and nothing made from it is ever committed. Put it at
`references/Ridge Racer (USA) (En,Fr,De,Es,It).iso`, then:

```sh
mkdir -p orig/us
python3 tools/common/isoget.py "references/Ridge Racer (USA) (En,Fr,De,Es,It).iso" PSP_GAME/SYSDIR/BOOT.BIN orig/us/BOOT.BIN
native/package_app.sh            # build/native/Ridge Racer.app
native/build.sh                  # or without the app, for this system: build/native/<system>/
native/build.sh windows          # or linux (x86-64), linux-arm64: a cross build
native/ios/build.sh              # iPhone and iPad, iOS 16 or later; --sim for the simulator
native/android/build.sh          # one APK for Android 10 or later: build/native/android/ridgeracer.apk
```

It needs `clang`, CMake, Ninja, Python 3 and `ffmpeg` (for the jingles and the movies' sound). Windows is built with mingw-w64. Windows and Linux also need
SDL 3, and Linux built on another system a sysroot: both are looked for in
[Boss Rally's](https://github.com/jeff-strutb/brally) `tools/toolchains`, in a checkout beside this one, or where
`RR_TOOLCHAINS` says; the `setup.sh` in its `linux` and `windows` folders makes them. For `linux-arm64` the sysroot is
Ubuntu 22.04's for ARM, at `~/jammy-sysroot-arm64` or where `ARM_SYSROOT` says, and SDL 3 is built from the same source by
`native/tools/toolchains/sdl3-arm64.sh`. The iPhone build needs Xcode, and your own certificate to go
on a phone; Android's needs the SDK, its NDK and a JDK. Both carry the data inside, so each is about 2 GB, and both take
`--install`. `ridgeracer --help` lists the
options.

| | Controller | Keyboard |
|---|---|---|
| Steer | left stick or D-pad | arrows |
| Gas | RT or A | X |
| Brake | LT or X | S |
| Nitrous | RB | W |
| View | LB | Q |
| Gears, with manual transmission | B and Y | Z and A |
| Start | Menu | Enter |
| Pause menu, with the controls | both sticks pressed in | Escape or F1 |
| Full screen | | F11 or Alt+Enter |

| On a touch screen | |
|---|---|
| Gas and steering | hold the right side: the wheel is drawn under the thumb and holds the gas; slide to steer, to the rim for full lock |
| Brake, boost | the left side, above and below the line between the two pads; the brake is stronger than the gas |
| Pause, view | the two signs at the top |
| Gears, with manual transmission | the two pads beside the boost and the brake |
| Menus | tap an entry, or swipe; the round button at the lower right goes back |
| Pause menu | tap with three fingers; its controls can be changed while a controller is connected |

The icon of all five systems is one picture, `native/icon/icon.jpg`; after changing it, run `native/tools/appicon.sh`.

The keys are the usual ones with the game's first button layout. Yours are kept in `keys.cfg`, beside the saves; one
from an earlier version is taken over.

### Checks

- **Nothing left out.** Each of the 5,963 functions of the game's parts is accounted for: 5,200 are ported, and 763 are
  replaced by the port's own graphics, sound, files and network or are not needed. `native/dropped/` says why, one by
  one, and `native/tools/coverage.py` counts them.
- **Same layout.** The records' sizes and field places are checked against the PSP's own by
  `native/tools/layout32.sh`.
- **Every course.** All 24 load and race.
- **On Windows.** Direct3D 12 and Direct3D 11 each ran 8,001 ticks in a window on a Radeon RX 6950 XT in a virtual
  machine: menus, movies and the start of a race.

- **Network races.** Two and three copies raced each other with 60 to 120 ms of delay each way and 2 to 5 % of the packets
  lost, one of them an Intel build against an ARM one: every comparison of the race's state between them agreed. A player who
  left in the middle, and the way from the menu to the lobby, the race, the results and back, by keys and by touch, upright
  and sideways, were looked at.
- **On phones.** In the iPhone 17 simulator and an Android 16 emulator, by touch alone: from first start through the
  name, the save and the menus into a race.

- **The builder.** Its Mac app, on this disc, made the app, a signed .ipa and an .apk; its Windows and Linux programs, on
  machines of their own, the game for their system and an .apk, each through its window too. Four frames of the Mac
  game, from the menus to a race, are the same to the last bit as those of a build from source, and the games built on
  Windows and Linux reached the same race. Apple's and Google's own tools accept the two packages.

How the port is made: [native/PORT.md](native/PORT.md).

## Progress

<!-- progress:start -->
Measured 2026-12-22 by `python3 tools/progress.py` at `9c4116d6`.

| | Routines | Bytes | Share |
|---|---|---|---|
| Game code (the official count) | 3,369 | 897,740 | |
| **M1** byte exact | 3,369 | 897,740 | **100.0%** |
| **M2** byte exact and fully symbolic | 3,369 | 897,740 | **100.0%** |

Support code (decompiled and tracked, not counted until its origin is proven): M1 100.0%, M2 100.0% of
239,632 B. Library code is its own project. The image rebuilds with 0 differing bytes.

![Progress by part of the game](docs/progress.svg)

![Every routine by part of the game, coloured by status](docs/progress-map.svg)

4 of the byte exact routines have one inferred line: the retail game shows no trace of that line, and it is
there only because the bytes match with it and not without it. Their headers say so under `INFERRED LINE`.

Every box is one routine, sized by its code bytes and grouped by part of the game: dark blue M2, light
blue M1 only, amber written but not yet byte exact, grey not written. Open the picture and hover a box
for its name and place. `tools/progress.py` draws both.

No game or support routine is left: `python3 tools/todo.py` lists what is not byte exact, and it lists none.
<!-- progress:end -->

## The standard

The game was compiled from C++ and C by SCE's GCC 3.3.3 for the Allegrex CPU, so one
source carries both proofs. A function is done when its source, compiled with
`psp-gcc-1.3.1-nocmov` and its object file's flags, gives the original's words and
relocations. **M1** counts those functions in code bytes over the game code (copies once),
and **M2** counts the ones that are also fully named. See [docs/STANDARD.md](docs/STANDARD.md).

## Building

```sh
./setup.sh                               # extract and verify the reference files
python3 tools/toolchains/cc.py --setup   # unpack the compilers on the compile host
python3 tools/image.py                   # rebuild BOOT.BIN: must be 0 differing bytes
python3 tools/progress.py                # grade every source; M1, M2 and the pictures
```

The compilers are 32-bit Linux programs: on a Mac they run in a local Lima VM
([docs/COMPILER.md](docs/COMPILER.md)). The original game files are not included.

## Docs

- [docs/STANDARD.md](docs/STANDARD.md): the standard and its rulings
- [docs/WRITER.md](docs/WRITER.md): how each function is written
- [docs/HANDBOOK.md](docs/HANDBOOK.md): compiler findings, one rule per finding
- [docs/COMPILER.md](docs/COMPILER.md): the compiler, flags and how they were settled
- [native/PORT.md](native/PORT.md): how the native port is made
- [builder/README.md](builder/README.md): the builder that makes the game from a player's disc
- [docs/DENOMINATOR.md](docs/DENOMINATOR.md): the static map of the binary
