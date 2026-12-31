// VP2S Launcher: what a player double-clicks. Their disc image is checked, the game is built from it on their PC
// (tools/vp2s_build.py run by the build kit's Python, in the background), then started. The look is the team's:
// RecompWatcher's PS2 BIOS blue, boot towers and glass (ui.cpp), drawn with Dear ImGui in an SDL3 window (ImGui's own
// SDL3 and OpenGL 3 backends; window.h).
//
// The release folder it expects (its own folder, or --release <dir>):
//   VP2S Launcher.exe
//   source\   the VP2S_Recomp code (tools\vp2s_build.py, external\BozoEngine\...)
//   kit\      the build kit (kit\python\python.exe, the compiler...); on Linux the libraries' sources only, the system's
//             python3 and compiler doing the rest, unless the release came as an AppImage (kit\toolchain\)
//   build\    vp2s_build's work folder (made here)
//   game\     the game folder the build stages (made here): vp2s-bozo.exe, disc.iso, data\ (the converted data)
// The player's settings: launcher.ini in the game's user folder (%APPDATA%\VP2S_BozoEngine, or PS2X_USER_DIR), next to
// the game's video.ini, whose keys the Settings tab changes in place (the game's other settings in it stay).
// Adapted from DC_Recomp's launcher (The Bozos, MIT; launcher/LICENSE). On Linux: vp2s-launcher, ~/.local/share/vp2s-bozoengine.
//
// --selftest <iso> --shots <dir>: the whole flow without a hand on it, a screenshot of each screen (see selftest()).

#include "build_model.h"
#include "config.h"
#include "platform.h"
#include "ui.h"

#include "window.h"
#include "imgui.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <chrono>
#include <vector>

namespace fs = std::filesystem;
using ui::S;

// The team's wordmark and the credits under it.
#define TEAM_NAME "The Bozos"
#define TEAM_CREDITS "by boubou666 & Arzaroth"
static const char *kSiteUrl = "https://thebozos.github.io/RecompWatcher/";
// The release's version and source commit (CMake's LAUNCHER_VERSION / LAUNCHER_COMMIT, from tools/make_release.py).
#ifndef VP2S_VERSION
#define VP2S_VERSION "dev"
#endif
#ifndef VP2S_COMMIT
#define VP2S_COMMIT ""
#endif
static const char *kVersion = VP2S_VERSION;
static const char *kCommit = VP2S_COMMIT;
// The update check: GitHub's latest release of the main repository (drafts and pre-releases are never "latest").
static const char *kLatestReleaseApi = "https://api.github.com/repos/TheBozos/VP2S_Recomp/releases/latest";
static const char *kReleasePagePrefix = "https://github.com/TheBozos/VP2S_Recomp/releases/tag/";
// A release's files (the Update button): <prefix><tag>/VP2S_Recomp-<version>-bozo.zip and its .sha256 (the build on
// BozoEngine: the release's other zip, VP2S_Recomp-<version>.zip, is the fork build's), the address made here from the
// tag like the page's, never one read from the API's response.
static const char *kReleaseDownloadPrefix = "https://github.com/TheBozos/VP2S_Recomp/releases/download/";
#ifdef _WIN32
static std::string releaseZipName(const std::string &version) { return "VP2S_Recomp-" + version + ".zip"; }
static const wchar_t *kGameExeName = L"vp2s-bozo.exe";
#else
static std::string releaseZipName(const std::string &version) { return "VP2S_Recomp-" + version + "-linux.tar.gz"; }
static const wchar_t *kGameExeName = L"vp2s-bozo";
#endif

// ---- language ----

static bool g_fr = false;
// Tests (--offscreen): the window drawn off the screen and never activated, the game started hidden; nothing takes
// the screen or the input of whoever uses the PC.
static bool g_offscreen = false;
static const char *L(const char *en, const char *fr) { return g_fr ? fr : en; }

static const char *stepTitle(const std::string &id)
{
    if (id == "verify")
        return L("Checking the disc", "Vérification du disque");
    if (id == "disc")
        return L("Copying the disc image", "Copie de l'image disque");
    if (id == "extract")
        return L("Reading the disc's files", "Lecture des fichiers du disque");
    if (id == "convert")
        return L("Converting textures and models", "Conversion des textures et des modèles");
    if (id == "build")
        return L("Recompiling and compiling (the long part)", "Recompilation et compilation (la partie longue)");
    if (id == "stage")
        return L("Assembling the game folder", "Assemblage du dossier du jeu");
    return id.c_str();
}

static std::string fmtDuration(double seconds)
{
    const int s = std::max(0, static_cast<int>(std::lround(seconds)));
    char buf[32];
    if (s >= 3600)
        std::snprintf(buf, sizeof(buf), "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
    else
        std::snprintf(buf, sizeof(buf), "%d:%02d", s / 60, s % 60);
    return buf;
}

static std::string fileName(const std::string &path)
{
    return plat::str(plat::path(path).filename());
}

static bool exists(const std::string &path)
{
    std::error_code ec;
    return fs::exists(plat::path(path), ec);
}

// ---- versions and the update check ----

// "v1.2.3-rc.1" -> {1, 2, 3} and "rc.1"; false when it does not start with three numbers.
static bool parseVersion(std::string v, int (&num)[3], std::string &pre)
{
    if (!v.empty() && (v[0] == 'v' || v[0] == 'V'))
        v.erase(0, 1);
    const size_t plus = v.find('+'); // build metadata: ignored
    if (plus != std::string::npos)
        v.resize(plus);
    const size_t dash = v.find('-');
    pre = dash == std::string::npos ? "" : v.substr(dash + 1);
    const std::string core = v.substr(0, dash);
    return std::sscanf(core.c_str(), "%d.%d.%d", &num[0], &num[1], &num[2]) == 3;
}

// True when `remote` is a newer version than `local` (semantic versioning: 1.0.0-rc < 1.0.0).
static bool newerVersion(const std::string &remote, const std::string &local)
{
    int r[3], l[3];
    std::string rp, lp;
    if (!parseVersion(remote, r, rp))
        return false;
    if (!parseVersion(local, l, lp))
        return true; // a "dev" launcher: anything released is newer
    for (int i = 0; i < 3; ++i)
        if (r[i] != l[i])
            return r[i] > l[i];
    if (rp.empty() != lp.empty())
        return rp.empty();
    return rp > lp;
}

// The value of "key": "..." in a JSON text (the first one; GitHub's release object has tag_name at the top level).
static std::string jsonString(const std::string &json, const char *key)
{
    const std::string needle = std::string("\"") + key + "\"";
    size_t at = json.find(needle);
    if (at == std::string::npos)
        return {};
    at = json.find(':', at + needle.size());
    if (at == std::string::npos)
        return {};
    at = json.find_first_not_of(" \t\r\n", at + 1);
    if (at == std::string::npos || json[at] != '"')
        return {};
    const size_t end = json.find('"', at + 1);
    return end == std::string::npos ? std::string() : json.substr(at + 1, end - at - 1);
}

// Runs in a thread; the UI polls the result. Offline, a proxy refusing, GitHub's rate limit, no release yet (404):
// all "could not tell", said only when the player pressed the button.
struct UpdateCheck
{
    enum class State
    {
        Idle,
        Running,
        Latest,    // this is the newest release
        Available, // a newer one: version, page
        Failed     // could not tell
    };
    std::mutex mutex;
    State state = State::Idle;
    std::string version, page, error, tag;
    bool manual = false; // the button: say the outcome, even "you have the latest"
    std::thread worker;

    void start(const std::string &url, bool byHand)
    {
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (state == State::Running)
                return;
            state = State::Running;
            manual = byHand;
        }
        if (worker.joinable())
            worker.join();
        worker = std::thread([this, url]
                             {
            std::string body, err;
            long status = 0;
            const bool ok = plat::httpGet(url, std::string("DC-Launcher/") + kVersion, body, status, err);
            const std::string tag = ok && status == 200 ? jsonString(body, "tag_name") : std::string();
            // Only a plain tag goes into the page's address (the link is ours, never one read from the response).
            const bool plain = !tag.empty() && tag.size() < 64 &&
                               tag.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-+") == std::string::npos;
            std::lock_guard<std::mutex> lock(mutex);
            if (!plain)
            {
                state = State::Failed;
                error = !ok ? err : status == 404 ? "no release published yet" : "HTTP " + std::to_string(status);
                return;
            }
            version = tag[0] == 'v' || tag[0] == 'V' ? tag.substr(1) : tag;
            this->tag = tag;
            page = kReleasePagePrefix + tag;
            state = newerVersion(tag, kVersion) ? State::Available : State::Latest; });
    }

    State get(std::string *v = nullptr, std::string *p = nullptr, std::string *e = nullptr, bool *byHand = nullptr,
              std::string *t = nullptr)
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (t)
            *t = tag;
        if (v)
            *v = version;
        if (p)
            *p = page;
        if (e)
            *e = error;
        if (byHand)
            *byHand = manual;
        return state;
    }

    ~UpdateCheck()
    {
        if (worker.joinable())
            worker.detach(); // a check still waiting on the network does not hold the launcher's exit
    }
};

// name = value lines (source\release.ini from tools/make_release.py, game\built_from.ini from vp2s_build).
static std::string iniValue(const std::string &file, const char *name)
{
    std::ifstream in(plat::path(file));
    std::string line;
    const std::string key = name;
    while (std::getline(in, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        const size_t eq = line.find('=');
        if (eq == std::string::npos || line[0] == '#')
            continue;
        std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        while (!k.empty() && (k.back() == ' ' || k.back() == '\t'))
            k.pop_back();
        const size_t first = v.find_first_not_of(" \t");
        v = first == std::string::npos ? "" : v.substr(first);
        if (k == key)
            return v;
    }
    return {};
}

// The section of a Keep a Changelog file for a version ("## [0.1.0] - date" up to the next "## "), without its
// heading and link references; "" when the file or the section is missing.
static std::string changelogSection(const std::string &file, std::string version)
{
    if (!version.empty() && (version[0] == 'v' || version[0] == 'V'))
        version.erase(0, 1);
    std::ifstream in(plat::path(file));
    std::string line, out;
    bool inside = false;
    while (std::getline(in, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.rfind("## ", 0) == 0)
        {
            if (inside)
                break;
            std::string v = line.substr(3);
            v.erase(0, v.find_first_not_of(" ["));
            v = v.substr(0, v.find_first_of("] \t"));
            if (!v.empty() && (v[0] == 'v' || v[0] == 'V'))
                v.erase(0, 1);
            inside = v == version;
            continue;
        }
        if (inside && !(line.size() > 1 && line[0] == '[' && line.find("]: ") != std::string::npos))
            out += line + "\n";
    }
    const size_t first = out.find_first_not_of(" \t\n"), last = out.find_last_not_of(" \t\n");
    return first == std::string::npos ? std::string() : out.substr(first, last - first + 1);
}

// Markdown's emphasis and code marks out of a changelog line (the launcher draws plain text).
static std::string plainMarkdown(std::string s)
{
    std::string out;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '`' || (s[i] == '*' && i + 1 < s.size() && s[i + 1] == '*'))
        {
            if (s[i] == '*')
                ++i;
            continue;
        }
        // [text](url) -> text
        if (s[i] == '[')
        {
            const size_t close = s.find("](", i);
            const size_t end = close == std::string::npos ? close : s.find(')', close);
            if (end != std::string::npos)
            {
                out += s.substr(i + 1, close - i - 1);
                i = end;
                continue;
            }
        }
        out += s[i];
    }
    return out;
}

// ---- the launcher ----

enum class Tab
{
    Play,
    Settings,
    Languages,
    Textures,
    Models,
    Maintenance
};

// Valkyrie Profile 2's other releases, which add their text and voices to the USA game (bozo/native_language.cpp
// knows them by the same boot files).
struct LanguageInfo
{
    const char *code, *executable, *serial, *en, *fr;
};
static const LanguageInfo kLanguages[] = {
    {"fr", "SLES_546.45", "SLES-54645", "French", "français"},   {"de", "SLES_546.46", "SLES-54646", "German", "allemand"},
    {"it", "SLES_546.47", "SLES-54647", "Italian", "italien"},   {"es", "SLES_546.48", "SLES-54648", "Spanish", "espagnol"},
    {"ja", "SLPM_664.19", "SLPM-66419", "Japanese", "japonais"},
};
// Fan translations built on the USA disc (<user>/languages/<code>.txt, written by vp2s_build.py --translation from the
// image the player picks; bozo/native_language.cpp loadFanTranslations reads the same files).
struct FanTranslation
{
    std::string code, name, image, list;
};
static std::vector<FanTranslation> g_fans;
static std::deque<LanguageInfo> g_fanInfos;
static std::deque<std::string> g_fanStrings;
static void readFanTranslations(const fs::path &folder)
{
    g_fans.clear();
    g_fanInfos.clear();
    g_fanStrings.clear();
    std::error_code ec;
    for (const auto &entry : fs::directory_iterator(folder, ec))
    {
        if (!entry.is_regular_file(ec) || entry.path().extension() != L".txt")
            continue;
        std::ifstream in(entry.path());
        FanTranslation f;
        f.list = plat::str(entry.path());
        std::string line;
        while (std::getline(in, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line.rfind("code=", 0) == 0)
                f.code = line.substr(5);
            else if (line.rfind("name=", 0) == 0)
                f.name = line.substr(5);
            else if (line.rfind("image=", 0) == 0)
                f.image = line.substr(6);
        }
        if (f.code.empty() || f.image.empty() || std::any_of(g_fans.begin(), g_fans.end(), [&](const FanTranslation &o) { return o.code == f.code; }))
            continue;
        if (f.name.empty())
            f.name = f.code;
        g_fanStrings.push_back(f.code);
        const char *code = g_fanStrings.back().c_str();
        g_fanStrings.push_back(f.name);
        const char *name = g_fanStrings.back().c_str();
        g_fanInfos.push_back({code, "", "", name, name});
        g_fans.push_back(f);
    }
}
static bool samePath(const std::string &a, const std::string &b)
{
    std::error_code ec;
    return fs::equivalent(plat::path(a), plat::path(b), ec) && !ec;
}
static const LanguageInfo *languageInfo(const std::string &code)
{
    for (const LanguageInfo &l : kLanguages)
        if (code == l.code)
            return &l;
    for (const LanguageInfo &l : g_fanInfos)
        if (code == l.code)
            return &l;
    return nullptr;
}

enum class Phase
{
    Incomplete, // source\ or kit\ missing
    Welcome,    // no disc yet
    Ready,      // a disc: prepare or play
    Building,
    Failed,
};

struct Paths
{
    std::string release, source, kit, python, script, buildOut, buildLogs, game, gameExe, elf, iso;
    std::string releaseIni, builtFrom; // the source's release stamp, and the one of the code the game was built from
    std::string user, launcherIni, videoIni, logs, crashes;
};

struct App
{
    Paths p;
    LauncherConfig cfg;
    VideoConfig video;
    Phase phase = Phase::Welcome;
    Tab tab = Tab::Play;
    std::string missingPart; // Incomplete: what is not there
    bool missingPython = false; // Linux: no python3 on the PATH

    // The disc check (vp2s_build.py --check).
    plat::Process checker;
    bool checking = false;
    std::string checkingPath, discError, discErrorDetail;

    // The build.
    plat::Process builder;
    BuildModel model;
    bool building = false, cancelled = false;
    bool playAfterBuild = false; // Play pressed after an update: the game starts once the rebuild is done
    std::string notice; // a line under the Play card (done, stopped)
    unsigned noticeColor = ui::color::good;

    // The game.
    plat::Process game;
    bool gameRunning = false, hidden = false;
    std::set<std::string> crashesBefore;
    std::string crashReport;
    long gameExit = 0;
    bool gameProblem = false;
    std::string launchError;

    // The update check, and the code the game was built from (an update unzipped over the release: Rebuild).
    UpdateCheck updates;
    std::string updateUrl = kLatestReleaseApi;

    // Installing an update (the Update button): the release's zip and .sha256 downloaded into the update folder (a
    // thread), then source/tools/apply_update.py (the kit's Python) checks and installs them, and the launcher starts
    // its new self.
    enum class UpdateStep
    {
        Idle,
        Downloading,
        Installing,
        Restarting,
        Failed
    };
    UpdateStep updateStep = UpdateStep::Idle;
    std::string updateVersion, updateError, updatePhase; // updatePhase: apply_update's step (verify, extract...)
    std::string downloadPrefix = kReleaseDownloadPrefix;
    std::vector<std::string> restartArgs; // this launcher's arguments, given to the new one
    std::atomic<uint64_t> updateDone{0}, updateTotal{0};
    std::atomic<bool> updateCancel{false}, downloadFinished{false};
    std::mutex downloadMutex;
    bool downloadOk = false;
    std::string downloadError;
    std::thread downloader;
    plat::Process installer;

    ~App()
    {
        updateCancel = true; // a download stops at its next block
        if (downloader.joinable())
            downloader.join();
    }
    std::string sourceCommit, sourceVersion, builtCommit;
    bool runCounted = false; // this build run's time is already in cfg.pendingSeconds
    // "What's new": CHANGELOG.md's section for the installed version (the release's top folder, else source\).
    std::string whatsNew, whatsNewVersion;
    bool openWhatsNew = false;

    bool wantQuit = false, quit = false;
    double time = 0;
    std::string pendingShot; // the selftest's screenshot of this frame

    // -- paths and state

