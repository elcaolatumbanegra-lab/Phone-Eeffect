# C Phone Effect

Plugin VST3 x64 (Windows 10/11) de efectos de teléfono y radio. C++17 + JUCE 8 + CMake.

## Estado real
- Probado (Linux, g++): motor DSP y los 200 presets (`Tests/dsp_tests.cpp`), también con AddressSanitizer/UBSan.
- **Sin compilar ni probar todavía:** la capa JUCE (procesador, interfaz, guardado), el VST3, pluginval y FL Studio.

## Compilar en su PC
1. Instale Visual Studio 2022 Community con la carga "Desarrollo para el escritorio con C++" (incluye CMake).
2. Instale Git para Windows.
3. Abra "Developer Command Prompt for VS 2022" en esta carpeta y ejecute `COMPILAR.bat`.
   La primera vez descarga JUCE (necesita Internet solo para compilar).

Resultado: `build\CPhoneEffect_artefacts\Release\VST3\C Phone Effect.vst3`

Para volver a compilar tras cambiar el código, ejecute de nuevo `COMPILAR.bat`.
Si algo queda en mal estado, borre la carpeta `build`.

## Compilar sin instalar nada (GitHub)
Suba el contenido de esta carpeta (incluida `.github`) a un repositorio. En la pestaña **Actions** se compila,
se ejecutan las pruebas y pluginval, y al terminar bien se descarga el artefacto `C-Phone-Effect-VST3-x64`.

## Instalar en FL Studio
1. Copie la carpeta completa `C Phone Effect.vst3` a `C:\Program Files\Common Files\VST3\`.
2. FL Studio: Options > Manage plugins > **Find installed plugins**.
3. En un canal del Mixer, añada **C Phone Effect** en un slot de inserto.

## Lista de comprobación en FL Studio
- [ ] Aparece como VST3 y carga sin errores
- [ ] Cambiar presets durante la reproducción no produce clics
- [ ] Automatizar una perilla funciona
- [ ] Guardar un preset propio y volver a cargarlo
- [ ] Guardar el proyecto, cerrar FL Studio y reabrir: se conservan los ajustes
- [ ] Cambiar tamaño de búfer y frecuencia de muestreo

## Controles
Los 8 principales más Saturación, Distorsión, Compresión y Ruido. Doble clic restaura el valor inicial.
El ruido sigue a la voz: con silencio no se oye nada. Un `*` junto al nombre indica un preset modificado.

## Presets
200 en 15 categorías. Sus valores los genera `tools/generate_presets.py` a partir de rangos por categoría;
**no están ajustados de oído**. Para afinarlos, edite los rangos o `Source/PresetData.h`.
Los presets propios se guardan en `%APPDATA%\C Phone Effect\Presets` (`.cphone`).

## Licencia
JUCE se usa bajo AGPLv3 o licencia comercial. Si va a distribuir o vender el plugin, revise https://juce.com
