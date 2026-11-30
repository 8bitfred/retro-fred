#!/bin/bash
#
# Xcode Cloud runs this script after cloning the repository. The SDL3 xcframeworks that the
# app links to are not in the repository, so build them from the source distributions of the
# libraries (this takes several minutes).

set -euo pipefail

IOS_DIR=$(cd "$(dirname "$0")/.." && pwd)
PROJECT_ROOT=$(cd "$IOS_DIR/.." && pwd)
WORKFLOW="$PROJECT_ROOT/.github/workflows/build.yml"

# Use the versions of the libraries of the GitHub workflow, so they are defined in one place
get_version()
{
    local version
    version=$(sed -nE "s/^[[:space:]]*$1: '([0-9.]+)'.*/\1/p" "$WORKFLOW" | head -1)
    if [ -z "$version" ]; then
        echo "error: cannot find $1 in $WORKFLOW"
        exit 1
    fi
    echo "$version"
}

SDL_VERSION=$(get_version SDL_VERSION)
SDL_IMAGE_VERSION=$(get_version SDL_IMAGE_VERSION)
SDL_MIXER_VERSION=$(get_version SDL_MIXER_VERSION)
echo "Building SDL3 $SDL_VERSION, SDL3_image $SDL_IMAGE_VERSION and SDL3_mixer $SDL_MIXER_VERSION"

WORK_DIR=$(mktemp -d)
trap 'rm -rf "$WORK_DIR"' EXIT
cd "$WORK_DIR"

curl -fsSL -O "https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VERSION/SDL3-$SDL_VERSION.tar.gz"
curl -fsSL -O "https://github.com/libsdl-org/SDL_image/releases/download/release-$SDL_IMAGE_VERSION/SDL3_image-$SDL_IMAGE_VERSION.tar.gz"
curl -fsSL -O "https://github.com/libsdl-org/SDL_mixer/releases/download/release-$SDL_MIXER_VERSION/SDL3_mixer-$SDL_MIXER_VERSION.tar.gz"
tar xzf "SDL3-$SDL_VERSION.tar.gz"
tar xzf "SDL3_image-$SDL_IMAGE_VERSION.tar.gz"
tar xzf "SDL3_mixer-$SDL_MIXER_VERSION.tar.gz"

"$IOS_DIR/build-sdl3-xcframeworks.sh" --sdl="$WORK_DIR/SDL3-$SDL_VERSION" \
                                      --sdl-image="$WORK_DIR/SDL3_image-$SDL_IMAGE_VERSION" \
                                      --sdl-mixer="$WORK_DIR/SDL3_mixer-$SDL_MIXER_VERSION"