    void init(const std::string &releaseDir)
    {
        const fs::path r = plat::path(releaseDir);
        p.release = plat::str(r);
        p.source = plat::str(r / L"source");
        p.kit = plat::str(r / L"kit");
#ifdef _WIN32
        p.python = plat::str(r / L"kit" / L"python" / L"python.exe");
#else
        p.python = plat::str(r / L"kit" / L"toolchain" / L"bin" / L"python3"); // the AppImage's kit has all the build needs
        if (!exists(p.python))
            p.python = plat::findProgram("python3");
#endif
        p.script = plat::str(r / L"source" / L"tools" / L"vp2s_build.py");
        p.buildOut = plat::str(r / L"build");
        p.buildLogs = plat::str(r / L"build" / L"logs");
        p.game = plat::str(r / L"game");
        p.gameExe = plat::str(r / L"game" / kGameExeName);
        p.elf = plat::str(r / L"game" / L"data" / L"bozo" / L"images" / L"main.elf"); // staged by vp2s_build
        p.iso = plat::str(r / L"game" / L"disc.iso");
        p.releaseIni = plat::str(r / L"source" / L"release.ini");
        p.builtFrom = plat::str(r / L"game" / L"built_from.ini");
        p.user = plat::userDirectory();
        const fs::path u = plat::path(p.user);
        p.launcherIni = plat::str(u / L"launcher.ini");
        p.videoIni = plat::str(u / L"video.ini");
        p.logs = plat::str(u / L"logs");
        p.crashes = plat::str(u / L"crashes");

        cfg.load(p.launcherIni);
        g_fr = (cfg.language.empty() ? plat::systemLanguage() : cfg.language) == "fr";
        video.load(p.videoIni);

        if (!exists(p.script))
            missingPart = plat::str(fs::path(L"source") / L"tools" / L"vp2s_build.py");
#ifdef _WIN32
        else if (!exists(p.python) || !exists(plat::str(r / L"kit" / L"kit_manifest.json")))
#else
        else if (!exists(plat::str(r / L"kit" / L"kit_manifest.json")))
#endif
            missingPart = plat::str(fs::path(L"kit") / L"");
        else if (p.python.empty())
        {
            missingPart = "python3";
            missingPython = true;
        }
        phase = !missingPart.empty() ? Phase::Incomplete : cfg.disc.empty() ? Phase::Welcome : Phase::Ready;
        readStamps();
        cleanUpdateLeftovers();
    }

    // -- languages (the game's language.ini: voices=, text=, disc= lines; bozo/native_language.cpp)

    struct LanguageDiscFile
    {
        std::string code, path;
        bool named = false; // a disc= line (chosen here), not one found in a folder
    };
    std::vector<LanguageDiscFile> languageDiscs;
    std::string voices = "en", text = "en", languageError, languageErrorDetail;
    bool languagesRead = false, languagesSaved = false;

    std::string languageIni() const { return plat::str(plat::path(p.user) / L"language.ini"); }

    // The release an image is, by the boot file SYSTEM.CNF names (in the disc's first sectors), as the game does.
    static std::string identifyLanguage(const std::string &file)
    {
        std::ifstream in(plat::path(file), std::ios::binary);
        std::string head(0x300000, '\0');
        in.read(head.data(), static_cast<std::streamsize>(head.size()));
        head.resize(static_cast<size_t>(in.gcount()));
        for (const FanTranslation &f : g_fans)
            if (samePath(f.image, file))
                return f.code;
        const size_t boot = head.find("BOOT2");
        if (boot == std::string::npos)
            return {};
        const std::string line = head.substr(boot, 48);
        for (const LanguageInfo &l : kLanguages)
            if (line.find(l.executable) != std::string::npos)
                return l.code;
        return line.find("SLUS_214.52") != std::string::npos ? "usa" : "";
    }

    const LanguageDiscFile *languageDisc(const std::string &code) const
    {
        for (const LanguageDiscFile &d : languageDiscs)
            if (d.code == code)
                return &d;
        return nullptr;
    }

    // language.ini, then the folders the game looks in (the game folder, discs\ in the user folder).
    void readLanguages()
    {
        languagesRead = true;
        readFanTranslations(plat::path(p.user) / L"languages");
        languageDiscs.clear();
        voices = text = "en";
        std::ifstream in(plat::path(languageIni()));
        std::string line;
        while (std::getline(in, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line.rfind("voices=", 0) == 0)
                voices = line.substr(7);
            else if (line.rfind("text=", 0) == 0)
                text = line.substr(5);
            else if (line.rfind("disc=", 0) == 0 && line.size() > 5)
            {
                const std::string code = identifyLanguage(line.substr(5));
                if (languageInfo(code) && !languageDisc(code))
                    languageDiscs.push_back({code, line.substr(5), true});
            }
        }
        for (const fs::path &folder : {plat::path(p.game), plat::path(p.user) / L"discs"})
        {
            std::error_code ec;
            for (const auto &entry : fs::directory_iterator(folder, ec))
            {
                std::wstring ext = entry.path().extension().wstring();
                for (wchar_t &c : ext)
                    c = static_cast<wchar_t>(std::towlower(c));
                if (ext != L".iso" || !entry.is_regular_file(ec))
                    continue;
                const std::string file = plat::str(entry.path());
                const std::string code = identifyLanguage(file);
                if (languageInfo(code) && !languageDisc(code))
                    languageDiscs.push_back({code, file, false});
            }
        }
        for (const FanTranslation &f : g_fans) // its image, as a disc= line (the game finds it there)
            if (!languageDisc(f.code))
                languageDiscs.push_back({f.code, f.image, true});
        if (voices != "ja" || !languageDisc("ja"))
            voices = "en";
        if (!languageDisc(text))
            text = "en";
    }

    void saveLanguages()
    {
        std::string out = "# VP2 languages from your other discs: next to the USA disc, in discs\\ here, or named by disc= lines (the launcher's\n"
                          "# Languages tab writes them).\nvoices=" + voices + "\ntext=" + text + "\n";
        for (const LanguageDiscFile &d : languageDiscs)
            if (d.named)
                out += "disc=" + d.path + "\n";
        std::error_code ec;
        fs::create_directories(plat::path(p.user), ec);
        std::ofstream f(plat::path(languageIni()), std::ios::binary | std::ios::trunc);
        f << out;
        languagesSaved = static_cast<bool>(f);
    }

    // A disc image the player chose (or a test names): kept when it is one of the other releases. False with a message
    // otherwise; `wanted` (a language code, or empty) is the release asked for.
    bool addLanguageDisc(const std::string &file, const std::string &wanted)
    {
        languageError.clear();
        languageErrorDetail = file;
        std::wstring ext = plat::path(file).extension().wstring();
        for (wchar_t &c : ext)
            c = static_cast<wchar_t>(std::towlower(c));
        if (ext != L".iso")
        {
            languageError = L("The game reads these discs as .iso images only (not .bin/.cue).",
                              "Le jeu ne lit ces disques qu'en image .iso (pas .bin/.cue).");
            return false;
        }
        const std::string code = identifyLanguage(file);
        const LanguageInfo *info = languageInfo(code);
        if (code == "usa" && !samePath(file, cfg.disc) && wanted.empty())
            return startTranslation(file), false; // a fan translation built on the USA disc
        if (code == "usa")
            languageError = L("This is the USA disc: the game's own languages are already there.",
                              "C'est le disque américain : ses langues sont déjà celles du jeu.");
        else if (!info)
            languageError = L("This image is not one of Valkyrie Profile 2: Silmeria's European or Japanese discs.",
                              "Cette image n'est pas un des disques européens ou japonais de Valkyrie Profile 2: Silmeria.");
        if (!info)
            return false;
        languageDiscs.erase(std::remove_if(languageDiscs.begin(), languageDiscs.end(),
                                           [&](const LanguageDiscFile &d) { return d.code == code && d.named; }),
                            languageDiscs.end());
        if (!languageDisc(code))
            languageDiscs.push_back({code, file, true});
        if (!wanted.empty() && wanted != code)
        {
            const LanguageInfo *w = languageInfo(wanted);
            char buf[256];
            std::snprintf(buf, sizeof(buf), L("This is the %s disc (kept), not the %s one.", "C'est le disque %s (gardé), pas le %s."),
                          g_fr ? info->fr : info->en, w ? (g_fr ? w->fr : w->en) : "?");
            languageError = buf;
            saveLanguages();
            return false;
        }
        languageErrorDetail.clear();
        return true;
    }

    // Text or voices in a language; without its disc yet, the player is asked for it first.
    void chooseLanguage(bool forVoices, const std::string &code)
    {
        languageError.clear();
        languageErrorDetail.clear();
        if (code != "en" && !languageDisc(code))
        {
            const LanguageInfo *info = languageInfo(code);
            char title[200];
            std::snprintf(title, sizeof(title), L("Select your %s disc image (%s)", "Choisir l'image du disque %s (%s)"),
                          g_fr ? info->fr : info->en, info->serial);
            const std::string file = plat::pickDiscImage(win::nativeHandle(), title, L("Disc images", "Images disque"),
                                                         L("All files", "Tous les fichiers"));
            if (file.empty() || !addLanguageDisc(file, code))
                return;
        }
        (forVoices ? voices : text) = code;
        saveLanguages();
    }

    // A fan translation's image: vp2s_build.py --translation writes <user>/languages/<code>.txt (a few minutes).
    plat::Process translator;
    bool translating = false;
    std::string translatingPath;

    void startTranslation(const std::string &file)
    {
        languageError.clear();
        languageErrorDetail.clear();
        if (translating)
            return;
        if (!built())
        {
            languageError = L("Build the game first (Play tab): a translation is read with what the build found on your disc.",
                              "Construisez d'abord le jeu (onglet Jouer) : une traduction se lit avec ce que la construction a trouvé sur votre disque.");
            return;
        }
        std::vector<std::string> args = pythonArgs();
        const std::string list = plat::str(plat::path(p.user) / L"languages" / L"pt.txt");
        args.insert(args.end(), {"--disc", cfg.disc, "--out", p.buildOut, "--game", p.game, "--translation", file, "--list-out", list});
        std::string error;
        if (!translator.start(p.python, args, p.source, true, error))
        {
            languageError = L("The translation could not be read.", "La traduction n'a pas pu être lue.");
            languageErrorDetail = error;
            return;
        }
        translating = true;
        translatingPath = file;
    }

    void pollTranslation()
    {
        if (!translating || translator.running())
            return;
        translator.drain(1000);
        std::string ok, err;
        for (const std::string &line : translator.takeLines())
        {
            if (line.rfind("OK", 0) == 0)
                ok = line;
            else if (line.rfind("ERROR translation ", 0) == 0)
                err = line.substr(18);
            else if (err.empty() && line.rfind("ERROR", 0) == 0)
                err = line;
        }
        translating = false;
        if (!ok.empty() && translator.exitCode() == 0)
        {
            readLanguages();
            for (const FanTranslation &f : g_fans)
                if (samePath(f.image, translatingPath))
                    text = f.code;
            saveLanguages();
            return;
        }
        languageError = L("This image is not a translation of the USA disc the game reads.",
                          "Cette image n'est pas une traduction du disque américain que lit le jeu.");
        languageErrorDetail = err.empty() ? translatingPath : err;
    }

    void removeLanguageDisc(const std::string &code)
    {
        for (const FanTranslation &f : g_fans)
            if (f.code == code)
            {
                std::error_code ec;
                fs::remove(plat::path(f.list), ec);
            }
        languageDiscs.erase(std::remove_if(languageDiscs.begin(), languageDiscs.end(),
                                           [&](const LanguageDiscFile &d) { return d.code == code && d.named; }),
                            languageDiscs.end());
        if (!languageDisc(code))
        {
            if (voices == code)
                voices = "en";
            if (text == code)
                text = "en";
        }
        saveLanguages();
        readLanguages();
    }

    // -- updates

    std::string updateDir() const { return plat::str(plat::path(p.release) / L"update"); }

