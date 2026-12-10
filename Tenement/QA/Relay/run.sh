#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/../.."
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
for f in Forecast/Test Search/Test BusReview/Test Phrases/Test Ensemble/Test Vocal/Test Long/Test Controls/Test Relay/Test Voice/Test DrumKey/Test Opt/Test Opt/Precision Temporal Balance/Stability Core/Check; do
    echo "$f"
    "${CXX:-g++}" -O2 -std=c++20 -DSTABLE -DUPDATED -ISource "QA/$f.cpp" -o "$dir/check"
    "$dir/check" "$dir/result.raw"
done
