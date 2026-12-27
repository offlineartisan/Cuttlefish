# Target Sheet — `akb825/Cuttlefish`

- **Repository:** `akb825/Cuttlefish` (`master`, commit `5fe6c36`)
- **Local checkout:** `/home/offlineartisan/code/rattle-scratchpad/Cuttlefish`
- **Root license:** `Apache-2.0` (`LICENSE.txt`)
- **Target file licenses:** `Apache-2.0` (`lib/src/StandardConverter.h`, `lib/src/StandardConverter.cpp`, `lib/src/Converter.h`, `lib/src/Converter.cpp`, `lib/src/Shared.h`, `lib/src/HalfFloat.h`)
- **AI / contribution policy:** None found (`CONTRIBUTING*`, `AGENTS.md`, `CLAUDE.md`, `.github/PULL_REQUEST_TEMPLATE*` absent; no AI restrictions in `README.md`, `lib/README.md`, or `doc/`).
- **CLA / DCO:** None detected.
- **Open overlapping PRs:** 0 open PRs (`gh pr list -R akb825/Cuttlefish --state open`).
- **Compiler / flags:** GCC 16.2.1, CMake 4.5.1, Ninja 1.13.2, C++17 (`-Wall -Werror -Wconversion -Wno-sign-conversion -fno-strict-aliasing`), Release (`-O3 -DNDEBUG`).
- **CPU / OS:** AMD Ryzen 9 7900X3D 12-Core Processor, x86-64 Linux.
- **Target functions:**
  - `lib/src/StandardConverter.cpp`: all 18 format converters (`R4G4Converter`, `R4G4B4A4Converter`, `B4G4R4A4Converter`, `A4R4G4B4Converter`, `R5G6B5Converter`, `B5G6R5Converter`, `R5G5B5A1Converter`, `B5G5R5A1Converter`, `A1R5G5B5Converter`, `B8G8R8Converter`, `B8G8R8A8Converter`, `A8B8G8R8Converter`, `A2R10G10B10UNormConverter`, `A2R10G10B10UIntConverter`, `A2B10G10R10UNormConverter`, `A2B10G10R10UIntConverter`, `B10R11R11UFloatConverter`, `E5B9G9R9UFloatConverter`)
  - `lib/src/StandardConverter.h`: all 5 generic converters (`UNormConverter`, `SNormConverter`, `IntConverter`, `FloatConverter`, `HalfConverter::process` software path and `HalfConverter::processHardware`)
- **Shipped callers:** `Converter::convert()` (`lib/src/Converter.cpp:508`) -> `createConverter()` (`lib/src/Converter.cpp:32`) -> `StandardConverter` subclass `process(x, 0, nullptr)`.
- **Contract regime:** `Regime B` (IEEE-754 binary32 clamp + scale + `round` `ties_away` + integer mask/pack; exact row-major indexing equivalence over `ℕ`).
- **Optimization:** Replace per-pixel integer division and modulo by `image().width()` inside every 32-pixel batch loop with a single row/column start calculation followed by a nested row-chunk loop (`count = std::min(remaining, width - col)`). Keep `std::round` and channel clamping/packing identical to upstream.
