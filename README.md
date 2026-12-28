# VOCAL DRAW PRO — Advanced Vocal FX Processor
PRO BY IVER CHAMBI · VST3 · JUCE 8.0.4 · C++17 · CMake

## Compilar para Windows 10 de 64 bits
**Opción A, sin instalar nada (GitHub Actions)**
1. Crea un repositorio en GitHub y sube el contenido de esta carpeta.
2. La carpeta `.github` suele quedarse fuera al subir desde la web. Si falta: *Add file > Create new file*,
   escribe `.github/workflows/build-windows.yml` y pega el contenido del archivo.
3. Pestaña *Actions* > espera la marca verde > descarga **VocalDrawPro-Instalador**.

**Opción B, en tu PC:** instala Visual Studio 2022 (C++ de escritorio), CMake y Git, y ejecuta `build_windows.bat`.
El instalador se crea abriendo `installer\VocalDrawPro.iss` con Inno Setup 6.

## Instalar
Ejecuta el instalador, o copia la carpeta `VOCAL DRAW PRO.vst3` a `C:\Program Files\Common Files\VST3\`.
En Ableton: Preferencias > Plug-Ins > activa la carpeta VST3 del sistema > *Rescan*.

## Usar en Ableton Live
1. Pon VOCAL DRAW PRO en la pista de la voz.
2. Pulsa **Record**, reproduce el clip en Ableton y pulsa **Stop** (máximo 60 s por captura).
3. Arrastra sobre la onda para seleccionar. Los bordes ajustan inicio y fin, Shift+clic extiende,
   doble clic selecciona todo, la rueda hace zoom y Shift+rueda desplaza.
4. Elige un efecto, ajusta, escucha con **Preview** y pulsa **Aplicar a la Selección**. Puedes apilar varios.
5. **Sync DAW**: el audio editado suena en la misma posición de la canción en la que se capturó,
   sustituyendo a la entrada en ese tramo.
6. **Exportar** crea un WAV de 24 bits (incluye Master) que puedes arrastrar a Ableton.
   El plugin no modifica el clip original: VST3 no lo permite.

## Cómo se comporta
- Los 7 efectos se aplican **a fragmentos capturados** (no en directo). El Master procesa en tiempo real.
- El botón de encendido de cada efecto es su bypass: apagado, sus ediciones dejan de oírse (no se borran).
- Los ajustes quedan fijados al aplicar. Para cambiarlos: Undo y vuelve a aplicar.
- **Throw Tail** (Delay) deja que los ecos suenen después de la selección. Apágalo para no tocar el resto.
- **Limpiar** quita la captura y **Undo** la recupera.
- A/B compara dos juegos de parámetros (no las ediciones ya aplicadas).
- El audio capturado y las ediciones se guardan dentro del proyecto de Ableton (aumenta su tamaño).

## Presets
20 de fábrica en 11 categorías (integrados en el plugin; copia en `Presets/`). Menú: guardar, renombrar,
eliminar, importar y exportar audio. Los de fábrica no se pueden borrar. Los tuyos se guardan en
`%APPDATA%\PRO BY IVER CHAMBI\Vocal Draw Pro\Presets`.

## Límites conocidos
- Procesamiento interno en coma flotante de 32 bits (no 64).
- Demon usa un vocoder de fase: con cambios grandes de tono se perciben artefactos.
- Aplicar efectos a capturas largas puede tardar unos instantes.

## Licencia de JUCE
JUCE se ofrece bajo AGPLv3 o licencia comercial. Para vender el plugin con código cerrado revisa juce.com.
