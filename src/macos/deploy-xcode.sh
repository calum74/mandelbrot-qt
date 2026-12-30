#!/bin/sh
# Copies Qt into the app when building with Xcode, which then signs the app.
# Usage: deploy-xcode.sh <path to macdeployqt>
# Uses the environment of an Xcode build phase, because archives are built in a
# different place from the one that CMake knows about.
set -e

# The identity is empty if signing is turned off, and "-" for ad-hoc signing
identity="${EXPANDED_CODE_SIGN_IDENTITY:--}"

set -- "$1" "$TARGET_BUILD_DIR/$WRAPPER_NAME" -appstore-compliant -no-strip \
    -always-overwrite "-codesign=$identity"
if [ "$ENABLE_HARDENED_RUNTIME" = YES ]; then
    set -- "$@" -hardened-runtime
fi
"$@"

# macdeployqt can report success when it has failed
test -d "$TARGET_BUILD_DIR/$WRAPPER_NAME/Contents/Frameworks/QtCore.framework"
test -f "$TARGET_BUILD_DIR/$WRAPPER_NAME/Contents/PlugIns/platforms/libqcocoa.dylib"
