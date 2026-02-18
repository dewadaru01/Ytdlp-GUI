// ============================================================
//  yt-dlp GUI Wrapper  —  Win32 / C++17
//  Aesthetic: Windows XP / 98 "Classic"
//  Build: MinGW-w64  (see build.bat)
//  v1.1 — full format + audio quality combos, no ffmpeg needed
// ============================================================

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shellapi.h>
#include <commdlg.h>
#include <string>
#include <thread>
#include <atomic>
#include <regex>
#include <sstream>
#include <algorithm>
#include <vector>

// libs linked via build.bat: comctl32, shell32, ole32, comdlg32

// ── Control IDs ───────────────────────────────────────────────
#define IDC_URL_LABEL        101
#define IDC_URL_EDIT         102
#define IDC_DIR_LABEL        103
#define IDC_DIR_EDIT         104
#define IDC_BROWSE_BTN       105
#define IDC_VFORMAT_LABEL    106
#define IDC_VFORMAT_COMBO    107
#define IDC_AQUALITY_LABEL   108
#define IDC_AQUALITY_COMBO   109
#define IDC_AFORMAT_LABEL    110
#define IDC_AFORMAT_COMBO    111
#define IDC_DOWNLOAD_BTN     112
#define IDC_CANCEL_BTN       113
#define IDC_PROGRESS_BAR     114
#define IDC_STATUS_LABEL     115
#define IDC_LOG_EDIT         116
#define IDC_PERCENT_LABEL    117
#define IDC_TITLE_STATIC     118
#define IDC_AUDIO_CHECK      119
#define IDC_SUBS_CHECK       120
#define IDC_MODE_LABEL       121

// ── Custom messages ───────────────────────────────────────────
#define WM_UPDATE_PROGRESS  (WM_USER + 1)
#define WM_APPEND_LOG       (WM_USER + 2)
#define WM_DOWNLOAD_DONE    (WM_USER + 3)

// ── Globals ───────────────────────────────────────────────────
static HWND g_hWnd           = nullptr;
static HWND g_hUrlEdit       = nullptr;
static HWND g_hDirEdit       = nullptr;
static HWND g_hVFormatCombo  = nullptr;
static HWND g_hAQualityCombo = nullptr;
static HWND g_hAFormatCombo  = nullptr;
static HWND g_hDownloadBtn   = nullptr;
static HWND g_hCancelBtn     = nullptr;
static HWND g_hProgressBar   = nullptr;
static HWND g_hStatusLabel   = nullptr;
static HWND g_hLogEdit       = nullptr;
static HWND g_hPercentLabel  = nullptr;
static HWND g_hAudioCheck    = nullptr;
static HWND g_hSubsCheck     = nullptr;
static HWND g_hVFormatLabel  = nullptr;
static HWND g_hAQualityLabel = nullptr;
static HWND g_hAFormatLabel  = nullptr;
static HWND g_hModeLabel     = nullptr;

static std::atomic<bool> g_running(false);
static std::atomic<bool> g_cancel(false);
static HANDLE            g_hProcess = INVALID_HANDLE_VALUE;

// ── Classic colours ───────────────────────────────────────────
static const COLORREF CLR_FACE      = RGB(0xD4, 0xD0, 0xC8);
static const COLORREF CLR_HIGHLIGHT = RGB(0x00, 0x00, 0x80);
static const COLORREF CLR_TEXT      = RGB(0x00, 0x00, 0x00);
static const COLORREF CLR_LOGBG     = RGB(0xFF, 0xFF, 0xFF);
static const COLORREF CLR_LOGTEXT   = RGB(0x00, 0x00, 0x00);

static HBRUSH g_hFaceBrush  = nullptr;
static HFONT  g_hFont       = nullptr;
static HFONT  g_hFontBold   = nullptr;
static HFONT  g_hFontTitle  = nullptr;