    // An update's leftovers: the files apply_update.py set aside because they were in use (this launcher's old exe,
    // the kit's Python), listed in update/old_files.txt; deleted now, or at a later start if still in use.
    void cleanUpdateLeftovers()
    {
        const fs::path list = plat::path(updateDir()) / L"old_files.txt";
        std::error_code ec;
        if (!fs::exists(list, ec))
            return;
        std::ifstream in(list);
        std::string line, kept;
        while (std::getline(in, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            // Only what it set aside in this release folder.
            if (line.rfind(p.release, 0) != 0 || line.find(".vp2s-old") == std::string::npos)
                continue;
            const fs::path file = plat::path(line);
            if (!fs::remove(file, ec) && fs::exists(file, ec))
                kept += line + "\n";
        }
        in.close();
        if (kept.empty())
        {
            fs::remove(list, ec);
            fs::remove(plat::path(updateDir()), ec); // only when empty (a stopped download's files stay)
        }
        else if (std::ofstream out{list, std::ios::trunc})
            out << kept;
    }

    bool updating() const
    {
        return updateStep == UpdateStep::Downloading || updateStep == UpdateStep::Installing || updateStep == UpdateStep::Restarting;
    }

    void startUpdate(const std::string &tag, const std::string &version)
    {
        if (updating() || building || converting || modelsBusy() || gameRunning || checking || tag.empty() || version.empty())
            return;
        std::error_code ec;
        fs::create_directories(plat::path(updateDir()), ec);
        updateVersion = version;
        updateError.clear();
        updatePhase.clear();
        updateCancel = false;
        downloadFinished = false;
        updateDone = 0;
        updateTotal = 0;
        updateStep = UpdateStep::Downloading;
        if (downloader.joinable())
            downloader.join();
        const std::string name = releaseZipName(version);
        const std::string url = downloadPrefix + tag + "/" + name;
        const std::string zip = plat::str(plat::path(updateDir()) / plat::path(name));
        downloader = std::thread([this, url, zip]
                                 {
            const std::string agent = std::string("DC-Launcher/") + kVersion;
            std::atomic<uint64_t> shaDone{0}, shaTotal{0};
            std::string error;
            const bool ok = plat::httpDownload(url + ".sha256", agent, zip + ".sha256", shaDone, shaTotal, updateCancel, error, 4096) &&
                            plat::httpDownload(url, agent, zip, updateDone, updateTotal, updateCancel, error);
            {
                std::lock_guard<std::mutex> lock(downloadMutex);
                downloadOk = ok;
                downloadError = error;
            }
            downloadFinished = true; });
    }

    void cancelUpdate()
    {
        if (updateStep == UpdateStep::Downloading)
            updateCancel = true;
    }

    void pollUpdate()
    {
        if (updateStep == UpdateStep::Downloading && downloadFinished)
        {
            downloader.join();
            bool ok;
            std::string error;
            {
                std::lock_guard<std::mutex> lock(downloadMutex);
                ok = downloadOk;
                error = downloadError;
            }
            if (!ok)
            {
                updateStep = updateCancel ? UpdateStep::Idle : UpdateStep::Failed;
                updateError = std::string(L("The download failed: ", "Le téléchargement a échoué : ")) + error + ".";
                return;
            }
            const std::string zip = plat::str(plat::path(updateDir()) / plat::path(releaseZipName(updateVersion)));
            const std::vector<std::string> args = {"-I", "-X", "utf8", plat::str(plat::path(p.source) / L"tools" / L"apply_update.py"),
                                                   "--zip", zip, "--sha256", zip + ".sha256", "--version", updateVersion,
                                                   "--install", p.release};
            updateDone = 0;
            updateTotal = 0;
            std::string startError;
            if (!installer.start(p.python, args, p.release, true, startError))
            {
                updateStep = UpdateStep::Failed;
                updateError = std::string(L("The update could not start: ", "La mise à jour n'a pas pu démarrer : ")) + startError;
                return;
            }
            updateStep = UpdateStep::Installing;
            return;
        }
        if (updateStep != UpdateStep::Installing)
            return;
        auto feed = [&](const std::string &line)
        {
            unsigned long long a = 0, b = 0;
            if (line.rfind("step ", 0) == 0)
            {
                updatePhase = line.substr(5);
                updateDone = 0;
                updateTotal = 0;
            }
            else if (line.rfind("progress ", 0) == 0 && std::sscanf(line.c_str() + 9, "%llu %llu", &a, &b) == 2)
            {
                updateDone = a;
                updateTotal = b;
            }
            else if (line.rfind("error ", 0) == 0)
                updateError = line.substr(6);
            else if (line.rfind("done ", 0) == 0)
                updatePhase = "done";
        };
        for (const std::string &line : installer.takeLines())
            feed(line);
        if (installer.running())
            return;
        installer.drain(2000);
        for (const std::string &line : installer.takeLines())
            feed(line);
        if (installer.exitCode() != 0 || updatePhase != "done")
        {
            updateStep = UpdateStep::Failed;
            if (updateError.empty())
                updateError = std::string(L("The update stopped (exit code ", "La mise à jour s'est arrêtée (code ")) +
                              std::to_string(installer.exitCode()) + ").";
            return;
        }
        // Installed: the new launcher (now at this exe's path) takes over, and offers Rebuild.
        plat::Process next;
        std::string startError;
        if (next.start(plat::exePath(), restartArgs, p.release, false, startError))
        {
            updateStep = UpdateStep::Restarting;
            quit = true;
            return;
        }
        updateStep = UpdateStep::Failed;
        updateError = std::string(L("Version ", "La version ")) + updateVersion +
                      L(" is installed: start the launcher again. ", " est installée : relancez le lanceur. ") + startError;
    }

    // The source's commit (source\release.ini, else the launcher's own) and the one the game was built from.
    void readStamps()
    {
        sourceCommit = iniValue(p.releaseIni, "commit");
        sourceVersion = iniValue(p.releaseIni, "version");
        if (sourceCommit.empty())
            sourceCommit = kCommit;
        builtCommit = iniValue(p.builtFrom, "commit");
        whatsNewVersion = sourceVersion.empty() ? std::string(kVersion) : sourceVersion;
        const fs::path r = plat::path(p.release);
        whatsNew = changelogSection(plat::str(r / L"CHANGELOG.md"), whatsNewVersion);
        if (whatsNew.empty())
            whatsNew = changelogSection(plat::str(r / L"source" / L"CHANGELOG.md"), whatsNewVersion);
    }

    // The code changed since the game was built (a new release unzipped over this one): offer Rebuild. A game built
    // before the stamp existed counts as changed when the source has one.
    bool codeChanged() const { return built() && !sourceCommit.empty() && builtCommit != sourceCommit; }

    bool built() const { return exists(p.gameExe) && exists(p.elf); }
    void saveConfig() { cfg.save(p.launcherIni); }

    std::vector<std::string> pythonArgs() const { return {"-I", "-X", "utf8", p.script}; }

    // -- the disc

    void pickDisc()
    {
        const std::string file = plat::pickDiscImage(win::nativeHandle(), L("Select your Valkyrie Profile 2: Silmeria disc image",
                                                                        "Choisir l'image disque de Valkyrie Profile 2: Silmeria"),
                                                     L("Disc images", "Images disque"), L("All files", "Tous les fichiers"));
        if (!file.empty())
            checkDisc(file);
    }

    void checkDisc(const std::string &file)
    {
        if (checking)
            return;
        std::vector<std::string> args = pythonArgs();
        args.insert(args.end(), {"--check", "--disc", file});
        std::string error;
        discError.clear();
        discErrorDetail.clear();
        if (!checker.start(p.python, args, p.source, true, error))
        {
            discError = L("The disc could not be checked.", "Le disque n'a pas pu être vérifié.");
            discErrorDetail = error;
            return;
        }
        checking = true;
        checkingPath = file;
    }

    void pollCheck()
    {
        if (!checking || checker.running())
            return;
        checker.drain(1000);
        std::string ok, err;
        for (const std::string &line : checker.takeLines())
        {
            if (line.rfind("OK", 0) == 0)
                ok = line;
            else if (line.rfind("ERROR verify ", 0) == 0)
                err = line.substr(13);
            else if (err.empty() && !line.empty() && line.rfind("INFO", 0) != 0)
                err = line;
        }
        checking = false;
        if (!ok.empty() && checker.exitCode() == 0)
        {
            cfg.disc = checkingPath; // a new disc: vp2s_build's verify key changes, the rest follows
            saveConfig();
            phase = Phase::Ready;
            tab = Tab::Play;
            notice.clear();
            return;
        }
        // In plain words, with vp2s_build's own message under it.
        discErrorDetail = err;
        if (err.find("European") != std::string::npos)
            discError = L("This is the European disc. Only the USA disc (SLUS-21452) can be the game disc.",
                          "C'est le disque européen. Seul le disque américain (SLUS-21452) peut servir de disque du jeu.");
        else if (err.find("Japanese") != std::string::npos)
            discError = L("This is the Japanese disc. Only the USA disc (SLUS-21452) can be the game disc.",
                          "C'est le disque japonais. Seul le disque américain (SLUS-21452) peut servir de disque du jeu.");
        else if (err.find("boots") != std::string::npos)
            discError = L("This disc image is another game.", "Cette image disque est un autre jeu.");
        else if (err.find("SHA-1") != std::string::npos)
            discError = L("This copy differs from the USA disc: modified or damaged. Make a fresh copy of your disc.",
                          "Cette copie diffère du disque américain : modifiée ou abîmée. Refaites une copie de votre disque.");
        else if (err.find("does not exist") != std::string::npos)
            discError = L("This file is no longer there.", "Ce fichier n'existe plus.");
        else
            discError = L("This file is not a PS2 disc image.", "Ce fichier n'est pas une image disque PS2.");
    }

    // -- the build

    void startBuild()
    {
        if (building || converting || modelsBusy() || cfg.disc.empty()) // the game program, or the files the build writes, are in use
            return;
        std::vector<std::string> args = pythonArgs();
        args.insert(args.end(), {"--disc", cfg.disc, "--out", p.buildOut, "--game", p.game});
        model.reset(plat::now());
        std::string error;
        cancelled = false;
        runCounted = false;
        if (!cfg.buildPending)
            cfg.pendingSeconds = 0; // a new build, not a resumed one
        notice.clear();
        if (!builder.start(p.python, args, p.source, true, error))
        {
            model.errorStep = "verify";
            model.errorMessage = L("The build could not start: ", "La préparation n'a pas pu démarrer : ") + error;
            phase = Phase::Failed;
            return;
        }
        building = true;
        cfg.buildPending = true;
        saveConfig();
        phase = Phase::Building;
        tab = Tab::Play;
    }

    void cancelBuild()
    {
        if (!building)
            return;
        cancelled = true;
        builder.kill();
        countRun(plat::now()); // quitting during a build: pollBuild will not see the end
    }

    // This run's time into the unfinished build's total, once.
    void countRun(double now)
    {
        if (runCounted)
            return;
        runCounted = true;
        cfg.pendingSeconds += now - model.startedAt;
        saveConfig();
    }

    void pollBuild()
    {
        if (!building)
            return;
        const double t = plat::now();
        for (const std::string &line : builder.takeLines())
            model.feed(line, t);
        if (builder.running())
            return;
        builder.drain(2000);
        for (const std::string &line : builder.takeLines())
            model.feed(line, t);
        building = false;
        const long code = builder.exitCode();
        countRun(t);
        if (model.finished && code == 0)
        {
            // Every run of this build, a stop and a resume included.
            cfg.built = true;
            cfg.buildPending = false;
            cfg.lastBuildSeconds = cfg.pendingSeconds;
            cfg.pendingSeconds = 0;
            saveConfig();
            readStamps();
            phase = Phase::Ready;
            notice = std::string(L("The game is ready. Prepared in ", "Le jeu est prêt. Préparé en ")) + fmtDuration(cfg.lastBuildSeconds) + ".";
            noticeColor = ui::color::good;
            if (playAfterBuild && !codeChanged())
                play();
            playAfterBuild = false;
        }
        else if (cancelled)
        {
            playAfterBuild = false;
            phase = Phase::Ready;
            notice = L("Stopped. Preparing continues from there next time.",
                       "Arrêté. La préparation reprendra à partir de là.");
            noticeColor = ui::color::wip;
        }
        else
        {
            if (model.errorMessage.empty())
            {
                model.errorStep = model.current() >= 0 ? model.steps[model.current()].id : "";
                model.errorMessage = std::string(L("The build stopped unexpectedly (exit code ", "La préparation s'est arrêtée (code ")) +
                                     std::to_string(code) + ").";
            }
            playAfterBuild = false;
            phase = Phase::Failed;
        }
    }

    std::string stepLog() const
    {
        const std::string step = model.errorStep.empty() ? "verify" : model.errorStep;
        return plat::str(plat::path(p.buildLogs) / plat::path(step + ".log"));
    }

    std::string details() const
    {
        std::string out = std::string("VP2S Launcher ") + kVersion + (*kCommit ? std::string(" (") + kCommit + ")" : "") + "\n";
        out += "Source: " + sourceVersion + " " + sourceCommit + ", game built from: " + builtCommit + "\n";
        out += "Step: " + model.errorStep + "\nMessage: " + model.errorMessage + "\n";
        out += "Disc: " + cfg.disc + "\nRelease folder: " + p.release + "\n\n--- vp2s_build output ---\n";
        const size_t from = model.details.size() > 60 ? model.details.size() - 60 : 0;
        for (size_t i = from; i < model.details.size(); ++i)
            out += model.details[i] + "\n";
        std::ifstream log(plat::path(stepLog()));
        if (log)
        {
            std::vector<std::string> lines;
            std::string line;
            while (std::getline(log, line))
                lines.push_back(line);
            out += "\n--- " + fileName(stepLog()) + " (last lines) ---\n";
            for (size_t i = lines.size() > 60 ? lines.size() - 60 : 0; i < lines.size(); ++i)
                out += lines[i] + "\n";
        }
        return out;
    }

    // -- HD textures: a PCSX2 texture pack the player downloaded, converted by the game's own program
    // (--convert-textures, bozo/native_texture_pack.cpp) into the user folder's texture_pack, which the game uses.

    plat::Process converter;
    bool converting = false, texturesRead = false, texturesComplete = false;
    int textureFiles = 0;          // the converted files there
    std::string texturePackName;   // the zip they came from
    std::string textureZip, textureError, textureDetail, textureNotice;
    unsigned long long textureDone = 0, textureTotal = 0, textureRefused = 0;
    bool textureResult = false;
    double textureStart = 0;

    std::string textureFolder() const { return plat::str(plat::path(p.user) / L"texture_pack"); }

    void readTextures()
    {
        texturesRead = true;
        texturesComplete = false;
        textureFiles = 0;
        texturePackName.clear();
        std::ifstream in(plat::path(textureFolder()) / "vp2s_texture_pack.txt");
        std::string line;
        std::set<std::string> files;
        if (std::getline(in, line) && line.rfind("pack ", 0) == 0)
            texturePackName = line.substr(5, line.rfind(' ') > 5 ? line.rfind(' ') - 5 : std::string::npos); // its size follows
        while (std::getline(in, line))
            if (line == "complete")
                texturesComplete = true;
            else if (!line.empty())
                files.insert(line); // one being written at a stop is named again by the next run
        textureFiles = static_cast<int>(files.size());
    }

    // texture_pack in video.ini: "" (the user folder's pack) or "off", the rest as the game last wrote it.
    void setTexturePack(const std::string &value)
    {
        video.load(p.videoIni);
        video.texturePack = value;
        VideoConfig out = video;
        if (out.width == 0) // the runner's own default size, written out
        {
            out.width = 1280;
            out.height = 960;
        }
        out.save(p.videoIni);
        video.exists = true;
    }

    bool texturesReady() const { return built() && !codeChanged() && !building && !updating() && !gameRunning && !converting && !modelsBusy(); }

    void startTextures(const std::string &zip)
    {
        if (!texturesReady())
            return;
        textureError.clear();
        textureDetail.clear();
        textureNotice.clear();
        textureDone = textureTotal = textureRefused = 0;
        textureResult = false;
        textureZip = zip;
        std::string error;
        if (!converter.start(p.gameExe, {"--convert-textures", zip, "--textures-out", textureFolder()}, p.game, true, error))
        {
            textureError = L("The conversion could not start.", "La conversion n'a pas pu démarrer.");
            textureDetail = error;
            return;
        }
        textureStart = plat::now();
        converting = true;
    }

    void stopTextures()
    {
        if (!converting)
            return;
        converter.kill();
        converting = false;
        readTextures();
        textureNotice = L("Stopped. Give the same pack again to go on from there.", "Arrêté. Redonnez le même pack pour continuer à partir de là.");
    }

    void removeTextures()
    {
        if (!texturesReady())
            return;
        std::string error;
        plat::Process remover;
        textureError.clear();
        textureNotice.clear();
        if (remover.start(p.gameExe, {"--remove-textures", textureFolder()}, p.game, true, error))
        {
            const double t0 = plat::now(); // a few thousand files: a second or two
            while (remover.running() && plat::now() - t0 < 60)
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            textureNotice = L("Removed: the game uses its own textures.", "Supprimées : le jeu utilise ses propres textures.");
        }
        else
            textureError = error;
        readTextures();
    }

    void pollTextures()
    {
        if (!converting)
            return;
        const bool ended = !converter.running();
        if (ended)
            converter.drain(2000);
        for (const std::string &line : converter.takeLines())
        {
            unsigned long long a = 0, b = 0;
            if (std::sscanf(line.c_str(), "PROGRESS %llu %llu", &a, &b) == 2)
            {
                textureDone = a;
                textureTotal = b;
            }
            else if (std::sscanf(line.c_str(), "RESULT %llu %llu", &a, &b) == 2)
            {
                textureResult = true;
                textureRefused = b;
            }
            else if (line.rfind("ERROR ", 0) == 0)
            {
                const size_t space = line.find(' ', 6);
                const std::string code = line.substr(6, space == std::string::npos ? std::string::npos : space - 6);
                textureDetail = space == std::string::npos ? "" : line.substr(space + 1);
                textureError = code == "zip"     ? L("This file cannot be read as a zip. Download it again.", "Ce fichier ne peut pas être lu comme un zip. Téléchargez-le à nouveau.")
                               : code == "pack"  ? L("This zip is not a PCSX2 texture pack.", "Ce zip n'est pas un pack de textures PCSX2.")
                               : code == "match" ? L("This pack is not for the USA version of the game.", "Ce pack n'est pas pour la version américaine du jeu.")
                               : code == "game"  ? L("The game's files are incomplete: prepare the game again.", "Les fichiers du jeu sont incomplets : préparez à nouveau le jeu.")
                                                 : L("The textures could not be written. Is the drive full?", "Les textures n'ont pas pu être écrites. Le disque est-il plein ?");
            }
        }
        if (!ended)
            return;
        converting = false;
        readTextures();
        if (converter.exitCode() == 0 && textureResult)
        {
            textureNotice = L("Done. The game uses them the next time it starts.", "Terminé. Le jeu les utilisera au prochain démarrage.");
            video.load(p.videoIni);
            if (!video.texturePack.empty()) // off, or another folder: the pack just made is the one wanted
                setTexturePack("");
        }
        else if (textureError.empty())
        {
            textureError = L("The conversion stopped.", "La conversion s'est arrêtée.");
            textureDetail = "exit code " + std::to_string(converter.exitCode());
        }
    }

    // -- 3D models: the disc's models as .glb files for Blender, made by source/tools/vp2_export_gltf.py from the files the
    // build extracted. The list is made once (tools/vp2_model_list.py describes it) and kept beside them.

    struct ModelRow
    {
        std::string name, group, who, find; // find: what the search looks in, in small letters
        int versions = 0, motions = 0, shapes = 0, bones = 0;
    };
    enum class ModelJob
    {
        None,
        List,
        Export
    };
    plat::Process modeler, previewer;
    ModelJob modelJob = ModelJob::None;
    std::vector<ModelRow> models;
    bool modelsRead = false, modelResult = false;
    std::string modelLast; // the tool's last other line
    std::string modelGroup, modelSelected, modelError, modelDetail, modelNotice; // modelGroup "": all
    char modelSearch[64] = "";
    unsigned long long modelDone = 0, modelTotal = 0, modelMade = 0, modelFailed = 0;
    std::string previewFor, previewShown; // the one being drawn; the one in previewPicture
    unsigned previewPicture = 0;

    bool modelsBusy() const { return modelJob != ModelJob::None; }
    fs::path modelTree() const { return plat::path(p.buildOut) / L"build"; }
    std::string modelList() const { return plat::str(modelTree() / L"vp2_models.tsv"); }
    std::string modelFolder() const { return plat::str(plat::path(p.user) / L"models"); }
    std::string previewFile(const std::string &name) const { return plat::str(modelTree() / L"vp2_model_previews" / plat::path(name + ".rgba")); }
    bool modelsReady() const { return built() && !codeChanged() && !building && !updating() && !gameRunning && !converting && !modelsBusy(); }

    std::vector<std::string> modelArgs() const
    {
        const fs::path tools = plat::path(p.source) / L"tools", tree = modelTree();
        return {"-I", "-X", "utf8", plat::str(tools / L"vp2_export_gltf.py"), "--assets", plat::str(tree / L"extract" / L"assets"),
                "--index", plat::str(tree / L"vp2_texture_index.json")};
    }

    // The list, unless the files it was made from are newer.
    void readModels()
    {
        modelsRead = true;
        models.clear();
        std::error_code none;
        const auto made = fs::last_write_time(plat::path(modelList()), none);
        if (none)
            return;
        const auto files = fs::last_write_time(modelTree() / L"extract" / L"assets.vas", none);
        if (!none && files > made)
            return;
        std::ifstream in(plat::path(modelList()), std::ios::binary);
        std::string line;
        if (!std::getline(in, line) || line != "vp2s models 1")
            return;
        while (std::getline(in, line))
        {
            std::vector<std::string> cell;
            for (size_t at = 0; cell.size() < 7 && at != std::string::npos;)
            {
                const size_t tab = line.find('\t', at);
                cell.push_back(line.substr(at, tab == std::string::npos ? tab : tab - at));
                at = tab == std::string::npos ? tab : tab + 1;
            }
            if (cell.size() < 7)
                continue;
            ModelRow r{cell[0], cell[1], cell[2], cell[0] + " " + cell[2], std::atoi(cell[3].c_str()), std::atoi(cell[4].c_str()),
                       std::atoi(cell[5].c_str()), std::atoi(cell[6].c_str())};
            for (char &c : r.find)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            models.push_back(std::move(r));
        }
    }

    std::vector<const ModelRow *> modelsShown() const
    {
        std::string want = modelSearch;
        for (char &c : want)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        std::vector<const ModelRow *> out;
        for (const ModelRow &r : models)
            if ((modelGroup.empty() || r.group == modelGroup) && r.find.find(want) != std::string::npos)
                out.push_back(&r);
        return out;
    }

    void startModels(ModelJob job, std::vector<std::string> args)
    {
        modelError.clear();
        modelDetail.clear();
        modelNotice.clear();
        modelLast.clear();
        modelDone = modelTotal = modelMade = modelFailed = 0;
        modelResult = false;
        std::vector<std::string> all = modelArgs();
        all.insert(all.end(), args.begin(), args.end());
        std::string error;
        if (!modeler.start(p.python, all, p.source, true, error))
        {
            modelError = L("The export could not start.", "L'export n'a pas pu démarrer.");
            modelDetail = error;
            return;
        }
        modelJob = job;
    }

    void listModels()
    {
        if (modelsReady())
            startModels(ModelJob::List, {"--catalog", modelList()});
    }

    void exportModels(const std::vector<std::string> &names)
    {
        if (!modelsReady() || names.empty())
            return;
        const fs::path file = modelTree() / L"vp2_models_wanted.txt"; // too many for a command line
        {
            std::ofstream out(file, std::ios::binary);
            for (const std::string &n : names)
                out << n << "\n";
        }
        startModels(ModelJob::Export, {"--from", modelList(), "--out", modelFolder(), "--take", "@" + plat::str(file)});
    }

    void stopModels()
    {
        previewer.kill();
        previewFor.clear();
        if (!modelsBusy())
            return;
        modeler.kill();
        modelJob = ModelJob::None;
        modelNotice = L("Stopped. The files made so far are kept.", "Arrêté. Les fichiers déjà faits sont gardés.");
    }

    void pollModels()
    {
        if (!modelsBusy())
            return;
        const bool ended = !modeler.running();
        if (ended)
            modeler.drain(2000);
        for (const std::string &line : modeler.takeLines())
        {
            unsigned long long a = 0, b = 0;
            if (std::sscanf(line.c_str(), "PROGRESS %llu %llu", &a, &b) == 2)
            {
                modelDone = a;
                modelTotal = b;
            }
            else if (std::sscanf(line.c_str(), "RESULT %llu %llu", &a, &b) == 2)
            {
                modelResult = true;
                modelMade = a;
                modelFailed = b;
            }
            else if (line.rfind("ERROR ", 0) == 0)
            {
                const size_t space = line.find(' ', 6);
                const std::string code = line.substr(6, space == std::string::npos ? std::string::npos : space - 6);
                modelDetail = space == std::string::npos ? "" : line.substr(space + 1);
                modelError = code == "write" ? L("The files could not be written. Is the drive full?", "Les fichiers n'ont pas pu être écrits. Le disque est-il plein ?")
                                             : L("The game's files are incomplete: prepare the game again.", "Les fichiers du jeu sont incomplets : préparez à nouveau le jeu.");
            }
            else if (line.rfind("NOTE ", 0) != 0 && !line.empty())
                modelLast = line; // a Python error's last line says what it is
        }
        if (!ended)
            return;
        const ModelJob job = modelJob;
        modelJob = ModelJob::None;
        if (modeler.exitCode() == 0 && modelResult)
        {
            if (job == ModelJob::List)
                readModels();
            else
                modelNotice = std::to_string(modelMade) + (modelMade == 1 ? L(" file made.", " fichier créé.") : L(" files made.", " fichiers créés.")) +
                              (modelFailed ? " " + std::to_string(modelFailed) + L(" could not be.", " n'ont pas pu l'être.") : "");
        }
        else if (modelError.empty())
        {
            modelError = L("The export stopped.", "L'export s'est arrêté.");
            modelDetail = modelLast.empty() ? "exit code " + std::to_string(modeler.exitCode()) : modelLast;
        }
    }

    // The selected model's picture: drawn by the tool the first time (about two seconds), then read from its file.
    void pollPreview()
    {
        if (!previewFor.empty())
        {
            if (previewer.running())
                return;
            previewShown = previewFor; // also when there is nothing to show
            previewFor.clear();
            showPreview(previewShown);
        }
        if (tab != Tab::Models || modelSelected.empty() || modelSelected == previewShown || !modelsReady())
            return;
        if (exists(previewFile(modelSelected)))
        {
            previewShown = modelSelected;
            showPreview(previewShown);
            return;
        }
        std::error_code none;
        fs::create_directories(modelTree() / L"vp2_model_previews", none);
        std::vector<std::string> args = modelArgs();
        args.insert(args.end(), {"--from", modelList(), "--preview", modelSelected, "--out", previewFile(modelSelected)});
        std::string error;
        if (previewer.start(p.python, args, p.source, true, error))
            previewFor = modelSelected;
        else
            previewShown = modelSelected;
    }

    bool previewThere = false;
    void showPreview(const std::string &name)
    {
        previewThere = false;
        std::ifstream in(plat::path(previewFile(name)), std::ios::binary);
        char head[12];
        if (!in.read(head, sizeof(head)) || std::string(head, 4) != "RGBA")
            return;
        uint32_t size[2];
        std::copy_n(head + 4, sizeof(size), reinterpret_cast<char *>(size));
        if (!size[0] || !size[1] || size[0] > 2048 || size[1] > 2048)
            return;
        std::vector<char> pixels(size_t(size[0]) * size[1] * 4);
        if (!in.read(pixels.data(), static_cast<std::streamsize>(pixels.size())))
            return;
        previewPicture = win::picture(previewPicture, static_cast<int>(size[0]), static_cast<int>(size[1]), pixels.data());
        previewThere = previewPicture != 0;
    }

    // -- the game

    // The Play button. After an update the game folder still holds the old version's game: it is built again first
    // (only what changed), then started. Playing the old build would keep the bugs the update fixed.
    void playOrRebuild()
    {
        if (gameRunning || building || !built())
            return;
        if (!codeChanged())
        {
            play();
            return;
        }
        startBuild();
        playAfterBuild = building;
    }

    void play()
    {
        if (gameRunning || building || !built())
            return;
        crashesBefore.clear();
        for (const auto &f : plat::listFiles(p.crashes, ".txt"))
            crashesBefore.insert(f.first);
        crashReport.clear();
        gameProblem = false;
        launchError.clear();
        notice.clear();
        std::string error;
        // The game on BozoEngine: its ELF and disc image beside it (native textures and overlay identities too, found beside the ELF).
        if (!game.start(p.gameExe, g_offscreen ? std::vector<std::string>{"--window", "--hidden-window", "--iso", p.iso}
                                    : std::vector<std::string>{"--window", "--iso", p.iso},
                        p.game, false, error))
        {
            launchError = error;
            return;
        }
        gameRunning = true;
        win::hide();
        hidden = true;
    }

    void pollGame()
    {
        if (!gameRunning || game.running())
            return;
        gameRunning = false;
        gameExit = game.exitCode();
        uint64_t newest = 0;
        for (const auto &f : plat::listFiles(p.crashes, ".txt"))
            if (!crashesBefore.count(f.first) && f.second >= newest)
            {
                newest = f.second;
                crashReport = f.first;
            }
        gameProblem = crashReport.empty() && gameExit != 0;
        win::show();
        hidden = false;
    }
};

// ---- drawing ----

static void heading(const char *s, unsigned rgb = ui::color::ink)
{
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    ui::glowText(pos, s, 30, rgb, 0.5f, true, 0.5f);
    ImGui::Dummy(ui::measure(s, 30, 0.5f));
}

static void gap(float px) { ImGui::Dummy(ImVec2(1, S(px))); }

static void drawHeader(App &app, float W)
{
    const float gutter = S(44);
    ImGui::SetCursorScreenPos(ImVec2(gutter, S(26)));
    ui::glowText(ImGui::GetCursorScreenPos(), TEAM_NAME, 24, ui::color::ink, 5.0f, true, 0.9f);
    const ImVec2 mark = ui::measure(TEAM_NAME, 24, 5.0f);
    ui::glowText(ImVec2(gutter, S(26) + mark.y + S(2)), TEAM_CREDITS, 14, ui::color::inkDim, 1.6f, false, 0);

    // The tabs and the language, on the right.
    if (app.phase == Phase::Incomplete || app.phase == Phase::Welcome)
    {
        ImGui::SetCursorScreenPos(ImVec2(W - gutter - S(110), S(30)));
        if (ui::pill(g_fr ? "English##lang" : "Français##lang", false, 16))
        {
            g_fr = !g_fr;
            app.cfg.language = g_fr ? "fr" : "en";
            app.saveConfig();
        }
        return;
    }
    const char *names[6] = {L("Play", "Jouer"), L("Settings", "Réglages"), L("Languages", "Langues"), L("HD textures", "Textures HD"),
                            L("3D models", "Modèles 3D"), L("Maintenance", "Maintenance")};
    float total = 0;
    for (const char *n : names)
        total += ui::measure(n, 17).x + S(30) + S(8);
    ImGui::SetCursorScreenPos(ImVec2(W - gutter - total, S(30)));
    for (int i = 0; i < 6; ++i)
    {
        if (i)
            ImGui::SameLine(0, S(8));
        char id[64];
        std::snprintf(id, sizeof(id), "%s##tab%d", names[i], i);
        if (ui::pill(id, static_cast<int>(app.tab) == i, 17))
            app.tab = static_cast<Tab>(i);
    }
}

static void drawTitle(float x, float y)
{
    ui::glowText(ImVec2(x, y), "Valkyrie Profile 2", 52, ui::color::ink, 1.0f, true, 1.0f);
    const float h = ui::measure("Valkyrie Profile 2", 52, 1.0f).y;
    ui::glowText(ImVec2(x + S(2), y + h + S(2)), L("Silmeria \xC2\xB7 PC port \xE2\x80\x94 your own disc required", "Silmeria \xC2\xB7 portage PC \xE2\x80\x94 votre propre disque requis"),
                 19, ui::color::inkDim, 1.2f, false, 0);
}

static void noteBox(const char *title, const std::string &detail, unsigned rgb, float width)
{
    // Measured first, then drawn: it sits inside a card, whose draw list is already split in channels.
    const float padX = S(18), padY = S(12), wrap = width - 2 * padX;
    const ImVec2 titleSz = ui::fonts.text->CalcTextSizeA(S(19), FLT_MAX, wrap, title);
    const ImVec2 detailSz = detail.empty() ? ImVec2(0, 0) : ui::fonts.mono->CalcTextSizeA(S(15), FLT_MAX, wrap, detail.c_str());
    const float h = padY * 2 + titleSz.y + (detail.empty() ? 0 : S(6) + detailSz.y);
    const ImVec2 a = ImGui::GetCursorScreenPos(), b(a.x + width, a.y + h);
    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(a, b, ui::rgba(rgb, 0.08f), S(12));
    dl->AddRect(a, b, ui::rgba(rgb, 0.45f), S(12), 0, S(1));
    dl->AddRectFilled(a, ImVec2(a.x + S(4), b.y), ui::rgba(rgb, 0.9f), S(12), ImDrawFlags_RoundCornersLeft);
    dl->AddText(ui::fonts.text, S(19), ImVec2(a.x + padX, a.y + padY), ui::rgba(rgb), title, nullptr, wrap);
    if (!detail.empty())
        dl->AddText(ui::fonts.mono, S(15), ImVec2(a.x + padX, a.y + padY + titleSz.y + S(6)), ui::rgba(ui::color::inkDim),
                    detail.c_str(), nullptr, wrap);
    ImGui::Dummy(ImVec2(width, h));
}

static void drawWelcome(App &app, float inner)
{
    heading(L("Welcome", "Bienvenue"));
    gap(4);
    ui::textWrapped(L("This launcher turns your own copy of Valkyrie Profile 2: Silmeria into a PC game. Nothing "
                      "from the game comes with it: the game is built here, on your PC, from your disc.",
                      "Ce lanceur transforme votre propre copie de Valkyrie Profile 2: Silmeria en jeu PC. Rien du jeu n'est "
                      "fourni : le jeu est construit ici, sur votre PC, à partir de votre disque."),
                    19, ui::color::ink, 0.92f);
    gap(2);
    ui::textWrapped(L("You need a disc image of the USA release (SLUS-21452): a .iso, or a .bin with its .cue. "
                      "The European and Japanese discs can add their text and voices later, in the game's settings (F2).",
                      "Il vous faut une image disque de la version américaine (SLUS-21452) : un .iso, ou un .bin avec "
                      "son .cue. Les disques européen et japonais peuvent ensuite ajouter leurs textes et voix, dans les "
                      "réglages du jeu (F2)."),
                    19, ui::color::inkDim);
    gap(10);
    if (app.checking)
    {
        const ImVec2 c = ImGui::GetCursorScreenPos();
        ui::spinner(ImVec2(c.x + S(14), c.y + S(14)), 11, app.time);
        ImGui::SetCursorScreenPos(ImVec2(c.x + S(40), c.y + S(2)));
        ui::text(L("Checking the disc\xE2\x80\xA6", "Vérification du disque\xE2\x80\xA6"), 20, ui::color::ink);
        ui::text(fileName(app.checkingPath).c_str(), 16, ui::color::inkFaint);
    }
    else
    {
        if (ui::button(L("Select your disc image\xE2\x80\xA6", "Choisir votre image disque\xE2\x80\xA6"), ImVec2(0, S(56)),
                       ui::Kind::Primary, true, 21))
            app.pickDisc();
        ImGui::SetItemDefaultFocus();
    }
    if (!app.discError.empty())
    {
        gap(6);
        noteBox(app.discError.c_str(), app.discErrorDetail, ui::color::early, inner);
    }
}

static void drawBuilding(App &app, float inner)
{
    const BuildModel &m = app.model;
    heading(L("Preparing the game", "Préparation du jeu"));
    ui::textWrapped(L("This happens once. You can keep using your PC meanwhile.",
                      "Cela n'arrive qu'une fois. Vous pouvez continuer à utiliser votre PC."),
                    18, ui::color::inkDim);
    gap(8);
    const float fraction = static_cast<float>(m.fraction());
    const float barW = inner - S(90);
    ui::progressBar(fraction, ImVec2(barW, S(18)), app.time);
    ImGui::SameLine(0, S(16));
    char pct[16];
    std::snprintf(pct, sizeof(pct), "%d %%", static_cast<int>(fraction * 100));
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - S(6));
    ui::text(pct, 22, ui::color::ink);
    const double now = plat::now();
    std::string times = std::string(L("Elapsed ", "Écoulé ")) + fmtDuration(now - m.startedAt);
    const double left = m.secondsLeft(now);
    if (left >= 0)
    {
        // Ninja's count runs ahead of the time (the small files compile first): a margin.
        const int minutes = static_cast<int>(std::ceil(left * 1.3 / 60.0));
        char buf[96];
        if (minutes <= 1)
            std::snprintf(buf, sizeof(buf), "%s", L("about a minute left", "environ une minute restante"));
        else
            std::snprintf(buf, sizeof(buf), L("about %d min left", "environ %d min restantes"), minutes);
        times += std::string("  \xC2\xB7  ") + buf;
    }
    ui::text(times.c_str(), 17, ui::color::inkDim);
    gap(8);

