# Ridge Racer: the native port

The decompiled game (`src/`) as a native 64-bit C program for macOS, iPhone and iPad (Metal), Linux and
Android (Vulkan) and Windows (Direct3D 12, falling back to Direct3D 11). Nothing of the PSP is emulated: no
instruction set, no GE command words, no kernel calls, no memory map, no Sony codec at run time.

## Principles

1. **The original game first.** The game logic is the decompilation's own logic, function by
   function: same arithmetic, same order, same tables. The platform layer only draws, plays,
   stores and reads what the game asks for. Enhancements come later and stay switchable.
2. **Proper C.** Everything under `native/` is C17 (Objective-C only where Cocoa, UIKit and Metal need
   it, and one Java file for what Android gives to Java alone).
   The decompiled C++ becomes structs and functions. No C++ and no inline assembly.
3. **Native objects, native pointers.** Every record is one C struct, declared once, in one header.
   Pointers are pointers. No raw offsets (`*(int *)(p + 20)`), no pointer kept in an `int`, no
   padded partial views, no address constants.
4. **The user's own disc, at build time.** Nothing derived from the disc is committed. The build
   converts it once into native data (`rrdata.bin`); the game never reads a PSP format.
5. **Converted audio is lossless.** Music, voices, sound effects and movie sound are decoded once from
   the disc's own format to 16-bit PCM and kept bit for bit from there: FLAC for streams and movie
   sound, plain PCM for sound banks. No lossy format, resampling, dither, gain, normalising or
   trimming at conversion; the sample rate, channels, length and loop points are the original's.
6. **Movies are the originals.** The disc's movies are already H.264. Their video streams are copied
   bit for bit, never re-encoded, scaled or filtered, and played by the port's own H.264 decoder in C,
   the same on every system: no operating system codec, GPU video unit or library. Their sound follows
   principle 5.
7. **Decompilation is the master.** `src/` is never edited for the port.

## Layout

| | |
|---|---|
| `include/rr/` | shared base: `rr_types.h`, `rr_math.h`, `rr_gfx.h`, `rr_pack.h`, `rr_audio.h`, `rr_os.h`, `rr_movie.h` |
| `include/<area>/`, `src/<area>/` | the game: `system` (with rrbios), `race`, `sequence`, `sound`, `swg` (the menu movie player) |
| `platform/gfx/` | runs the game's typed drawing commands and hands draws to a renderer |
| `platform/render/{metal,vulkan,d3d,null}/` | renderers behind `rdr.h` |
| `platform/audio/`, `platform/movie/` | voice mixer, streamed music, video playback |
| `platform/os/` | threads, time, input, saves, dialogs, text entry, network, start-up |
| `platform/host/` | one small interface per OS (window, input, audio out, files, UDP; on phones play without a network) |
| `ios/`, `android/` | the two phone builds: packaging, signing |
| `icon/` | the icon's picture and every system's icon, made from it by `tools/appicon.sh` |
| `convert/` | the disc converter, run by the build |
| `tools/` | `viewdb.py` (what the decomp knows of each record), `liftdata.py` (tables out of BOOT.BIN), `coverage.py` |

## Names

- A class keeps its name without its namespace: `RRP::CRidgeMycar` is `CRidgeMycar`. When two
  different classes share a name, the header says which got a suffix.
- A method is `Class_Method(Class *self, ...)`. Constructors are `Class_Init`, destructors
  `Class_Fini`; a deleting destructor is `Class_Delete`. The C1/C2 and D1/D2 copies are one function.
- A free function or an `extern "C"` function keeps its decompiled name. Overloads get a
  descriptive suffix; the header is the authority.
- A base class is the first member, `base`. A class with virtual methods has `const XVtbl *vt` as
  the very first word of its root base; `XVtbl` is a struct of function pointers in slot order.
- Template instantiations (`std::string`, `vector`, `map`, lists) are not transcribed. Use
  `rr/rr_containers.h`.

## Types and layout

- Use the fixed-width types of `rr_types.h`. Give each field its real type and name; bytes nobody
  touches are `uint8_t unk_OFFSET[n]` with the PSP offset in hex.
- Under every record that has a known size, write `RR_SIZE32(T, 0x...)`, and `RR_OFF32(T, field,
  0x...)` for a few fields across a big record. They are checked by compiling the header for a
  32-bit target (`native/tools/layout32.sh HEADER...`), where the struct must have the PSP's
  layout, and mean nothing in the real build.