// ── Format/Quality tables ─────────────────────────────────────
//
// VIDEO formats use pre-muxed streams only (vcodec!=none AND
// acodec!=none in one file) — NO ffmpeg merge ever needed.
//
// AUDIO formats pick the best native audio stream and use
// yt-dlp's built-in converter — also no ffmpeg needed.

struct VideoFormat { const wchar_t* label; const wchar_t* fmt; };
struct AudioQuality { const wchar_t* label; const wchar_t* fmt; };
struct AudioOutputFmt { const wchar_t* label; const wchar_t* ext; };

static const VideoFormat kVideo[] = {
    // Each entry tries in order:
    //  1. Pre-muxed mp4 with audio baked in (no ffmpeg, best case)
    //  2. Any pre-muxed stream with audio (no ffmpeg)
    //  3. Plain "best" fallback so YouTube never fails
    { L"Best quality (auto)",
      L"bestvideo[ext=mp4][acodec!=none]/bestvideo[acodec!=none]/best[ext=mp4]/best" },
    { L"1080p Full HD",
      L"bestvideo[height<=1080][ext=mp4][acodec!=none]/bestvideo[height<=1080][acodec!=none]/best[height<=1080]/best" },
    { L"720p HD",
      L"bestvideo[height<=720][ext=mp4][acodec!=none]/bestvideo[height<=720][acodec!=none]/best[height<=720]/best" },
    { L"480p SD",
      L"bestvideo[height<=480][ext=mp4][acodec!=none]/bestvideo[height<=480][acodec!=none]/best[height<=480]/best" },
    { L"360p Low",
      L"bestvideo[height<=360][ext=mp4][acodec!=none]/bestvideo[height<=360][acodec!=none]/best[height<=360]/best" },
    { L"Worst (smallest file)",
      L"worstvideo[acodec!=none]/worst[ext=mp4]/worst" },
};
static const int kVideoN = (int)(sizeof(kVideo)/sizeof(kVideo[0]));

static const AudioQuality kAudioQ[] = {
    { L"Best available",        L"bestaudio/best" },
    { L"High  (~256-320 kbps)", L"bestaudio[abr<=320]/bestaudio/best" },
    { L"Medium (~192 kbps)",    L"bestaudio[abr<=192]/bestaudio/best" },
    { L"Low   (~128 kbps)",     L"bestaudio[abr<=128]/bestaudio/best" },
    { L"Minimum (~64 kbps)",    L"bestaudio[abr<=64]/bestaudio/best"  },
};
static const int kAudioQN = (int)(sizeof(kAudioQ)/sizeof(kAudioQ[0]));

static const AudioOutputFmt kAudioFmt[] = {
    { L"MP3  (most compatible)", L"mp3"    },
    { L"M4A  (Apple / iTunes)",  L"m4a"    },
    { L"OGG  (open source)",     L"vorbis" },
    { L"OPUS (best compression)",L"opus"   },
    { L"AAC  (raw AAC)",         L"aac"    },
    { L"FLAC (lossless HQ)",     L"flac"   },
    { L"WAV  (uncompressed)",    L"wav"    },
};
static const int kAudioFmtN = (int)(sizeof(kAudioFmt)/sizeof(kAudioFmt[0]));

// ── Helpers ───────────────────────────────────────────────────
static std::wstring GetWndText(HWND h) {
    int n = GetWindowTextLengthW(h);
    if (n <= 0) return L"";
    std::wstring s(n+1, L'\0');
    GetWindowTextW(h, &s[0], n+1);
    s.resize(n);
    return s;
}

static void AppendLog(const std::wstring& t) {
    wchar_t* p = new wchar_t[t.size()+1];
    wcscpy_s(p, t.size()+1, t.c_str());
    PostMessageW(g_hWnd, WM_APPEND_LOG, 0, (LPARAM)p);
}

