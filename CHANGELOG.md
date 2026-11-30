# 1.2.0

* Add a web version, built with Emscripten (see the README). The configuration and the
  high scores are stored in the browser. The web build can be packed in a zip file with
  CPack, and the GitHub workflow builds it.

* Android: build with SDL3 3.4, SDL3_image 3.4 and SDL3_mixer 3.2 (previously SDL2). The
  minimum Android version is now 5.0 (API 21), and the target is API 37 (Android 17). The
  SDL2 AAudio buffer size patch is no longer needed. The native libraries are now built with
  NDK 28, which aligns them for devices with 16 KB memory pages.

* Add a "Full map mode" option to the options menu and the in-game menu, which can be changed
  while the game is running and is saved in the configuration file. In the desktop version the window is resized
  to show the whole map (the --full-map command-line option still starts the game in this
  mode, and takes precedence over the saved option). In Android the screen scales to fill the
  device, and the width of the game window is limited to 512 pixels in portrait orientation
  and 1024 pixels in landscape orientation. Half of the size of each button of the virtual
  controller is placed outside of the game window.

* Add a "Full size mode" option to the options menu and the in-game menu (and the
  --full-size command-line option). In this mode the game window takes the whole window or
  screen, at the same scale as the normal mode, and it changes size when the window is
  resized or the device is rotated. In mobile devices the space for the virtual controller is
  reserved as in the full map mode, and the full size mode is the default: it is enabled by
  the "Normal mode" menu option and disabled by the "Classic mode" option (in the desktop
  version these options do not change it). The full map and full size modes are mutually
  exclusive.

* Draw each frame of the game to a texture with the size of the game window, and scale the
  texture to the window as a whole, instead of scaling each sprite separately. This avoids
  artifacts (uneven pixel sizes and gaps between sprites) when the scale is not an integer.

* The minimum macOS version is now 12.0.

* Android: run in full screen (immersive) mode, so the system bars no longer cover the game
  and the virtual controller on Android 15 and later.

* Fix the position of the intro screens (splash, menus, high scores) when the window does
  not have the same aspect ratio as the game, e.g. on phones: they were not centered.

* Add SDL hint to avoid detecting accelerometer devices are joysticks.

* Use the controller API if a joystick is detected as a controller.

* Move all SDL-specific code into a new `sdlbackend` library, behind abstract
  rendering/audio/input interfaces owned by `fredcore`. The rest of the codebase
  (`fredcore`, `fredgame`, `Application`) no longer depends on SDL directly, which makes it
  possible to support a different graphics/sound backend in the future. No user-visible
  behavior change.

* iOS: build with SDL3 (previously SDL2) and current versions of Xcode. The SDL3 libraries
  are built as xcframeworks with `ios/build-sdl3-xcframeworks.sh`, the app uses the UIScene
  life cycle, and the minimum iOS version is 15.6.

* Lay out the game and the virtual controller in the safe area of the screen, so that they
  are not covered by the status bar, camera notch, rounded corners or home indicator of
  phones.

* Pause the game when the app goes to the background (or is interrupted, e.g. by a phone
  call), and show the game menu when it comes back.

* `check_version.sh` also checks the version of the iOS app (`MARKETING_VERSION`), runs on
  macOS, and runs as part of the iOS build.

* Add an iOS build to the GitHub workflow.

* Build the macOS app with the Xcode project (the same multi-platform target as iOS, with no
  CMake), and add builds of it to the GitHub workflow. The macOS builds made with CMake are
  now called macos-cmake-mk and macos-cmake-xc in the GitHub workflow.

* The app finds its sprites and sounds when it is started from the Finder, in the macOS
  bundles made with CMake or Xcode (the working directory is now the resources directory of
  the bundle, as the CMake bundles assumed).

* Full map mode: show the level-ending screen at the same scale as the scoreboard, and size
  the initial window of the desktop version for the layout with the scoreboard at the top.

# 1.1.2

* Add SDL hint to avoid detecting accelerometer devices as joysticks.

* Use the controller API if a joystick is detected as a controller.

# 1.1.1

* Ignore accelerometer joysticks

# 1.1.0