- One owner per record. Another area that needs a field asks for it by adding it to the owning
  header at the right offset, in place of the `unk_` bytes that hold it.

## Tables

A table whose values are only in BOOT.BIN is declared in its header as
`extern const CarSpec g_carSpec[13] RR_DATA(0x1b9000);`. `tools/liftdata.py` reads the headers, takes
the 32-bit layout from the compiler, reads the values from the user's BOOT.BIN (pointers through
its relocations: to other tables, strings or functions) and generates `gen/rr_data.c` in the
build folder. Zero-initialised globals are plain definitions in their owner's `.c` file.

The builder (`builder/README.md`) ships the game before there is a disc, so its tables are data instead: `liftdata.py
--tables FOLDER` writes the same tables empty, a list of them for the game, and a recipe without values for the
converter. `convert/conv_tables.c` follows the recipe over the player's BOOT.BIN into the "Native"/"Tables" part of
`rrdata.bin`, and `platform/os/tables.c` fills the tables from it at start (CMake: `RR_TABLES_DIR`). Both files carry a
mark of the recipe, so a game never takes another version's tables. Every `rrdata.bin` has that part; a build from
source does not read it.

## The converter

`convert/rrconvert.c` is a program for the build and a function (`rrc_convert`) for the builder.

- Pictures' lettering, streams and movies are converted on all of the computer's processors (`conv_threads.c`); the file
  comes out the same whatever their number.
- FLAC is written by our own encoder (`conv_flac.c`) and read back to compare before it is kept.
- ATRAC3plus, for the jingles and the movies' sound, is decoded by the ffmpeg program in a build from source
  (`conv_at3.c`) and by the same decoder linked into the builder. It works in floating point: between processors a
  sample in some thousands differs by one step of 65,536.

## Where a function came from

Each ported function carries its retail address in the comment above it, with what it does:

```c
/* @from 0x0bfae4 0x0bfb30
   Builds the race car, then clears the input record pointer and the eye offset. */
void CRidgeMycar_Init(CRidgeMycar *self)
```

`liftdata.py` resolves function pointers in tables by these tags, and `tools/coverage.py` lists every
decompiled function that has neither a tag nor a line in `native/dropped/<area>.csv`
(`addr,reason`: template code, C++ runtime, PSP-only plumbing the platform layer replaces).

## Drawing

The game appends typed commands to a `GfxList` (`rr_gfx.h`). A decompiled writer
`unsigned int *WriteX(..., unsigned int *p)` becomes `void WriteX(..., GfxList *l)`: read what the GE
words mean and call the matching `gfx_` function. Never build a command word. Models, course
geometry and textures arrive from `rrdata.bin` as `GfxMesh` and `GfxTexture`.

Coordinates for 2D stay the game's 480 x 272.

## Resolution, shape and field of view

Unrestricted (`rr/rr_view.h`). The window takes any size and shape, the picture fills all of it at its
own resolution, and there are no bars, no locked shape and no upper limit.

- **3D:** a wider window sees more to the sides, a taller one more above and below; nothing is stretched
  or cropped. The player's field-of-view setting multiplies the lens freely on top.
- **What is drawn follows the lens:** every full-screen camera goes through `rr_view_lens`, and every
  frustum, clip window, visibility set and screen-edge test uses
  the opened view, so nothing pops or is missing at the edges. No bare 480 or 272 in a test for
  "on the screen": use `rr_view()`'s edges.
- **Cars have one level of detail:** an opponent is always the finest of its file's three drawings, in the mirror too, and
  keeps its shine at any distance (`CarManager.c`). The original changes to coarser ones from 20 and 30 metres on.
- **HUD:** each piece keeps its shape, anchored to the edge or corner it sat by (`gfx_anchor`).
- **HUD size:** the race's display, its mirror and the names over the cars follow the size of the window in points, not
  pixels (`RrView.race_k`, `platform/gfx/view.c`). Up to 960 x 544 they fill what they did on the PSP. In a larger window
  they grow no further until 480 of their pixels, not 272, fill its height, and keep that share from there on. Menus,
  the replay's band and the touch controls are not part of it.
- **Full-screen effects** (fades, flashes, clears, flares, reflections) reach the window's edges.
- **Menus:** laid out as the original in the middle, their background covering the window; what slides
  in and out does so from the window's edges.