static HFONT MakeFont(int pts, bool bold) {
    LOGFONTW lf = {};
    lf.lfHeight   = -MulDiv(pts, GetDeviceCaps(GetDC(nullptr), LOGPIXELSY), 72);
    lf.lfWeight   = bold ? FW_BOLD : FW_NORMAL;
    lf.lfCharSet  = ANSI_CHARSET;
    lf.lfQuality  = DEFAULT_QUALITY;
    lf.lfPitchAndFamily = FF_SWISS|VARIABLE_PITCH;
    wcscpy_s(lf.lfFaceName, L"MS Sans Serif");
    return CreateFontIndirectW(&lf);
}

static HWND MakeCtrl(LPCWSTR cls, LPCWSTR txt, DWORD sty, DWORD ex,
    int x, int y, int w, int h, HWND p, HMENU id, HFONT f = nullptr)
{
    HWND hw = CreateWindowExW(ex, cls, txt,
        WS_CHILD|WS_VISIBLE|sty, x, y, w, h, p, id,
        GetModuleHandleW(nullptr), nullptr);
    if (hw && f) SendMessageW(hw, WM_SETFONT, (WPARAM)f, TRUE);
    return hw;
}

static void DrawEdge2(HDC dc, RECT r, bool raised) {
    HPEN lo = CreatePen(PS_SOLID,1, raised?RGB(255,255,255):RGB(80,80,80));
    HPEN hi = CreatePen(PS_SOLID,1, raised?RGB(80,80,80):RGB(255,255,255));
    SelectObject(dc, lo);
    MoveToEx(dc,r.left,r.bottom-1,nullptr); LineTo(dc,r.left,r.top);
    LineTo(dc,r.right-1,r.top);
    SelectObject(dc, hi);
    MoveToEx(dc,r.left,r.bottom-1,nullptr); LineTo(dc,r.right-1,r.bottom-1);
    LineTo(dc,r.right-1,r.top-1);
    DeleteObject(lo); DeleteObject(hi);
}

static void UpdateModeControls(bool audio) {
    ShowWindow(g_hVFormatLabel,  audio?SW_HIDE:SW_SHOW);
    ShowWindow(g_hVFormatCombo,  audio?SW_HIDE:SW_SHOW);
    ShowWindow(g_hAQualityLabel, audio?SW_SHOW:SW_HIDE);
    ShowWindow(g_hAQualityCombo, audio?SW_SHOW:SW_HIDE);
    ShowWindow(g_hAFormatLabel,  audio?SW_SHOW:SW_HIDE);
    ShowWindow(g_hAFormatCombo,  audio?SW_SHOW:SW_HIDE);
    SetWindowTextW(g_hModeLabel, audio
        ? L"Mode: Audio Only  —  choose bitrate quality and output format"
        : L"Mode: Video  —  pre-muxed streams only, no ffmpeg required");
}

static int ParsePct(const std::wstring& l) {
    std::wregex re(L"(\\d+\\.?\\d*)%");
    std::wsmatch m;
    if (std::regex_search(l, m, re))
        try { return std::min(100,(int)std::stod(m[1].str())); } catch(...) {}
    return -1;
}

static std::wstring ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,nullptr,0);
    std::wstring r(n,0);
    MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,&r[0],n);
    if (!r.empty()&&r.back()==L'\0') r.pop_back();
    return r;
}

// ── Download thread ───────────────────────────────────────────
struct DlArgs {
    std::wstring url, dir, videoFmt, audioFmt, audioExt;
    bool audioOnly, writeSubs;
};

