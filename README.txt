================================================================
  yt-dlp GUI Downloader  —  v1.1
  A Windows XP/98 style frontend for yt-dlp
  Built with Win32 C++ | No installation required
================================================================


----------------------------------------------------------------
  QUICK START
----------------------------------------------------------------

  1. Make sure your folder looks like this:

       ytdlp-gui.exe
       yt-dlp/
       └── yt-dlp.exe

  2. Double-click ytdlp-gui.exe

  3. Paste a video URL, pick your settings, click Download.

----------------------------------------------------------------
  SYSTEM REQUIREMENTS
----------------------------------------------------------------

  - Windows 8 or newer (Windows 10/11 recommended)
  - 64-bit system
  - Internet connection

---------------------------------------------------------------
  FEATURES
----------------------------------------------------------------

  VIDEO DOWNLOADING
  -----------------
  - Download videos from 1000+ supported websites
  - Choose resolution: Best / 1080p / 720p / 480p / 360p / Worst
  - Pre-muxed streams preferred (no ffmpeg merge needed)
  - Smart fallback — always finds something even on YouTube
  - Output saved as MP4 whenever possible

  AUDIO ONLY MODE
  ---------------
  - Tick "Audio Only" checkbox to switch modes
  - Choose bitrate quality:
      Best available
      High  (~256-320 kbps)
      Medium (~192 kbps)
      Low   (~128 kbps)
      Minimum (~64 kbps)
  - Choose output format:
      MP3   — most compatible, works everywhere
      M4A   — best for Apple / iTunes
      OGG   — open source format
      OPUS  — smallest file size, great quality
      AAC   — raw AAC audio
      FLAC  — lossless, highest quality
      WAV   — uncompressed, very large files

  OTHER OPTIONS
  -------------
  - Browse button — pick any output folder with a native dialog
  - Download subtitles — auto-downloads English subtitles (.vtt)
    alongside the video if available
  - Cancel button — stops download immediately at any time
  - Real-time progress bar with percentage
  - Full log box showing everything yt-dlp is doing live
  - Confirmation dialog on exit if download is in progress

  UI / STYLE
  ----------
  - Windows XP / 98 Classic aesthetic
  - MS Sans Serif typography
  - Classic grey #D4D0C8 background
  - Raised/sunken 3D borders
  - Navy blue title banner
  - Smooth progress bar
 
----------------------------------------------------------------
  SUPPORTED SITES (popular ones)
----------------------------------------------------------------

  Video Platforms
    YouTube, Vimeo, Dailymotion, Rumble, Odysee, PeerTube

  Social Media
    TikTok, Instagram (reels/posts), Twitter/X, Facebook,
    Reddit (video posts), Tumblr

  Music
    SoundCloud, Bandcamp, Mixcloud, Audiomack

  Live Streaming
    Twitch (VODs and clips), YouTube Live

  News & TV
    BBC, CNN, Reuters, NBC, CBS, ABC News

  Anime & Entertainment
    Bilibili, NicoNico, Crunchyroll (free content)

  And 1000+ more. Full list:
  https://github.com/yt-dlp/yt-dlp/blob/master/supportedsites.md


----------------------------------------------------------------
  HOW TO USE
----------------------------------------------------------------

  DOWNLOADING A VIDEO
  -------------------
  1. Copy the URL of any video page (the full browser URL)
  2. Paste it into the "Video URL" field
  3. Choose where to save it with the Browse button
     (defaults to your Desktop)
  4. Pick a resolution from the Resolution dropdown
  5. Click Download
  6. Watch the progress bar — a popup appears when done

  DOWNLOADING AUDIO ONLY
  ----------------------
  1. Paste the URL as above
  2. Tick the "Audio Only (no video)" checkbox
  3. The controls switch to Bitrate and Save as dropdowns
  4. Pick your quality and format (MP3 recommended for most)
  5. Click Download

  DOWNLOADING SUBTITLES
  ---------------------
  1. Tick "Download subtitles (EN)" checkbox
  2. Download as normal
  3. A .vtt subtitle file will be saved alongside the video

  CANCELLING A DOWNLOAD
  ---------------------
  - Click the Cancel button at any time
  - The download stops immediately
  - Any partial file may remain in your output folder

  READING THE LOG
  ---------------
  - The log box shows everything yt-dlp prints in real time
  - If a download fails, the error will appear here
  - "[CMD]" line shows the exact command being run
  - Look for "ERROR:" lines if something goes wrong


