# BrowserFUZZ

<p align="center">
  <img src="assets/browserfuzz_ninjas_logo.png" alt="BrowserFUZZ by NINJAS Security Research" width="900">
</p>

<p align="center">
  <strong>BrowserFUZZ by NINJAS Security Research</strong><br>
  Production-grade multi-browser fuzzing for Windows security research.
</p>

<p align="center">
  <img alt="Platform" src="https://img.shields.io/badge/platform-Windows%2010%2F11-0078D6">
  <img alt="Language" src="https://img.shields.io/badge/C%2B%2B-20%2F23-00599C">
  <img alt="Targets" src="https://img.shields.io/badge/targets-Chrome%20%7C%20Edge%20%7C%20Firefox-2ea44f">
  <img alt="Team" src="https://img.shields.io/badge/team-NINJAS-black">
</p>

Multi-browser fuzzer for Windows targeting **Chrome**, **Edge**, and **Firefox**. BrowserFUZZ generates context-aware HTML/CSS/JS test cases, launches browsers in isolated processes, monitors crashes, deduplicates findings, and produces MSRC-ready bug reports.

## Domato Integration

BrowserFUZZ integrates Google's **Domato** grammar-based DOM fuzzing engine with modern extensions:

| Feature | Description |
|---------|-------------|
| **Dual backend** | Python Domato (full 7000+ API rules) + native C++ grammar engine |
| **HTML↔JS binding** | Auto `htmlvar00001` IDs linked to `getElementById()` and CSS selectors |
| **Typed variable pool** | `fuzzervars` / `GetVariable` / `SetVariable` like Domato |
| **Event re-entrancy** | 6 JS entry points with `runcount` guards (onload + 5 handlers) |
| **Mutation hybrid** | Optional post-generation mutation (unique to BrowserFUZZ) |
| **Multi-browser** | Domato samples run through Chrome, Edge, Firefox with crash triage |

### Generate a Domato sample

```powershell
.\build\Release\browserfuzz.exe --generate-domato output\corpus\sample.html
```

### Fuzz with Domato (default weight: 40%)

```powershell
.\build\Release\browserfuzz.exe --domato-weight 60 --threads 4
.\build\Release\browserfuzz.exe --domato-only --threads 8
```

Domato rules live in `data/domato/rules/` (copied from [Domato](https://github.com/googleprojectzero/domato)).

## Features

- DOM, JavaScript, CSS, and input generators with mutation engine
- Multi-threaded fuzzing orchestration
- Process isolation with timeout, hang, and OOM detection
- Crash monitoring with Windows exception analysis
- Stack-trace deduplication and exploitability triage
- Corpus management and testcase minimization
- Markdown, JSON, and MSRC report generation

## Requirements

- Windows 10/11 x64
- Visual Studio 2022 with C++20 support
- CMake 3.20+
- [vcpkg](https://github.com/microsoft/vcpkg)

## Build

```powershell
git clone https://github.com/security-attack/BrowserFUZZ BrowserFUZZ
cd BrowserFUZZ

$env:VCPKG_ROOT = "C:\path\to\vcpkg"
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Usage

```powershell
# Fuzz all browsers with 8 threads
.\build\Release\browserfuzz.exe --browsers all --threads 8 --timeout 5000 --max-iterations 1000000

# Fuzz only Edge
.\build\Release\browserfuzz.exe --browsers edge --corpus data\seeds --crashes output\crashes

# Resume from existing corpus
.\build\Release\browserfuzz.exe --resume --corpus output\corpus --browsers chrome,edge

# Analyze a crash and generate reports
.\build\Release\browserfuzz.exe --analyze output\crashes\crash_a3f2.html --browser edge --report

# Minimize a crashing testcase
.\build\Release\browserfuzz.exe --minimize output\crashes\crash_a3f2.html --output minimized.html
```

## Configuration

Edit `data/config/fuzzer_config.json` to set browser binary paths, fuzzer limits, generator weights, and reporting options.

## Project Layout

```
BrowserFUZZ/
├── src/           Core fuzzer implementation
├── include/       Shared headers
├── data/          Seeds, dictionaries, config
├── output/        Crashes, corpus, logs, reports
└── tests/         Catch2 unit tests
```

## Security & Ethical Use

BrowserFUZZ is intended for **authorized security research only**:

- Authorized penetration testing
- Coordinated vulnerability disclosure
- Approved bug bounty programs

Do not use this tool against systems you do not own or lack explicit permission to test.

## License

Use responsibly. Follow vendor disclosure timelines (typically 90 days).