    // The steps, in two columns.
    const float colW = (inner - S(20)) / 2;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float rowH = S(34);
    const int perCol = 5;
    for (size_t i = 0; i < m.steps.size(); ++i)
    {
        const BuildStep &s = m.steps[i];
        const float x = origin.x + (i < perCol ? 0 : colW + S(20));
        const float y = origin.y + rowH * (i % perCol);
        const int state = static_cast<int>(s.state);
        ui::statusDot(ImVec2(x + S(10), y + rowH / 2), state, app.time);
        const bool running = s.state == BuildStep::State::Running;
        const unsigned c = running ? ui::color::ink : s.state == BuildStep::State::Pending ? ui::color::inkFaint
                                                       : s.state == BuildStep::State::Failed ? ui::color::early
                                                                                             : ui::color::inkDim;
        ImDrawList *dl = ImGui::GetWindowDrawList();
        dl->AddText(ui::fonts.text, S(18), ImVec2(x + S(30), y + (rowH - S(18)) / 2 - S(2)), ui::rgba(c), stepTitle(s.id));
        char right[32] = "";
        if (running && s.percent > 0)
            std::snprintf(right, sizeof(right), "%d %%", s.percent);
        else if (s.state == BuildStep::State::Done && s.seconds >= 1)
            std::snprintf(right, sizeof(right), "%s", fmtDuration(s.seconds).c_str());
        else if (s.state == BuildStep::State::Skipped)
            std::snprintf(right, sizeof(right), "%s", L("done before", "déjà fait"));
        if (*right)
        {
            const float tw = ui::fonts.text->CalcTextSizeA(S(15), FLT_MAX, 0, right).x;
            dl->AddText(ui::fonts.text, S(15), ImVec2(x + colW - tw, y + (rowH - S(15)) / 2 - S(1)),
                        ui::rgba(running ? ui::color::cross : ui::color::inkFaint), right);
        }
    }
    ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + rowH * perCol + S(10)));
    if (ui::button(app.cancelled ? L("Stopping\xE2\x80\xA6", "Arrêt\xE2\x80\xA6") : L("Stop", "Arrêter"), ImVec2(S(150), S(48)),
                   ui::Kind::Danger, !app.cancelled))
        app.cancelBuild();
    ImGui::SameLine(0, S(16));
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + S(12));
    ui::text(L("Stopping is safe: it continues from there next time.", "Arrêter est sans risque : la suite reprendra plus tard."),
             16, ui::color::inkFaint);
}

static void drawFailed(App &app, float inner)
{
    heading(L("Preparing stopped", "La préparation s'est arrêtée"), ui::color::early);
    gap(2);
    std::string at = std::string(L("At: ", "Étape : ")) + stepTitle(app.model.errorStep);
    ui::text(at.c_str(), 18, ui::color::inkDim);
    gap(4);
    const std::string &msg = app.model.errorMessage;
    const bool space = msg.find("free space") != std::string::npos || msg.find("No space") != std::string::npos;
    const bool gone = app.model.errorStep == "verify" && msg.find("does not exist") != std::string::npos;
    noteBox(space  ? L("The drive is full. Free some space and try again.", "Le disque est plein. Libérez de la place et réessayez.")
            : gone ? L("The disc image is no longer where it was. Select it again.",
                       "L'image disque n'est plus à son emplacement. Choisissez-la à nouveau.")
                   : L("Try again. If it stops at the same place, copy the details and send them to us.",
                       "Réessayez. Si cela s'arrête au même endroit, copiez les détails et envoyez-les nous."),
            msg, ui::color::early, inner);
    gap(10);
    if (ui::button(L("Try again", "Réessayer"), ImVec2(0, S(52)), ui::Kind::Primary))
        app.startBuild();
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine(0, S(12));
    if (ui::button(L("Open log", "Ouvrir le journal"), ImVec2(0, S(52))))
        plat::open(exists(app.stepLog()) ? app.stepLog() : app.p.buildLogs);
    ImGui::SameLine(0, S(12));
    static double copiedAt = -10;
    if (ui::button(app.time - copiedAt < 2 ? L("Copied", "Copié") : L("Copy details", "Copier les détails"), ImVec2(0, S(52))))
    {
        ImGui::SetClipboardText(app.details().c_str());
        copiedAt = app.time;
    }
    ImGui::SameLine(0, S(12));
    if (ui::button(L("Change disc image", "Changer d'image disque"), ImVec2(0, S(52))))
        app.pickDisc();
}

