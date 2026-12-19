#!/bin/bash

case "$1" in
    compile)
        echo "-> Configuration CMake..."
        cmake -S . -B build
        echo "-> Compilation..."
        cmake --build build -j$(nproc)
        ;;

    run | "")
        echo "-> Démarrage du serveur..."
        ./build/TypstBackend
        ;;

    *)
        echo "Usage: ./run.sh [compile|run]"
        exit 1
        ;;
esac