* Add basic support for joysticks and game pads. We map SDL events for joystick axis, hats
  and buttons to events. This is expected to work for most devices, but we only had one
  joystick that we could use for testing.

# 1.0.4

* Use SDL2 2.30.11 to avoid compatibility issues of SDL2 with Android 15.

# 1.0.3

* Avoid crashing if playChannel() fails.

# 1.0.2

* Use static build for Linux and MacOS builds.

* Fix out-of-bounds object type bug: it was causing object pickup sounds to be played at
  unexpected times.

* Move virtual controller away from the edge of the screen to avoid triggering gestures
  that start at the end of the screen.

* Update to high resolution Fred log.

* Minor fix on the hat in the sprite of Fred climbing.

# 1.0.1

* First release in the Apple App Store, as version 1.0

* Add support for iOS.

* Modify scaling/viewport settings to add support for high DPI devices.

* Add back button to the virtual controller, for devices with no back gesture.

# 1.0.0

* First official release.

# 0.4.2

* Added command line option to select window size on initialization.

* Fixed audio clipping: playing of some of the sound effects was getting interrupted at
  the beginning of the game loop.

* Refactored audio support: use SDL_mixer library to allow multiple sound effects to play
  simultaneously.

* Set configuration defaults to easier values. Store version number in configuration file.
  Store true or false for all supported options in configuration file.

* Separate the in-game menu between configuration options, and cheats (POKEs).
  Configuration changes from the in-game menu affect the global configuration (instead of
  just for the current game). Cheats get reset to their default values (which can only be
  set from te command line) at the beginning of every game.

# 0.4.1

* Removed unnecessary "low latency audio" feature from Android manifest. Some users are
  getting an "incompatible device" error when they try to download the app from Google
  Play, and this may be the fix for it.

# 0.4.0

* Refactored "full-map" mode: moved the initialization of the SDL window to the
  DisplayConfig class; added support for scaling the window frame and scoreboard in
  full-map mode.

* Bugfix: add 200 points every time an enemy (ghost, mummy, vampire or skeleton) is hit by
  a bullet.

* Bugfix: intentionally mis-align the current score and the high score, as the original
  game did it. The high score numer is one pixel to the left of the current score.

# 0.3.1

* Use custom package name in Android app, instead of the default app.libsdl.org. In
  Android, check version names in build.gradle, in addition to AndroidManifest.xml.

* Bugfix: fix "seeping" of fonts by ensuring that there is at least 1 empty pixel on every
  side of every character in the font sprite sheet.

# 0.3.0

* Added minimap tracker (configurable): when enabled, it shows the position of fred in the
  minimap with a red dot.

* Added support for saving and restoring high scores. High scores get saved in the
  user-and-app specific path, as reported by SDL_GetPrefPath(). In Linux this is
  `~/.local/share/8bitfred/Retro-Fred/high_scores.tbl`.

* Added option menu for configuration. The new menu can be used by the user to set up game
  configuration flags and cheats, like infinite power or ammo, the minimap tracker, etc.

* Fixed bug in "manual kill" mode: when, with --debug-keys enabled, Shift+D is pressed
  Fred cycled through one color too many.

* Added version attributes to AndroidManifest.xml. Added checks to make sure that the
  Android version name matches the version specified in CMakeLists.txt. Added checks to
  make sure that the Android version code matches the number of versions in CHANGELOG.md.
  Run checks on every build that runs from Linux

* Added in-game menu. Menu contains some of the same options as the configuration menus,
  and it adds a few cheats. Enabling cheats prevents the score from being added to the
  high scores.

* Added option to delete the last letter when entering high scores. If the user selects
  symbol '<' the last letter gets deleted.

* Bugfix: fix reference to element of empty sprite list after Fred sprite has been destroyed,
  during the game over sequence. This was causing crashes in Windows, but not in other
  builds.

* Bugfix: when mummies get shot make them disappear and respawn in a different location,
  instead of killing them.

* Bugfix: increase power by 2 units when starting a new level, per the original game.

# 0.2.0

* Initial release

* Supports game in Linux, Windows and Android. It builds for MacOS X, but there seems to
  be some problem when trying to run the code in a different machine that the one where
  the code was built. This is probably due to the bundle not being signed
