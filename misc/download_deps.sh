#!/bin/sh
git submodule update --init --recursive --depth 1 --jobs "$(nproc)" --remote --progress
git pull
git submodule update --init --recursive
