# osu! Beatmap Downloader

Порт osu! Beatmap Downloader на C++20 и Qt 6. Приложение принимает TXT-файлы, вставленные ссылки и ID наборов карт, а также ID коллекций osu!collector. Карты из коллекций сохраняются в подпапках с названием и ID коллекции.

## Сборка под Windows x64

Нужны MSVC с Windows SDK, CMake 3.25 или новее, Ninja, Git и vcpkg. Откройте **Developer PowerShell for VS** с окружением x64. Переменная `VCPKG_ROOT` должна указывать на каталог vcpkg со скриптом `scripts/buildsystems/vcpkg.cmake`. Для встроенного vcpkg в Visual Studio можно задать её командой ниже.

```powershell
$env:VCPKG_ROOT = Join-Path $env:VSINSTALLDIR 'VC\vcpkg'
```

Команды сборки выполняются из каталога `cpp-port`.

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64-release
& '.\out\build\windows-x64\src\Release\osu_downloader.exe'
```

При первой конфигурации vcpkg устанавливает зависимости из `vcpkg.json`. Если Qt 6 нет в кэше vcpkg, он соберётся из исходников. Для отладочной сборки используйте пресет `windows-x64-debug`.

## Сборка под Linux x86_64 и aarch64

Нужны CMake 3.25+, компилятор C++20, Qt 6.4+ и системные libcurl, libzip и nlohmann/json. Команды CMake выполняются из каталога `cpp-port` на целевой архитектуре.

**Ubuntu 24.04**

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build pkg-config qt6-base-dev \
  qt6-image-formats-plugins libcurl4-openssl-dev libzip-dev nlohmann-json3-dev
```

**CachyOS / Arch Linux**

```bash
sudo pacman -S --needed base-devel cmake ninja pkgconf qt6-base qt6-imageformats \
  curl libzip nlohmann-json
```

**NixOS**

```bash
nix-shell -p gcc cmake ninja pkg-config qt6.qtbase qt6.qtimageformats curl libzip nlohmann_json
```

После установки пакетов или входа в `nix-shell` выполните сборку и запуск.

```bash
cmake -S . -B out/build/linux-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build out/build/linux-release --parallel
./out/build/linux-release/src/osu_downloader
```

GitHub Actions собирает нативные артефакты `osu-downloader-linux-x86_64` и `osu-downloader-linux-arm64` через `.github/workflows/build-linux.yml` в корне репозитория. Архивы сохраняют право запуска бинарника. Для запуска нужны системные библиотеки Qt 6, libcurl и libzip. Плагин Qt Image Formats добавляет поддержку фона WebP.

## Настройки и журнал

Порт использует те же поля `settings.json`, что и Python-версия, и сохраняет их рядом с исполняемым файлом. При первом запуске он также читает `settings.json` из рабочего каталога, если рядом с исполняемым файлом его ещё нет. Журнал загрузок записывается в `logs/downloader.log` в рабочем каталоге.

В готовом комплекте `dist/Release` папка для загрузок по умолчанию — `downloads` рядом с программой. Иконки GitHub и Telegram встроены в исполняемый файл.

После остановки или завершения с ошибками оставшиеся задачи записываются в `download-queue.json` рядом с программой. Кнопки «Продолжить» и «Повторить ошибки» используют сохранённые папки назначения. Уже скачанные и проверенные архивы отмечаются в журнале как `SKIP (already exists)`.

Опция «Создавать копию» применяется при запуске новой загрузки коллекции. Если папка коллекции занята, программа выбирает свободное имя с суффиксом `(1)`, `(2)` и далее.
