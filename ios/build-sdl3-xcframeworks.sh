#!/bin/bash
#
# Builds SDL3, SDL3_image and SDL3_mixer as xcframeworks for iOS (device and simulator) and
# macOS (Apple silicon and Intel), and copies them to the ios directory, where the Retro-Fred
# Xcode project expects to find them.

set -euo pipefail

show_help()
{
    cat <<HELP
$0 --sdl=<SDL3_SOURCE_DIR> --sdl-image=<SDL3_IMAGE_SOURCE_DIR> --sdl-mixer=<SDL3_MIXER_SOURCE_DIR>

Builds SDL3.xcframework, SDL3_image.xcframework and SDL3_mixer.xcframework (iOS device,
iOS simulator and macOS slices) from the source distributions of the libraries, and copies
them to the ios directory. Intermediate files are written to build/xcode-sdl3 in the
repository root.

The deployment targets default to iOS 15.6 and macOS 12.0, and can be changed with the
IOS_DEPLOYMENT_TARGET and MACOS_DEPLOYMENT_TARGET environment variables.
HELP
}

SCRIPT_DIR=$(cd "$(dirname "$0")" && pwd)
PROJECT_ROOT=$(cd "$SCRIPT_DIR/.." && pwd)
WORK_DIR="$PROJECT_ROOT/build/xcode-sdl3"

# Should match IPHONEOS_DEPLOYMENT_TARGET in the Retro-Fred target. The SDL projects default
# to iOS 11.0, which current versions of Xcode no longer accept (the minimum is iOS 15.0).
IOS_DEPLOYMENT_TARGET="${IOS_DEPLOYMENT_TARGET:-15.6}"
# The same for macOS: it should match MACOSX_DEPLOYMENT_TARGET in the Retro-Fred target
MACOS_DEPLOYMENT_TARGET="${MACOS_DEPLOYMENT_TARGET:-12.0}"

SDL_PATH=""
SDL_IMAGE_PATH=""
SDL_MIXER_PATH=""

# macOS ships BSD getopt, which does not support long options, so parse them by hand
while [ $# -gt 0 ]; do
    case "$1" in
        --help)
            show_help
            exit 0
            ;;
        --sdl=*)
            SDL_PATH="${1#*=}"
            ;;
        --sdl-image=*)
            SDL_IMAGE_PATH="${1#*=}"
            ;;
        --sdl-mixer=*)
            SDL_MIXER_PATH="${1#*=}"
            ;;
        *)
            echo "Invalid option: $1"
            show_help
            exit 2
            ;;
    esac
    shift
done

check_dir()
{
    local option="$1" path="$2"
    if [ -z "$path" ]; then
        echo "Please set the path of the library sources with option $option=<path>"
        exit 2
    fi
    if [ ! -d "$path" ]; then
        echo "Directory $path does not exist"
        exit 1
    fi
}

check_dir --sdl "$SDL_PATH"
check_dir --sdl-image "$SDL_IMAGE_PATH"
check_dir --sdl-mixer "$SDL_MIXER_PATH"

SDL_PATH=$(cd "$SDL_PATH" && pwd)
SDL_IMAGE_PATH=$(cd "$SDL_IMAGE_PATH" && pwd)
SDL_MIXER_PATH=$(cd "$SDL_MIXER_PATH" && pwd)

# build_xcframework <xcodeproj> <scheme/framework name>
#
# The xcframework targets in the SDL projects also build the tvOS slices, which need an SDK
# that is not installed by default with Xcode, so archive the slices that we need directly.
# SDL3_image and SDL3_mixer link against a stub SDL3.framework included in their source
# distributions, so they do not need the SDL3 framework built here.
build_xcframework()
{
    local project="$1" name="$2"
    local device_archive="$WORK_DIR/$name-iphoneos.xcarchive"
    local simulator_archive="$WORK_DIR/$name-iphonesimulator.xcarchive"
    local macos_archive="$WORK_DIR/$name-macosx.xcarchive"

    echo "=== Building $name for iOS devices"
    xcodebuild archive \
        -project "$project" \
        -scheme "$name" \
        -configuration Release \
        -destination 'generic/platform=iOS' \
        -archivePath "$device_archive" \
        -derivedDataPath "$WORK_DIR/DerivedData-$name" \
        IPHONEOS_DEPLOYMENT_TARGET="$IOS_DEPLOYMENT_TARGET" \
        SKIP_INSTALL=NO \
        BUILD_LIBRARY_FOR_DISTRIBUTION=YES

    echo "=== Building $name for the iOS simulator"
    xcodebuild archive \
        -project "$project" \
        -scheme "$name" \
        -configuration Release \
        -destination 'generic/platform=iOS Simulator' \
        -archivePath "$simulator_archive" \
        -derivedDataPath "$WORK_DIR/DerivedData-$name" \
        IPHONEOS_DEPLOYMENT_TARGET="$IOS_DEPLOYMENT_TARGET" \
        SKIP_INSTALL=NO \
        BUILD_LIBRARY_FOR_DISTRIBUTION=YES \
        ONLY_ACTIVE_ARCH=NO

    echo "=== Building $name for macOS"
    xcodebuild archive \
        -project "$project" \
        -scheme "$name" \
        -configuration Release \
        -destination 'generic/platform=macOS' \
        -archivePath "$macos_archive" \
        -derivedDataPath "$WORK_DIR/DerivedData-$name" \
        MACOSX_DEPLOYMENT_TARGET="$MACOS_DEPLOYMENT_TARGET" \
        SKIP_INSTALL=NO \
        BUILD_LIBRARY_FOR_DISTRIBUTION=YES \
        ONLY_ACTIVE_ARCH=NO

    local framework_path="Products/Library/Frameworks/$name.framework"
    local args=(-framework "$device_archive/$framework_path")
    if [ -d "$device_archive/dSYMs/$name.framework.dSYM" ]; then
        args+=(-debug-symbols "$device_archive/dSYMs/$name.framework.dSYM")
    fi
    args+=(-framework "$simulator_archive/$framework_path")
    if [ -d "$simulator_archive/dSYMs/$name.framework.dSYM" ]; then
        args+=(-debug-symbols "$simulator_archive/dSYMs/$name.framework.dSYM")
    fi
    args+=(-framework "$macos_archive/$framework_path")
    if [ -d "$macos_archive/dSYMs/$name.framework.dSYM" ]; then
        args+=(-debug-symbols "$macos_archive/dSYMs/$name.framework.dSYM")
    fi

    rm -rf "$SCRIPT_DIR/$name.xcframework"
    xcodebuild -create-xcframework "${args[@]}" -output "$SCRIPT_DIR/$name.xcframework"
}

mkdir -p "$WORK_DIR"
build_xcframework "$SDL_PATH/Xcode/SDL/SDL.xcodeproj" SDL3
build_xcframework "$SDL_IMAGE_PATH/Xcode/SDL_image.xcodeproj" SDL3_image
build_xcframework "$SDL_MIXER_PATH/Xcode/SDL_mixer.xcodeproj" SDL3_mixer

echo "=== Done: SDL3.xcframework, SDL3_image.xcframework and SDL3_mixer.xcframework are in $SCRIPT_DIR"
