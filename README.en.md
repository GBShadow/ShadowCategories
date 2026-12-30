# ShadowCategories (Private Fork of Game Categories Lite / `gclite`)

![ShadowCategories](./assets/shadowcategories-banner-en.jpg)

**[Português (BR)](./README.md)** · **[English](./README.en.md)**

Development and modernization fork of **Game Categories Lite (`category_lite.prx`)**, a VSH/XMB user plugin to organize games (ISO/CSO/ZSO), homebrews, PS1 Classics, and DLCs into categories/folders on the **PlayStation Portable (PSP)**.

> **Repository note:** GitHub does not allow private forks of public repositories. This repository is a private mirror with the `upstream` remote pointing to the original public repository [`codestation/gclite`](https://github.com/codestation/gclite).

---

## 🎯 Goals

Modernize and harden `category_lite.prx` for the current PSP ecosystem:

- Clean builds with the modern [`pspdev/pspdev`](https://github.com/pspdev/pspdev) toolchain (`pspsdk`, `psp-gcc 15.2.0`) with **zero warnings**.
- Expand Folder mode capacity on 6.61 from **8** to **32 categories** (`HijackGameClass_66x(32)`, see `docs/decisoes-tecnicas/DEC-TEC-001-hijack-game-class-66x-32-slots.md`).
- Harden path handling (up to 255 bytes), UTF-8 validation, exact size-bounded filtering, atomic translation loading, and safe firmware profile checks before patching VSH modules.
- Provide reviewed **PT-BR** (`lang/category_lite_pt.txt`) and reproducible host unit tests (`make test-host`).

---

## 🖥️ Tested Hardware

- **Validated device:** **PSP-3000** (non-Go, `ms0:`)
- **Firmware / CFW:** **6.61 with ARK-4 cIPL** (`PLUGINS.TXT`: `vsh, ms0:/seplugins/category_lite.prx, on`)
- **Media tested:** **7.46 GB FAT32** Memory Stick / adapter
- **Validated artifact:** `category_lite.prx` (`CONFIG_LANG=pt`, commit `6c1e116`, `51,154` bytes, `sha256=73b96e457e06847d232a66a5fba7d3718242b66469ec7e56946a73c9ff6b54db`, built with `psp-gcc 15.2.0` / `0` warnings)

> **Not tested on hardware in this round:** PSP-1000/2000/E1000, **PSP Go (`ef0:`)**, firmware **6.60**, **PRO-C2**, **LME**, **128 GB+** cards, and dedicated on-device fixtures for **CSO/ZSO/DLC**.

---

## 🐛 Reporting Bugs (Issues)

Found a bug, crash, freeze, translation glitch, or unexpected behavior on another model/CFW? **Please open an Issue in this repository** describing what happened with as many details as possible:

- **PSP model:** (e.g., 1000, 2000, 3000, Street/E1000, Go)
- **Firmware & CFW version:** (e.g., 6.61 ARK-4 cIPL, 6.60 PRO-C2, 6.61 LME)
- **Active ISO driver:** (e.g., Inferno, NP9660, M33)
- **Card / storage:** capacity, filesystem (FAT32), and whether you use `ms0:` or `ef0:`
- **Plugin setup:** active mode (*Multi MS*, *Contextual menu*, or *Folders*), prefix (`CAT_` or none), language (embedded or external `en`/`pt`), and the exact line from `PLUGINS.TXT` / `VSH.TXT`
- **Steps to reproduce:** what you did and what happened (include category count and long/accented names if relevant)
- **Debug log (if possible):** build with `DEBUG=1` (`scripts/build-psp.ps1 -DebugBuild`) and attach `ms0:/category_lite.log` (or `ef0:/category_lite.log`)

---

## 🔧 Build (PSPSDK / pspdev)

Built as a user PRX (`USE_USER_LIBS = 1`, `USE_USER_LIBC = 1`, `BUILD_PRX = 1`, `-std=c99 -fshort-wchar`), linking `-lpsprtc` and `-lpspreg`, embedding the selected language via `bin2c`.

```bash
# Default build (embedded language: en)
make

# Build with a specific embedded language (e.g., pt)
make CONFIG_LANG=pt

# Debug logging build (writes ms0:/category_lite.log or ef0:/category_lite.log)
make DEBUG=1

# Folder mode benchmark build
make BENCHMARK=1

# Clean build artifacts
make clean

# Pure C99 host unit tests (no PSPSDK required; on Windows use mingw32-make)
make test-host
```

**Windows (Docker `pspdev/pspdev`):**
```powershell
powershell -ExecutionPolicy Bypass -File scripts/build-psp.ps1
powershell -ExecutionPolicy Bypass -File scripts/build-psp.ps1 -Lang pt
powershell -ExecutionPolicy Bypass -File scripts/build-psp.ps1 -DebugBuild
powershell -ExecutionPolicy Bypass -File scripts/build-psp.ps1 -Clean
```

Also available via [`Dockerfile.psp`](./Dockerfile.psp).

---

## 🎮 Installation, Usage & Rollback

Copy `category_lite.prx` (and optionally `category_lite_pt.txt` and `gclite_filter.txt`) to `ms0:/seplugins/` (or `ef0:/seplugins/` on PSP Go).

**ARK-4 (`PLUGINS.TXT` — do not duplicate in `VSH.TXT`):**
```text
vsh, ms0:/seplugins/category_lite.prx, on
```
*(On PSP Go: `vsh, ef0:/seplugins/category_lite.prx, on`.)*

**Legacy CFW (`VSH.TXT` — keep as the 1st listed plugin):**
```text
ms0:/seplugins/category_lite.prx 1
```

**Disable / Rollback (no flash changes required):**
- **ARK-4:** change `on` to `off` in `PLUGINS.TXT` (or remove the line) and run **Reset VSH**.
- **Legacy CFW:** change `1` to `0` in `VSH.TXT` and run **Reset VSH**.

- **Category sorting:** prefix folders with `CAT_XXname` or `XXname` (`XX` from `00` to `99`). Categories without a valid `XX` prefix keep their full display name; `Uncategorized` always appears last.
- **Hiding entries:** create `seplugins/gclite_filter.txt` with one exact name per line (LF or CRLF, trailing LF optional). Missing, empty, or partially read filter files hide nothing.
- **Translations:** save `category_lite_<code>.txt` in **UTF-8 without BOM** (`21` non-empty lines, max `255` bytes per line). Invalid external files fall back completely to the embedded catalog (`en` by default, or `pt` with `CONFIG_LANG=pt`).
- **Default config (`gclite.bin`):** when missing or incomplete, the plugin defaults to showing `Uncategorized` on both volumes (`uncategorized = BOTH`) so the Memory Stick icon never disappears on a fresh install.

---

## 🧪 Compatibility Status

| Environment | Status | Evidence |
| --- | --- | --- |
| **PSP-3000 · 6.61 ARK-4 cIPL (`ms0:`, `M1`)** | **Validated (core + smoke + `ERR-002` + `ERR-003` — see `tests/psp/resultados.md`)** | Boot via `PLUGINS.TXT`, 4 PT-BR options on 1st open (`ERR-002`), **fast 32/32 Folder mode categories**, native flat fallback at **33 categories** (`SC-02`/`ERR-003`), `gcread` 10-opcode check, full physical path boundary **`146/255` accepted & `256/279` skipped** (`SC-03`/`SC-04`), `ERR-001` (`filebuf[64]`), empty category hidden, filter without trailing LF, `XX` prefix stripping + `SemPrefixo` intact, `Uncategorized` last, and all 3 modes OK |
| **Non-Go PSP · 6.60 ARK-4 (`M1b`), PRO-C2 (`M2/M3`), LME (`M4/M5`)** | **NO EVIDENCE** | No hardware available in this round (`HijackGameClass_66x` signature check guards against partial patches) |
| **FAT32 ≥ 128 GB card (`M6`) / CSO / ZSO / DLC** | **NO EVIDENCE** | No media/fixtures available in this round |
| **PSP Go · 6.61 ARK-4 (`ef0:`, `M7`)** | **NO EVIDENCE** | No PSP Go hardware available in this round |

---

## ⚠️ Known Limitations & Findings

- **Folder mode capacity (6.61 ARK-4 cIPL):** expanded from **8** to **32 categories** (including `Uncategorized`) via `HijackGameClass_66x(32)` (`DEC-TEC-001`). Above 32 (or on 6.6x variants where the signature check fails), the plugin safely falls back instead of overflowing `game_plugin_module`'s BSS.
- **ARK-4 `@ISOGAME@` entries:** virtual ISO entries enumerated by ARK-4 inside `ms0:/PSP/GAME` (`@ISOGAME@00000000..`) change IDs on every directory rescan; they must not be used as persistent cache or filter keys.
- **PSP Go:** hot switching without VSH reset and `ef0:` ↔ `ms0:` reentry remain unverified on real hardware.

---

## 📚 References & Credits

- **Original upstream:** [codestation/gclite](https://github.com/codestation/gclite)
- **Related fork:** [ticky/game-categories-lite](https://github.com/ticky/game-categories-lite)
- **Original documentation:** [`readme.txt`](./readme.txt)
- **Roadmap & future ideas:** [`docs/ROADMAP.md`](./docs/ROADMAP.md)
- **License:** GNU General Public License v3.0 ([`COPYING.txt`](./COPYING.txt))
- **Credits:** Codestation (`gclite`), Bubbletune (*GCR v12 / GCL v1.3*), `ticky`, `azumukupoe`, `Nekmo`, `raing3`, `RUSTII`, `popsdeco`, `KOlle`, `The Z`, `Xian Nox`, `phoe-nix`, `Raiyou`, `Frostegater`, `stevealexanderames`.
