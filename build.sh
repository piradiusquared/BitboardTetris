#!/bin/bash

cd ~/BitboardTetris

if [ "$1" == "headless" ]; then
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_HEADLESS=ON
else
    # cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_HEADLESS=OFF
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_HEADLESS=OFF
fi

cmake --build build