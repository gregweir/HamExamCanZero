# HamExamCanZero

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Platform: Cardputer Zero ARM64](https://img.shields.io/badge/platform-Cardputer%20Zero%20ARM64-234b68.svg)](https://docs.m5stack.com/en/CardputerZero)
[![Build and test](https://github.com/gregweir/HamExamCanZero/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/gregweir/HamExamCanZero/actions/workflows/build.yml)

Copyright (c) 2026 Tartanleaf.com Inc.\
Developed for Tartanleaf.com by Greg Weir VA1GW

HamExamCanZero is a keyboard-only practice app for the Canadian amateur radio exams on the M5Stack Cardputer Zero (C154, C154-V1 and C155 Lite). Version **1.0.0-1**, Debian package **`hamexamcanzero`**, proposed Store share code **`HECZ`**.

Provided by [tartanleaf.com](https://tartanleaf.com/).

| Qualification | Questions in each language | Questions per sitting | Pass | Honours |
| --- | ---: | ---: | ---: | ---: |
| Basic | 984 | 100 | 70% | 80% |
| Advanced | 549 | 50 | 70% | — |

Innovation, Science and Economic Development Canada (ISED) administers the Canadian Amateur Radio Operator Certificate. Basic is the entry qualification. Advanced is an additional qualification. The sitting lengths and grade thresholds follow sections 5.1 and 5.3 of [ISED's RIC-3](https://ised-isde.canada.ca/site/spectrum-management-telecommunications/en/licences-and-certificates/radiocom-information-circulars-ric/ric-3-information-amateur-radio-service).

## Study and simulate

- Open Basic or Advanced, choose **Study by section**, and select a question. An answer reveals the correct option. Press M to save or remove a bookmark. The qualification menu's **Bookmarks** row opens saved questions for that exam.
- **Simulate exam** samples distinct questions, in proportion to each section's share of the bank, using largest-remainder allocation as in HamExamTrainer. ISED's official generator uses one question per official topic. Answer order is shuffled and stays fixed throughout a sitting. Use the exam menu to review answered questions, submit, or quit. A blank contributes zero marks and remains in the denominator. Results show correct and total counts by section.
- The main menu shows the last submitted simulation score for each exam. **Last result** reopens its breakdown. **Settings** changes question and answer text to English or French and remembers the most recently selected qualification. English is the initial setting. The interface labels are in English.

In study and exam mode, answer with keys 1–4 or A–D. Both are always accepted.

| Screen | Keys |
| --- | --- |
| Any screen | H, Help or F1 opens contextual keyboard help. H or Esc closes it. |
| Menu, settings, sections, question list and bookmarks | F / X or ↑ / ↓ moves up / down. Enter opens the selected row or saves the selected language. Esc goes back or exits from the main menu. |
| Study card | A–D or 1–4 selects an option. F / X or ↑ / ↓ scrolls up / down by 29 pixels, matching FlashcardZero. M toggles a bookmark. N advances. Esc returns to the list. |
| Exam card | A–D or 1–4 selects or changes an option. N / P moves next / previous. F / X or ↑ / ↓ scrolls. Esc opens the exam menu. N on the last card opens the exam menu with submission selected. |
| Exam menu, answered review and submission confirmation | F / X or ↑ / ↓ moves. Enter opens the selected row, jumps to an answered card or confirms submission. Esc returns to the previous screen. |
| Results, About and keyboard help | F / X or ↑ / ↓ scrolls. Esc goes back. |

## Data and privacy

The bundled English and French Basic and Advanced question text comes from the official banks published by Innovation, Science and Economic Development Canada (ISED) and packaged by the [HamExamTrainer project](https://www.tartanleaf.com/ham-exam-trainer/). The question banks are Crown copyright and are not covered by the app’s MIT licence. See [question bank sources, attribution, and reproduction terms](data/SOURCES.md).

The Canadian pools have no figure-dependent questions, so the app is text-only. ISED provides a separate formula and block diagram reference sheet for Basic candidates. [ISED exam generator and reference material](https://ised-isde.canada.ca/site/amateur-radio-operator-certificate-services/en/amateur-radio-exam-generator).

The installed app runs offline with no accounts, telemetry or network requests. Bookmarks, last results and settings are written atomically to `bookmarks.json`, `results.json` and `settings.json` in `~/.config/hamexamcanzero/` on the system microSD. Active simulations live in memory until submitted. The question banks are read-only.

For desktop practice, use the free [Ham Exam Trainer](https://www.tartanleaf.com/ham-exam-trainer/). For the RadioBook study path, see [Getting Your License](https://www.tartanleaf.com/radiobook/radiobook-getting-your-license/).

## Build
**Installed size: 1,730 KiB (about 1.77 MB)** for the ARM64 package.

The [FlashcardZero](https://github.com/gregweir/FlashcardZero) and [TaskZero](https://github.com/gregweir/TaskZero) workflow uses C++17, LVGL, SDL2 for the desktop preview, and the Cardputer Zero SDK sysroot with the ARM64 GCC cross-compiler. Python 3 runs the converter using the standard library. CMake fetches LVGL, nlohmann/json and, for a fresh ARM64 build, the BSP. The installed package uses the same runtime dependencies as FlashcardZero.

```sh
make data

cmake -S . -B build/desktop -DCMAKE_BUILD_TYPE=Release
cmake --build build/desktop --parallel
ctest --test-dir build/desktop --output-on-failure
build/desktop/hamexamcanzero

cmake -S . -B build/arm64 -DUSE_DESKTOP=OFF -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/cp0-aarch64-linux-gnu.cmake
cmake --build build/arm64 --parallel
cpack --config build/arm64/CPackConfig.cmake -B dist
(cd dist && sha256sum hamexamcanzero_1.0.0-1_arm64.deb > SHA256SUMS && sha256sum -c SHA256SUMS)
dpkg-deb -f dist/hamexamcanzero_1.0.0-1_arm64.deb Installed-Size
```

`make data` runs `scripts/convert_banks.py` independently. CMake and CI run it automatically when the inputs change. It validates the ID and ten text fields, reports each pool and section count, verifies French coverage, and reports repaired rows. Quoted semicolons are preserved in their fields. Extra unquoted delimiters are rejoined in the final field. The short JSON keys `id`, `s`, `q`, `o`, and `a` encode the question ID, section, prompt, four options, and zero-based answer index.

The generated `basic_en.json.gz`, `basic_fr.json.gz`, `advanced_en.json.gz` and `advanced_fr.json.gz` files are embedded byte for byte in the executable so both AppBuilder’s binary and the CMake package have the full banks. The app inflates the requested bank in memory using the decoder bundled with LVGL. Basic English is 68,896 bytes and Basic French is 77,138 bytes compressed, above the 60 KB target. Advanced English and French are 36,223 and 41,190 bytes. This build keeps the complete source wording and all four choices in both languages.

AppBuilder reads `app-builder.json` and invokes `scons`, which delegates to CMake. Use the CMake/CI package for the Store because it includes the specified version, launcher metadata, licence files and dependencies. GitHub Actions builds and tests the SDL preview, then uploads the ARM64 package and `SHA256SUMS`. The [Store listing](docs/STORE.md) and [device checklist](docs/DEVICE-TESTS.md) are included.

## Screenshots

The Canadian launcher icon uses a maple leaf. The matching HamExamUSZero PNG uses stars and stripes. [Canadian icon](packaging/hamexamcanzero.png) · [US icon](packaging/hamexamuszero.png).

Desktop preview at the device’s 320×170 resolution.

| Main menu | Basic sections | French study card |
| --- | --- | --- |
| ![Main menu](screenshots/menu.png) | ![Basic sections with counts](screenshots/sections.png) | ![French question with accents](screenshots/question-fr.png) |

| Basic simulation | Results |
| --- | --- |
| ![Basic simulation](screenshots/simulation.png) | ![Results and per-section breakdown](screenshots/results.png) |

Application code is [MIT-licensed](LICENSE). [ISED question data](data/SOURCES.md) and the [DejaVu Sans font subset](assets/fonts/DejaVu-LICENSE.txt) retain their own terms.