static void drawReady(App &app, float inner)
{
    const bool built = app.built();
    if (built && !app.cfg.buildPending)
    {
        const ImVec2 start = ImGui::GetCursorScreenPos();
        const bool stale = app.codeChanged();
        if (ui::button(L("Play##play", "Jouer##play"), ImVec2(S(300), S(84)), ui::Kind::Primary, !app.gameRunning, 34))
            app.playOrRebuild();
        ImGui::SetItemDefaultFocus();
        ImGui::SetCursorScreenPos(ImVec2(start.x + S(330), start.y + S(4)));
        ImGui::BeginGroup();
        if (stale)
            ui::text(L("Play rebuilds the game first", "Jouer reconstruit d'abord le jeu"), 22, ui::color::wip);
        else
            ui::text(L("Ready to play", "Prêt à jouer"), 22, ui::color::good);
        ui::text(fileName(app.cfg.disc).c_str(), 16, ui::color::inkFaint);
        ImGui::EndGroup();
        ImGui::SetCursorScreenPos(ImVec2(start.x, start.y + S(84)));
        gap(14);
        // F2 as a key cap.
        const ImVec2 k = ImGui::GetCursorScreenPos();
        ImDrawList *dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(k, ImVec2(k.x + S(38), k.y + S(30)), IM_COL32(30, 50, 120, 110), S(7));
        dl->AddRect(k, ImVec2(k.x + S(38), k.y + S(30)), ui::rgba(ui::color::cross, 0.6f), S(7), 0, S(1));
        dl->AddText(ui::fonts.text, S(16), ImVec2(k.x + S(10), k.y + S(5)), ui::rgba(ui::color::cross), "F2");
        ImGui::SetCursorScreenPos(ImVec2(k.x + S(50), k.y + S(3)));
        ui::text(L("In the game, F2 opens the settings: controls, video, languages and cheats.",
                   "En jeu, F2 ouvre les réglages : commandes, vidéo, langues et astuces."),
                 18, ui::color::inkDim);
    }
    else
    {
        heading(app.cfg.buildPending ? L("Preparing was stopped", "La préparation a été interrompue")
                                     : L("Your disc is ready", "Votre disque est prêt"));
        std::string line = std::string(L("USA disc (SLUS-21452)", "Disque américain (SLUS-21452)")) + "  \xC2\xB7  " + fileName(app.cfg.disc);
        ui::text(line.c_str(), 17, ui::color::good);
        gap(4);
        ui::textWrapped(app.cfg.buildPending
                            ? L("It continues where it left off.", "Elle reprend là où elle s'était arrêtée.")
                            : L("The game is built once, from your disc. It takes 10 to 45 minutes, depending on the PC, and about 20 GB "
                                  "of free space.",
                                "Le jeu est construit une seule fois, à partir de votre disque. Cela prend de 10 à 45 minutes "
                                "selon le PC, et environ 20 Go d'espace libre."),
                        19, ui::color::ink, 0.92f);
        const double freeGb = plat::freeBytes(app.p.release) / 1073741824.0;
        if (freeGb > 0 && freeGb < 20)
        {
            char buf[160];
            std::snprintf(buf, sizeof(buf), L("Only %.1f GB free on this drive.", "Seulement %.1f Go libres sur ce disque."), freeGb);
            ui::text(buf, 17, ui::color::wip);
        }
        gap(10);
        if (!exists(app.cfg.disc))
        {
            noteBox(L("The disc image is no longer where it was. Select it again.",
                      "L'image disque n'est plus à son emplacement. Choisissez-la à nouveau."),
                    app.cfg.disc, ui::color::wip, inner);
            gap(8);
            if (ui::button(L("Select your disc image\xE2\x80\xA6", "Choisir votre image disque\xE2\x80\xA6"), ImVec2(0, S(56)), ui::Kind::Primary))
                app.pickDisc();
        }
        else
        {
            if (ui::button(app.cfg.buildPending ? L("Continue preparing", "Reprendre la préparation") : L("Prepare the game", "Préparer le jeu"),
                           ImVec2(S(300), S(64)), ui::Kind::Primary, true, 24))
                app.startBuild();
            ImGui::SetItemDefaultFocus();
        }
        if (app.checking)
            ui::text(L("Checking the disc\xE2\x80\xA6", "Vérification du disque\xE2\x80\xA6"), 17, ui::color::inkDim);
        if (!app.discError.empty())
        {
            gap(6);
            noteBox(app.discError.c_str(), app.discErrorDetail, ui::color::early, inner);
        }
    }
    if (!app.notice.empty())
    {
        gap(10);
        ui::text(app.notice.c_str(), 18, app.noticeColor);
    }
    if (built && !app.cfg.buildPending && app.codeChanged() && !app.building)
    {
        // A new release unzipped over this one: the game is still the old code until it is built again.
        gap(12);
        std::string what = app.sourceVersion.empty() ? std::string(L("New code is installed.", "Un nouveau code est installé."))
                                                     : std::string(L("Version ", "La version ")) + app.sourceVersion +
                                                           L(" is installed.", " est installée.");
        noteBox(what.c_str(),
                L("The game is built again before it starts (Play or Rebuild now): only what changed. Your saves and settings are kept.",
                  "Le jeu est reconstruit avant de démarrer (Jouer ou Reconstruire maintenant) : seul ce qui a changé. Vos sauvegardes et réglages sont conservés."),
                ui::color::wip, inner);
        gap(6);
        if (ui::button(L("Rebuild now", "Reconstruire maintenant"), ImVec2(0, S(48)), ui::Kind::Primary, !app.gameRunning))
            app.startBuild();
        if (!app.whatsNew.empty())
        {
            ImGui::SameLine(0, S(12));
            if (ui::button(L("What's new", "Nouveautés"), ImVec2(0, S(48))))
                app.openWhatsNew = true;
        }
    }
    std::string newVersion, page;
    // One note at a time (both do not fit the card at the window's smallest size): Rebuild first; the footer and
    // Maintenance still say a newer release is out.
    const bool rebuildShown = built && !app.cfg.buildPending && app.codeChanged() && !app.building;
    std::string newTag;
    if (app.updating())
    {
        // Downloading, then apply_update.py's steps, each with its bar.
        gap(12);
        const std::string what = std::string(L("Updating to version ", "Mise à jour vers la version ")) + app.updateVersion + "\xE2\x80\xA6";
        const uint64_t done = app.updateDone, total = app.updateTotal;
        char detail[160];
        if (app.updateStep == App::UpdateStep::Downloading)
            std::snprintf(detail, sizeof(detail), L("Downloading: %.0f of %.0f MB.", "Téléchargement : %.0f sur %.0f Mo."), done / 1e6, total / 1e6);
        else
            std::snprintf(detail, sizeof(detail), "%s",
                          app.updatePhase == "verify"    ? L("Checking the download.", "Vérification du téléchargement.")
                          : app.updatePhase == "extract" ? L("Unpacking.", "Décompression.")
                          : app.updatePhase == "install" ? L("Installing.", "Installation.")
                                                         : L("Finishing.", "Finalisation."));
        noteBox(what.c_str(), detail, ui::color::wip, inner);
        gap(6);
        ui::progressBar(total ? static_cast<float>(static_cast<double>(done) / static_cast<double>(total)) : 0.0f, ImVec2(inner, S(18)), app.time);
        if (app.updateStep == App::UpdateStep::Downloading)
        {
            gap(6);
            if (ui::button(L("Stop", "Arrêter"), ImVec2(0, S(48))))
                app.cancelUpdate();
        }
    }
    else if (!rebuildShown && app.updates.get(&newVersion, &page, nullptr, nullptr, &newTag) == UpdateCheck::State::Available &&
             newVersion != app.sourceVersion)
    {
        gap(12);
        const bool failed = app.updateStep == App::UpdateStep::Failed;
        std::string what = std::string(L("Version ", "La version ")) + newVersion + L(" is available.", " est disponible.");
        noteBox(what.c_str(),
                failed ? app.updateError
                       : std::string(L("Update downloads and installs it here, then the launcher restarts and Rebuild prepares the game again "
                                       "(only what changed). Your saves and settings stay.",
                                       "Mettre à jour la télécharge et l'installe ici, puis le lanceur redémarre et Reconstruire prépare "
                                       "à nouveau le jeu (seulement ce qui a changé). Vos sauvegardes et réglages restent.")),
                failed ? ui::color::early : ui::color::cross, inner);
        gap(6);
        if (ui::button(failed ? L("Try again", "Réessayer") : L("Update", "Mettre à jour"), ImVec2(0, S(48)), ui::Kind::Primary,
                       !app.building && !app.gameRunning))
            app.startUpdate(newTag, newVersion);
        ImGui::SameLine(0, S(12));
        if (ui::button(L("Open the release page", "Ouvrir la page de la version"), ImVec2(0, S(48))))
            plat::open(page);
    }
    if (!app.crashReport.empty() || app.gameProblem || !app.launchError.empty())
    {
        gap(10);
        std::string detail = !app.crashReport.empty() ? app.crashReport : !app.launchError.empty() ? app.launchError
                                                                                                      : "exit code " + std::to_string(app.gameExit);
        noteBox(!app.launchError.empty() ? L("The game could not start.", "Le jeu n'a pas pu démarrer.")
                                         : L("The game closed unexpectedly.", "Le jeu s'est fermé de façon inattendue."),
                detail, ui::color::early, inner);
        gap(8);
        if (!app.crashReport.empty())
        {
            if (ui::button(L("Open crash report", "Ouvrir le rapport de plantage"), ImVec2(0, S(48)), ui::Kind::Danger))
                plat::open(app.crashReport);
            ImGui::SameLine(0, S(12));
        }
        if (ui::button(L("Open log", "Ouvrir le journal"), ImVec2(0, S(48))))
            plat::open(app.p.logs);
    }
}

static void drawSettings(App &app, float inner)
{
    heading(L("Settings", "Réglages"));
    gap(2);
    ui::textWrapped(L("Controls, video, languages and cheats are in the game: press F2 while playing. Here, the window the game opens with.",
                      "Les commandes, la vidéo, les langues et les astuces sont dans le jeu : appuyez sur F2 en jouant. Ici, la fenêtre "
                      "avec laquelle le jeu démarre."),
                    18, ui::color::inkDim);
    gap(10);
    VideoConfig &v = app.video;
    bool changed = false;
    ui::text(L("Window", "Fenêtre"), 17, ui::color::inkFaint);
    const char *modes[3] = {"windowed", "fullscreen", "borderless"};
    const char *modeNames[3] = {L("Windowed", "Fenêtré"), L("Full screen", "Plein écran"), L("Borderless window", "Fenêtre sans bordure")};
    for (int i = 0; i < 3; ++i)
    {
        if (i)
            ImGui::SameLine(0, S(8));
        char id[64];
        std::snprintf(id, sizeof(id), "%s##mode%d", modeNames[i], i);
        if (ui::pill(id, v.mode == modes[i], 18))
        {
            v.mode = modes[i];
            changed = true;
        }
    }
    gap(6);
    const float settingsRowY = ImGui::GetCursorPosY();
    ImGui::BeginGroup(); // Resolution, with Game language beside it
    ui::text(L("Resolution", "Résolution"), 17, ui::color::inkFaint);
    const auto sizes = offeredResolutions(win::monitorWidth(), win::monitorHeight());
    auto label = [&](int w, int h)
    {
        char buf[96];
        if (w == 0)
            std::snprintf(buf, sizeof(buf), "%s", L("Game default (1280 \xC3\x97 960)", "Par défaut (1280 \xC3\x97 960)"));
        else
            std::snprintf(buf, sizeof(buf), "%d \xC3\x97 %d", w, h);
        return std::string(buf);
    };
    if (v.mode == "borderless")
        ui::text(L("The monitor's own size.", "La taille de l'écran."), 18, ui::color::inkDim);
    else
    {
        ImGui::SetNextItemWidth(S(320));
        ImGui::PushFont(ui::fonts.text, S(18));
        if (ImGui::BeginCombo("##resolution", label(v.width, v.height).c_str()))
        {
            if (ImGui::Selectable(label(0, 0).c_str(), v.width == 0))
            {
                v.width = v.height = 0;
                changed = true;
            }
            for (const auto &[w, h] : sizes)
                if (ImGui::Selectable(label(w, h).c_str(), v.width == w && v.height == h))
                {
                    v.width = w;
                    v.height = h;
                    changed = true;
                }
            ImGui::EndCombo();
        }
        ImGui::PopFont();
    }
    ImGui::EndGroup();
    if (changed)
    {
        VideoConfig out = v;
        if (out.width == 0) // the runner's own default size, written out
        {
            out.width = 1280;
            out.height = 960;
        }
        out.save(app.p.videoIni);
        app.video.exists = true;
    }
    if (v.exists)
        ui::text(L("Saved. The game uses it the next time it starts.", "Enregistré. Le jeu l'utilisera au prochain démarrage."), 16,
                 ui::color::good);
    gap(12);
    ui::text(L("Launcher", "Lanceur"), 17, ui::color::inkFaint);
    if (ui::pill("English##en", !g_fr, 18))
    {
        g_fr = false;
        app.cfg.language = "en";
        app.saveConfig();
    }
    ImGui::SameLine(0, S(8));
    if (ui::pill("Français##fr", g_fr, 18))
    {
        g_fr = true;
        app.cfg.language = "fr";
        app.saveConfig();
    }
    ImGui::SameLine(0, S(28));
    char id[96];
    std::snprintf(id, sizeof(id), "%s##motion", app.cfg.motion ? L("Background motion: on", "Animation du fond : oui")
                                                               : L("Background motion: off", "Animation du fond : non"));
    if (ui::pill(id, app.cfg.motion, 18))
    {
        app.cfg.motion = !app.cfg.motion;
        app.saveConfig();
    }
    gap(6);
    std::snprintf(id, sizeof(id), "%s##updates", app.cfg.updateCheck ? L("Check for updates at start: on", "Vérifier les mises à jour au démarrage : oui")
                                                                     : L("Check for updates at start: off", "Vérifier les mises à jour au démarrage : non"));
    if (ui::pill(id, app.cfg.updateCheck, 18))
    {
        app.cfg.updateCheck = !app.cfg.updateCheck;
        app.saveConfig();
    }
    ui::text(L("It only asks GitHub for the latest version number; nothing is downloaded or sent.",
               "Il demande seulement à GitHub le numéro de la dernière version ; rien n'est téléchargé ni envoyé."),
             15, ui::color::inkFaint);
    (void)inner;
}

static void drawTextures(App &app, float inner)
{
    if (!app.texturesRead)
        app.readTextures();
    heading(L("HD textures", "Textures HD"));
    gap(2);
    ui::textWrapped(L("Sharper textures from a texture pack made for PCSX2 and the USA version of the game. Download the pack yourself, "
                      "then give its .zip here: the launcher converts it on this PC. No pack comes with this port.",
                      "Des textures plus nettes grâce à un pack de textures fait pour PCSX2 et la version américaine du jeu. Téléchargez "
                      "le pack vous-même, puis donnez son .zip ici : le lanceur le convertit sur ce PC. Aucun pack n'est fourni avec ce portage."),
                    18, ui::color::inkDim);
    gap(8);
    if (app.converting)
    {
        char text[160];
        const int percent = app.textureTotal ? static_cast<int>(app.textureDone * 100 / app.textureTotal) : 0;
        std::snprintf(text, sizeof(text), L("Converting the textures\xE2\x80\xA6 %d %%", "Conversion des textures\xE2\x80\xA6 %d %%"), percent);
        ui::text(text, 19, ui::color::ink);
        gap(2);
        ui::progressBar(app.textureTotal ? static_cast<float>(static_cast<double>(app.textureDone) / static_cast<double>(app.textureTotal)) : 0.0f,
                        ImVec2(inner, S(18)), app.time);
        gap(6);
        if (ui::button(L("Stop##textures", "Arrêter##textures"), ImVec2(0, S(48)), ui::Kind::Danger))
            app.stopTextures();
        return;
    }
    const bool ready = app.texturesReady();
    if (ui::button(app.textureFiles ? L("Choose another pack\xE2\x80\xA6##textures", "Choisir un autre pack\xE2\x80\xA6##textures")
                                    : L("Choose the pack (.zip)\xE2\x80\xA6##textures", "Choisir le pack (.zip)\xE2\x80\xA6##textures"),
                   ImVec2(0, S(48)), app.textureFiles && app.texturesComplete ? ui::Kind::Normal : ui::Kind::Primary, ready))
    {
        const std::string file = plat::pickZip(win::nativeHandle(), L("Select the texture pack", "Choisir le pack de textures"),
                                               L("Texture packs", "Packs de textures"), L("All files", "Tous les fichiers"));
        if (!file.empty())
            app.startTextures(file);
    }
    if (app.textureFiles)
    {
        ImGui::SameLine(0, S(12));
        if (ui::button(L("Remove##textures", "Supprimer##textures"), ImVec2(0, S(48)), ui::Kind::Normal, ready))
            app.removeTextures();
    }
    gap(4);
    if (!app.built())
        ui::text(L("Prepare the game first (Play).", "Préparez d'abord le jeu (Jouer)."), 16, ui::color::inkFaint);
    else if (app.codeChanged())
        ui::text(L("Rebuild the game first (Play).", "Reconstruisez d'abord le jeu (Jouer)."), 16, ui::color::inkFaint);
    else if (!app.textureFiles)
        ui::text(L("It takes a few minutes and about 4 GB of free space.", "Cela prend quelques minutes et environ 4 Go d'espace libre."), 16, ui::color::inkFaint);
    if (app.textureFiles)
    {
        const std::string what = std::to_string(app.textureFiles) + L(" HD textures from ", " textures HD de ") + app.texturePackName +
                                 (app.texturesComplete ? "" : L(" (not finished: give the same pack again to go on)", " (pas terminé : redonnez le même pack pour continuer)"));
        ui::textWrapped(what.c_str(), 17, app.texturesComplete ? ui::color::ink : ui::color::wip);
        gap(4);
        const bool on = app.video.texturePack != "off" && app.video.texturePack != "0";
        ui::text(L("In the game", "Dans le jeu"), 17, ui::color::inkFaint);
        const bool pressOn = ui::pill(L("HD textures##tex-on", "Textures HD##tex-on"), on, 18);
        ImGui::SameLine(0, S(8));
        const bool pressOff = ui::pill(L("The game's own##tex-off", "Celles du jeu##tex-off"), !on, 18);
        if ((pressOn && !on) || (pressOff && on))
            app.setTexturePack(on ? "off" : "");
        gap(2);
        ui::text(L("Also in the game: F2 > Video.", "Aussi dans le jeu : F2 > Video."), 15, ui::color::inkFaint);
    }
    gap(4);
    if (!app.textureError.empty())
        noteBox(app.textureError.c_str(), app.textureDetail, ui::color::early, inner);
    else if (!app.textureNotice.empty())
        ui::text(app.textureNotice.c_str(), 18, ui::color::good);
}

