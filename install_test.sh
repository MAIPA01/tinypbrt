#!/usr/bin/env sh
# Installs tinypbrt (static, with mstd and fmt) into ./dist and builds the tests and examples against the installed
# package. Every argument is passed to configuration of both projects, e.g. ./install_test.sh -DTINYPBRT_BUILD_MODULES=ON
set -e
rm -rf build/install-lib build/install-test dist
cmake -S . -B build/install-lib -G Ninja -DCMAKE_BUILD_TYPE=Release -DTINYPBRT_BUILD_TESTS=OFF -DTINYPBRT_BUILD_EXAMPLES=OFF \
	-DTINYPBRT_BUILD_SHARED=OFF -DTINYPBRT_INSTALL=ON "$@"
cmake --build build/install-lib
cmake --install build/install-lib --prefix dist
cmake -S . -B build/install-test -G Ninja -DCMAKE_BUILD_TYPE=Release -DTINYPBRT_INSTALL_TEST=ON -DTINYPBRT_INSTALL=OFF \
	-DCMAKE_PREFIX_PATH="$(pwd)/dist" "$@"
cmake --build build/install-test
ctest --test-dir build/install-test --output-on-failure
