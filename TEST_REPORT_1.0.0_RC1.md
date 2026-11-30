# BarCat 1.0.0 RC1 — отчёт

GCC C++20 -O2: rs (12100), rs_audit (28820 + 4 invalid indices), rs_load (100000 corrections + 100000 invalid symbols) — PASS. rs_load uses deterministic pseudo-random payloads, not necessarily unique IDs, and tests RS only, not optical decoding.
CMake configuration failed: Qt6Config.cmake missing. API, geometry, optical, concurrency, SDK installation, MinGW and mobile CI not executed. No binary SDK. Legacy format compatibility not verified. Full source audit not completed.
CMake/qmake numeric version 1.0.0, runtime version 1.0.0-rc1, SOVERSION 1 is provisional; exact CMake version matching does not distinguish RC from final. Mobile CI changed to SDK-only installation, not app packaging. QtServiceCenter unchanged.
