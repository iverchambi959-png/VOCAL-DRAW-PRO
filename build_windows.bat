@echo off
rem Requiere Visual Studio 2022 (Desarrollo para escritorio con C++), CMake y Git.
cmake -B build -G "Visual Studio 17 2022" -A x64 || exit /b 1
cmake --build build --config Release --target VocalDrawPro_VST3 VdpTests --parallel || exit /b 1
ctest --test-dir build -C Release --output-on-failure || exit /b 1
echo.
echo Plugin: build\VocalDrawPro_artefacts\Release\VST3\VOCAL DRAW PRO.vst3
