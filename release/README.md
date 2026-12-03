# GTA 5 — GoPro Helmet Camera Mod

## Важное ограничение (платформа)
Официальной версии **GTA 5 для Android / iOS не существует**. На телефоне GTA 5 можно запускать только через эмуляторы Windows (например, **Winlator**, **Mobox**, **GameHub**) или облачный гейминг.
- Если ты играешь через **Winlator / ПК-версию**, этот мод (`GoProHelmetCam.cs`) работает напрямую.
- Если ты имеешь в виду **GTA San Andreas (Android)** или фанатский мобильный порт на Unity/UE — формат модов там совершенно другой (CLEO `.csa` для SA).

## Как работает мод
- При переключении камеры кнопкой смены вида (`V` на клавиатуре или кнопка смены камеры на геймпаде) после режима от первого лица включается **вид с нашлемной GoPro**:
  - Положение камеры привязано к кости головы (`Bone.SkelHead`) со смещением вперёд и вверх (как крепление на шлем).
  - Широкий угол обзора (`FOV 92°`).
  - Лёгкий наклон вниз (`-6°`) и микро-тряска (`CameraShake.Hand`).
- Повторное нажатие смены камеры возвращает стандартную камеру.
- Также можно включить/выключить вручную клавишей `F9`.

## Установка (ПК / Winlator)

### Вариант 1: `.asi` плагин (как `Menyoo.asi`)
Исходники лежат в папке `asi-src/`:
- [src/main.cpp](asi-src/src/main.cpp)
- [src/script.cpp](asi-src/src/script.cpp)
- [src/script.h](asi-src/src/script.h)
- [GoProHelmetCam.ini](asi-src/GoProHelmetCam.ini) — настройки FOV, смещения камеры, наклона, тряски и клавиши.
- [CMakeLists.txt](asi-src/CMakeLists.txt)

Для сборки в `GoProHelmetCam.asi` нужен **ScriptHookV SDK** (`inc/main.h`, `inc/natives.h`, `lib/ScriptHookV.lib`) и компилятор C++ (MSVC x64 / CMake):
```powershell
cd asi-src
cmake -B build -A x64 -DSCRIPTHOOKV_SDK_DIR="C:\path\to\ScriptHookV_SDK"
cmake --build build --config Release
```
Готовый `GoProHelmetCam.asi` и `GoProHelmetCam.ini` скопируй в корневую папку с `GTA5.exe` (рядом с `ScriptHookV.dll` и `Menyoo.asi`).

### Вариант 2: ScriptHookVDotNet (`.cs`, без компиляции)
1. Установи **ScriptHookV** и **ScriptHookVDotNet** (v3) в папку с `GTA5.exe`.
2. Скопируй `GoProHelmetCam.cs` в папку `scripts\`.
3. Запусти игру.