- **Movies** are shown whole, as large as fits, uncropped.
- Mirrors, reflections and pictures in a frame of their own keep their own shape.
- The view changes what is seen, never what happens: game logic, physics, the computer's cars and replays do
  not depend on it.
- At 480:272, up to 960 x 544 points, and the default field of view the picture is the original's.

## Lettering

The menus' two fonts, and the words that are pictures in the original, are drawn anew at eight (pictures: four)
times the size when the disc is converted (`convert/conv_type.c`, `conv_font.c`).

- Each letter is a stroke drawing (`font_shapes.h`) fitted to the disc's own pixels, so shape, weight and place
  are the original's. Nothing from the disc is in the source.
- A font's letters share one baseline, one capital height and one small-letter height. Each letter is fitted alone
  first, the lines are found from all of them, and then every letter is fitted again on the lines.
- `GfxTexture.scale` says how much finer a picture is; the game goes on counting the original's pixels.
- Widths and spacing stay the original's, so every text breaks and sits where it did.
- The system's dialogs use the game's menu font too (`system/DialogFont.c`).
- The logos and the lettering of the race's displays are still the disc's pictures.

## Controls

`platform/os/input.c`, over the host's one controller (`host_pad_read`).

- The controller used last plays; any other takes over once the first is let go. One that comes or goes is named on
  the screen for three seconds.
- Escape, F1, both sticks pressed in or three fingers open the pause menu over anything (`platform/os/pause.c`). The
  game and its sound stand still behind it; in a network game it does not open, and what opens it opens that
  race's own (`os_menu_refused`). START in a race is still the game's own pause. Behind the menu is the game's last picture, made small and blurred once, when it opens.
- What is assigned is what the player does (`OS_ACT_*`): some while driving, some in the menus, the field of view in
  both. A key or button does one thing at a time; given to another, the two change places. The menu has keys of its own,
  so no assignment can lock the player out. Each change is written to `keys.cfg` at once.
- A phone offers controls to change only while a controller is connected; until then the menu has the field of view.
- "Quit to title" ends whatever runs, by what each part has for that itself (`src/system/BackToTitle.c`), and begins the
  game again without its logos. It waits for a save, a dialog or loading to finish.
- "Restart race" and "Quit race" are there from the countdown until the player is home (`os_race_here`). The race mode takes
  them (`os_race_take`) as the answers of the game's own pause menu, so both go the original's way: the same race with the
  same grid, or the main menu.
- The game's texts name what the player really presses: the key, or what is printed on the controller's button when
  a controller was used last (`system/PromptText.c`). The texts in the data are not changed.
- The game steers by the stick from a quarter to about four fifths of its way, for the PSP's loose nub. The
  controller's own dead zone (0.08) ends where that range begins, so the car answers from the first movement.
- The PSP has no motor and the game no signal for one. `src/race/PadRumble.c` makes one from what the game works out for
  the eye: hits and landings as they shake the camera, slides as they make the tyres smoke, rough ground, nitro and
  the start's wheel spin. `platform/os/rumble.c` takes it to the controller that plays, or to a phone's own motor while
  fingers do; said each tick, it ends by itself with the race, in a pause and in a replay. `RR_RUMBLE_LOG=1` prints it.

## Touch

`platform/os/touch.c` turns fingers into the wheel, the pedals, taps and swipes; its head says how each behaves.
`src/sequence/MenuTouch.c` finds what a tap in a menu is for.

- The menus are movies without buttons, so a tap is matched with what the movie drew: rows, arrows, squares, the main
  menu's names. The way there is walked by the game's own presses, so no menu needed a second logic. The movie runs
  through it within the tick of the tap, unseen and unheard, so a tapped entry is chosen at once.
- In a race the finger on the wheel holds the gas. There is no pad for it; the brake is stronger.
- The controls are drawn as the race's display is, not from pictures: the wheel is the map's line of light with its blue
  and red points, the boost a nitrous bottle with what the fullest one holds (`os_touch_nitrous`), the brake a plate with
  the rev counter's line, the gears its lit panels. Their words are in the disc's wide letters, leaning, in a glow
  (`os_ui_neon`). The way back in the menus is their red band.
- What is drawn of the pedals is small, to leave the road free; the left 30% of the screen is still all theirs.
- The wheel's radius is the way to full lock: a thumb on its rim is the PSP's stick at its end.
- The game starts without Rally-X: from the logo the title follows at once (query 4 in `src/sequence/MenuStart.c`, the
  way that the original goes with its mini game set to off). The options still have the game, and their switch for it
  at the start no longer does anything.
