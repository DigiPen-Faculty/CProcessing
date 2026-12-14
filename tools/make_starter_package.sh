#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 DigiPen Institute of Technology and CProcessing contributors

# Assemble a release package: the CMake starter project (templates/cmake)
# with a prebuilt CProcessing library.
#
#   tools/make_starter_package.sh <built library or folder> <output .zip>
#
# For Linux and macOS, give the built library, for example after a Release
# build of the repository with CMake:
#   tools/make_starter_package.sh build/bin/libCProcessing.so CProcessingTemplate-linux-x64.zip
# For Windows, give a folder with x64 and x86 subfolders, each holding
# CProcessing.dll, CProcessing.lib, CProcessingd.dll and CProcessingd.lib (the
# CProcessing/lib folder of the Visual Studio template package):
#   tools/make_starter_package.sh CProcessingTemplate/CProcessing/lib CProcessingTemplate-windows-cmake.zip
#
# The zip holds one folder, CProcessingTemplate/:
#   CMakeLists.txt, main.c, README.md, .vscode/,
#   .editorconfig                                 the starter project
#   assets/                                       the template's sample assets
#   examples/                                     the example programs (source)
#   CProcessing/inc/cprocessing*.h                the public headers
#   CProcessing/lib/<library>                     the prebuilt library (or the
#                                                 x64 and x86 folders)
#   CProcessing/Exo2_license.txt                  license of the built-in font
set -euo pipefail

if [ $# -ne 2 ]; then
    echo "usage: $0 <built library> <output .zip>" >&2
    exit 2
fi

repo="$(cd "$(dirname "$0")/.." && pwd)"
lib="$1"
out="$(cd "$(dirname "$2")" && pwd)/$(basename "$2")"

stage="$(mktemp -d)"
trap 'rm -rf "$stage"' EXIT
pkg="$stage/CProcessingTemplate"

mkdir -p "$pkg/CProcessing/inc" "$pkg/CProcessing/lib"
cp -R "$repo/templates/cmake/." "$pkg/"
rm -rf "$pkg/build"
cp -R "$repo/templates/vs/assets/." "$pkg/assets/"
cp -R "$repo/examples" "$pkg/examples"
cp "$repo"/CProcessing/inc/cprocessing*.h "$pkg/CProcessing/inc/"
if [ -d "$lib" ]; then
    cp -R "$lib/." "$pkg/CProcessing/lib/"
else
    cp "$lib" "$pkg/CProcessing/lib/"
fi
cp "$repo/templates/vs/assets/Exo2_license.txt" "$pkg/CProcessing/"

rm -f "$out"
(cd "$stage" && cmake -E tar cf "$out" --format=zip CProcessingTemplate)
echo "Wrote $out:"
(cd "$stage" && find CProcessingTemplate -type f | sort)
