@echo off
cd /d "%~dp0"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || goto :error
cmake --build build --config Release --parallel || goto :error
ctest --test-dir build -C Release --output-on-failure || goto :error
echo.
echo LISTO: build\CPhoneEffect_artefacts\Release\VST3\C Phone Effect.vst3
pause
exit /b 0
:error
echo La compilacion fallo. Copie el primer mensaje de error.
pause
exit /b 1
