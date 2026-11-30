# BarCat 0.9.0 — предварительная версия
См. BarCat/README.md, раздел 0.9.0. QtServiceCenter сохранён без изменений. Для GitHub Actions поместите содержимое BarCat в корень отдельного репозитория. Бинарные файлы не включены. Qt 6.11 SDK отсутствует в локальной среде.

0.9.4: установка SDK через CMake, пример внешнего клиента в BarCat/examples/consumer, ограниченный кэш и частичная сортировка меток. См. TEST_REPORT_0.9.4.md и BarCat/README.md. Полная сборка требует Qt 6.11.

Текущая версия: BarCat 1.0.0 RC2. См. TEST_REPORT_1.0.0_RC2.md.

## RC3
Распакуйте архив в корень репозитория GitHub, включая `.github/workflows`. Конфигурации CI теперь находятся в корне комплекта, а не внутри BarCat. См. TEST_REPORT_1.0.0_RC3.md. Локальный полный тест: `barcat_optical 10000 optical.csv` (в Windows добавьте .exe). Для CMake используйте `cmake -S BarCat -B build -DBUILD_TESTING=ON`, затем сборку и ctest. Для интеграции `cmake -S QtServiceCenter -B service-build -DSC_BARCAT=ON`. Qt SDK 6.11 необходим.
