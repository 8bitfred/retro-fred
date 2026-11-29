#!/bin/bash

# fail if any command fails
set -e

SOURCE_DIR=$(realpath $(dirname "$0")/..)

# Report an error and exit: as a GitHub Actions annotation, or as an Xcode issue when the
# script runs from an Xcode build phase
error()
{
    local title="$1" message="$2"
    if [ -n "$XCODE_VERSION_ACTUAL" ]; then
        echo "error: $message"
    else
        echo "::error title='$title'::$message"
    fi
    exit 1
}

cd "$SOURCE_DIR"

if [ "$1" = "--check-release-ref" ]; then
    CHECK_RELEASE_REF="$2"
elif [ "$1" = "--check-unique" ]; then
    CHECK_UNIQUE="$2"
elif [ "$1" == "--show-version" ]; then
    SHOW_VERSION=1
fi
# Use sed and awk instead of grep -P, which is not available on macOS (this script also runs
# as part of the Xcode build)
last_version=$(sed -nE 's/^# ([^[:space:]]+).*/\1/p' CHANGELOG.md | head -1)
cmake_version=$(sed -nE 's/^project.*VERSION[[:space:]]+([0-9.]+).*/\1/p' CMakeLists.txt)
manifest_version_code=$(sed -nE 's/.*android:versionCode="([^"]+)".*/\1/p' android/app/src/main/AndroidManifest.xml)
manifest_version_name=$(sed -nE 's/.*android:versionName="([^"]+)".*/\1/p' android/app/src/main/AndroidManifest.xml)
gradle_version_code=$(sed -nE 's/.*versionCode[[:space:]]+([^[:space:]]+).*/\1/p' android/app/build.gradle)
gradle_version_name=$(sed -nE 's/.*versionName[[:space:]]+"([^"]+)".*/\1/p' android/app/build.gradle)
android_version_name=$(awk -v code="$gradle_version_code" '!/^#/ && $2 == code { print $1 }' android/versions)
# The Xcode project has one MARKETING_VERSION per build configuration; list the distinct values
ios_marketing_version=$(sed -nE 's/^[[:space:]]*MARKETING_VERSION = "?([^";]+)"?;/\1/p' \
                            ios/Retro-Fred.xcodeproj/project.pbxproj | sort -u | tr '\n' ' ' | sed 's/ $//')
if [ -n "$SHOW_VERSION" ]; then
    echo "$cmake_version"
else
    echo "Version information:"
    echo "    Last version in CHANGELOG.md: $last_version"
    echo "    Version name in CMakeLists.txt: $cmake_version"
    echo "    Version code in AndroidManifest.xml: $manifest_version_code"
    echo "    Version name in AndroidManifest.xml: $manifest_version_name"
    echo "    Version code in build.gradle: $gradle_version_code"
    echo "    Version name in build.gradle: $gradle_version_name"
    echo "    Version name for version code $gradle_version_code in android/versions: $android_version_name"
    echo "    MARKETING_VERSION in the iOS Xcode project: $ios_marketing_version"
fi

if [ -z "$android_version_name" ]; then
    error "Unknown Android version name" \
        "Version code $gradle_version_code not found in android/versions table"
fi
if [ "$manifest_version_name" != "$cmake_version" ]; then
    error "Mismatching Android manifest version name" \
        "CMake version ($cmake_version) does not match version name in AndroidManifest.xml ($manifest_version_name)"
fi
if [ "$manifest_version_name" != "$android_version_name" ]; then
    error "Mismatching Android manifest version name" \
        "Android version name ($android_version_name) does not match version name in AndroidManifest.xml ($manifest_version_name)"
fi
if [ "$gradle_version_name" != "$cmake_version" ]; then
    error "Mismatching Gradle build version name" \
        "CMake version ($cmake_version) does not match version name in build.gradle ($gradle_version_name)"
fi
if [ "$gradle_version_name" != "$android_version_name" ]; then
    error "Mismatching Gradle build version name" \
        "Android version name ($android_version_name) does not match version name in build.gradle ($gradle_version_name)"
fi
if [ "$ios_marketing_version" != "$cmake_version" ]; then
    error "Mismatching iOS marketing version" \
        "CMake version ($cmake_version) does not match MARKETING_VERSION in the iOS Xcode project ($ios_marketing_version)"
fi
if [ "$last_version" != "$cmake_version" ]; then
    error "Mismatching version name" \
        "CMake version ($cmake_version) does not match latest release in CHANGELOG.md ($last_version)"
fi
if [ -n "$CHECK_RELEASE_REF" ]; then
    if [ "$CHECK_RELEASE_REF" != "refs/tags/${cmake_version}" ]; then
        echo -n "::error title='Mismatching tag name'::"
        echo "Tag ref ($CHECK_RELEASE_REF) does not match version number ($cmake_version)"
        exit 1
    fi
fi
if [ -n "$CHECK_UNIQUE" ]; then
    if gh api \
        -H "Accept: application/vnd.github+json" \
        -H "X-GitHub-Api-Version: 2022-11-28" \
        "/repos/${CHECK_UNIQUE}/git/ref/tags/${cmake_version}"; then
        echo -n "::error title='Tag already exists'::"
        echo "Tag ${cmake_version} already exists in repository"
        exit 1
    fi
fi