- A tap while the main menu turns waits until it stands.
- Settings with a value between two arrows go with the finger; everything else is content that follows it.
- `system/PromptText.c` words the game's texts for touch while it is in use, in all five languages, and the title's
  PRESS START BUTTON picture is replaced by words in the same lettering (`DrawStartWords`).
- The back button is on every full menu page that can go back. A race, its pause menu, replays, Rally-X and the
  movies have none; each has its own way out on the screen. Android's own back pauses a race.
- `rr_view_safe` says what a phone's camera and corners hide. The picture still fills the screen; what
  `gfx_anchor` puts by an edge keeps clear, and a tap on it must be looked for from the same edges (`TouchTapped`).
- The signs for pause and view stand below the rear mirror where there is one (`os_touch_below`).
- A controller or keyboard takes over when it is used, and the touch controls go until the next touch.

## Phones

- Portrait and landscape are one game; `rr_view()->tall` says that the window is upright. The menus' pages are then
  arranged by `src/swg/SwgTall.c`: title, panel, list and line of help one below the other, each with its own scale
  (`gfx_place`). It goes by the names of the movies' clips; a page's rows, band, panel and questions must be in its
  tables. A tap is taken back the same way (`SwgMoviePoint`). What is anchored to an edge, the race's display above
  all, gets its place and scale from `rr_view_place` in `platform/gfx/view.c`.
- The host runs `os_main` on a thread of its own; the system's thread only passes events on. Out of sight the game
  stands still, and Android's surface is made anew on return.
- `rrdata.bin` lies in the app, uncompressed in the APK, and is mapped from there: nothing is unpacked.
- iPhones find other players by asking the nearest 254 addresses, since broadcast needs Apple's entitlement.

## Network races

The mode for several players is the port's own; it has the place of the original's wireless battle, whose functions are listed in
`dropped/netplay.csv`. Up to four machines on one local network, or phones near each other without one, and one of them is
the host.

| | |
|---|---|
| `platform/os/net.c` | datagrams over UDP, to one address or to everybody; delay and loss can be imitated: `RR_NETLAG="60 10 2"` (ms, ms of jitter, % lost) |
| `platform/host/near/near.c` | the same between phones without a network. Bluetooth: `host/ios/near_ios.m`, `android/.../Near.java`; direct Wi-Fi: `host/ios/direct_ios.m`, `android/.../Direct.java` |
| `src/net/NetSession.c` | finding games, the lobby, who is there, start and end |
| `src/net/NetInput.c` | the controls of every player for every tick, and the race's common clock |
| `src/race/NetSim.c` | the race itself: prediction, going back, smoothing, comparing |
| `src/sequence/NetBattleModeJob.c`, `NetScreens.c`, `NetTexts.c` | the mode's steps, its screens, its words |

- **Only controls are sent,** never cars. Each machine drives all cars by the same rules from the same random seed, so
  everything a race depends on must come out the same on every processor: `rr_math.h`, no host libm, no clock, no random
  numbers but the race's own.
- **Prediction and rollback.** A player whose controls have not come yet is taken to hold what was held last. When they
  come and differ, the race goes back to that tick and is driven again up to now, within the same tick. The cars' jumps
  that this makes are spread over the next pictures, in the display only.
- **The host has the last word** on the order and the content of the controls. Each packet repeats those not yet
  confirmed, so a lost one costs nothing. A guest's clock follows the host's by making its ticks a little longer or shorter
  (`os_frame_follow`).
- **The state is compared** at regular ticks by a hash. If a guest's differs, it asks for the host's whole state.
- What a rollback drives again must be in `State` of `NetSim.c`. Sounds, sparks and the race's display are made once, from
  the tick that is shown.
- **Phones without a network** play by direct Wi-Fi within one family, and by Bluetooth LE across: that is the one link
  that iPhones and Android phones open to each other by themselves. Bluetooth also serves where Wi-Fi is turned off.
- Between Apple's devices the direct Wi-Fi is the system's own link, which AirDrop uses, through the Network framework. On
  Android it is Wi-Fi Direct: the host makes a network, the others come into it, and the ordinary sockets do the rest. A
  guest that is in the lobby by Bluetooth asks for it (`PK_WANT`), and the host makes one with a name and a password of its
  own and tells both by Bluetooth (`PK_INVITE`), so several hosts close by do not get in each other's way. Phones that
  cannot use Bluetooth, because it is off or not allowed, use one name that is the same everywhere; they meet only each
  other, and of two such hosts a phone finds one.
