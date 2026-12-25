#include "config.h"
#include "platform.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace
{
    std::string trim(const std::string &text)
    {
        const size_t first = text.find_first_not_of(" \t\r");
        if (first == std::string::npos)
            return {};
        return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
    }

    // name = value lines; '#' starts a comment, [sections] are ignored (as the runner reads video.ini).
    bool readIni(const std::string &file, std::map<std::string, std::string> &out, bool hashComments)
    {
        std::ifstream in(plat::path(file));
        if (!in)
            return false;
        std::string line;
        while (std::getline(in, line))
        {
            if (hashComments)
                line = line.substr(0, line.find('#'));
            line = trim(line);
            const size_t equal = line.find('=');
            if (line.empty() || line.front() == '[' || line.front() == '#' || line.front() == ';' || equal == std::string::npos)
                continue;
            out[trim(line.substr(0, equal))] = trim(line.substr(equal + 1));
        }
        return true;
    }

    bool writeAtomically(const std::string &file, const std::string &text)
    {
        const std::string tmp = file + ".tmp";
        {
            std::ofstream out(plat::path(tmp), std::ios::binary | std::ios::trunc);
            if (!out)
                return false;
            out << text;
            if (!out)
                return false;
        }
        std::error_code ec;
        std::filesystem::rename(plat::path(tmp), plat::path(file), ec);
        return !ec;
    }
}

bool LauncherConfig::load(const std::string &file)
{
    std::map<std::string, std::string> v;
    if (!readIni(file, v, false))
        return false;
    disc = v["disc"];
    language = v["language"];
    motion = v.count("motion") ? v["motion"] != "0" : true;
    buildPending = v["build_pending"] == "1";
    built = v["built"] == "1";
    lastBuildSeconds = std::atof(v["last_build_seconds"].c_str());
    pendingSeconds = std::atof(v["pending_build_seconds"].c_str());
    updateCheck = v.count("update_check") ? v["update_check"] != "0" : true;
    return true;
}

bool LauncherConfig::save(const std::string &file) const
{
    char seconds[32];
    std::snprintf(seconds, sizeof(seconds), "%.0f", lastBuildSeconds);
    std::string text = "# VP2S Launcher's settings (the launcher writes this file).\n[launcher]\n";
    text += "disc = " + disc + "\n";
    text += "language = " + language + "\n";
    text += std::string("motion = ") + (motion ? "1" : "0") + "\n";
    text += std::string("build_pending = ") + (buildPending ? "1" : "0") + "\n";
    text += std::string("built = ") + (built ? "1" : "0") + "\n";
    text += std::string("last_build_seconds = ") + seconds + "\n";
    std::snprintf(seconds, sizeof(seconds), "%.0f", pendingSeconds);
    text += std::string("pending_build_seconds = ") + seconds + "\n";
    text += std::string("update_check = ") + (updateCheck ? "1" : "0") + "\n";
    return writeAtomically(file, text);
}

bool VideoConfig::load(const std::string &file)
{
    std::map<std::string, std::string> v;
    exists = readIni(file, v, true);
    if (!exists)
        return false;
    int w = 0, h = 0;
    if (std::sscanf(v["size"].c_str(), "%dx%d", &w, &h) == 2 && w >= 160 && h >= 120)
    {
        width = w;
        height = h;
    }
    if (v["mode"] == "windowed" || v["mode"] == "fullscreen" || v["mode"] == "borderless")
        mode = v["mode"];
    if (!v["render_scale"].empty())
        renderScale = v["render_scale"];
    if (!v["gs_scale"].empty())
        gsScale = std::clamp(std::atoi(v["gs_scale"].c_str()), 1, 4);
    if (!v["frame_rate"].empty()) frameRate = v["frame_rate"];
    texturePack = v["texture_pack"];
    return true;
}

bool VideoConfig::save(const std::string &file) const
{
    // Only the launcher's keys change, in place: the rest of the game's file (anti-aliasing, widescreen, texture
    // smoothing... and its comments) stays as the game wrote it. A file without them gets them appended to [video].
    const std::pair<std::string, std::string> keys[] = {
        {"size", std::to_string(width) + "x" + std::to_string(height)},
        {"mode", mode},
        {"render_scale", renderScale},
        {"gs_scale", std::to_string(gsScale)},
        {"frame_rate", frameRate},
        {"texture_pack", texturePack},
    };
    std::string text;
    if (std::ifstream in{plat::path(file), std::ios::binary})
        text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    if (text.empty())
        text = "# The window (the game's settings, F2 > Video, write this file too).\n\n[video]\n";
    std::vector<std::string> lines;
    for (size_t at = 0; at <= text.size();)
    {
        const size_t end = text.find('\n', at);
        lines.push_back(text.substr(at, end == std::string::npos ? std::string::npos : end - at));
        if (end == std::string::npos)
            break;
        at = end + 1;
    }
    if (!lines.empty() && lines.back().empty())
        lines.pop_back();
    bool done[6] = {};
    done[5] = texturePack.empty(); // unset: no line added (one that is there is emptied)
    size_t videoEnd = lines.size(), videoAt = lines.size();
    bool inVideo = false;
    for (size_t i = 0; i < lines.size(); ++i)
    {
        std::string l = lines[i];
        if (!l.empty() && l.back() == '\r')
            l.pop_back();
        const size_t first = l.find_first_not_of(" \t");
        if (first != std::string::npos && l[first] == '[')
        {
            if (inVideo && videoEnd == lines.size())
                videoEnd = i;
            inVideo = l.compare(first, 7, "[video]") == 0;
            if (inVideo)
                videoAt = i;
            continue;
        }
        if (!inVideo || first == std::string::npos || l[first] == '#' || l[first] == ';')
            continue;
        const size_t eq = l.find('=');
        if (eq == std::string::npos)
            continue;
        std::string key = l.substr(first, eq - first);
        while (!key.empty() && (key.back() == ' ' || key.back() == '\t'))
            key.pop_back();
        for (int k = 0; k < 6; ++k)
            if (key == keys[k].first)
            {
                lines[i] = keys[k].first + " = " + keys[k].second;
                done[k] = true;
            }
    }
    if (videoAt == lines.size())
    {
        lines.push_back("[video]");
        videoEnd = lines.size();
    }
    std::vector<std::string> added;
    for (int k = 0; k < 6; ++k)
        if (!done[k])
            added.push_back(keys[k].first + " = " + keys[k].second);
    lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(std::min(videoEnd, lines.size())), added.begin(), added.end());
    std::string out;
    for (const std::string &l : lines)
        out += l + "\n";
    return writeAtomically(file, out);
}

std::vector<std::pair<int, int>> offeredResolutions(int monitorWidth, int monitorHeight)
{
    static const std::pair<int, int> kCommon[] = {
        {640, 480}, {800, 600}, {1024, 768}, {1280, 960}, {1440, 1080}, {1600, 1200}, {1920, 1440}, {2880, 2160}, // 4:3
        {1280, 720}, {1366, 768}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3200, 1800}, {3840, 2160},           // 16:9
    };
    std::vector<std::pair<int, int>> sizes;
    for (const auto &size : kCommon)
        if (monitorWidth <= 0 || (size.first <= monitorWidth && size.second <= monitorHeight))
            sizes.push_back(size);
    if (monitorWidth > 0)
        sizes.emplace_back(monitorWidth, monitorHeight);
    std::sort(sizes.begin(), sizes.end());
    sizes.erase(std::unique(sizes.begin(), sizes.end()), sizes.end());
    return sizes;
}
