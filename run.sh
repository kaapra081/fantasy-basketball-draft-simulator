#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
PORT=8080
if [ "$#" -gt 0 ]; then PORT="$1"; fi
clang++ -std=c++17 -Wall -Wextra -pedantic src/server.cpp src/draft_engine.cpp -o build/fantasy-draft-room
exec ./build/fantasy-draft-room "$PORT"

