#!/usr/bin/bash

# -D CMAKE_BUILD_TYPE=Debug # Debug, Release or Dist
cmake -S . -B build -D \
    CMAKE_EXPORT_COMPILE_COMMANDS=ON
