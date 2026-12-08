
Prerequisites for all builds: CMake 3.16 or newer, and the SDL3, SDL3_image and SDL3_mixer
libraries. The continuous integration build uses SDL 3.4.20, SDL3_image 3.4.8 and
SDL3_mixer 3.2.4, which are the latest versions at the time of writing:

    https://github.com/libsdl-org/SDL/releases/tag/release-3.4.20
    https://github.com/libsdl-org/SDL_image/releases/tag/release-3.4.8
    https://github.com/libsdl-org/SDL_mixer/releases/tag/release-3.2.4


## Linux

If your distribution does not provide recent versions of SDL3, SDL3_image and SDL3_mixer
you can build them from source. Replace <SDL3_SOURCE>, <SDL3_IMAGE_SOURCE> and
<SDL3_MIXER_SOURCE> with the directories of the source distributions of the libraries, and
<SDL3_PREFIX> with the directory where you want to install them (they can all be installed
in the same directory). SDL3 needs some development packages, listed in docs/README-linux.md
in the SDL3 source code. In Ubuntu or Debian:

```
    sudo apt-get install build-essential git pkg-config cmake ninja-build \
        libasound2-dev libpulse-dev libaudio-dev libfribidi-dev libjack-dev libsndio-dev \
        libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev \
        libxss-dev libxtst-dev libxkbcommon-dev libdrm-dev libgbm-dev libgl1-mesa-dev \
        libgles2-mesa-dev libegl1-mesa-dev libdbus-1-dev libibus-1.0-dev libudev-dev \
        libthai-dev libusb-1.0-0-dev libpipewire-0.3-dev libwayland-dev libdecor-0-dev \
        liburing-dev
```

Then build and install the libraries (SDL3 first, since the others need it):

```
    cmake -S <SDL3_SOURCE> -B build-sdl3 -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=<SDL3_PREFIX> -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF
    cmake --build build-sdl3
    cmake --install build-sdl3

    cmake -S <SDL3_IMAGE_SOURCE> -B build-sdl3_image -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=<SDL3_PREFIX> -DCMAKE_PREFIX_PATH=<SDL3_PREFIX> \
        -DSDLIMAGE_SAMPLES=OFF -DSDLIMAGE_TESTS=OFF
    cmake --build build-sdl3_image
    cmake --install build-sdl3_image

    cmake -S <SDL3_MIXER_SOURCE> -B build-sdl3_mixer -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=<SDL3_PREFIX> -DCMAKE_PREFIX_PATH=<SDL3_PREFIX> \
        -DSDLMIXER_EXAMPLES=OFF -DSDLMIXER_TESTS=OFF
    cmake --build build-sdl3_mixer
    cmake --install build-sdl3_mixer
```

To build the game, replace <SDL3_PREFIX>, <SDL3_IMAGE_PREFIX> and <SDL3_MIXER_PREFIX> with the
installation prefix of the SDL3, SDL3_image and SDL3_mixer libraries, respectively (for
example: /opt/sdl/sdl3-3.4.20 or /usr/local):

```
    git clone <repository> retro-fred
    cd retro-fred
    mkdir build
    cd build
    cmake '-DCMAKE_PREFIX_PATH=<SDL3_PREFIX>;<SDL3_IMAGE_PREFIX>;<SDL3_MIXER_PREFIX>' ..
    cmake --build .
```

To run, from the `retro-fred/build` directory:

```
    ./cpp/retro-fred
```

The executable looks for the subdirectories sprites and sounds in the directory of the
executable, in its parent directories (which finds them in the build directory), and in the
current directory. If you move the executable somewhere else, set the environment variable
`RETRO_FRED_ASSETS` to the directory that contains them. If the program cannot find them it
shows an error message with the list of directories that it searched. In the web and Android
versions the files are packed with the program, and in the macOS and iOS bundles they are in
the resources directory of the bundle.

Use option --help to get a list of configuration options.

### CMake presets / IDE setup (VSCode, CLion, etc.)

