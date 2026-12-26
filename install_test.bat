@echo off
:: Installs tinypbrt (static, with mstd and fmt) into .\dist and builds the tests and examples against the installed
:: package (run from VS Developer Command Prompt). Every argument is passed to configuration of both projects, e.g.
:: install_test.bat -DTINYPBRT_BUILD_MODULES=ON
if exist build\install-lib rmdir /s /q build\install-lib
if exist build\install-test rmdir /s /q build\install-test
if exist dist rmdir /s /q dist
cmake -S . -B build/install-lib -G Ninja -DCMAKE_BUILD_TYPE=Release -DTINYPBRT_BUILD_TESTS=OFF -DTINYPBRT_BUILD_EXAMPLES=OFF -DTINYPBRT_BUILD_SHARED=OFF -DTINYPBRT_INSTALL=ON %* || exit /b 1
cmake --build build/install-lib || exit /b 1
cmake --install build/install-lib --prefix dist || exit /b 1
cmake -S . -B build/install-test -G Ninja -DCMAKE_BUILD_TYPE=Release -DTINYPBRT_INSTALL_TEST=ON -DTINYPBRT_INSTALL=OFF -DCMAKE_PREFIX_PATH="%cd%/dist" %* || exit /b 1
cmake --build build/install-test || exit /b 1
ctest --test-dir build/install-test --output-on-failure