static void drawModels(App &app, float inner)
{
    if (!app.modelsRead)
        app.readModels();
    heading(L("3D models", "Modèles 3D"));
    gap(2);
    ui::textWrapped(L("The characters, monsters and objects of your disc, with their skeletons, animations and faces, as .glb files for "
                      "Blender and other 3D programs. They are the game's: for your own use.",
                      "Les personnages, monstres et objets de votre disque, avec squelettes, animations et visages, en fichiers .glb pour "
                      "Blender et d'autres logiciels 3D. Ils appartiennent au jeu : pour votre usage personnel."),
                    17, ui::color::inkDim);
    gap(4);
    const bool ready = app.modelsReady();
    if (app.modelsBusy())
    {
        const bool list = app.modelJob == App::ModelJob::List;
        char text[160];
        if (list || !app.modelTotal)
            std::snprintf(text, sizeof(text), "%s", list ? L("Looking through the disc's files (about a minute)\xE2\x80\xA6", "Lecture des fichiers du disque (environ une minute)\xE2\x80\xA6")
                                                         : L("Starting\xE2\x80\xA6", "Démarrage\xE2\x80\xA6"));
        else
            std::snprintf(text, sizeof(text), L("Exporting\xE2\x80\xA6 %llu of %llu files", "Export\xE2\x80\xA6 %llu fichiers sur %llu"), app.modelDone, app.modelTotal);
        ui::text(text, 19, ui::color::ink);
        gap(2);
        ui::progressBar(app.modelTotal ? static_cast<float>(static_cast<double>(app.modelDone) / static_cast<double>(app.modelTotal)) : 0.0f,
                        ImVec2(inner, S(18)), app.time);
        gap(6);
        if (ui::button(L("Stop##models", "Arrêter##models"), ImVec2(0, S(48)), ui::Kind::Danger))
            app.stopModels();
        return;
    }
    if (app.models.empty())
    {
        if (ui::button(L("List the models##models", "Lister les modèles##models"), ImVec2(0, S(48)), ui::Kind::Primary, ready))
            app.listModels();
        gap(4);
        if (!app.built())
            ui::text(L("Prepare the game first (Play).", "Préparez d'abord le jeu (Jouer)."), 16, ui::color::inkFaint);
        else if (app.codeChanged())
            ui::text(L("Rebuild the game first (Play).", "Reconstruisez d'abord le jeu (Jouer)."), 16, ui::color::inkFaint);
        else
            ui::text(L("Needed once. It takes about a minute.", "Nécessaire une seule fois. Cela prend environ une minute."), 16, ui::color::inkFaint);
        gap(4);
        if (!app.modelError.empty())
            noteBox(app.modelError.c_str(), app.modelDetail, ui::color::early, inner);
        return;
    }
    // The groups and the search, on one line.
    const char *groups[5][2] = {{"", L("All##models", "Tous##models")}, {"character", L("Characters", "Personnages")}, {"monster", L("Monsters", "Monstres")},
                                {"scenery", L("Objects", "Objets")}, {"effect", L("Effects", "Effets")}};
    for (int i = 0; i < 5; ++i)
    {
        if (i)
            ImGui::SameLine(0, S(8));
        if (ui::pill(groups[i][1], app.modelGroup == groups[i][0], 16))
            app.modelGroup = groups[i][0];
    }
    ImGui::SameLine(0, S(14));
    ImGui::PushFont(ui::fonts.text, S(17));
    ImGui::SetNextItemWidth(S(200));
    ImGui::InputTextWithHint("##modelsearch", L("Search", "Rechercher"), app.modelSearch, sizeof(app.modelSearch));
    const std::vector<const App::ModelRow *> shown = app.modelsShown();
    gap(2);
    // The list, and beside it the selected one's picture.
    const float side = S(190), listW = inner - side - S(20);
    const ImVec2 top = ImGui::GetCursorScreenPos();
    const App::ModelRow *selected = nullptr;
    for (const App::ModelRow *r : shown)
        if (r->name == app.modelSelected)
            selected = r;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(6), S(8)));
    if (ImGui::BeginChild("##models", ImVec2(listW, side), ImGuiChildFlags_Borders))
    {
        if (shown.empty())
            ImGui::TextColored(ui::vec(ui::color::inkFaint), "%s", L("Nothing found.", "Aucun résultat."));
        ImGuiListClipper clip;
        clip.Begin(static_cast<int>(shown.size()));
        while (clip.Step())
            for (int i = clip.DisplayStart; i < clip.DisplayEnd; ++i)
            {
                const App::ModelRow &r = *shown[i];
                ImGui::PushID(r.name.c_str());
                if (ImGui::Selectable("##row", &r == selected))
                    app.modelSelected = r.name;
                ImGui::SameLine(S(14));
                ImGui::TextUnformatted((r.who.empty() ? r.name : r.who + "  \xC2\xB7  " + r.name).c_str());
                // The disc's own names say where it is used: cp001_b01... in battle, _f in the towns and dungeons, _e in cutscenes.
                std::string what;
                const size_t kind = r.name.find('_');
                if (r.name[0] == 'c' && kind != std::string::npos && kind + 2 < r.name.size() && std::isdigit(static_cast<unsigned char>(r.name[kind + 2])))
                    what = r.name[kind + 1] == 'b'   ? L("battle", "combat")
                           : r.name[kind + 1] == 'f' ? L("field", "exploration")
                           : r.name[kind + 1] == 'e' ? L("cutscenes", "cinématiques")
                                                     : "";
                if (r.motions)
                    what += (what.empty() ? "" : ", ") + std::to_string(r.motions) + (r.motions == 1 ? L(" animation", " animation") : L(" animations", " animations"));
                if (r.shapes)
                    what += (what.empty() ? "" : ", ") + std::string(L("face", "visage"));
                if (!what.empty())
                {
                    ImGui::SameLine(listW * 0.58f);
                    ImGui::TextColored(ui::vec(ui::color::inkFaint), "%s", what.c_str());
                }
                ImGui::PopID();
            }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopFont();
    const ImVec2 at(top.x + listW + S(20), top.y), end(at.x + side, at.y + side);
    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(at, end, ui::rgba(ui::color::ink, 0.05f), S(12));
    if (selected && app.previewShown == selected->name && app.previewThere)
        dl->AddImage(static_cast<ImTextureID>(app.previewPicture), at, end);
    else if (selected && app.previewShown != selected->name)
        ui::spinner(ImVec2((at.x + end.x) / 2, (at.y + end.y) / 2), S(16), app.time);
    ImGui::SetCursorScreenPos(ImVec2(top.x, top.y + side));
    gap(4);
    const auto names = [&](bool all)
    {
        std::vector<std::string> out;
        for (const App::ModelRow *r : shown)
            if (all || r == selected)
                out.push_back(r->name);
        return out;
    };
    if (ui::button(L("Export this one##models", "Exporter celui-ci##models"), ImVec2(0, S(42)), ui::Kind::Primary, ready && selected, 18))
        app.exportModels(names(false));
    ImGui::SameLine(0, S(10));
    char all[96];
    std::snprintf(all, sizeof(all), L("Export the %d shown##models-all", "Exporter les %d affichés##models-all"), static_cast<int>(shown.size()));
    if (ui::button(all, ImVec2(0, S(42)), ui::Kind::Normal, ready && !shown.empty(), 18))
        app.exportModels(names(true));
    if (exists(app.modelFolder()))
    {
        ImGui::SameLine(0, S(10));
        if (ui::button(L("Open the folder##models", "Ouvrir le dossier##models"), ImVec2(0, S(42)), ui::Kind::Normal, true, 18))
            plat::open(app.modelFolder());
    }
    if (!app.modelError.empty())
    {
        gap(2);
        ui::textWrapped((app.modelError + "  " + app.modelDetail).c_str(), 16, ui::color::early);
    }
    else if (!app.modelNotice.empty())
    {
        ImGui::SameLine(0, S(14));
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + S(10));
        ui::text(app.modelNotice.c_str(), 17, ui::color::good);
    }
}

static void drawLanguages(App &app, float inner)
{
    if (!app.languagesRead)
        app.readLanguages();
    heading(L("Languages", "Langues"));
    gap(2);
    ui::textWrapped(L("Your European and Japanese discs of the game add their text and voices: pick a language, and give "
                      "that disc's image (.iso) once. A fan translation made from your USA disc (.iso) is added the same way. "
                      "Used from the game's next start (F2 > Languages in the game too).",
                      "Vos disques européens et japonais du jeu ajoutent leurs textes et voix : choisissez une langue, et donnez "
                      "une fois l'image (.iso) de ce disque. Une traduction de fan faite à partir de votre disque américain (.iso) "
                      "s'ajoute de la même façon. Utilisé dès le prochain démarrage du jeu (F2 > Langues en jeu aussi)."),
                    17, ui::color::inkDim);
    gap(6);
    ui::text(L("Text and menus", "Textes et menus"), 17, ui::color::inkFaint);
    static const char *textNames[6][2] = {{"en", "English"}, {"fr", "Français"}, {"de", "Deutsch"},
                                          {"it", "Italiano"}, {"es", "Español"}, {"ja", "Japanese"}};
    for (int i = 0; i < 6; ++i)
    {
        if (i)
            ImGui::SameLine(0, S(8));
        char id[64];
        const char *name = i == 5 ? L("Japanese", "Japonais") : textNames[i][1];
        std::snprintf(id, sizeof(id), "%s%s##text-%s", name, i && !app.languageDisc(textNames[i][0]) ? " \xE2\x80\xA6" : "",
                      textNames[i][0]);
        if (ui::pill(id, app.text == textNames[i][0], 18) && app.text != textNames[i][0])
            app.chooseLanguage(false, textNames[i][0]);
    }
    for (const FanTranslation &f : g_fans) // fan translations (their image added below)
    {
        ImGui::SameLine(0, S(8));
        const std::string id = f.name + "##text-" + f.code;
        if (ui::pill(id.c_str(), app.text == f.code, 18) && app.text != f.code)
            app.chooseLanguage(false, f.code);
    }
    gap(4);
    ui::text(L("Voices", "Voix"), 17, ui::color::inkFaint);
    if (ui::pill(L("English##voices-en", "Anglais##voices-en"), app.voices == "en", 18) && app.voices != "en")
        app.chooseLanguage(true, "en");
    ImGui::SameLine(0, S(8));
    char jaId[96];
    std::snprintf(jaId, sizeof(jaId), "%s%s##voices-ja", L("Japanese, lip sync included", "Japonais, synchro labiale incluse"),
                  app.languageDisc("ja") ? "" : " \xE2\x80\xA6");
    if (ui::pill(jaId, app.voices == "ja", 18) && app.voices != "ja")
        app.chooseLanguage(true, "ja");
    gap(2);
    // "Your discs", with the button to add one on the same line; then one short line per disc (five at most).
    const float titleY = ImGui::GetCursorPosY();
    ui::text(L("Your discs", "Vos disques"), 17, ui::color::inkFaint);
    const char *addLabel = L("Add a disc image\xE2\x80\xA6##adddisc", "Ajouter une image disque\xE2\x80\xA6##adddisc");
    ImGui::SameLine(0, S(16));
    ImGui::SetCursorPosY(titleY - S(6));
    if (ui::pill(addLabel, false, 15))
    {
        const std::string file = plat::pickDiscImage(win::nativeHandle(), L("Select a European or Japanese disc image",
                                                                            "Choisir une image disque européenne ou japonaise"),
                                                     L("Disc images", "Images disque"), L("All files", "Tous les fichiers"));
        if (!file.empty() && app.addLanguageDisc(file, ""))
            app.saveLanguages();
    }
    ImGui::SetCursorPosY(titleY + S(30));
    if (app.languageDiscs.empty())
        ui::text(L("None yet: the USA disc's English only.", "Aucun pour l'instant : l'anglais du disque américain seulement."), 16,
                 ui::color::inkDim);
    // Two columns, one line a disc: its language and file (shortened to fit), then Remove (the ones chosen here).
    std::string remove;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float colW = inner / 2, rowH = S(26);
    ImDrawList *dl = ImGui::GetWindowDrawList();
    for (size_t i = 0; i < app.languageDiscs.size(); ++i)
    {
        const App::LanguageDiscFile &d = app.languageDiscs[i];
        const LanguageInfo *info = languageInfo(d.code);
        const ImVec2 at(origin.x + (i % 2) * colW, origin.y + (i / 2) * rowH);
        const char *removeLabel = L("Remove", "Retirer");
        const float removeW = d.named ? ui::measure(removeLabel, 14).x + S(14) : 0;
        std::string label = std::string(g_fr ? info->fr : info->en) + "  \xC2\xB7  ";
        const float room = colW - S(16) - removeW - ui::measure(label.c_str(), 16).x;
        std::string file = fileName(d.path) + (d.named ? "" : L(" (folder)", " (dossier)"));
        if (ui::measure(file.c_str(), 16).x > room)
        {
            while (!file.empty() && ui::measure((file + "\xE2\x80\xA6").c_str(), 16).x > room)
            {
                file.pop_back();
                while (!file.empty() && (static_cast<unsigned char>(file.back()) & 0xC0) == 0x80)
                    file.pop_back();
                if (!file.empty() && static_cast<unsigned char>(file.back()) >= 0xC0)
                    file.pop_back();
            }
            file += "\xE2\x80\xA6";
        }
        label += file;
        dl->AddText(ui::fonts.text, S(16), at, ui::rgba(d.named ? ui::color::ink : ui::color::inkDim), label.c_str());
        if (d.named)
        {
            const float lx = at.x + ui::measure(label.c_str(), 16).x + S(14);
            ImGui::SetCursorScreenPos(ImVec2(lx, at.y + S(1)));
            ImGui::PushID(static_cast<int>(i));
            const ImVec2 sz = ui::measure(removeLabel, 14);
            if (ImGui::InvisibleButton("remove", ImVec2(sz.x, S(20))))
                remove = d.code;
            const bool hover = ImGui::IsItemHovered();
            ImGui::PopID();
            dl->AddText(ui::fonts.text, S(14), ImVec2(lx, at.y + S(2)), ui::rgba(hover ? ui::color::early : ui::color::link), removeLabel);
            if (hover)
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        }
    }
    ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + ((app.languageDiscs.size() + 1) / 2) * rowH));
    ImGui::Dummy(ImVec2(inner, 0));
    if (!remove.empty())
        app.removeLanguageDisc(remove);
    // One line (the card has no room for a box under five discs): the message, then the file it is about.
    if (app.translating)
    {
        gap(4);
        ui::text(L("Reading the translation (a few minutes)\xE2\x80\xA6", "Lecture de la traduction (quelques minutes)\xE2\x80\xA6"), 16,
                 ui::color::inkDim);
    }
    else if (!app.languageError.empty())
    {
        gap(4);
        const std::string message = app.languageError + (app.languageErrorDetail.empty() ? "" : "  " + fileName(app.languageErrorDetail));
        ui::textWrapped(message.c_str(), 16, ui::color::early);
    }
    else if (app.languagesSaved)
    {
        gap(4);
        ui::text(L("Saved. The game uses it the next time it starts.", "Enregistré. Le jeu l'utilisera au prochain démarrage."), 16,
                 ui::color::good);
    }
}

static void drawMaintenance(App &app, float inner)
{
    heading(L("Maintenance", "Maintenance"));
    gap(6);
    const float bw = S(270);
    auto row = [&](const char *label, const char *what, bool enabled, ui::Kind kind = ui::Kind::Normal)
    {
        // Fixed rows (the button's height and a small gap, more only when the text wraps): six rows fit the card at
        // the window's smallest size.
        const float y0 = ImGui::GetCursorPosY();
        const bool pressed = ui::button(label, ImVec2(bw, S(42)), kind, enabled, 18);
        ImGui::SameLine(0, S(18));
        ImGui::SetCursorPosY(y0 + S(9));
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + inner - bw - S(20));
        ui::textWrapped(what, 17, ui::color::inkDim);
        ImGui::PopTextWrapPos();
        const float textBottom = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(std::max(y0 + S(42), textBottom - ImGui::GetStyle().ItemSpacing.y));
        ImGui::Dummy(ImVec2(1, 0));
        return pressed;
    };
    const bool idle = !app.building && !app.gameRunning && !app.cfg.disc.empty();
    if (row(L("Rebuild", "Reconstruire"), L("After an update: builds the game again (only what changed).",
                                            "Après une mise à jour : reconstruit le jeu (seulement ce qui a changé)."),
            idle))
        app.startBuild();
    if (row(L("Change disc image", "Changer d'image disque"), L("Use another copy of your disc.", "Utiliser une autre copie de votre disque."),
            !app.building))
        app.pickDisc();
    std::string saves = std::string(L("Memory cards and settings: ", "Cartes mémoire et réglages : ")) + app.p.user;
    if (row(L("Open saves folder", "Dossier des sauvegardes"), saves.c_str(), true))
        plat::open(app.p.user);
    if (row(L("Open game logs", "Journaux du jeu"), L("What the game wrote, and crash reports.", "Ce que le jeu a écrit, et les rapports de plantage."),
            true))
        plat::open(exists(app.p.logs) ? app.p.logs : app.p.user);
    if (row(L("Open build logs", "Journaux de préparation"), L("One file per step of preparing the game.", "Un fichier par étape de la préparation."),
            exists(app.p.buildLogs)))
        plat::open(app.p.buildLogs);
    std::string version, page, error;
    bool byHand = false;
    const UpdateCheck::State st = app.updates.get(&version, &page, &error, &byHand);
    std::string status = std::string(L("This is version ", "Version installée : ")) + kVersion + ".";
    if (st == UpdateCheck::State::Running)
        status += L(" Checking\xE2\x80\xA6", " Vérification\xE2\x80\xA6");
    else if (st == UpdateCheck::State::Available)
        status += std::string(L(" Version ", " La version ")) + version + L(" is available (Play tab).", " est disponible (onglet Jouer).");
    else if (st == UpdateCheck::State::Latest)
        status += L(" It is the latest.", " C'est la plus récente.");
    else if (st == UpdateCheck::State::Failed && byHand)
        status += std::string(L(" Could not check: ", " Vérification impossible : ")) + error + ".";
    if (row(L("Check for updates", "Vérifier les mises à jour"), status.c_str(), st != UpdateCheck::State::Running))
        app.updates.start(app.updateUrl, true);
}

static void drawIncomplete(App &app)
{
    heading(L("Some files are missing", "Des fichiers manquent"), ui::color::early);
    gap(4);
    std::string text = app.missingPython
                           ? std::string(L("Python 3 is not installed. Install your distribution's python3 package, then start "
                                           "the launcher again.",
                                           "Python 3 n'est pas installé. Installez le paquet python3 de votre distribution, puis "
                                           "relancez le lanceur."))
                           : std::string(L("The launcher did not find ", "Le lanceur ne trouve pas ")) + app.missingPart +
                                 L(" next to it. Unzip the whole download again, keeping its folders together.",
                                   " à côté de lui. Décompressez à nouveau tout le téléchargement, en gardant ses dossiers ensemble.");
    ui::textWrapped(text.c_str(), 19, ui::color::ink);
    ui::text(app.p.release.c_str(), 15, ui::color::inkFaint);
}

