/*
   Game data folders (port).

   The port needs the Polanie CD (1997) data and can use a few files from the
   1996 floppy edition (music, extra sounds, intro, portraits). The two editions
   have files with the same names (graf.dat, pal.dat, font.dat...), so each one
   stays in its own folder and the player just points to them:

     cd=<folder>   required: Polanie CD data
     fd=<folder>   optional: floppy edition, "-" = don't have it / don't ask

   kept in polanie.cfg next to the program. Files are looked up:
     - floppy-only files (graf/graf.NNN, data/w001-w055, swiat.dat, and the
       floppy graf.dat/pal.dat as graf_fd.dat/pal_fd.dat): floppy folder,
     - everything else: CD folder,
     - and always the program's own folder first (saves, setup changes, and the
       older "everything in one folder" layout keep working).
   Writes (saves) always go to the program's folder.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <string>

// system headers before dos.h: its inp/outp macros clash with MinGW <intrin.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shobjidl.h>
#else
#include <dirent.h>
#include <strings.h>
#endif
#include <SDL.h>

#include "dos.h"

#define PAGE_URL "https://kadece.github.io/Polanie-Win64/"
#define CFG_FILE "polanie.cfg"
#include "portopts.h"
#include "printlog.h"

static std::string dirCD, dirFD;   // empty = not set

// ------------------------------------------------------------------ low-level open
#ifdef _WIN32
static FILE *openUtf8(const std::string &path, const char *mode) {
  wchar_t wpath[4096], wmode[8];
  if ( !MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wpath, 4096) ) return 0;
  MultiByteToWideChar(CP_UTF8, 0, mode, -1, wmode, 8);
  return _wfopen(wpath, wmode);
}
#else
// rel inside dir, ignoring case in every path component (the CD pack has DATA/I001.dat)
static FILE *openNoCase(const std::string &dir, const char *rel, const char *mode) {
  DIR *d = opendir(dir.c_str());
  if ( !d ) return 0;
  const char *slash = strchr(rel, '/');
  size_t n = slash ? (size_t)(slash - rel) : strlen(rel);
  FILE *f = 0;
  struct dirent *e;
  while ( !f && (e = readdir(d)) ) {
    if ( strlen(e->d_name) != n || strncasecmp(e->d_name, rel, n) != 0 ) continue;
    std::string p = dir + "/" + e->d_name;
    f = slash ? openNoCase(p, slash + 1, mode) : fopen(p.c_str(), mode);
  }
  closedir(d);
  return f;
}
#endif

// rel uses '/', may start with "./"; case-insensitive on case-sensitive systems
static FILE *openIn(const std::string &dir, const char *rel, const char *mode) {
  std::string r(rel);
  while ( r.compare(0, 2, "./") == 0 || r.compare(0, 2, ".\\") == 0 ) r.erase(0, 2);
  for ( size_t i = 0; i < r.size(); i++ ) if ( r[i] == '\\' ) r[i] = '/';
  std::string base = dir.empty() ? std::string() : dir + "/";

#ifdef _WIN32
  std::string p = base + r;
  for ( size_t i = 0; i < p.size(); i++ ) if ( p[i] == '/' ) p[i] = '\\';
  return openUtf8(p, mode);
#else
  FILE *f = fopen((base + r).c_str(), mode);
  if ( f ) return f;
  return openNoCase(dir.empty() ? "." : dir, r.c_str(), mode);
#endif
}

// floppy-only files; fdName gets the name inside the floppy folder
static bool floppyFile(const char *rel, std::string &fdName) {
  std::string r(rel);
  while ( r.compare(0, 2, "./") == 0 || r.compare(0, 2, ".\\") == 0 ) r.erase(0, 2);
  for ( size_t i = 0; i < r.size(); i++ ) { if ( r[i] == '\\' ) r[i] = '/'; r[i] = tolower((unsigned char)r[i]); }
  if ( r == "graf_fd.dat" ) { fdName = "graf.dat"; return true; }
  if ( r == "pal_fd.dat" ) { fdName = "pal.dat"; return true; }
  if ( r == "swiat.dat" ) { fdName = r; return true; }
  if ( r.size() == 13 && r.compare(0, 10, "graf/graf.") == 0 ) { fdName = r; return true; }
  if ( r.size() == 13 && r.compare(0, 6, "data/w") == 0 && atoi(r.c_str() + 6) <= 55 ) { fdName = r; return true; }
  return false;
}

// used by myFopen (osdep/common.cpp)
FILE *dataFopen(const char *pathname, const char *mode) {
  FILE *f;
  bool write = strchr(mode, 'w') || strchr(mode, 'a') || strchr(mode, '+');
  if ( (f = openIn("", pathname, mode)) || write ) return f;   // program folder

  std::string fdName;
  if ( floppyFile(pathname, fdName) ) {
    if ( !dirFD.empty() && (f = openIn(dirFD, fdName.c_str(), mode)) ) return f;
    return 0;   // never take floppy files from the CD folder (or CD files from the floppy one)
  }
  if ( !dirCD.empty() ) f = openIn(dirCD, pathname, mode);
  return f;
}

// ------------------------------------------------------------------ checks
static long sizeIn(const std::string &dir, const char *rel) {
  FILE *f = openIn(dir, rel, "rb");
  if ( !f ) return -1;
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  fclose(f);
  return n;
}

static uint32_t hashIn(const std::string &dir, const char *rel) {   // FNV-1a 32
  FILE *f = openIn(dir, rel, "rb");
  if ( !f ) return 0;
  uint32_t h = 2166136261u;
  static unsigned char buf[65536];
  size_t n;
  while ( (n = fread(buf, 1, sizeof buf, f)) > 0 )
    for ( size_t i = 0; i < n; i++ ) h = (h ^ buf[i]) * 16777619u;
  fclose(f);
  return h;
}

#define HASH_GRAF_CD 0xf15a4ddeu
#define HASH_GRAF_FD 0x158801f3u

// problems with the CD data in dir ("" = program folder); empty = OK
static std::string checkCD(const std::string &dir) {
  std::string out;
  char line[300];
  struct Req { const char *fn; long size; } req[] = {
    {"graf.dat", 990000}, {"pic.dat", 2266880}, {"pal.dat", 10752}, {"font.dat", 32326},
    {"data/sound.dat", 3681170},
    {"levels/level.dat", 131420}, {"levels/level.ini", -1}, {"levels/level2.ini", -1},
    {"levels/level.26", -1}, {"levels/level.52", -1},
  };
  for ( size_t i = 0; i < sizeof req / sizeof req[0]; i++ ) {
    long s = sizeIn(dir, req[i].fn);
    if ( s < 0 ) snprintf(line, sizeof line, "  - brak pliku %s\n", req[i].fn);
    else if ( req[i].size > 0 && s != req[i].size ) snprintf(line, sizeof line, "  - %s ma %ld bajtów, powinien mieć %ld\n", req[i].fn, s, req[i].size);
    else continue;
    out += line;
  }
  if ( sizeIn(dir, "graf.dat") == 990000 && hashIn(dir, "graf.dat") == HASH_GRAF_FD )
    out += "  - to jest wersja dyskietkowa (1996), a tu potrzebna jest wersja CD\n";
  return out;
}

// is dir a usable floppy edition folder?
static std::string checkFD(const std::string &dir) {
  if ( sizeIn(dir, "graf.dat") == 990000 && hashIn(dir, "graf.dat") == HASH_GRAF_CD )
    return "To jest wersja CD. Tu wskaż wersję dyskietkową (1996).";
  if ( sizeIn(dir, "swiat.dat") < 0 && sizeIn(dir, "graf/graf.001") < 0 )
    return "W tym folderze nie ma plików wersji dyskietkowej (np. swiat.dat, graf\\graf.001).";
  return "";
}

// ------------------------------------------------------------------ config
static bool fdDeclinedCfg = false;   // fd=- : the user said there is no floppy edition
static void loadCfg(bool &haveCD, bool &haveFD) {
  haveCD = haveFD = false;
  FILE *f = openIn("", CFG_FILE, "rb");
  if ( !f ) return;
  char line[4096];
  while ( fgets(line, sizeof line, f) ) {
    size_t n = strlen(line);
    while ( n && (line[n - 1] == '\n' || line[n - 1] == '\r') ) line[--n] = 0;
    if ( !strncmp(line, "cd=", 3) ) { dirCD = line + 3; haveCD = true; }
    if ( !strncmp(line, "fd=", 3) ) { dirFD = strcmp(line + 3, "-") ? line + 3 : ""; haveFD = true; fdDeclinedCfg = dirFD.empty(); }
  }
  fclose(f);
}

static void saveCfg(bool fdDeclined) {
  fdDeclinedCfg = fdDeclined && dirFD.empty();
  FILE *f = openIn("", CFG_FILE, "wb");
  if ( !f ) return;
  fprintf(f, "# Polanie Win64: foldery z danymi gry\n");
  fprintf(f, "cd=%s\n", dirCD.c_str());
  fprintf(f, "fd=%s\n", dirFD.empty() ? (fdDeclined ? "-" : "") : dirFD.c_str());
  fprintf(f, "# Ustawienia portu (Opcje -> Opcje portu); preset: classic, modern, custom\n");
  fprintf(f, "preset=%s\n", popt.preset == PRESET_CLASSIC ? "classic" : popt.preset == PRESET_MODERN ? "modern" : "custom");
  fprintf(f, "groups=%d\n", popt.groups);
  fprintf(f, "dblclick=%d\n", popt.dblclick);
  fprintf(f, "attackmove=%d\n", popt.attackmove);
  fprintf(f, "returnpost=%d\n", popt.returnpost);
  fprintf(f, "seekshooter=%d\n", popt.seekshooter);
  fprintf(f, "pathfind=%d\n", popt.pathfind);
  fprintf(f, "tooltips=%d\n", popt.tooltips);
  fprintf(f, "portraits=%d\n", popt.portraits);
  fprintf(f, "display=%d\n", popt.display);
  fprintf(f, "grab=%d\n", popt.grab);
  fclose(f);
}

// ------------------------------------------------------------------ port options
PortOptions popt;
int portCliPreset = -1;
int portCliDisplay = -1;

void portOptsSetPreset(int preset) {
  int m = preset != PRESET_CLASSIC;
  popt.groups = popt.dblclick = popt.attackmove = popt.returnpost = popt.seekshooter = popt.pathfind = m;
  popt.tooltips = popt.portraits = m;
  popt.display = m ? 0 : 2;
  popt.preset = preset == PRESET_CLASSIC ? PRESET_CLASSIC : PRESET_MODERN;
}

void portOptsUpdatePreset(void) {
  PortOptions t = popt;
  for ( int p = PRESET_CLASSIC; p <= PRESET_MODERN; p++ ) {
    portOptsSetPreset(p);
    PortOptions q = popt;
    popt = t;
    if ( q.groups == t.groups && q.dblclick == t.dblclick && q.attackmove == t.attackmove &&
         q.returnpost == t.returnpost && q.seekshooter == t.seekshooter && q.pathfind == t.pathfind && q.tooltips == t.tooltips &&
         q.portraits == t.portraits && q.display == t.display ) {
      popt.preset = p;
      return;
    }
  }
  popt.preset = PRESET_CUSTOM;
}

void portOptsLoad(void) {
  portOptsSetPreset(PRESET_MODERN);
  popt.grab = 1;
  FILE *f = openIn("", CFG_FILE, "rb");
  if ( f ) {
    char line[512];
    while ( fgets(line, sizeof line, f) ) {
      char key[64];
      int v;
      if ( sscanf(line, "%63[a-z]=%d", key, &v) != 2 ) continue;
      if ( !strcmp(key, "groups") ) popt.groups = v != 0;
      else if ( !strcmp(key, "dblclick") ) popt.dblclick = v != 0;
      else if ( !strcmp(key, "attackmove") ) popt.attackmove = v != 0;
      else if ( !strcmp(key, "returnpost") ) popt.returnpost = v != 0;
      else if ( !strcmp(key, "seekshooter") ) popt.seekshooter = v != 0;
      else if ( !strcmp(key, "pathfind") ) popt.pathfind = v != 0;
      else if ( !strcmp(key, "tooltips") ) popt.tooltips = v != 0;
      else if ( !strcmp(key, "portraits") ) popt.portraits = v != 0;
      else if ( !strcmp(key, "display") && v >= 0 && v <= 4 ) popt.display = v;
      else if ( !strcmp(key, "grab") ) popt.grab = v != 0;
    }
    fclose(f);
  }
  if ( portCliPreset >= 0 ) portOptsSetPreset(portCliPreset);
  if ( portCliDisplay >= 0 ) popt.display = portCliDisplay;
  portOptsUpdatePreset();
  printLog("port options: preset %d, groups %d, dblclick %d, attackmove %d, returnpost %d, seekshooter %d, "
           "pathfind %d, tooltips %d, portraits %d, display %d, grab %d\n", popt.preset, popt.groups, popt.dblclick,
           popt.attackmove, popt.returnpost, popt.seekshooter, popt.pathfind, popt.tooltips, popt.portraits, popt.display, popt.grab);
}

void portOptsSave(void) {
  portOptsUpdatePreset();
  saveCfg(fdDeclinedCfg);
}

// ------------------------------------------------------------------ UI
static int ask(const char *title, const std::string &text, const char *yes, const char *no) {
  SDL_MessageBoxButtonData b[2] = {
    {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, yes},
    {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, no},
  };
  SDL_MessageBoxData d = {SDL_MESSAGEBOX_INFORMATION, 0, title, text.c_str(), 2, b, 0};
  int r = 0;
  if ( SDL_ShowMessageBox(&d, &r) != 0 ) return 0;
  return r;
}

static bool pickFolder(const char *title, std::string &out) {
#ifdef _WIN32
  bool ok = false;
  HRESULT co = CoInitializeEx(0, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
  IFileOpenDialog *dlg = 0;
  if ( SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, 0, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog, (void **)&dlg)) ) {
    DWORD opts = 0;
    dlg->GetOptions(&opts);
    dlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    wchar_t wtitle[256];
    MultiByteToWideChar(CP_UTF8, 0, title, -1, wtitle, 256);
    dlg->SetTitle(wtitle);
    if ( SUCCEEDED(dlg->Show(0)) ) {
      IShellItem *item = 0;
      if ( SUCCEEDED(dlg->GetResult(&item)) ) {
        PWSTR path = 0;
        if ( SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) ) {
          char u[4096];
          if ( WideCharToMultiByte(CP_UTF8, 0, path, -1, u, sizeof u, 0, 0) ) { out = u; ok = true; }
          CoTaskMemFree(path);
        }
        item->Release();
      }
    }
    dlg->Release();
  }
  if ( SUCCEEDED(co) ) CoUninitialize();
  return ok;
#else
  (void)title; (void)out;
  return false;   // no native folder dialog here: use -cd <folder> / -fd <folder>
#endif
}

// ------------------------------------------------------------------ start-up
// cdArg/fdArg: from -cd / -fd (may be null); reset: -setup
// returns false if the game cannot start
bool setupDataDirs(const char *cdArg, const char *fdArg, bool reset) {
  bool haveCD = false, haveFD = false;
  if ( !reset ) loadCfg(haveCD, haveFD);
  else { dirCD.clear(); dirFD.clear(); }
  if ( cdArg ) { dirCD = cdArg; haveCD = true; }
  if ( fdArg ) { dirFD = strcmp(fdArg, "-") ? fdArg : ""; haveFD = true; }
  bool changed = cdArg || fdArg || reset;

  // --- CD (required)
  if ( !haveCD && checkCD("").empty() ) {
    // everything already in the program's folder (older layout): nothing to ask
    haveCD = true;
    dirCD.clear();
  }
  std::string problem = haveCD ? checkCD(dirCD) : std::string("first");
  while ( !problem.empty() ) {
    std::string text;
    if ( problem == "first" ) {
      text = "Witaj! Ten port potrzebuje plików gry Polanie CD (1997).\n\n"
             "Wskaż folder, w którym masz Polanie CD, np. rozpakowaną paczkę "
             "„Polanie CD – wersja okrojona” (polanie_cd.zip) ze strony fanów polanie.prv.pl "
             "albo skopiowaną zawartość płyty.\n\n"
             "Niczego nie trzeba przenosić ani zmieniać: port tylko zapamięta, gdzie są pliki.";
    } else {
      text = "Folder:\n" + (dirCD.empty() ? std::string("(folder programu)") : dirCD) +
             "\n\nnie zawiera poprawnych danych Polanie CD:\n\n" + problem +
             "\nWskaż folder z Polanie CD (1997).\n\nSzczegóły: " PAGE_URL;
    }
    if ( !ask("Polanie: dane gry (1 z 2, wymagane)", text, "Wskaż folder Polanie CD…", "Zakończ") ) return false;
    std::string dir;
    if ( !pickFolder("Wskaż folder z Polanie CD (1997)", dir) ) {
#ifndef _WIN32
      printLog("Use: polanie -cd <folder with Polanie CD> [-fd <floppy folder>]\n");
      return false;
#endif
      continue;
    }
    dirCD = dir;
    changed = true;
    problem = checkCD(dirCD);
  }

  // --- floppy (optional)
  if ( !haveFD ) {
    // older layout: floppy files already next to the program
    if ( sizeIn("", "swiat.dat") >= 0 || sizeIn("", "graf/graf.001") >= 0 ) haveFD = true;
  }
  bool declined = false;
  if ( !haveFD ) {
    std::string text =
      "Masz też wersję dyskietkową Polan (1996)?\n\n"
      "Nie jest wymagana, ale z niej pochodzą muzyka, intro, dodatkowe dźwięki "
      "i portrety jednostek. Wskaż jej folder (zainstalowaną grę, z plikiem swiat.dat).";
    while ( true ) {
      if ( !ask("Polanie: dane gry (2 z 2, opcjonalne)", text, "Wskaż folder wersji dyskietkowej…", "Pomiń") ) {
        declined = true;
        dirFD.clear();
        break;
      }
      std::string dir;
      if ( !pickFolder("Wskaż folder z wersją dyskietkową Polan (1996)", dir) ) continue;
      std::string p = checkFD(dir);
      if ( p.empty() ) { dirFD = dir; break; }
      text = p + "\n\nWskaż inny folder albo pomiń ten krok.";
    }
    changed = true;
  } else if ( !dirFD.empty() && !checkFD(dirFD).empty() ) {
    printLog("datadirs: floppy folder %s looks wrong: %s\n", dirFD.c_str(), checkFD(dirFD).c_str());
  }

  if ( changed ) saveCfg(declined);
  printLog("data folders: CD=%s  floppy=%s\n",
           dirCD.empty() ? "(program folder)" : dirCD.c_str(),
           !dirFD.empty() ? dirFD.c_str() : (sizeIn("", "swiat.dat") >= 0 || sizeIn("", "graf/graf.001") >= 0 ? "(program folder)" : "(none)"));

  std::string fdMissing;
  const char *probe[3][2] = {{"graf/graf.001", "music "}, {"swiat.dat", "intro "}, {"graf_fd.dat", "portraits "}};
  for ( int i = 0; i < 3; i++ ) {
    FILE *f = dataFopen(probe[i][0], "rb");
    if ( f ) fclose(f); else fdMissing += probe[i][1];
  }
  if ( !fdMissing.empty() ) printLog("datadirs: not available (floppy edition files): %s\n", fdMissing.c_str());
  return true;
}

// -skipcheck: use whatever polanie.cfg says, without checking or asking
void loadDataDirsNoCheck(void) {
  bool a, b;
  loadCfg(a, b);
}