The repository ships a `CMakePresets.json` with a `linux` configure preset (generates
`compile_commands.json`, which is what most editors use for C++ IntelliSense/indexing). It
does not hardcode `CMAKE_PREFIX_PATH`, since that is specific to where you installed SDL on
your machine. Instead, create a `CMakeUserPresets.json` next to it (already gitignored, not
meant to be committed) with your own prefix paths:

```json
{
    "version": 3,
    "configurePresets": [
        {
            "name": "linux-local",
            "inherits": "linux",
            "cacheVariables": {
                "CMAKE_PREFIX_PATH": "<SDL3_PREFIX>;<SDL3_IMAGE_PREFIX>;<SDL3_MIXER_PREFIX>"
            }
        }
    ]
}
```

Then configure and build with:

```
    cmake --preset linux-local
    cmake --build --preset linux
```

In VSCode with the CMake Tools extension installed, the presets above show up directly in
the CMake preset picker (status bar, or Command Palette → "CMake: Select Configure Preset"),
and compile_commands.json-backed IntelliSense will work without any further configuration.
`windows-x64`/`windows-x86` (Visual Studio 2026, which needs CMake 4.2 or newer),
`windows-vs2022-x64`/`windows-vs2022-x86` (Visual Studio 2022) and `macos` presets are also
provided, following the same `CMakeUserPresets.json` pattern for `CMAKE_PREFIX_PATH` where
needed.


## Android

The Android build needs the source distributions of SDL3, SDL3_image and SDL3_mixer
(SDL 3.4.20, SDL3_image 3.4.8 and SDL3_mixer 3.2.4 were tested), which are compiled from
source as part of the Gradle build. The SDL3 sources include the Java glue code
(`android/app/src/main/java/org/libsdl/app`), which must come from the same SDL3 release as
the native library; when upgrading SDL3, copy the files from
`<SDL3_SOURCE>/android-project/app/src/main/java/org/libsdl/app` and
`<SDL3_SOURCE>/android-project/app/proguard-rules.pro`.

The AAudio buffer size patch that was required with SDL2 does not apply to SDL3, which sizes
the audio buffer itself. Audio on Android has not been verified yet; if there is crackling or
lag, try the SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES and SDL_HINT_ANDROID_LOW_LATENCY_AUDIO hints.

Set up the links to the source code of the SDL3 libraries in the android directory,
and an internal link to the assets directory from the android/app/src/main directory
(<SDL3_SOURCE>, <SDL3_IMAGE_SOURCE> and <SDL3_MIXER_SOURCE> are the directories of the
source distributions of the SDL3, SDL3_image and SDL3_mixer libraries):

```
    ./android/configure --sdl=<SDL3_SOURCE> \
                        --sdl-image=<SDL3_IMAGE_SOURCE> \
                        --sdl-mixer=<SDL3_MIXER_SOURCE>
```

Now the build can be started using the gradle tool included in the android directory.
JAVA_HOME must point to a JDK 17 or newer that includes the compiler (the JBR bundled with
Android Studio works),
and ANDROID_HOME to the Android SDK directory:

```
    JAVA_HOME=<JAVA_HOME> ANDROID_HOME=<ANDROID_HOME> ./android/gradlew build
```

The APKs with the packages will be available in the android/app/build/outputs/apk
directory. The wrapper downloads Gradle 9.9.2, and the build uses version 9.5.2 of the
Android Gradle plugin.

Android SDK versions (see File|Settings, Languages & Frameworks|Android SDK from Android
studio):

  SDK Tools:
    Android SDK Build-Tools 36
      36.0.0
    NDK
      28.2.13676358
    CMake
      3.22.1
    Android Emulator 37.3.10
    Android SDK Platform-Tools 37.0.3

  SDK Platforms:
    Android 17.0
      Android SDK Platform 37.0
      Google APIs Intel x86_64 Atom System Image

To build the project using Android Studio:

  * In Android Studio: File|Open..., then open the android-project
    folder

  * Select Build | Make Project

### Signed bundle

The Play Store needs an Android App Bundle (.aab) signed with your own key. The release
build is signed if the following environment variables are set (the key is never stored in
the repository); otherwise it is left unsigned:

  * `ANDROID_KEYSTORE_FILE`: path of the keystore file
  * `ANDROID_KEYSTORE_PASSWORD`: password of the keystore
  * `ANDROID_KEY_ALIAS`: alias of the key in the keystore
  * `ANDROID_KEY_PASSWORD`: password of the key

