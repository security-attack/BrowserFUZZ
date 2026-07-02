# GitHub Upload Guide

این فایل‌ها برای ریپازیتوری GitHub لازم هستند و سبک می‌مانند:

- `CMakeLists.txt`
- `vcpkg.json`
- `README.md`
- `.gitignore`
- `GITHUB_FILES.md`
- `assets/`
- `bin/browserfuzz.exe`
- `bin/tests.exe`
- `include/`
- `src/`
- `tests/`
- `data/config/`
- `data/dictionaries/`
- `data/seeds/`
- `data/domato/`
- `output/crashes/.gitkeep`
- `output/corpus/.gitkeep`

این موارد را روی GitHub نگذارید:

- `build/`
- `vcpkg_installed/`
- `.git/`
- `output/logs/`
- `output/reports/`
- `output/hangs/`
- فایل‌های تولیدشده مثل `output/corpus/*.html`
- فایل‌های build متفرقه مثل `*.dll`, `*.pdb`, `*.lib`
- فقط فایل‌های اجرایی داخل `bin/` را نگه دارید.

برای ساخت نسخه تمیز:

```powershell
git init
git add .
git status
git commit -m "Initial BrowserFUZZ release"
```