static void drawFrame(App &app)
{
    const float W = static_cast<float>(win::width()), H = static_cast<float>(win::height());
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(W, H));
    ImGui::Begin("##root", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus);
    drawHeader(app, W);
    const float gutter = S(44);
    drawTitle(gutter, S(100));

    const float cardW = std::min(W - 2 * gutter, S(1040));
    const float pad = 30;
    const float inner = cardW - 2 * S(pad);
    ImGui::SetCursorScreenPos(ImVec2(gutter, S(208)));
    ui::beginCard(cardW, pad);
    switch (app.phase)
    {
    case Phase::Incomplete:
        drawIncomplete(app);
        break;
    case Phase::Welcome:
        drawWelcome(app, inner);
        break;
    default:
        if (app.tab == Tab::Settings)
            drawSettings(app, inner);
        else if (app.tab == Tab::Languages)
            drawLanguages(app, inner);
        else if (app.tab == Tab::Textures)
            drawTextures(app, inner);
        else if (app.tab == Tab::Models)
            drawModels(app, inner);
        else if (app.tab == Tab::Maintenance)
            drawMaintenance(app, inner);
        else if (app.phase == Phase::Building)
            drawBuilding(app, inner);
        else if (app.phase == Phase::Failed)
            drawFailed(app, inner);
        else
            drawReady(app, inner);
        break;
    }
    ui::endCard();

    // The footer: the site, the version.
    ImGui::SetCursorScreenPos(ImVec2(gutter - S(2), H - S(46)));
    if (ui::button("RecompWatcher \xE2\x80\xBA##site", ImVec2(0, 0), ui::Kind::Quiet, true, 16))
        plat::open(kSiteUrl);
    ImGui::SameLine(0, S(16));
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + S(2));
    std::string ver = std::string("VP2S_Recomp ") + kVersion;
    if (*kCommit)
        ver += std::string("  \xC2\xB7  ") + std::string(kCommit).substr(0, 10);
    if (app.updates.get() == UpdateCheck::State::Available)
        ver += L("  \xC2\xB7  update available", "  \xC2\xB7  mise à jour disponible");
    ui::text(ver.c_str(), 15, ui::color::inkFaint);
    if (!app.whatsNew.empty())
    {
        ImGui::SameLine(0, S(16));
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() - S(2));
        if (ui::button(L("What's new \xE2\x80\xBA##whatsnew-footer", "Nouveautés \xE2\x80\xBA##whatsnew-footer"), ImVec2(0, 0),
                       ui::Kind::Quiet, true, 16))
            app.openWhatsNew = true;
    }
    if (app.building && app.tab != Tab::Play)
    {
        char buf[96];
        std::snprintf(buf, sizeof(buf), L("Preparing\xE2\x80\xA6 %d %%", "Préparation\xE2\x80\xA6 %d %%"), static_cast<int>(app.model.fraction() * 100));
        const float tw = ui::measure(buf, 16).x;
        ImGui::GetWindowDrawList()->AddText(ui::fonts.text, S(16), ImVec2(W - gutter - tw, H - S(42)), ui::rgba(ui::color::cross), buf);
    }

    // Esc: back to Play from the other tabs.
    if (ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId) && app.tab != Tab::Play)
        app.tab = Tab::Play;

    // Closing while the build runs: ask.
    if (app.wantQuit)
    {
        ImGui::OpenPopup("##quit");
        app.wantQuit = false;
    }
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(28), S(24)));
    ImGui::SetNextWindowPos(ImVec2(W / 2, H / 2), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    if (ImGui::BeginPopupModal("##quit", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize))
    {
        heading(L("Stop preparing and quit?", "Arrêter la préparation et quitter ?"));
        ui::text(L("It continues from there next time.", "Elle reprendra à partir de là."), 18, ui::color::inkDim);
        gap(8);
        if (ui::button(L("Keep going", "Continuer"), ImVec2(S(200), S(48)), ui::Kind::Primary))
            ImGui::CloseCurrentPopup();
        ImGui::SetItemDefaultFocus();
        ImGui::SameLine(0, S(12));
        if (ui::button(L("Stop and quit", "Arrêter et quitter"), ImVec2(S(220), S(48)), ui::Kind::Danger))
        {
            app.cancelBuild();
            app.quit = true;
        }
        ImGui::EndPopup();
    }

    // "What's new": the changelog's section for the installed version (shipped CHANGELOG.md), as plain text.
    if (app.openWhatsNew)
    {
        ImGui::OpenPopup("##whatsnew");
        app.openWhatsNew = false;
    }
    ImGui::SetNextWindowPos(ImVec2(W / 2, H / 2), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    const float popupW = std::min(W - 2 * S(40), S(820));
    ImGui::SetNextWindowSize(ImVec2(popupW, 0));
    if (ImGui::BeginPopupModal("##whatsnew", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize))
    {
        const std::string title = std::string(L("What's new in ", "Nouveautés de la version ")) + app.whatsNewVersion;
        heading(title.c_str());
        const float boxW = popupW - 2 * S(28);
        ImGui::BeginChild("##whatsnew-text", ImVec2(boxW, std::min(H - S(260), S(420))), ImGuiChildFlags_None);
        ImGui::PushTextWrapPos(boxW - S(16));
        // Lines, a bullet's indented continuation lines joined to it (the text wraps to the box instead).
        std::vector<std::string> lines;
        for (size_t at = 0; at <= app.whatsNew.size();)
        {
            size_t end = app.whatsNew.find('\n', at);
            if (end == std::string::npos)
                end = app.whatsNew.size();
            std::string line = app.whatsNew.substr(at, end - at);
            at = end + 1;
            const size_t text = line.find_first_not_of(' ');
            if (text != std::string::npos && text >= 2 && !lines.empty() && !lines.back().empty())
                lines.back() += " " + line.substr(text);
            else
                lines.push_back(text == std::string::npos ? std::string() : line);
        }
        for (std::string &line : lines)
        {
            if (line.empty())
            {
                gap(4);
                continue;
            }
            if (line.rfind("### ", 0) == 0)
            {
                gap(4);
                ui::text(plainMarkdown(line.substr(4)).c_str(), 19, ui::color::accent);
                continue;
            }
            if (line.rfind("- ", 0) == 0)
                line = "\xE2\x80\xA2 " + line.substr(2);
            ui::textWrapped(plainMarkdown(line).c_str(), 17, ui::color::ink);
        }
        ImGui::PopTextWrapPos();
        ImGui::EndChild();
        gap(8);
        if (ui::button(L("Close", "Fermer"), ImVec2(S(160), S(44)), ui::Kind::Primary) || ImGui::IsKeyPressed(ImGuiKey_Escape))
            ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
    ImGui::End();
}

// ---- the selftest ----

struct Selftest
{
    std::string iso, shots, wrong;
    std::vector<std::string> languageDiscFiles; // --language-disc
    std::string texturePack;                    // --texture-pack
    bool modelExport = false;                   // --model-export
    bool errorDemo = false, cancel = false, screensOnly = false, rebuildTest = false;
    bool failed = false;
    double playSeconds = 40, crashSeconds = 0;
    std::FILE *log = nullptr;

    struct Step
    {
        std::string name;
        std::function<bool(App &, double)> run; // (app, seconds in this step) -> done
    };
    std::vector<Step> steps;
    size_t index = 0;
    double stepStart = 0;
    double buildStart = 0;

    void say(const char *fmt, const std::string &a = "", const std::string &b = "")
    {
        if (!log)
            return;
        std::fprintf(log, "[%8.1f] ", plat::now() - t0);
        std::fprintf(log, fmt, a.c_str(), b.c_str());
        std::fputc('\n', log);
        std::fflush(log);
    }
    double t0 = 0;

    // A step that takes a screenshot once the screen has settled.
    Step shot(const std::string &name, double settle = 0.8)
    {
        return {"shot " + name, [this, name, settle, asked = false](App &app, double t) mutable
                {
                    if (t < settle)
                        return false;
                    if (!asked)
                    {
                        app.pendingShot = plat::str(plat::path(shots) / plat::path(name + ".png"));
                        asked = true;
                        return false;
                    }
                    if (!app.pendingShot.empty())
                        return false;
                    say("screenshot %s", name);
                    return true;
                }};
    }

    // --screens: the three tabs as they are now (a layout check at a --ui-scale, the update notice), then quit.
    void buildScreens()
    {
        steps.push_back({"wait for the update check", [](App &app, double t)
                         { return t > 6.0 || (app.updates.get() != UpdateCheck::State::Running && t > 0.5); }});
        steps.push_back(shot("s1-play", 0.5));
        steps.push_back({"settings", [](App &app, double) { app.tab = Tab::Settings; return true; }});
        steps.push_back(shot("s2-settings"));
        addLanguageShots("s2b-languages", "s2c-languages-discs", "s2d-languages-fr");
        addTextureSteps();
        addModelSteps();
        steps.push_back({"settings again", [](App &app, double) { app.tab = Tab::Settings; return true; }});
        steps.push_back({"maintenance", [](App &app, double) { app.tab = Tab::Maintenance; return true; }});
        steps.push_back(shot("s3-maintenance"));
        steps.push_back({"french", [](App &app, double) { g_fr = true; app.tab = Tab::Play; return true; }});
        steps.push_back(shot("s4-play-fr"));
        steps.push_back({"french maintenance", [](App &app, double) { app.tab = Tab::Maintenance; return true; }});
        steps.push_back(shot("s5-maintenance-fr"));
        steps.push_back({"what's new", [](App &app, double)
                         {
                             g_fr = false;
                             app.tab = Tab::Play;
                             app.openWhatsNew = !app.whatsNew.empty();
                             return true;
                         }});
        steps.push_back(shot("s6-whats-new"));
        steps.push_back({"quit", [this](App &app, double)
                         {
                             std::string v, page, error;
                             const auto st = app.updates.get(&v, &page, &error);
                             say("update check: state %s, %s", std::to_string(static_cast<int>(st)), v + " " + page + " " + error);
                             say("source %s, built from %s", app.sourceCommit, app.builtCommit);
                             say("screens done");
                             app.quit = true;
                             return true;
                         }});
    }

    // The Languages tab: empty, then with the discs --language-disc names (French text and Japanese voices chosen).
    void addLanguageShots(const char *empty, const char *filled, const char *french)
    {
        steps.push_back({"languages", [](App &app, double) { app.tab = Tab::Languages; app.readLanguages(); return true; }});
        steps.push_back(shot(empty));
        if (languageDiscFiles.empty())
            return;
        steps.push_back({"add the language discs", [this](App &app, double)
                         {
                             for (const std::string &file : languageDiscFiles)
                                 say("language disc %s: %s", file, app.addLanguageDisc(file, "") ? "ok" : app.languageError);
                             if (app.languageDisc("fr"))
                                 app.text = "fr";
                             if (app.languageDisc("ja"))
                                 app.voices = "ja";
                             app.saveLanguages();
                             return true;
                         }});
        // A fan translation's image (built on the USA disc) is read in the background: its list, then text in it.
        steps.push_back({"read the translations", [this](App &app, double t)
                         {
                             if (app.translating && t < 1200)
                                 return false;
                             if (app.translating)
                                 say("FAIL the translation was not read in 1200 s");
                             else if (!app.languageError.empty())
                                 say("translation: %s / %s", app.languageError, app.languageErrorDetail);
                             app.readLanguages(); // back from the file, as the game reads it
                             say("language.ini: %s", "text " + app.text + ", voices " + app.voices + ", " + std::to_string(app.languageDiscs.size()) + " discs");
                             return true;
                         }});
        steps.push_back(shot(filled));
        steps.push_back({"french languages", [](App &, double) { g_fr = true; return true; }});
        steps.push_back(shot(french));
        steps.push_back({"english", [](App &app, double) { g_fr = false; app.tab = Tab::Play; return true; }});
    }

    // The HD textures tab: empty, a file that is no pack, then --texture-pack's zip stopped, resumed, turned off and on,
    // removed and converted again (left on for the Play step).
    void addTextureSteps()
    {
        steps.push_back({"textures", [](App &app, double) { app.tab = Tab::Textures; app.readTextures(); return true; }});
        steps.push_back(shot("t1-textures"));
        if (texturePack.empty())
            return;
        auto expect = [this](App &app, bool ok, const std::string &what)
        {
            say(ok ? "textures: %s ok" : "FAIL textures: %s", what);
            if (!ok)
            {
                failed = true;
                app.quit = true;
            }
        };
        auto ini = [](App &app) { VideoConfig v; v.load(app.p.videoIni); return v.texturePack; };
        auto convert = [this, expect](const char *name, bool stopHalf)
        {
            steps.push_back({name, [this, expect, stopHalf](App &app, double t)
                             {
                                 if (t == 0.0)
                                 {
                                     app.startTextures(texturePack);
                                     expect(app, app.converting, "start " + app.textureError);
                                     return !app.converting;
                                 }
                                 if (stopHalf && app.textureTotal && app.textureDone * 3 > app.textureTotal)
                                 {
                                     app.pendingShot = plat::str(plat::path(shots) / L"t3-converting.png");
                                     return true;
                                 }
                                 if (app.converting && t < 3600)
                                     return false;
                                 expect(app, app.textureResult && app.texturesComplete && app.textureFiles > 0 && app.textureError.empty(),
                                        std::to_string(app.textureFiles) + " files, " + std::to_string(app.textureRefused) + " refused, in " +
                                            std::to_string(static_cast<int>(t)) + " s " + app.textureError + " " + app.textureDetail);
                                 return true;
                             }});
        };
        steps.push_back({"not a pack", [expect](App &app, double t)
                         {
                             if (t == 0.0)
                                 app.startTextures(app.p.videoIni);
                             if (app.converting && t < 60)
                                 return false;
                             expect(app, !app.textureError.empty() && !app.textureFiles, "a file that is no zip: " + app.textureError);
                             return true;
                         }});
        steps.push_back(shot("t2-not-a-pack"));
        convert("convert, stopped", true);
        steps.push_back({"stop", [expect](App &app, double t)
                         {
                             if (t < 0.5)
                                 return false;
                             app.stopTextures();
                             expect(app, app.textureFiles > 0 && !app.texturesComplete, "stopped at " + std::to_string(app.textureFiles) + " files");
                             return true;
                         }});
        steps.push_back(shot("t4-stopped"));
        convert("convert, resumed", false);
        steps.push_back(shot("t5-done"));
        steps.push_back({"off, on, removed", [expect, ini](App &app, double)
                         {
                             app.setTexturePack("off");
                             expect(app, ini(app) == "off", "off in video.ini");
                             app.removeTextures();
                             expect(app, !app.textureFiles && !exists(app.textureFolder()), "removed");
                             return true;
                         }});
        convert("convert again", false);
        steps.push_back({"on again", [expect, ini](App &app, double) { expect(app, ini(app).empty(), "a new pack is on"); g_fr = true; return true; }});
        steps.push_back(shot("t6-textures-fr"));
        steps.push_back({"english", [](App &app, double) { g_fr = false; app.tab = Tab::Play; return true; }});
    }

    // The 3D models tab: the list made, one model looked at and exported, a group stopped half way, no match.
    void addModelSteps()
    {
        auto expect = [this](App &app, bool ok, const std::string &what)
        {
            say(ok ? "models: %s ok" : "FAIL models: %s", what);
            if (!ok)
            {
                failed = true;
                app.quit = true;
            }
        };
        steps.push_back({"models", [](App &app, double)
                         {
                             std::error_code none;
                             fs::remove(plat::path(app.modelList()), none);
                             app.tab = Tab::Models;
                             app.readModels();
                             return true;
                         }});
        steps.push_back(shot("m1-models"));
        if (!modelExport)
            return;
        auto wait = [expect](App &app, double t, const char *what)
        {
            if (app.modelsBusy() && t < 900)
                return false;
            expect(app, app.modelResult && app.modelError.empty(), std::string(what) + " in " + std::to_string(static_cast<int>(t)) + " s " + app.modelError + " " + app.modelDetail);
            return true;
        };
        steps.push_back({"list the models", [wait](App &app, double t)
                         {
                             if (t == 0.0)
                                 app.listModels();
                             return wait(app, t, "the list");
                         }});
        steps.push_back({"select one", [expect](App &app, double t)
                         {
                             if (t == 0.0)
                             {
                                 expect(app, app.models.size() > 500, std::to_string(app.models.size()) + " models listed");
                                 app.modelGroup = "character";
                                 std::snprintf(app.modelSearch, sizeof(app.modelSearch), "alicia");
                                 const auto shown = app.modelsShown();
                                 expect(app, !shown.empty(), std::to_string(shown.size()) + " found for alicia");
                                 app.modelSelected = shown.empty() ? "" : shown[0]->name;
                             }
                             if (app.previewShown != app.modelSelected && t < 60)
                                 return false;
                             expect(app, app.previewThere, "the picture of " + app.modelSelected);
                             return true;
                         }});
        steps.push_back(shot("m2-selected"));
        steps.push_back({"export one", [wait](App &app, double t)
                         {
                             if (t == 0.0)
                                 app.exportModels({app.modelSelected});
                             return wait(app, t, "one exported");
                         }});
        steps.push_back({"french", [](App &, double) { g_fr = true; return true; }});
        steps.push_back(shot("m3-exported-fr"));
        steps.push_back({"stop half way", [this, expect](App &app, double t)
                         {
                             if (t == 0.0)
                             {
                                 g_fr = false;
                                 app.modelSearch[0] = 0;
                                 std::vector<std::string> names;
                                 for (const auto *r : app.modelsShown())
                                     names.push_back(r->name);
                                 app.exportModels(names);
                             }
                             if (app.modelsBusy() && app.modelDone < 12 && t < 300)
                                 return false;
                             app.pendingShot = plat::str(plat::path(shots) / L"m4-exporting.png");
                             expect(app, app.modelsBusy() && app.modelDone >= 12, std::to_string(app.modelDone) + " of " + std::to_string(app.modelTotal) + " when stopped");
                             return true;
                         }});
        steps.push_back({"stopped", [expect](App &app, double t)
                         {
                             if (t < 0.5)
                                 return false;
                             app.stopModels();
                             expect(app, !app.modelsBusy() && exists(app.modelFolder()), "stopped");
                             std::snprintf(app.modelSearch, sizeof(app.modelSearch), "nothing like it");
                             return true;
                         }});
        steps.push_back(shot("m5-no-match"));
        steps.push_back({"back to play", [](App &app, double) { app.modelSearch[0] = 0; app.modelGroup.clear(); app.tab = Tab::Play; return true; }});
    }

    // --rebuild-test: the game folder was built from an older release (an update unzipped over it). Play must build
    // the game again first, then start it: never the old build.
    void buildRebuildTest()
    {
        steps.push_back(shot("r1-stale", 1.0));
        steps.push_back({"play after an update", [this](App &app, double t)
                         {
                             if (t == 0.0)
                             {
                                 say("source %s, built from %s", app.sourceCommit, app.builtCommit);
                                 if (!app.codeChanged())
                                 {
                                     say("FAIL the game is not seen as built from older code");
                                     failed = true;
                                     app.quit = true;
                                     return true;
                                 }
                                 app.playOrRebuild();
                                 if (!app.building || app.gameRunning)
                                 {
                                     say("FAIL Play did not rebuild first (building %s, game running %s)",
                                         app.building ? "yes" : "no", app.gameRunning ? "yes" : "no");
                                     failed = true;
                                     app.quit = true;
                                     return true;
                                 }
                                 say("Play started the rebuild");
                                 return false;
                             }
                             if (app.building)
                                 return false;
                             if (!app.gameRunning)
                             {
                                 say("FAIL the game did not start after the rebuild (phase %s, notice: %s)",
                                     std::to_string(static_cast<int>(app.phase)), app.notice);
                                 failed = true;
                                 app.quit = true;
                                 return true;
                             }
                             say("rebuilt, then the game started; built from %s", app.builtCommit);
                             return true;
                         }});
        steps.push_back({"game exits", [this](App &app, double t)
                         {
                             if (app.gameRunning && t < 30)
                                 return false;
                             if (app.gameRunning)
                                 app.game.kill();
                             return !app.gameRunning;
                         }});
        steps.push_back(shot("r2-after", 1.0));
        steps.push_back({"quit", [this](App &app, double)
                         {
                             if (app.codeChanged())
                             {
                                 say("FAIL still seen as built from older code");
                                 failed = true;
                             }
                             say("rebuild test done");
                             app.quit = true;
                             return true;
                         }});
    }

    void build()
    {
        if (screensOnly)
        {
            buildScreens();
            return;
        }
        if (rebuildTest)
        {
            buildRebuildTest();
            return;
        }
        steps.push_back(shot("01-welcome", 1.5));
        steps.push_back({"french welcome", [](App &app, double) { g_fr = true; (void)app; return true; }});
        steps.push_back(shot("02-welcome-fr"));
        steps.push_back({"english", [](App &, double) { g_fr = false; return true; }});
        if (!wrong.empty())
        {
            steps.push_back({"check the wrong disc", [this](App &app, double t)
                             {
                                 if (t == 0.0)
                                     app.checkDisc(wrong);
                                 return t > 0.2 && !app.checking;
                             }});
            steps.push_back(shot("03-wrong-disc"));
        }
        if (errorDemo)
        {
            // A hard link to the ISO, checked, then removed before the build: vp2s_build's verify fails.
            const std::string link = plat::str(plat::path(shots) / L"vanishing-disc.iso");
            steps.push_back({"check a disc that then vanishes", [this, link](App &app, double t)
                             {
                                 if (t == 0.0)
                                 {
                                     std::error_code ec;
                                     fs::remove(plat::path(link), ec);
                                     fs::create_hard_link(plat::path(iso), plat::path(link), ec);
                                     app.checkDisc(link);
                                 }
                                 if (t < 0.2 || app.checking)
                                     return false;
                                 std::error_code ec;
                                 fs::remove(plat::path(link), ec); // the link only; the ISO stays
                                 say("disc check: %s", app.discError.empty() ? "ok" : app.discError);
                                 app.startBuild();
                                 return true;
                             }});
            steps.push_back({"wait for the error", [](App &app, double) { return !app.building; }});
            steps.push_back(shot("04-build-error"));
        }
        steps.push_back({"check the disc", [this](App &app, double t)
                         {
                             if (t == 0.0)
                                 app.checkDisc(iso);
                             if (t < 0.2 || app.checking)
                                 return false;
                             say("disc check: %s", app.discError.empty() ? "ok" : app.discError);
                             return true;
                         }});
        steps.push_back(shot("05-ready"));
        steps.push_back({"build", [this, seen = std::set<std::string>(), cancelled = false, half = false,
                                   stoppedShot = 0](App &app, double t) mutable
                         {
                             if (t == 0.0)
                             {
                                 buildStart = plat::now();
                                 app.startBuild();
                                 say("build started");
                                 return false;
                             }
                             if (!app.pendingShot.empty())
                                 return false;
                             if (stoppedShot == 1) // the stopped screen was shot: resume
                             {
                                 stoppedShot = 2;
                                 say("build resumed");
                                 app.startBuild();
                                 return false;
                             }
                             if (app.building)
                             {
                                 const int cur = app.model.current();
                                 if (cur >= 0)
                                 {
                                     const BuildStep &s = app.model.steps[cur];
                                     if (!seen.count(s.id) && plat::now() - s.startedAt > 1.0)
                                     {
                                         seen.insert(s.id);
                                         say("step %s", s.id);
                                         app.pendingShot = plat::str(plat::path(shots) / plat::path("06-build-" + std::to_string(cur + 1) + "-" + s.id + ".png"));
                                     }
                                     if (s.id == "build" && cancel && !cancelled && s.percent >= 40)
                                     {
                                         cancelled = true;
                                         say("stop at compile %s %%", std::to_string(s.percent));
                                         app.cancelBuild();
                                     }
                                     if (s.id == "build" && !half && s.percent >= 50)
                                     {
                                         half = true;
                                         app.pendingShot = plat::str(plat::path(shots) / L"07-build-half.png");
                                     }
                                 }
                                 return false;
                             }
                             if (app.phase == Phase::Ready && cancelled && stoppedShot == 0)
                             {
                                 app.pendingShot = plat::str(plat::path(shots) / L"08-stopped.png");
                                 stoppedShot = 1;
                                 return false;
                             }
                             for (const BuildStep &s : app.model.steps)
                                 say("  %s", s.id + " " + (s.state == BuildStep::State::Skipped ? std::string("skipped") : std::to_string(s.seconds) + " s"));
                             say("build ended after %s s: %s", std::to_string(plat::now() - buildStart),
                                 app.phase == Phase::Ready ? "ready" : "failed: " + app.model.errorMessage);
                             say("notice: %s (launcher.ini last_build_seconds %s)", app.notice, std::to_string(app.cfg.lastBuildSeconds));
                             if (!errorDemo && (app.phase != Phase::Ready || !app.built()))
                             {
                                 say("FAIL build did not produce a playable game");
                                 failed = true;
                                 app.quit = true;
                             }
                             return true;
                         }});
        steps.push_back(shot("09-built", 1.0));
        steps.push_back({"settings", [](App &app, double) { app.tab = Tab::Settings; return true; }});
        steps.push_back(shot("10-settings"));
        steps.push_back({"video change", [](App &app, double)
                         {
                             app.video.mode = "windowed";
                             app.video.width = 1280;
                             app.video.height = 960;
                             VideoConfig v = app.video;
                             v.save(app.p.videoIni);
                             app.video.exists = true;
                             return true;
                         }});
        steps.push_back(shot("11-settings-saved"));
        addLanguageShots("11b-languages", "11c-languages-discs", "11d-languages-fr");
        addTextureSteps();
        addModelSteps();
        steps.push_back({"maintenance", [](App &app, double) { app.tab = Tab::Maintenance; return true; }});
        steps.push_back(shot("12-maintenance"));
        steps.push_back({"french", [](App &app, double) { g_fr = true; app.tab = Tab::Play; return true; }});
        steps.push_back(shot("13-play-fr"));
        steps.push_back({"french settings", [](App &app, double) { app.tab = Tab::Settings; return true; }});
        steps.push_back(shot("14-settings-fr"));
        steps.push_back({"english", [](App &app, double) { g_fr = false; app.tab = Tab::Play; return true; }});
        steps.push_back({"play", [this](App &app, double t)
                         {
                             if (t == 0.0)
                             {
                                 captureInto("play");
                                 app.play();
                                 say("game started (pid %s)", std::to_string(app.game.pid()));
                                 if (!errorDemo && !app.gameRunning)
                                 {
                                     say("FAIL game did not start");
                                     failed = true;
                                     app.quit = true;
                                 }
                                 return false;
                             }
                             if (app.gameRunning && t >= playSeconds && t < playSeconds + 0.1)
                                 say("asking the game to close");
                             if (app.gameRunning && t >= playSeconds)
                                 app.game.requestClose(g_offscreen);
                             if (app.gameRunning && t >= playSeconds + 30)
                             {
                                 say("the game did not close: ending it");
                                 app.game.kill();
                             }
                             if (app.gameRunning)
                                 return false;
                             say("game exited, code %s, crash report: %s", std::to_string(app.gameExit), app.crashReport.empty() ? "none" : app.crashReport);
                             if (!errorDemo && app.gameExit != 0)
                                 failed = true;
                             return true;
                         }});
        steps.push_back(shot("15-after-play", 1.5));
        if (crashSeconds > 0)
        {
            steps.push_back({"crash", [this](App &app, double t)
                             {
                                 if (t == 0.0)
                                 {
                                     captureInto("crash");
                                     plat::setEnv("PS2X_TEST_CRASH", std::to_string(static_cast<int>(crashSeconds)));
                                     plat::setEnv("PS2X_NO_DIALOGS", "1");
                                     app.play();
                                     plat::setEnv("PS2X_TEST_CRASH", "");
                                     plat::setEnv("PS2X_NO_DIALOGS", "");
                                     say("game started to crash (pid %s)", std::to_string(app.game.pid()));
                                     if (!errorDemo && !app.gameRunning)
                                     {
                                         failed = true;
                                         app.quit = true;
                                         say("FAIL crash-test game did not start");
                                     }
                                     return false;
                                 }
                                 if (app.gameRunning && t > crashSeconds + 90)
                                     app.game.kill();
                                 if (app.gameRunning)
                                     return false;
                                 say("game exited, code %s, crash report: %s", std::to_string(app.gameExit), app.crashReport.empty() ? "none" : app.crashReport);
                                 if (!errorDemo && (app.gameExit == 0 || app.crashReport.empty()))
                                     failed = true;
                                 return true;
                             }});
            steps.push_back(shot("16-crash", 1.5));
        }
        steps.push_back({"quit", [this](App &app, double)
                         {
                             say("selftest done");
                             app.quit = true;
                             return true;
                         }});
    }

    // The game's window captures (PS2X_CAPTURE_WINDOW_DIR, when set) of each run in a folder of their own.
    std::string captureRoot;
    void captureInto(const char *name)
    {
        if (captureRoot.empty())
            captureRoot = plat::getEnv("PS2X_CAPTURE_WINDOW_DIR");
        if (captureRoot.empty())
            return;
        const fs::path dir = plat::path(captureRoot) / plat::path(name);
        std::error_code ec;
        fs::create_directories(dir, ec);
        plat::setEnv("PS2X_CAPTURE_WINDOW_DIR", plat::str(dir));
    }

    void tick(App &app)
    {
        if (index >= steps.size())
            return;
        const double now = plat::now();
        if (stepStart == 0)
            stepStart = now;
        const double t = now - stepStart;
        if (steps[index].run(app, t == 0 ? 0.0 : std::max(t, 1e-6)))
        {
            ++index;
            stepStart = 0;
        }
    }
};

// ---- the self-check ----

// --version / --self-check <file> [--report <path>]: no window (the release workflow runs it with no display and no
// disc). Writes the version and commit, then with --self-check: the release folder is complete (source, the kit's
// Python and manifest), CHANGELOG.md has the version's section (a release build), and the disc check of <file> (any
// file that is not a disc, e.g. zeros) runs through the kit's Python and vp2s_build.py and is refused as not a disc.
// Exit 0 when all of that holds. The report goes to --report, else to stdout (inherited handles; the exe is a GUI one).
static int selfCheck(const std::string &release, const std::string &file, const std::string &reportPath)
{
    std::string report;
    auto say = [&](const std::string &line) { report += line + "\n"; };
    say(std::string("version ") + kVersion);
    say(std::string("commit ") + (*kCommit ? kCommit : "(none)"));
    bool ok = true;
    if (!file.empty())
    {
        App app;
        app.init(release);
        say("release " + app.p.release);
        say("source version " + (app.sourceVersion.empty() ? std::string("(no release.ini)") : app.sourceVersion));
        if (!app.missingPart.empty())
        {
            say("FAIL missing " + app.missingPart);
            ok = false;
        }
        const bool released = std::strcmp(kVersion, "dev") != 0;
        say("whats_new " + std::to_string(app.whatsNew.size()) + " bytes for " + app.whatsNewVersion);
        if (released && app.whatsNew.empty())
        {
            say("FAIL CHANGELOG.md has no section for " + app.whatsNewVersion);
            ok = false;
        }
        if (released && app.sourceVersion != kVersion)
        {
            say("FAIL " + plat::str(fs::path(L"source") / L"release.ini") + " says " + app.sourceVersion + ", the launcher " + kVersion);
            ok = false;
        }
        if (app.missingPart.empty())
        {
            app.checkDisc(file);
            const double t0 = plat::now();
            while (app.checking && plat::now() - t0 < 120)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                app.pollCheck();
            }
            if (app.checking)
            {
                app.checker.kill();
                say("FAIL the disc check did not finish in 120 s");
                ok = false;
            }
            else
            {
                say("disc check: " + (app.discError.empty() ? std::string("accepted") : app.discError) + " / " +
                    app.discErrorDetail);
                // Refused as not a disc: the launcher ran the kit's Python and vp2s_build and read its answer.
                if (app.discErrorDetail.find("not an ISO9660 disc image") == std::string::npos)
                {
                    say("FAIL expected vp2s_build's \"not an ISO9660 disc image\"");
                    ok = false;
                }
            }
        }
        say(ok ? "self-check OK" : "self-check FAILED");
    }
    if (!reportPath.empty())
    {
        std::ofstream out(plat::path(reportPath), std::ios::binary);
        out << report;
    }
    else
    {
        std::fputs(report.c_str(), stdout);
        std::fflush(stdout);
    }
    return ok ? 0 : 1;
}

// ---- main ----

int main(int argc, char **argv)
{
    std::string release, selftestIso, shots, wrong;
    std::vector<std::string> languageDiscFiles;
    std::string texturePack;
    bool modelExport = false;
    bool errorDemo = false, cancel = false, screensOnly = false, rebuildTest = false;
    double playSeconds = 40, crashSeconds = 0;
    float uiScale = 0;
    std::string updateUrl, selfCheckFile, reportPath, downloadPrefix;
    bool versionOnly = false, updateNow = false;
    (void)argc;
    (void)argv;
    const std::vector<std::string> args = plat::arguments(); // UTF-8, from the wide command line
    for (size_t i = 0; i < args.size(); ++i)
    {
        const std::string &a = args[i];
        auto next = [&] { return i + 1 < args.size() ? args[++i] : std::string(); };
        if (a == "--release")
            release = next();
        else if (a == "--selftest")
            selftestIso = next();
        else if (a == "--shots")
            shots = next();
        else if (a == "--wrong")
            wrong = next();
        else if (a == "--error-demo")
            errorDemo = true;
        else if (a == "--cancel")
            cancel = true;
        else if (a == "--play-seconds")
            playSeconds = std::atof(next().c_str());
        else if (a == "--crash-seconds")
            crashSeconds = std::atof(next().c_str());
        else if (a == "--offscreen")
        {
            g_offscreen = true;
            win::setOffscreen(true);
        }
        else if (a == "--language-disc") // a test: an other release's disc image added on the Languages tab
            languageDiscFiles.push_back(next());
        else if (a == "--texture-pack") // a test: a PCSX2 texture pack converted on the HD textures tab
            texturePack = next();
        else if (a == "--model-export") // a test: models listed and exported on the 3D models tab
            modelExport = true;
        else if (a == "--screens")
            screensOnly = true;
        else if (a == "--rebuild-test") // a built game whose built_from.ini is an older release's: Play rebuilds, then plays
            rebuildTest = true;
        else if (a == "--ui-scale") // a test: the layout at another DPI scale (1.5 = Windows' 150 %)
            uiScale = static_cast<float>(std::atof(next().c_str()));
        else if (a == "--update-url") // a test: another address answering as GitHub's latest-release API
            updateUrl = next();
        else if (a == "--download-prefix") // a test: another address serving <tag>/VP2S_Recomp-<version>-bozo.zip
            downloadPrefix = next();
        else if (a == "--update-now") // a test: presses Update once the check finds a newer release
            updateNow = true;
        else if (a == "--self-check") // no window: the release folder and the disc check on a file (see selfCheck)
            selfCheckFile = next();
        else if (a == "--report")
            reportPath = next();
        else if (a == "--version")
            versionOnly = true;
    }
    if (release.empty())
        release = plat::exeDirectory();
    if (versionOnly || !selfCheckFile.empty())
        return selfCheck(release, selfCheckFile, reportPath);

    App app;
    app.init(release);

    std::string error;
    if (!win::open("VP2S Launcher", 1120, 760, uiScale, error))
    {
        plat::messageBox("VP2S Launcher", error);
        return 1;
    }
    win::setMinimumSize(static_cast<int>(980 * ui::scale), static_cast<int>(700 * ui::scale));
    ImGui::StyleColorsDark();
    ui::setup();

    // The update check at start (setting "update_check"): not for a development launcher, unless pointed somewhere.
    if (!updateUrl.empty())
        app.updateUrl = updateUrl;
    if (!downloadPrefix.empty())
        app.downloadPrefix = downloadPrefix;
    app.restartArgs = args;
    if (app.cfg.updateCheck && (std::strcmp(kVersion, "dev") != 0 || !updateUrl.empty()))
        app.updates.start(app.updateUrl, false);

    Selftest test;
    if (!selftestIso.empty())
    {
        test.iso = selftestIso;
        test.shots = shots.empty() ? plat::str(plat::path(release) / L"selftest") : shots;
        std::error_code ec;
        fs::create_directories(plat::path(test.shots), ec);
        test.wrong = wrong;
        test.errorDemo = errorDemo;
        test.cancel = cancel;
        test.playSeconds = playSeconds;
        test.crashSeconds = crashSeconds;
        test.screensOnly = screensOnly;
        test.languageDiscFiles = languageDiscFiles;
        test.texturePack = texturePack;
        test.modelExport = modelExport;
        test.rebuildTest = rebuildTest;
#ifdef _WIN32
        test.log = _wfopen((plat::path(test.shots) / L"selftest.log").c_str(), L"w");
#else
        test.log = std::fopen((plat::path(test.shots) / "selftest.log").c_str(), "w");
#endif
        test.t0 = plat::now();
        test.say("release %s, user folder %s", app.p.release, app.p.user);
        test.build();
    }

    const double t0 = plat::now();
    while (!app.quit)
    {
        if (win::pollEvents()) // the window's close button (or Alt+F4)
        {
            if (app.building)
                app.wantQuit = true;
            else if (app.updateStep != App::UpdateStep::Installing) // installing: not stopped half way
                break;
        }
        app.time = plat::now() - t0;
        app.pollCheck();
        app.pollTranslation();
        app.pollBuild();
        app.pollUpdate();
        if (updateNow && app.updateStep == App::UpdateStep::Idle)
        {
            std::string version, tag;
            if (app.updates.get(&version, nullptr, nullptr, nullptr, &tag) == UpdateCheck::State::Available)
            {
                updateNow = false;
                app.startUpdate(tag, version);
            }
        }
        app.pollTextures();
        app.pollModels();
        app.pollPreview();
        app.pollGame();
        if (!selftestIso.empty())
            test.tick(app);
        if (app.hidden)
        {
            win::idle(0.1);
            continue;
        }
        win::beginFrame();
        ui::drawBackground(app.time, app.cfg.motion);
        drawFrame(app);
        win::endFrame(app.pendingShot); // the selftest's screenshot of this frame, when asked
        app.pendingShot.clear();
    }
    app.cancelBuild();
    app.stopTextures();
    app.stopModels();
    win::close();
    if (test.log)
        std::fclose(test.log);
    const bool incomplete = !selftestIso.empty() && test.index < test.steps.size();
    return test.failed || incomplete ? 1 : 0;
}
