#!/bin/sh
set -eu
git submodule sync --recursive
git submodule update --init --recursive --depth 1 --jobs 8