To create a keystore (only needed once, keep it and its passwords in a safe place: if you
lose the key you cannot publish updates of the app):

```
    keytool -genkeypair -v -keystore release.keystore -alias <KEY_ALIAS> \
        -keyalg RSA -keysize 4096 -validity 10000
```

Then build the bundle, after setting up the project as described above:

```
    ANDROID_KEYSTORE_FILE=<PATH>/release.keystore ANDROID_KEYSTORE_PASSWORD=<PASSWORD> \
        ANDROID_KEY_ALIAS=<KEY_ALIAS> ANDROID_KEY_PASSWORD=<PASSWORD> \
        JAVA_HOME=<JAVA_HOME> ANDROID_HOME=<ANDROID_HOME> ./android/gradlew bundleRelease
```

The bundle is android/app/build/outputs/bundle/release/app-release.aab. In Android Studio
you can use Build | Generate Signed App Bundle / APK... instead.

The GitHub workflow builds the signed bundle if the repository has the secrets
`ANDROID_KEYSTORE_BASE64` (the keystore file encoded with `base64 -w0 release.keystore`),
`ANDROID_KEYSTORE_PASSWORD`, `ANDROID_KEY_ALIAS` and `ANDROID_KEY_PASSWORD`, and it
archives it as the `retro-fred-android-bundle` artifact. Without the secrets (for example in
pull requests from forks) the bundle is skipped.


## Windows - Visual Studio

The continuous integration build uses Visual Studio 2026 and CMake 4.x. CMake 4.2 or newer
is required for the "Visual Studio 18 2026" generator; for Visual Studio 2022 use
"Visual Studio 17 2022" instead.

Download the SDL3-devel-<version>-VC.zip, SDL3_image-devel-<version>-VC.zip and
SDL3_mixer-devel-<version>-VC.zip packages from the release pages of the libraries and unpack
them. Replace <SDL3_PREFIX>, <SDL3_IMAGE_PREFIX> and <SDL3_MIXER_PREFIX> with the directories
created by unpacking the .zip files, respectively (for example C:\SDL3\SDL3-3.4.20)

```
    git clone <repository> retro-fred
    cd retro-fred
    mkdir build
    cd build
    mkdir win64
    cd win64
    cmake -G "Visual Studio 18 2026" -A x64 \
        "-DCMAKE_PREFIX_PATH=<SDL3_PREFIX>;<SDL3_IMAGE_PREFIX>;<SDL3_MIXER_PREFIX>" ../..
    cmake --build . --config Release
    cpack -G ZIP --config .\CPackConfig.cmake
```

And for the 32 bit build:

```
    cd ..\..\build
    mkdir win32
    cd win32
    cmake -G "Visual Studio 18 2026" -A Win32 \
        "-DCMAKE_PREFIX_PATH=<SDL3_PREFIX>;<SDL3_IMAGE_PREFIX>;<SDL3_MIXER_PREFIX>" ../..
    cmake --build . --config Release
    cpack -G ZIP --config .\CPackConfig.cmake
```

## Windows - mingw-w64: cross compiling from Linux

Replace <SDL3_PREFIX>, <SDL3_IMAGE_PREFIX> and <SDL3_MIXER_PREFIX> with the installation
prefix of the SDL3, SDL3_image and SDL3_mixer libraries for the x86_64 target. For example:
/opt/sdl3/3.4.20/x86_64-w64-mingw32 and /opt/sdl3_image/3.4.8/x86_64-w64-mingw32. You can
use the SDL3-devel-<version>-mingw.tar.gz, SDL3_image-devel-<version>-mingw.tar.gz and
SDL3_mixer-devel-<version>-mingw.tar.gz binary distributions from the release pages.

Replace <MINGW_TOOLCHAIN> with the path of the CMake toolchain file
for the mingw install. For example:
/opt/mingw/14.0.0/x86_64-w64-mingw32/lib/cmake/x86_64-w64-mingw32.cmake