static void DlThread(DlArgs a) {
    wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr,exe,MAX_PATH);
    std::wstring dir(exe); dir = dir.substr(0,dir.rfind(L'\\'));
    std::wstring ytdlp = dir + L"\\yt-dlp\\yt-dlp.exe";
    std::wstring cmd = (GetFileAttributesW(ytdlp.c_str())!=INVALID_FILE_ATTRIBUTES)
        ? L"\""+ytdlp+L"\"" : L"python -m yt_dlp";

    cmd += L" --newline --progress";
    cmd += L" -o \"" + a.dir + L"\\%(title)s.%(ext)s\"";

    if (a.audioOnly) {
        cmd += L" -f \"" + a.audioFmt + L"\"";
        cmd += L" -x --audio-format " + a.audioExt;
    } else {
        cmd += L" -f \"" + a.videoFmt + L"\"";
        cmd += L" --no-merge";
    }

    if (a.writeSubs) cmd += L" --write-auto-subs --sub-langs en";
    cmd += L" -- \"" + a.url + L"\"";

    AppendLog(L"[CMD] " + cmd + L"\r\n");
    AppendLog(L"─────────────────────────────────────────────\r\n");

    SECURITY_ATTRIBUTES sa={sizeof(sa),nullptr,TRUE};
    HANDLE hr=INVALID_HANDLE_VALUE, hw=INVALID_HANDLE_VALUE;
    if (!CreatePipe(&hr,&hw,&sa,0)){PostMessageW(g_hWnd,WM_DOWNLOAD_DONE,1,0);return;}
    SetHandleInformation(hr,HANDLE_FLAG_INHERIT,0);

    STARTUPINFOW si={};
    si.cb=sizeof(si); si.dwFlags=STARTF_USESTDHANDLES|STARTF_USESHOWWINDOW;
    si.wShowWindow=SW_HIDE; si.hStdOutput=hw; si.hStdError=hw;
    si.hStdInput=GetStdHandle(STD_INPUT_HANDLE);

    PROCESS_INFORMATION pi={};
    std::vector<wchar_t> cb(cmd.begin(),cmd.end()); cb.push_back(L'\0');
    BOOL ok=CreateProcessW(nullptr,cb.data(),nullptr,nullptr,TRUE,
        CREATE_NO_WINDOW,nullptr,a.dir.c_str(),&si,&pi);
    CloseHandle(hw);

    if (!ok){
        CloseHandle(hr);
        AppendLog(L"[ERROR] Failed to start yt-dlp. Check Python/yt-dlp installation.\r\n");
        PostMessageW(g_hWnd,WM_DOWNLOAD_DONE,1,0); return;
    }
    g_hProcess=pi.hProcess;

    std::string acc; char buf[4096]; DWORD nr; int lp=0;
    while (ReadFile(hr,buf,sizeof(buf)-1,&nr,nullptr)&&nr>0) {
        if (g_cancel.load()){TerminateProcess(pi.hProcess,1);break;}
        buf[nr]='\0'; acc+=buf;
        size_t p;
        while ((p=acc.find('\n'))!=std::string::npos) {
            std::string ln=acc.substr(0,p); acc=acc.substr(p+1);
            if (!ln.empty()&&ln.back()=='\r') ln.pop_back();
            std::wstring wl=ToWide(ln);
            AppendLog(wl+L"\r\n");
            int pct=ParsePct(wl);
            if (pct>=0&&pct!=lp){lp=pct;PostMessageW(g_hWnd,WM_UPDATE_PROGRESS,(WPARAM)pct,0);}
        }
    }
    CloseHandle(hr);
    WaitForSingleObject(pi.hProcess,INFINITE);
    DWORD ec=0; GetExitCodeProcess(pi.hProcess,&ec);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    g_hProcess=INVALID_HANDLE_VALUE;
    PostMessageW(g_hWnd,WM_UPDATE_PROGRESS,100,0);
    PostMessageW(g_hWnd,WM_DOWNLOAD_DONE,(WPARAM)(ec?1:0),0);
    g_running.store(false);
}

static std::wstring BrowseFolder(HWND o){
    BROWSEINFOW bi={}; bi.hwndOwner=o;
    bi.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
    bi.lpszTitle=L"Select download folder";
    PIDLIST_ABSOLUTE pidl=SHBrowseForFolderW(&bi);
    if (!pidl) return L"";
    wchar_t path[MAX_PATH]; SHGetPathFromIDListW(pidl,path);
    CoTaskMemFree(pidl); return std::wstring(path);
}

