#!/bin/bash

set -e

mkdir -p cmake
touch cmake/arm-none-eabi.cmake

mkdir -p platform
touch platform/stm32f446re.ld platform/startup_stm32f446retx.s platform/regs.hpp

mkdir -p libs
mkdir -p libs/core
mkdir -p libs/drivers
mkdir -p libs/app

mkdir -p tests

mkdir -p tools

mkdir -p src
touch src/main.cpp

touch CMakeLists.txt

echo "Project structure created."