Example toolchain file for mingw:

```
    set(CMAKE_SYSTEM_NAME Windows)
    set(TOOLCHAIN_PATH /opt/mingw/14.0.0)
    set(TOOLCHAIN_PREFIX x86_64-w64-mingw32)
    set(CMAKE_SYSTEM_VERSION 1)
    set(CMAKE_SYSTEM_PROCESSOR x86_64)

    # cross compilers to use for C and C++
    set(CMAKE_C_COMPILER ${TOOLCHAIN_PATH}/bin/${TOOLCHAIN_PREFIX}-gcc)
    set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PATH}/bin/${TOOLCHAIN_PREFIX}-g++)

    # target environment on the build host system
    set(CMAKE_FIND_ROOT_PATH /usr/${TOOLCHAIN_PATH}/${TOOLCHAIN_PREFIX})

    # modify default behavior of FIND_XXX() commands
    set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
    set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
    set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
```


```
    git clone <repository> retro-fred
    cd retro-fred
    mkdir -p build/mingw-w64
    cd build/mingw-w64
    cmake '-DCMAKE_PREFIX_PATH=<SDL3_PREFIX>;<SDL3_IMAGE_PREFIX>;<SDL3_MIXER_PREFIX>' \
        -DCMAKE_TOOLCHAIN_FILE=<MINGW_TOOLCHAIN> -G Ninja ../..
    cmake --build .
```

TODO: you should be able to run cpack to create a zip file, but it
currently fails to archive all the required .dlls:

```
    cpack -G ZIP --config ./CPackConfig.cmake
```

## MacOS X

The game can be deployed to macOS 12.0 and newer. The build has been tested with a deployment
target of 12.0, using Xcode 27.2. The game builds with this deployment target by default, and
the CMake commands below set it for the libraries. The app can be built with CMake or with
Xcode, see the subsections below, and the .dmg file with the app can be signed (see "Signing the
.dmg file").

### CMake

First you need to build and install the SDL3, SDL3_image and SDL3_mixer libraries from their
source distributions. Replace <SDL3_SOURCE>, <SDL3_IMAGE_SOURCE> and <SDL3_MIXER_SOURCE> with the
directories of the source distributions, and <SDL3_PREFIX> with the directory where you want to
install the libraries (for example /usr/local/sdl, or a directory inside your home directory
if you do not want to use sudo):

```
    cmake -S <SDL3_SOURCE> -B build-sdl3 -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 -DCMAKE_INSTALL_PREFIX=<SDL3_PREFIX>
    cmake --build build-sdl3
    cmake --install build-sdl3

    cmake -S <SDL3_IMAGE_SOURCE> -B build-sdl3_image -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 -DCMAKE_INSTALL_PREFIX=<SDL3_PREFIX> \
        -DCMAKE_PREFIX_PATH=<SDL3_PREFIX> -DSDLIMAGE_SAMPLES=OFF -DSDLIMAGE_TESTS=OFF
    cmake --build build-sdl3_image
    cmake --install build-sdl3_image

    cmake -S <SDL3_MIXER_SOURCE> -B build-sdl3_mixer -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 -DCMAKE_INSTALL_PREFIX=<SDL3_PREFIX> \
        -DCMAKE_PREFIX_PATH=<SDL3_PREFIX> -DSDLMIXER_EXAMPLES=OFF -DSDLMIXER_TESTS=OFF
    cmake --build build-sdl3_mixer
    cmake --install build-sdl3_mixer
```

The binaries are built for the architecture of the machine. To build universal binaries (Intel
and Apple silicon), add `"-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64"` to all the cmake
invocations (including the ones to build the game).

Then build the game, using the same prefix for the libraries:

```
    git clone <repository> retro-fred
    cd retro-fred
    mkdir build
    cd build
    cmake -DCMAKE_PREFIX_PATH=<SDL3_PREFIX> ..
    cmake --build . --config Release
    cpack -G Bundle --config ./CPackConfig.cmake
```

This will generate a Retro-Fred-<version>.dmg file in the build directory.

You can also build using the Xcode generator:

```
    git clone <repository> retro-fred
    cd retro-fred
    mkdir build
    cd build
    cmake -DCMAKE_PREFIX_PATH=<SDL3_PREFIX> -G Xcode ..
    cmake --build . --config Release
    cpack -G Bundle --config ./CPackConfig.cmake
```

Note that the generated .dmg file and the .app bundle inside are not signed, so they will
not run if you transfer them to a different machine. To be able to run in a different
machine you need to copy the .app directory to a separate directory, then use `xattr -c
Retro-Fred.app` to clear the attributes, which should allow the executable to run.

### Xcode

The Retro-Fred target of the Xcode project in the ios directory is a multi-platform target: it
builds the macOS app, which can be built and run directly from Xcode, without CMake (the CMake
builds above still work), and the iOS app (see the iOS section below). The target uses the SDL3,
SDL3_image and SDL3_mixer libraries packaged as xcframeworks, which contain the binaries for
macOS (arm64 and x86_64), iOS devices (arm64) and the iOS simulator (arm64 and x86_64). The
macOS app is universal (Apple silicon and Intel), and can be deployed to macOS 12.0 and newer.

  1) Unpack the source distributions of SDL3, SDL3_image and SDL3_mixer, and clone the
     repository:

```
    cd <work_directory>
    tar xf SDL3-<version>.tar.gz
    tar xf SDL3_image-<version>.tar.gz
    tar xf SDL3_mixer-<version>.tar.gz
    git clone <repository> retro-fred
```

  2) Build the xcframeworks. Replace <SDL3_SOURCE>, <SDL3_IMAGE_SOURCE> and
     <SDL3_MIXER_SOURCE> with the directories of the source distributions:

```
    cd retro-fred
    ./ios/build-sdl3-xcframeworks.sh --sdl=<SDL3_SOURCE> \
                                     --sdl-image=<SDL3_IMAGE_SOURCE> \
                                     --sdl-mixer=<SDL3_MIXER_SOURCE>
```

     This archives each library with the Xcode projects included in its source distribution
     (Xcode/SDL/SDL.xcodeproj, Xcode/SDL_image.xcodeproj and Xcode/SDL_mixer.xcodeproj),
     and leaves SDL3.xcframework, SDL3_image.xcframework and SDL3_mixer.xcframework in the
     ios directory, where the Retro-Fred project expects them (they are ignored by git).
     Intermediate files go to build/xcode-sdl3. Set the IOS_DEPLOYMENT_TARGET and
     MACOS_DEPLOYMENT_TARGET environment variables if you change the deployment targets of the
     app (iOS 15.6 and macOS 12.0 by default: current versions of Xcode do not build for older
     versions).

     The script does not use the SDL3.xcframework targets of the SDL Xcode projects, because
     they also build the tvOS version, which needs an SDK that is not installed with Xcode by
     default. SDL3_image and SDL3_mixer link against a stub SDL3.framework included in their
     source distributions, so (unlike with SDL2) there is no need to add SDL3 to their
     projects.

  3) Open ios/Retro-Fred.xcodeproj with Xcode. In Signing & Capabilities, select your
     development team (you need an Apple account in Xcode → Settings → Apple Accounts).

  4) Select "My Mac" as the run destination, and Product → Run. To build for distribution
     select "Any Mac" and Product → Archive, then Distribute App (Developer ID with
     notarization, for distribution outside of the App Store).

To build the app from the command line, without signing, replace <SIGNING> with the options
below:

```
    xcodebuild -project ios/Retro-Fred.xcodeproj -scheme Retro-Fred -configuration Release \
               -destination 'generic/platform=macOS' ONLY_ACTIVE_ARCH=NO <SIGNING> build
```

Use `CODE_SIGNING_ALLOWED=NO` to build an app that is not signed (it does not run in Apple
silicon Macs), or `CODE_SIGN_IDENTITY=- CODE_SIGN_STYLE=Manual DEVELOPMENT_TEAM=
ENABLE_HARDENED_RUNTIME=NO` to sign it ad hoc. The hardened runtime (which is enabled in the
project, and required to notarize the app) only loads libraries signed by the same team, so
an ad hoc signed app needs it disabled. The built app is in the products directory of the
build (add `SYMROOT=<directory>` to choose it).