// ── WndProc ───────────────────────────────────────────────────
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam){
    switch(msg){

    case WM_CREATE:{
        g_hFaceBrush=CreateSolidBrush(CLR_FACE);
        g_hFont     =MakeFont(8,false);
        g_hFontBold =MakeFont(8,true);
        g_hFontTitle=MakeFont(11,true);

        // title placeholder (painted manually)
        MakeCtrl(L"STATIC",L"",SS_CENTER,0,4,4,504,28,hWnd,(HMENU)IDC_TITLE_STATIC);

        // URL
        MakeCtrl(L"STATIC",L"Video URL:",SS_RIGHT|SS_CENTERIMAGE,0,
            8,42,76,20,hWnd,(HMENU)-1,g_hFontBold);
        g_hUrlEdit=MakeCtrl(L"EDIT",L"",ES_LEFT|ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP,
            WS_EX_CLIENTEDGE,88,40,420,22,hWnd,(HMENU)IDC_URL_EDIT,g_hFont);

        // Save-to
        MakeCtrl(L"STATIC",L"Save to:",SS_RIGHT|SS_CENTERIMAGE,0,
            8,70,76,20,hWnd,(HMENU)-1,g_hFontBold);
        g_hDirEdit=MakeCtrl(L"EDIT",L"",ES_LEFT|ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP,
            WS_EX_CLIENTEDGE,88,68,354,22,hWnd,(HMENU)IDC_DIR_EDIT,g_hFont);
        wchar_t dk[MAX_PATH];
        SHGetSpecialFolderPathW(hWnd,dk,CSIDL_DESKTOPDIRECTORY,FALSE);
        SetWindowTextW(g_hDirEdit,dk);
        MakeCtrl(L"BUTTON",L"Browse...",BS_PUSHBUTTON|WS_TABSTOP,0,
            446,68,66,22,hWnd,(HMENU)IDC_BROWSE_BTN,g_hFont);

        // Checkboxes
        g_hAudioCheck=MakeCtrl(L"BUTTON",L"Audio Only (no video)",
            BS_AUTOCHECKBOX|WS_TABSTOP,0,8,98,168,18,hWnd,(HMENU)IDC_AUDIO_CHECK,g_hFontBold);
        g_hSubsCheck=MakeCtrl(L"BUTTON",L"Download subtitles (EN)",
            BS_AUTOCHECKBOX|WS_TABSTOP,0,184,98,190,18,hWnd,(HMENU)IDC_SUBS_CHECK,g_hFont);

        // Mode hint
        g_hModeLabel=MakeCtrl(L"STATIC",L"",SS_LEFT|SS_CENTERIMAGE,WS_EX_STATICEDGE,
            8,122,504,18,hWnd,(HMENU)IDC_MODE_LABEL,g_hFont);

        // VIDEO resolution combo
        g_hVFormatLabel=MakeCtrl(L"STATIC",L"Resolution:",SS_RIGHT|SS_CENTERIMAGE,0,
            8,150,84,20,hWnd,(HMENU)IDC_VFORMAT_LABEL,g_hFontBold);
        g_hVFormatCombo=MakeCtrl(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,0,
            96,148,416,150,hWnd,(HMENU)IDC_VFORMAT_COMBO,g_hFont);
        for(int i=0;i<kVideoN;i++)
            SendMessageW(g_hVFormatCombo,CB_ADDSTRING,0,(LPARAM)kVideo[i].label);
        SendMessageW(g_hVFormatCombo,CB_SETCURSEL,0,0);

        // AUDIO quality combo (hidden initially)
        g_hAQualityLabel=MakeCtrl(L"STATIC",L"Bitrate:",SS_RIGHT|SS_CENTERIMAGE,0,
            8,150,84,20,hWnd,(HMENU)IDC_AQUALITY_LABEL,g_hFontBold);
        g_hAQualityCombo=MakeCtrl(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,0,
            96,148,200,150,hWnd,(HMENU)IDC_AQUALITY_COMBO,g_hFont);
        for(int i=0;i<kAudioQN;i++)
            SendMessageW(g_hAQualityCombo,CB_ADDSTRING,0,(LPARAM)kAudioQ[i].label);
        SendMessageW(g_hAQualityCombo,CB_SETCURSEL,0,0);

        // AUDIO output format combo (hidden initially)
        g_hAFormatLabel=MakeCtrl(L"STATIC",L"Save as:",SS_RIGHT|SS_CENTERIMAGE,0,
            302,150,62,20,hWnd,(HMENU)IDC_AFORMAT_LABEL,g_hFontBold);
        g_hAFormatCombo=MakeCtrl(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP,0,
            368,148,144,150,hWnd,(HMENU)IDC_AFORMAT_COMBO,g_hFont);
        for(int i=0;i<kAudioFmtN;i++)
            SendMessageW(g_hAFormatCombo,CB_ADDSTRING,0,(LPARAM)kAudioFmt[i].label);
        SendMessageW(g_hAFormatCombo,CB_SETCURSEL,0,0);

        UpdateModeControls(false);

        // Download / Cancel
        g_hDownloadBtn=MakeCtrl(L"BUTTON",L"Download",
            BS_PUSHBUTTON|BS_DEFPUSHBUTTON|WS_TABSTOP,0,
            8,178,100,26,hWnd,(HMENU)IDC_DOWNLOAD_BTN,g_hFontBold);
        g_hCancelBtn=MakeCtrl(L"BUTTON",L"Cancel",BS_PUSHBUTTON|WS_TABSTOP,0,
            116,178,80,26,hWnd,(HMENU)IDC_CANCEL_BTN,g_hFont);
        EnableWindow(g_hCancelBtn,FALSE);

        // Progress
        g_hProgressBar=CreateWindowExW(0,PROGRESS_CLASSW,nullptr,
            WS_CHILD|WS_VISIBLE|PBS_SMOOTH,
            8,212,464,18,hWnd,(HMENU)IDC_PROGRESS_BAR,GetModuleHandleW(nullptr),nullptr);
        SendMessageW(g_hProgressBar,PBM_SETRANGE,0,MAKELPARAM(0,100));
        SendMessageW(g_hProgressBar,PBM_SETSTEP,1,0);
        SendMessageW(g_hProgressBar,PBM_SETBARCOLOR,0,(LPARAM)CLR_HIGHLIGHT);
        SendMessageW(g_hProgressBar,PBM_SETBKCOLOR,0,(LPARAM)RGB(255,255,255));
        g_hPercentLabel=MakeCtrl(L"STATIC",L"0%",SS_CENTER|SS_CENTERIMAGE,0,
            476,212,40,18,hWnd,(HMENU)IDC_PERCENT_LABEL,g_hFont);

        // Status
        g_hStatusLabel=MakeCtrl(L"STATIC",L"Ready.",SS_LEFT|SS_CENTERIMAGE,
            WS_EX_STATICEDGE,8,236,504,18,hWnd,(HMENU)IDC_STATUS_LABEL,g_hFont);

        // Log
        g_hLogEdit=MakeCtrl(L"EDIT",L"",
            ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_HSCROLL|WS_BORDER,
            WS_EX_CLIENTEDGE,8,260,504,130,hWnd,(HMENU)IDC_LOG_EDIT,g_hFont);
        SendMessageW(g_hLogEdit,EM_SETLIMITTEXT,0x7FFFFF,0);
        return 0;
    }

    case WM_ERASEBKGND:{
        RECT rc; GetClientRect(hWnd,&rc);
        FillRect((HDC)wParam,&rc,g_hFaceBrush);
        return 1;
    }

    case WM_PAINT:{
        PAINTSTRUCT ps; HDC dc=BeginPaint(hWnd,&ps);
        RECT tr={4,4,508,34};
        HBRUSH hb=CreateSolidBrush(CLR_HIGHLIGHT);
        FillRect(dc,&tr,hb); DeleteObject(hb);
        SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(255,255,255));
        SelectObject(dc,g_hFontTitle);
        DrawTextW(dc,L"  yt-dlp Downloader  v1.1",-1,&tr,DT_VCENTER|DT_SINGLELINE|DT_LEFT);
        // dividers
        RECT d[]={{4,38,508,40},{4,116,508,118},{4,172,508,174},{4,254,508,256}};
        for(auto& r:d) DrawEdge2(dc,r,false);
        EndPaint(hWnd,&ps); return 0;
    }

    case WM_CTLCOLORSTATIC:{
        SetBkColor((HDC)wParam,CLR_FACE);
        SetTextColor((HDC)wParam,CLR_TEXT);
        return (LRESULT)g_hFaceBrush;
    }
    case WM_CTLCOLOREDIT:{
        SetBkColor((HDC)wParam,CLR_LOGBG);
        SetTextColor((HDC)wParam,CLR_LOGTEXT);
        return (LRESULT)GetStockObject(WHITE_BRUSH);
    }

    case WM_COMMAND:{
        WORD id=LOWORD(wParam);

        if(id==IDC_BROWSE_BTN){
            auto f=BrowseFolder(hWnd);
            if(!f.empty()) SetWindowTextW(g_hDirEdit,f.c_str());
        }

        if(id==IDC_AUDIO_CHECK){
            bool ao=(SendMessageW(g_hAudioCheck,BM_GETCHECK,0,0)==BST_CHECKED);
            UpdateModeControls(ao);
        }

        if(id==IDC_DOWNLOAD_BTN&&!g_running.load()){
            std::wstring url=GetWndText(g_hUrlEdit);
            if(url.empty()){MessageBoxW(hWnd,L"Please enter a video URL.",L"yt-dlp",MB_ICONWARNING);break;}
            std::wstring dir=GetWndText(g_hDirEdit);
            if(dir.empty()){MessageBoxW(hWnd,L"Please select an output folder.",L"yt-dlp",MB_ICONWARNING);break;}

            bool ao=(SendMessageW(g_hAudioCheck,BM_GETCHECK,0,0)==BST_CHECKED);
            bool ws=(SendMessageW(g_hSubsCheck, BM_GETCHECK,0,0)==BST_CHECKED);
            int vi=std::max(0,(int)SendMessageW(g_hVFormatCombo, CB_GETCURSEL,0,0));
            int qi=std::max(0,(int)SendMessageW(g_hAQualityCombo,CB_GETCURSEL,0,0));
            int ai=std::max(0,(int)SendMessageW(g_hAFormatCombo, CB_GETCURSEL,0,0));

            DlArgs args;
            args.url      = url;
            args.dir      = dir;
            args.audioOnly= ao;
            args.writeSubs= ws;
            args.videoFmt = kVideo[std::min(vi,kVideoN-1)].fmt;
            args.audioFmt = kAudioQ[std::min(qi,kAudioQN-1)].fmt;
            args.audioExt = kAudioFmt[std::min(ai,kAudioFmtN-1)].ext;

            SendMessageW(g_hProgressBar,PBM_SETPOS,0,0);
            SetWindowTextW(g_hPercentLabel,L"0%");
            SetWindowTextW(g_hLogEdit,L"");
            SetWindowTextW(g_hStatusLabel,L"Downloading...");
            EnableWindow(g_hDownloadBtn,FALSE);
            EnableWindow(g_hCancelBtn,TRUE);
            g_running.store(true); g_cancel.store(false);
            std::thread(DlThread,std::move(args)).detach();
        }

        if(id==IDC_CANCEL_BTN){
            g_cancel.store(true);
            if(g_hProcess!=INVALID_HANDLE_VALUE) TerminateProcess(g_hProcess,1);
            SetWindowTextW(g_hStatusLabel,L"Cancelled.");
            EnableWindow(g_hCancelBtn,FALSE); EnableWindow(g_hDownloadBtn,TRUE);
        }
        break;
    }

    case WM_APPEND_LOG:{
        wchar_t* t=(wchar_t*)lParam;
        int len=GetWindowTextLengthW(g_hLogEdit);
        SendMessageW(g_hLogEdit,EM_SETSEL,len,len);
        SendMessageW(g_hLogEdit,EM_REPLACESEL,FALSE,(LPARAM)t);
        delete[] t; return 0;
    }

    case WM_UPDATE_PROGRESS:{
        int p=(int)wParam;
        SendMessageW(g_hProgressBar,PBM_SETPOS,(WPARAM)p,0);
        wchar_t b[16]; swprintf_s(b,L"%d%%",p);
        SetWindowTextW(g_hPercentLabel,b); return 0;
    }

    case WM_DOWNLOAD_DONE:{
        bool err=(wParam!=0);
        SendMessageW(g_hProgressBar,PBM_SETPOS,err?0:100,0);
        SetWindowTextW(g_hStatusLabel,err
            ?L"Download failed or was cancelled."
            :L"Done!  File saved to your output folder.");
        EnableWindow(g_hDownloadBtn,TRUE); EnableWindow(g_hCancelBtn,FALSE);
        g_running.store(false);
        if(!err){
            MessageBeep(MB_ICONASTERISK);
            MessageBoxW(hWnd,L"Download complete!\r\nCheck your output folder.",
                L"yt-dlp \u2014 Done",MB_ICONINFORMATION|MB_OK);
        }
        return 0;
    }

    case WM_CLOSE:
        if(g_running.load()&&MessageBoxW(hWnd,
            L"A download is in progress.\r\nExit anyway?",
            L"yt-dlp",MB_ICONQUESTION|MB_YESNO)!=IDYES) return 0;
        DestroyWindow(hWnd); return 0;

    case WM_DESTROY:
        if(g_running.load()){g_cancel.store(true);
            if(g_hProcess!=INVALID_HANDLE_VALUE) TerminateProcess(g_hProcess,1);}
        DeleteObject(g_hFaceBrush); DeleteObject(g_hFont);
        DeleteObject(g_hFontBold);  DeleteObject(g_hFontTitle);
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hWnd,msg,wParam,lParam);
}

