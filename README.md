# osu! Beatmap Downloader

Загрузчик карт osu! с интерфейсом Qt 6. Принимает TXT-файлы, вставленные ссылки и ID наборов карт, а также коллекции osu!collector.

- [Актуальная версия на C++](cpp-port/README.md) — исходники в `cpp-port/src/` и инструкции по сборке под Windows и Linux. При вызове CMake из корня указывайте `-S cpp-port` и выбирайте каталог сборки внутри `cpp-port/out/`.
- [Прежняя версия на Python](legacy-python/README.md) — исходники, ресурсы и запуск через `legacy-python/run.bat`.

При отправке тега `v*` [workflow публикации](.github/workflows/release.yml) запускает обе матрицы сборки и прикрепляет к GitHub Release пять архивов. Linux x86_64 и ARM64 публикуются в `.tar.gz`, Windows x64, x86 и ARM64 — в `.zip`.