The game opens its sprites and sounds with paths relative to the working directory: when the
sprites are not in the working directory (the usual case for an app started from the Finder)
it changes to the directory of the resources of the app bundle.

### Signing the .dmg file

To distribute the app in a .dmg file that macOS opens without warnings when it is downloaded,
the app must be signed with a "Developer ID Application" certificate (with the hardened runtime
and a secure timestamp), and the .dmg file must be signed, notarized by Apple (an automatic scan
for malware) and stapled (the notarization ticket is attached to the file, so it also works
without a network connection). This needs a paid Apple Developer Program membership. A .dmg
file that is not notarized is blocked by macOS when it is downloaded, even if it is signed.

To do it on your Mac:

  1) Create the certificate in Xcode (Settings → Accounts → Manage Certificates → + →
     Developer ID Application). `security find-identity -v -p codesigning` lists the
     certificates and their names, which look like "Developer ID Application: <name> (<team>)".

  2) Store the credentials for the notarization (once), using an app-specific password
     (https://appleid.apple.com) or an App Store Connect API key:

```
    xcrun notarytool store-credentials retro-fred-notary --apple-id <apple_id> \
        --team-id <team> --password <app_specific_password>
```

  3) Build the app signed with the certificate, and create the .dmg file (see the commands to
     build the app above, with these options instead of the ones to sign it ad hoc):

```
    xcodebuild -project ios/Retro-Fred.xcodeproj -scheme Retro-Fred -configuration Release \
        -destination 'generic/platform=macOS' ONLY_ACTIVE_ARCH=NO \
        CODE_SIGN_IDENTITY="Developer ID Application: <name> (<team>)" \
        CODE_SIGN_STYLE=Manual DEVELOPMENT_TEAM=<team> ENABLE_HARDENED_RUNTIME=YES \
        OTHER_CODE_SIGN_FLAGS=--timestamp CODE_SIGN_INJECT_BASE_ENTITLEMENTS=NO \
        SYMROOT=build/xcode-macos build

    mkdir build/xcode-macos/dmg
    ditto build/xcode-macos/Release/Retro-Fred.app build/xcode-macos/dmg/Retro-Fred.app
    ln -s /Applications build/xcode-macos/dmg/Applications
    hdiutil create -volname Retro-Fred -srcfolder build/xcode-macos/dmg -ov -format UDZO \
        build/xcode-macos/Retro-Fred.dmg
```

  4) Sign, notarize and staple the .dmg file with tools/sign_macos_dmg.sh (it waits for the
     notarization, which can take a few minutes, and shows the log if it is rejected). Use
     `--notary-key=<file.p8> --notary-key-id=<id> --notary-issuer=<id>` instead of
     `--notary-profile` to use an API key, and `--skip-notarize` to only sign the file:

```
    tools/sign_macos_dmg.sh --identity="Developer ID Application: <name> (<team>)" \
        --notary-profile=retro-fred-notary build/xcode-macos/Retro-Fred.dmg
```

  5) Check the result. `spctl` should say "accepted" with source "Notarized Developer ID",
     and `stapler` that the ticket is valid:

```
    spctl -a -t open --context context:primary-signature -v build/xcode-macos/Retro-Fred.dmg
    xcrun stapler validate build/xcode-macos/Retro-Fred.dmg
```

The "MacOS X build (Xcode)" job of the GitHub workflow does the same steps if the following
secrets are defined in the repository (Settings → Secrets and variables → Actions):

| Secret | Value |
|---|---|
| `MACOS_CERTIFICATE` | The Developer ID Application certificate with its private key, exported as a .p12 file (in Keychain Access: My Certificates, right click on the certificate, Export), and encoded with `base64 -i certificate.p12 \| pbcopy` |
| `MACOS_CERTIFICATE_PASSWORD` | The password chosen when exporting the .p12 file |
| `NOTARY_API_KEY` | The contents of the .p8 file of an App Store Connect API key (App Store Connect → Users and Access → Integrations → Team Keys, with the Developer role). The file can only be downloaded once |
| `NOTARY_API_KEY_ID` | The key ID of the API key |
| `NOTARY_API_ISSUER_ID` | The issuer ID, shown above the list of keys |