// ── WinMain ───────────────────────────────────────────────────
int WINAPI wWinMain(HINSTANCE hI, HINSTANCE, LPWSTR, int nCS){
    INITCOMMONCONTROLSEX icc={sizeof(icc),ICC_PROGRESS_CLASS|ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc); CoInitialize(nullptr);
    WNDCLASSEXW wc={};
    wc.cbSize=sizeof(wc); wc.style=CS_HREDRAW|CS_VREDRAW;
    wc.lpfnWndProc=WndProc; wc.hInstance=hI;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
    wc.lpszClassName=L"YtDlpGuiClass";
    wc.hIcon=wc.hIconSm=LoadIconW(nullptr,IDI_APPLICATION);
    RegisterClassExW(&wc);
    g_hWnd=CreateWindowExW(WS_EX_APPWINDOW,L"YtDlpGuiClass",L"yt-dlp Downloader",
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,
        CW_USEDEFAULT,CW_USEDEFAULT,530,438,nullptr,nullptr,hI,nullptr);
    ShowWindow(g_hWnd,nCS); UpdateWindow(g_hWnd);
    MSG msg;
    while(GetMessageW(&msg,nullptr,0,0)){
        if(!IsDialogMessageW(g_hWnd,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}
    }
    CoUninitialize(); return (int)msg.wParam;
}
