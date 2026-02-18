# ================================================================
#  scaffold.ps1  -  Create full yt-dlp GUI project tree
#  Run this FIRST, before build.bat
#  Usage: powershell -ExecutionPolicy Bypass -File scaffold.ps1
# ================================================================

param(
    [string]$ProjectDir = ".\ytdlp-gui-project"
)

Write-Host "==================================================" -ForegroundColor Cyan
Write-Host "  yt-dlp GUI Wrapper — Project Scaffold"          -ForegroundColor Cyan
Write-Host "==================================================" -ForegroundColor Cyan
Write-Host ""

# ── Create directory tree ──────────────────────────────────────
$dirs = @(
    "",                     # root
    "yt-dlp",               # yt-dlp binary lives here
    "src",                  # C++ source
    "build",                # build artefacts (gitignored)
    "resources",            # icons, manifests
    "dist"                  # final distributable
)

foreach ($d in $dirs) {
    $path = Join-Path $ProjectDir $d
    if (-not (Test-Path $path)) {
        New-Item -ItemType Directory -Path $path -Force | Out-Null
        Write-Host "  [+] Created: $path"
    } else {
        Write-Host "  [=] Exists:  $path"
    }
}

# ── Copy source files (expected alongside this script) ─────────
function CopyIfExists($src, $dst) {
    if (Test-Path $src) {
        Copy-Item $src $dst -Force
        Write-Host "  [+] Copied: $src -> $dst"
    } else {
        Write-Host "  [!] Not found (skipped): $src" -ForegroundColor Yellow
    }
}

CopyIfExists "main.cpp"  (Join-Path $ProjectDir "src\main.cpp")
CopyIfExists "build.bat" (Join-Path $ProjectDir "build.bat")

# Copy build.bat next to src for convenience
CopyIfExists "build.bat" (Join-Path $ProjectDir "src\build.bat")

# ── Download yt-dlp.exe ────────────────────────────────────────
$ytdlpDst = Join-Path $ProjectDir "yt-dlp\yt-dlp.exe"
if (-not (Test-Path $ytdlpDst)) {
    Write-Host ""
    Write-Host "  [*] Downloading yt-dlp.exe from GitHub releases..." -ForegroundColor Yellow
    $url = "https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp.exe"
    try {
        Invoke-WebRequest -Uri $url -OutFile $ytdlpDst -UseBasicParsing
        Write-Host "  [+] yt-dlp.exe downloaded." -ForegroundColor Green
    } catch {
        Write-Host "  [!] Download failed: $_" -ForegroundColor Red
        Write-Host "      Manually place yt-dlp.exe in: $(Join-Path $ProjectDir 'yt-dlp\')" -ForegroundColor Red
    }
} else {
    Write-Host "  [=] yt-dlp.exe already present."
}

# ── Download ffmpeg (optional but recommended) ─────────────────
Write-Host ""
$ffmpegDst = Join-Path $ProjectDir "yt-dlp\ffmpeg.exe"
if (-not (Test-Path $ffmpegDst)) {
    Write-Host "  [i] ffmpeg not found. For merging video+audio streams, you need ffmpeg." -ForegroundColor Yellow
    Write-Host "      Get it from: https://www.gyan.dev/ffmpeg/builds/" -ForegroundColor Yellow
    Write-Host "      Place ffmpeg.exe in: $(Join-Path $ProjectDir 'yt-dlp\') or add to PATH."
} else {
    Write-Host "  [=] ffmpeg.exe present."
}

# ── Write README ───────────────────────────────────────────────
$readme = @"
# yt-dlp GUI Wrapper
Windows XP/98 style native C++ frontend for yt-dlp.

## Project Structure

ytdlp-gui-project/
├── build.bat          ← Build script (MinGW or MSVC)
├── src/
│   ├── main.cpp       ← Full Win32 C++ source
│   └── build.bat      ← Convenience copy
├── yt-dlp/
│   ├── yt-dlp.exe     ← yt-dlp binary (auto-downloaded)
│   └── ffmpeg.exe     ← ffmpeg binary (add manually)
├── resources/
│   └── (icons, etc.)
├── build/             ← Compiler output (auto-created)
└── dist/              ← Final .exe for distribution

## Build Instructions

### Option A — MinGW-w64
1. Install MinGW-w64: https://www.mingw-w64.org/  
   (or via MSYS2: `pacman -S mingw-w64-x86_64-gcc`)
2. Open a command prompt in this folder.
3. Run: `build.bat mingw`

### Option B — MSVC
1. Open a "x64 Native Tools Command Prompt for VS 20xx"
2. cd to this folder
3. Run: `build.bat msvc`

### Auto-detect
Just run `build.bat` — it will find whichever compiler is on PATH.

## Runtime Requirements

The compiled .exe looks for yt-dlp in this order:
1. `yt-dlp\yt-dlp.exe`  (same folder as the .exe)
2. `python -m yt_dlp`   (Python + yt-dlp installed globally)

Keep yt-dlp.exe and ffmpeg.exe in the same folder as ytdlp-gui.exe.

## Usage

1. Paste a video URL
2. Choose output folder (Browse button or type path)
3. Select format/quality from dropdowns
4. Optionally enable: Audio only, Embed thumbnail, Subtitles
5. Click Download
6. Watch the XP-style progress bar fill up!

## Supported Sites

Anything yt-dlp supports — YouTube, Twitch, Twitter/X, Vimeo, and 1000+ more.
Full list: https://github.com/yt-dlp/yt-dlp/blob/master/supportedsites.md
"@

$readme | Out-File -FilePath (Join-Path $ProjectDir "README.md") -Encoding utf8
Write-Host "  [+] README.md written."

# ── Write .gitignore ───────────────────────────────────────────
$gitignore = @"
build/
*.exe
*.obj
*.o
*.res
*.pdb
*.ilk
res_tmp.*
"@
$gitignore | Out-File -FilePath (Join-Path $ProjectDir ".gitignore") -Encoding utf8
Write-Host "  [+] .gitignore written."

# ── Summary ────────────────────────────────────────────────────
Write-Host ""
Write-Host "==================================================" -ForegroundColor Green
Write-Host "  Scaffold complete!"                               -ForegroundColor Green
Write-Host "==================================================" -ForegroundColor Green
Write-Host ""
Write-Host "  Project folder: $((Resolve-Path $ProjectDir).Path)"
Write-Host ""
Write-Host "  Next steps:"
Write-Host "    1. cd $ProjectDir"
Write-Host "    2. run: build.bat"
Write-Host "    3. run: ytdlp-gui.exe"
Write-Host ""

# ── Print final tree ───────────────────────────────────────────
Write-Host "  Project tree:"
function Show-Tree($path, $indent="") {
    $items = Get-ChildItem $path | Sort-Object { $_.PSIsContainer }, Name
    foreach ($item in $items) {
        if ($item.PSIsContainer) {
            Write-Host ("  " + $indent + "├── " + $item.Name + "/") -ForegroundColor Cyan
            Show-Tree $item.FullName ($indent + "│   ")
        } else {
            Write-Host ("  " + $indent + "├── " + $item.Name)
        }
    }
}
Show-Tree $ProjectDir
Write-Host ""