If `MACOS_CERTIFICATE` is not defined (for example in pull requests from forks, which do not
have access to the secrets) the job signs the app ad hoc and does not sign the .dmg file, as
before. If it is defined but the notarization key is not, the .dmg file is signed but not
notarized, and the job shows a warning. The certificate is imported into a temporary keychain
that is deleted at the end of the job. Keep in mind that the workflow has access to the secrets
in the branches of the repository, so everybody who can push branches can use the certificate.
The .dmg files made with CMake are not signed.

## iOS

The iOS build uses the same Xcode project in the ios directory as the macOS app, and the same
SDL3 xcframeworks. It has been tested with Xcode 27.2 and the iOS 27.2 SDK. The game can be
deployed to iOS 15.6 and newer (current versions of Xcode do not support deployment targets
older than iOS 15.0).

  1) Build the xcframeworks, following steps 1 and 2 of the "Xcode" subsection of the MacOS X
     section above. Set the IOS_DEPLOYMENT_TARGET environment variable if you change the
     deployment target of the app.

  2) Open ios/Retro-Fred.xcodeproj with Xcode. In Signing & Capabilities, select your
     development team (you need an Apple account in Xcode → Settings → Apple Accounts).

  3) Select a simulator or a device as the run destination, and Product → Run. To build for
     distribution, select "Any iOS Device (arm64)" and Product → Archive.

