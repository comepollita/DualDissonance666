# DUAL DISSONANCE — proyecto inicial para Windows / Studio One

Este ZIP contiene un **proyecto inicial JUCE/C++**, preparado para generar un plugin VST3 en Windows y probarlo en Studio One.

## IMPORTANTE: estado real de esta entrega

- Incluye la ilustración original proporcionada, incrustada dentro del plugin para que no dependa de un archivo externo.
- Incluye controles gráficos y parámetros host-automatable.
- Procesa audio: dos voces desafinadas (abajo y arriba), mezcla de cada una, mezcla general y modulación libre o sincronizada al tempo.



## Qué necesitas instalar (gratis)

1. Git for Windows: https://git-scm.com/download/win
2. CMake: https://cmake.org/download/
3. Visual Studio 2022 Community: https://visualstudio.microsoft.com/vs/community/
   - En el instalador selecciona **Desarrollo para el escritorio con C++**.
4. Una conexión a Internet para que CMake descargue JUCE desde GitHub.

## Compilar el VST3

1. Descomprime este ZIP en una carpeta sencilla, por ejemplo `C:\\Audio\\DUAL_DISSONANCE`.
2. Abre **CMake GUI**.
3. En "Where is the source code" selecciona la carpeta `DUAL_DISSONANCE_Starter`.
4. En "Where to build the binaries" crea y selecciona una carpeta `build` dentro del proyecto.
5. Pulsa **Configure** y elige `Visual Studio 17 2022`, arquitectura `x64`.
6. Pulsa **Generate**.
7. Abre `DualDissonance.sln` dentro de `build` con Visual Studio.
8. Selecciona `Release` y `x64`.
9. En el Explorador de soluciones, clic derecho en `DualDissonance_VST3` y selecciona **Compilar**.

El plugin compilado debería quedar en una carpeta parecida a:

`build\\DualDissonance_artefacts\\Release\\VST3\\DUAL DISSONANCE.vst3`

La ubicación exacta puede variar según la versión de JUCE y Visual Studio.

## Instalar en Studio One

1. Copia `DUAL DISSONANCE.vst3` a:
   `%COMMONPROGRAMFILES%\\VST3`
   (normalmente `C:\\Program Files\\Common Files\\VST3`).
2. Abre Studio One.
3. Entra en **Opciones/Preferencias > Ubicaciones > Plug-ins VST** (el nombre puede variar por versión).
4. Actualiza o vuelve a escanear los plug-ins.
5. Busca `DUAL DISSONANCE` en los efectos.

## Subirlo a GitHub

1. Entra en https://github.com y crea un repositorio nuevo llamado `DUAL-DISSONANCE`.
2. Descomprime el ZIP.
3. En GitHub, dentro del repositorio, pulsa **Add file > Upload files**.
4. Arrastra las carpetas `Source`, `Resources` y el archivo `CMakeLists.txt`, además de `README.md`.
5. Pulsa **Commit changes**.

También puedes abrir GitHub Desktop, elegir **Add an Existing Repository** y seleccionar la carpeta descomprimida.

## Nota sobre la imagen y el diseño

El plugin usa `Resources/background.png` (JUCE no lee WebP); el original se conserva en `Resources/background.webp`. Los controles superpuestos son una primera implementación técnica y sus posiciones/tamaños pueden necesitar ajustes visuales para quedar perfectamente alineados con cada perilla de la imagen original.
