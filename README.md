# BenchLd

Небольшой диагностический ZDL-эффект для Zoom MS-50G / MS-60B / MS-70CDR. Он не меняет звук при нулевых настройках, но создаёт управляемую нагрузку на DSP и память. Нужно находить предел, при котором на железе начинается треск.

Готовый файл: `dist/BenchLd.ZDL`.

- fxid: 550
- версия: 0.01
- размер: 7346 байт
- SHA256: `8c9ff8057403194e594be6a9c4bb407db084b68596014fe85b95a3415c9b646e`
- иконка: `bench_cover.png`, надпись `BENCH`, 128×64, монохромный bitmap
- `c6xzdl`: 15 relocations, 0 unsupported, `Fx_MOD_BenchLd`

## Что делает

Эффект на каждый аудиоблок:

- `ALU` — performs dummy float iterations (0..100 → 0..4000);
- `MEM` — reads from the ZDL arena (0..100 → 0..4000 floats);
- `Stride` — step through the arena, 1..32 floats (32 floats = 128 bytes, one L2 line);
- `Write` — turns part of those reads into writes, increasing writeback pressure;
- `Mix` — mixes the internal residue into the output. Leave it at 0 if you only need load and want clean sound.

The first four knobs create load. The fifth knob only makes the effect audible.

## Как пользоваться

1. Скопируйте `dist/BenchLd.ZDL` в пользовательские эффекты педали.
2. Поставьте `BenchLd` в любой слот и включите его.
3. Начните с `ALU=0`, `MEM=0`, `Stride=1`, `Write=0`, `Mix=0`.
4. Поднимайте `ALU` 25 → 50 → 100, затем `MEM` 25 → 50 → 100, затем `Write`.
5. `Stride` трогайте последним: 8 уже заметно перегружает кэш, 32 — специально очень тяжело.
6. Запишите положение ручек, при котором появился треск или заикание. Это предел запаса.

Прошивку педали менять не нужно — это обычный ZDL.

## Измерения

Полная таблица — в `REPORT.md`. Основные точки с `--cachepen 5:3:385:40`:

| Режим | cycles/block | загрузка |
|---|---:|---:|
| idle | 426 | 0.8% |
| ALU 100 | 32 426 | 59.6% |
| MEM 100 | 49 392 | 90.8% |
| Stride 32 | 1 604 823 | 2948.8% |
| всё на максимум | 2 244 065 | 4123.5% |

100% в `c6xzdl` соответствует 54 422 тактам на аудиоблок при 300 МГц.

## Сравнение прошивок

Контрольная сборка DU5 5.92: `C:\zoom\dialup-cfw\firmware\dialup5-cfw.exe`, SHA256 `ed107328f059ae72027ba94f0fcb8df4e02c0cae6e19c24247e14a75dbcce8ad`.

Experimental mailbox: `C:\zoom\dialup-builds\EXPR_CFG44_DE61_592\DU5-expr-cfg44-de61-5.92-oc456.exe`, SHA256 `9106faad5c2af0a7a71102eae98363c0c79bfc7beec6fd329a9862825204b7f2`.

Для A/B используйте одинаковые положения ручек и сравнивайте точку появления треска.

## Сборка

Локально в окружении проекта:

```powershell
python build.py
```

Скрипт берёт `src/benchld.c`, генерирует заголовок параметров из `src/manifest_pedal.json`, встраивает обложку из `bench_cover.json` через `encode_zoom_rle`, собирает `cl6x`, линкует ZDL в `dist/BenchLd.ZDL` и копирует результат в `C:\zoom\zdlnew`.

Пути тулчейна заданы в `paths.py` основного репозитория `C:\zoom\senty3kat`; при сборке на другом ПК их нужно подправить.

## Лицензия

GPL-3.0. См. `LICENSE`.