Notes:

  * The C++ sources and the assets are included as folder references (synchronized groups),
    so new source files are picked up automatically. Files that are not part of the app
    (CMakeLists.txt files, autofred.cpp, sandbox.cpp and the Windows resources) are
    excluded in the File Inspector (Target Membership). The SDL3 headers are found inside
    the xcframeworks, and the Header Search Paths only point to the cpp directory.

  * build_config.hpp is generated by a Run Script build phase from cpp/build_config.hpp.in,
    using the version in the project() command of the top level CMakeLists.txt. CMake is not
    needed for the iOS and macOS builds. The marketing version of the app (MARKETING_VERSION) is
    separate, and must be updated by hand.

  * SDL3 implements main() in the SDL3/SDL_main.h header included by main.cpp, so the app does
    not need its own main() for iOS (SDL2 needed an iosmain.m file calling SDL_UIKitRunApp()).

  * SDL3 uses the UIScene life cycle, which is required by recent iOS SDKs. The scene
    configuration (SDLSceneConfiguration, using SDL's SDLUIKitSceneDelegate class) is in
    ios/Retro-Fred/Info.plist, which Xcode merges with the keys that it generates from the
    build settings. The app has no main storyboard, since SDL creates its own window, and the
    launch screen is an empty one generated by Xcode (UILaunchScreen).

  * For more details see docs/README-ios.md in the SDL3 source distribution
    (https://github.com/libsdl-org/SDL/blob/release-3.4.x/docs/README-ios.md).

## Web (Emscripten)

The game can be compiled to WebAssembly and run in a web browser. The build produces a
page (`retro-fred.html`) together with `retro-fred.js`, `retro-fred.wasm` and
`retro-fred.data` (the sprites and sounds).

Install the Emscripten SDK (version 7.0.1 was used at the time of writing) and activate it
in the current shell:

```
    git clone https://github.com/emscripten-core/emsdk.git
    cd emsdk
    ./emsdk install latest
    ./emsdk activate latest
    source ./emsdk_env.sh
```

Then build SDL3, SDL3_image and SDL3_mixer with `emcmake`. Emscripten only builds static
libraries. The game only uses PNG images and WAV sounds, which the libraries decode with
their built-in code, so all the optional codecs can be disabled:

```
    emcmake cmake -S <SDL3_SOURCE> -B build-sdl3-web -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=<SDL3_WEB_PREFIX> -DSDL_SHARED=OFF -DSDL_STATIC=ON \
        -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF
    cmake --build build-sdl3-web
    cmake --install build-sdl3-web

    emcmake cmake -S <SDL3_IMAGE_SOURCE> -B build-sdl3_image-web -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=<SDL3_IMAGE_WEB_PREFIX> \
        -DCMAKE_PREFIX_PATH=<SDL3_WEB_PREFIX> -DCMAKE_FIND_ROOT_PATH=<SDL3_WEB_PREFIX> \
        -DBUILD_SHARED_LIBS=OFF -DSDLIMAGE_VENDORED=OFF -DSDLIMAGE_STRICT=OFF \
        -DSDLIMAGE_PNG_LIBPNG=OFF -DSDLIMAGE_AVIF=OFF -DSDLIMAGE_TIF=OFF \
        -DSDLIMAGE_WEBP=OFF -DSDLIMAGE_JXL=OFF -DSDLIMAGE_SAMPLES=OFF -DSDLIMAGE_TESTS=OFF
    cmake --build build-sdl3_image-web
    cmake --install build-sdl3_image-web

    emcmake cmake -S <SDL3_MIXER_SOURCE> -B build-sdl3_mixer-web -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=<SDL3_MIXER_WEB_PREFIX> \
        -DCMAKE_PREFIX_PATH=<SDL3_WEB_PREFIX> -DCMAKE_FIND_ROOT_PATH=<SDL3_WEB_PREFIX> \
        -DBUILD_SHARED_LIBS=OFF -DSDLMIXER_VENDORED=OFF -DSDLMIXER_EXAMPLES=OFF \
        -DSDLMIXER_TESTS=OFF -DSDLMIXER_OPUS=OFF -DSDLMIXER_MOD=OFF -DSDLMIXER_MIDI=OFF \
        -DSDLMIXER_GME=OFF -DSDLMIXER_MP3=OFF -DSDLMIXER_FLAC=OFF \
        -DSDLMIXER_VORBIS_STB=OFF -DSDLMIXER_VORBIS_VORBISFILE=OFF -DSDLMIXER_WAVPACK=OFF
    cmake --build build-sdl3_mixer-web
    cmake --install build-sdl3_mixer-web
```

Finally build the game. `CMAKE_FIND_ROOT_PATH` must list the three installation prefixes,
because the Emscripten toolchain only searches for libraries in that path:

```
    emcmake cmake -S . -B build/web -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_PREFIX_PATH="<SDL3_WEB_PREFIX>;<SDL3_IMAGE_WEB_PREFIX>;<SDL3_MIXER_WEB_PREFIX>" \
        -DCMAKE_FIND_ROOT_PATH="<SDL3_WEB_PREFIX>;<SDL3_IMAGE_WEB_PREFIX>;<SDL3_MIXER_WEB_PREFIX>"
    cmake --build build/web
```

The result is in `build/web/cpp`. Browsers do not load WebAssembly from `file://` URLs,
so serve the directory with a web server and open the page in a browser:

```
    cd build/web/cpp
    python3 -m http.server 8000
    # open http://localhost:8000/retro-fred.html
```

`cmake --install build/web --prefix <DIR>` copies the four files to `<DIR>`, ready to be
published on a web site.

To create a zip file with the four files, run CPack in the build directory:

```
    cd build/web
    cpack -G ZIP --config CPackConfig.cmake
```

The result is `build/web/Retro-Fred-<version>-Emscripten.zip`. Unpack it in a directory of
a web server to publish the game.

Notes:

- The main loop blocks while it waits for events, so the program is linked with
  `-sASYNCIFY`, which lets it yield to the browser.
- The sprites and sounds are packed into `retro-fred.data` and mounted as the `/sprites` and
  `/sounds` directories of a virtual file system.
- The configuration and the high scores are stored in the browser (IndexedDB), in the
  `/libsdl` directory of the virtual file system. They are saved when the options or the
  high scores change.
- Browsers only allow sounds to play after the user interacts with the page, so the page
  waits for a click, a tap or a key press before it starts the program. Otherwise the
  sounds of the splash screen would be lost.
- The virtual controller is enabled if the browser reports a touch screen
  (`navigator.maxTouchPoints > 0`).
- The page template is in `emscripten/shell.html`.