----------------------------------------------------------------
  TROUBLESHOOTING
----------------------------------------------------------------

  "Download failed or was cancelled" immediately
  → Check the log box for the actual error message
  → Make sure the URL is correct and the video is public
  → Some sites require login — not supported in this version

  Progress bar stuck at 0% for a long time
  → yt-dlp is still fetching video info, this is normal
  → Very long videos or slow connections may take time to start

  Video downloads but has no audio / video only
  → The site only offers separate streams and no pre-muxed file
  → Install ffmpeg and add it to PATH to fix this for all cases
    Get ffmpeg: https://www.gyan.dev/ffmpeg/builds/

  File saves with wrong name or weird characters
  → Normal — yt-dlp uses the original video title as filename
  → Windows automatically strips illegal characters

  "yt-dlp.exe not found" in the log
  → Make sure yt-dlp.exe is inside a folder named "yt-dlp"
  → That folder must be in the SAME folder as ytdlp-gui.exe

  App won't open / crashes immediately
  → You need Windows 8 or newer
  → Try right-clicking → Run as administrator


----------------------------------------------------------------
  FOLDER STRUCTURE
----------------------------------------------------------------

  Required layout (do not change):

    📄 ytdlp-gui.exe          The app itself
    📁 yt-dlp/
       📄 yt-dlp.exe          Download engine (required)
       📄 ffmpeg.exe          Optional — enables video+audio merge
                              and higher quality on some sites


----------------------------------------------------------------
  KEEPING yt-dlp UPDATED
----------------------------------------------------------------

  yt-dlp gets updated frequently to keep up with site changes.
  If downloads suddenly stop working, update yt-dlp.exe:

  Option A — Manual:
    1. Go to: https://github.com/yt-dlp/yt-dlp/releases/latest
    2. Download yt-dlp.exe
    3. Replace the one in your yt-dlp/ folder

  Option B — Command line:
    Open Command Prompt in your folder and run:
      yt-dlp\yt-dlp.exe -U


----------------------------------------------------------------
  OPTIONAL: ADDING FFMPEG (better quality on some sites)
----------------------------------------------------------------

  ffmpeg is not required but enables:
  - Higher quality 1080p+ on YouTube (separate stream merging)
  - Better audio conversion quality
  - Thumbnail embedding

  To install:
  1. Download from: https://www.gyan.dev/ffmpeg/builds/
     Get "ffmpeg-release-essentials.zip"
  2. Extract it
  3. Copy ffmpeg.exe into your yt-dlp/ folder alongside yt-dlp.exe
  OR add ffmpeg to your system PATH


----------------------------------------------------------------
  CREDITS & LICENSES
----------------------------------------------------------------

  yt-dlp
    License: Unlicense (public domain)
    Source:  https://github.com/yt-dlp/yt-dlp
    Authors: yt-dlp contributors

  ytdlp-gui (this app)
    Built with Win32 API / C++17 / MinGW-w64
    License: Do whatever you want with it

  This software is provided as-is with no warranty.
  The developers are not responsible for how it is used.
  Always respect copyright laws and terms of service
  of the websites you download from.


----------------------------------------------------------------
  VERSION HISTORY
----------------------------------------------------------------

  v1.1  — Smart format fallback (YouTube fix), Audio Only mode
          with bitrate + format selection, no ffmpeg required
  v1.0  — Initial release, basic video download, XP aesthetic