- By Bluetooth the host advertises a service in which the number of its L2CAP channel can be read; each phone that searches links to every host
  in reach. The phones are not paired. A link is one more address for `os_net_send`, so everything above is the same.
- All ways are tried at once, and the best is taken (`os_net_rank`): a network, direct Wi-Fi, Bluetooth. Direct Wi-Fi needs
  some seconds, so a guest may be in the lobby by Bluetooth already. There it goes on looking; when it hears its host by a
  better way it asks there for its place again, and the host moves it over with its car and all. In a race nothing is
  searched for, which would take the radio's time.
- **Bluetooth stays as the spare way** (`Peer.spare`). Once a second a guest and its host say by it that it is there
  (`PK_SPARE`), and whether they hear the other by Wi-Fi. When one has heard nothing by Wi-Fi for a quarter of a second,
  both send by both ways until it is back, so a race goes on when the Wi-Fi drops; the others guess for about 20 ticks. In
  the lobby a way that stays silent for three seconds is left for Bluetooth, and a better one is looked for again. This also
  serves phones that share a router, when they are near enough. Builder 0.91's game passes over these packets: it plays
  with this one, without a spare way.
- `RR_NEAR=only` sends nothing over the network, to try the links between phones.
- Bluetooth loses nothing, so what is held up would hold up all that follows: `near.c` lets no more than six packets wait
  and drops the oldest. A race's whole state (42 KB) goes in pieces with room between them for the controls, and takes
  two to three seconds; the host makes no new one meanwhile.
- A pause menu does not stop the race: the player's hands are off the controls meanwhile. A player who leaves or is silent for
  five seconds is out; when the host leaves, the session ends.
- Only the host has "Quit race" in that menu. It ends the race for everybody, without a result, and all are back in the lobby
  (`NetSession_CallOff`): the lobby opens although the host has not seen the race's end, by which the guests know it. A guest
  has "Leave game" there, and neither quits nor restarts the race for the others.
- Only the same version with the same data can join. All cars and courses are open in this mode.
- A race starts when all players are ready, the host too (`NetSession_CanStart`). Another class takes everybody's Ready back,
  another car the player's own.
- The lobby is the host's: a guest sends wishes, the host sends the whole lobby again and again. The class is part of it, and
  a car of another class is changed for one that fits.
- The screens are drawn by `NetScreens.c` from the window's own edges, not by a movie; `lay_out` has their one arrangement for
  upright and one for wide windows.
- The menu's pictures and texts still say WIRELESS BATTLE in the data. `DrawNetworkWords` (`system/DialogFont.c`) and
  `kNetwork` (`system/PromptText.c`) put the new name in their place, in five languages.

## Arithmetic

- `-ffp-contract=off`, no fast-math. Float code stays float, in the original's order.
- VFPU sequences become the plain vector functions of `rr_math.h`.
- A float converted to int out of range saturates as on the Allegrex: use `rr_f2i`.
- Integer shifts and overflow the original relied on use unsigned types.

## Threads and time

**The game ticks at exactly 60 Hz, the picture runs at the display's refresh rate.** One step of the game
per 1/60 s of the monotonic clock, on one thread, whatever the display does: physics, timers, the
computer's cars, menus, input and replays only ever see that step. The picture has no limit but the
display (60, 120, 144, 240 Hz, variable refresh), presented with vsync, at the window's native pixels.

- `gfx_submit` ends a tick's drawing. Until the next tick is due, `os_frame_wait` calls `gfx_present` once
  per refresh with the moment between the last two ticks that will be on the screen, and the executor
  moves cameras, objects and particles smoothly between them (`gfx_object`, `gfx_cut`). On a 60 Hz
  display each tick is shown once, as it is, with no added delay.
- A display slower than 60 Hz, or a slow frame, never slows the game: several ticks pass between pictures.
- Anything drawn that moves is named with `gfx_object`: cars and each of their parts, scenery that
  moves, particles by their slot, menu clips. Any jump is announced with `gfx_cut` or `gfx_object_cut`.
- Every menu, panel and dialog moves at each of the 60 ticks and between them. The movies are drawn for 60 frames
  a second; a text or picture that moves is placed exactly, not on the original's whole pixels.
- Loading is immediate from the mapped data file: an asynchronous read finishes at the next poll. The
  audio mixer runs on the host's audio callback. Nothing polls hardware.
