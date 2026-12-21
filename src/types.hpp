#pragma once
// types.hpp - shared data types for the osu! Beatmap Downloader (Win32 C++ port).
//
// Mirrors the Python definitions:
//   - downloader.py: DownloadConfig, MIRRORS, get_mirror_urls()
//   - gui.py / settings.json: the persisted settings dict, theme palettes
//
// Header-only: every free function/variable is `inline`, no types.cpp needed.
//
// NOTE: all types live in namespace `osudl`. The legacy skeleton
// (http_client.hpp) still declares global `HttpOptions` / `HttpResponse` with
// a different layout, so a namespace keeps both headers includable in one TU.

#include <algorithm>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace osudl {

// ---------------------------------------------------------------------------
// HTTP
// ---------------------------------------------------------------------------

struct HttpOptions {
    std::string proxy;   // "http://127.0.0.1:7890", "socks5://127.0.0.1:1080" or empty = direct
    int timeout = 30;    // seconds per request
    int retries = 3;     // retry attempts on 429 / 5xx / network errors
};

struct HttpResponse {
    int status = 0;                              // HTTP status code; 0 = transport error
    std::string body;                            // response payload bytes
    std::string error;                           // transport error text, empty on success
    std::map<std::string, std::string> headers;  // header name -> value
};

// ---------------------------------------------------------------------------
// Download result
// ---------------------------------------------------------------------------

struct DownloadResult {
    bool ok = false;
    std::string reason;  // human-readable status or failure reason
    std::string file;    // path to the saved .osz, empty on failure
};

// ---------------------------------------------------------------------------
// Mirrors
// ---------------------------------------------------------------------------

enum class MirrorMode { Direct, Nerinyan, Catboy, BeatConnect };

// URL templates per mirror; "{id}" is replaced with the beatmapset ID.
// A mirror may hold several fallback URLs (vector), same shape as downloader.py.
inline const std::map<std::string, std::vector<std::string>> MIRRORS = {
    {"direct",      {"https://osu.direct/api/d/{id}"}},
    {"nerinyan",    {"https://api.nerinyan.moe/d/{id}"}},
    {"catboy",      {"https://catboy.best/d/{id}"}},
    {"beatconnect", {"https://beatconnect.io/b/{id}"}},
};

// Fallback order after the priority mirror (matches Python dict order).
inline const std::vector<std::string> MIRROR_ORDER = {
    "direct", "nerinyan", "catboy", "beatconnect",
};

inline std::string mirror_name(MirrorMode mode) {
    switch (mode) {
    case MirrorMode::Nerinyan:    return "nerinyan";
    case MirrorMode::Catboy:      return "catboy";
    case MirrorMode::BeatConnect: return "beatconnect";
    case MirrorMode::Direct:
    default:                      return "direct";
    }
}

inline MirrorMode mirror_from_name(const std::string& name) {
    if (name == "nerinyan")    return MirrorMode::Nerinyan;
    if (name == "catboy")      return MirrorMode::Catboy;
    if (name == "beatconnect") return MirrorMode::BeatConnect;
    return MirrorMode::Direct;
}

// Ordered list of mirror URLs for a beatmapset:
// priority mirror first, then every other mirror, duplicates removed.
inline std::vector<std::string> get_mirror_urls(int id, const std::string& priority = "direct") {
    std::vector<std::string> urls;
    const std::string sid = std::to_string(id);

    auto add = [&](const std::string& name) {
        auto it = MIRRORS.find(name);
        if (it == MIRRORS.end()) return;
        for (const std::string& tmpl : it->second) {
            std::string url = tmpl;
            for (std::size_t pos = 0; (pos = url.find("{id}", pos)) != std::string::npos; pos += sid.size())
                url.replace(pos, 4, sid);
            if (std::find(urls.begin(), urls.end(), url) == urls.end())
                urls.push_back(url);
        }
    };

    add(priority);
    for (const std::string& name : MIRROR_ORDER)
        if (name != priority) add(name);
    return urls;
}

inline std::vector<std::string> get_mirror_urls(int id, MirrorMode priority) {
    return get_mirror_urls(id, mirror_name(priority));
}

// ---------------------------------------------------------------------------
// Settings (settings.json)
// ---------------------------------------------------------------------------

// Default palette for custom_colors (gui.py PRESETS["light"]).
inline const std::map<std::string, std::string> DEFAULT_CUSTOM_COLORS = {
    {"accent", "#FF66AA"},
    {"accent_dark", "#E5508F"},
    {"accent_soft", "#FFE6F0"},
    {"accent_soft_hover", "#FFD3E5"},
    {"bg", "#FFFFFF"},
    {"card", "#FFFFFF"},
    {"input", "#FFF8FB"},
    {"border", "#F2D6E2"},
    {"text", "#333333"},
    {"muted", "#8A8A8A"},
    {"disabled_bg", "#EAEAEA"},
    {"disabled_fg", "#A0A0A0"},
    {"ok", "#22C55E"},
    {"err", "#EF4444"},
    {"log_bg", "#1E1E1E"},
    {"log_fg", "#E6E6E6"},
    {"slider_track", "#F2D6E2"},
    {"slider_thumb", "#FFFFFF"},
};

// Keys editable in the Appearance dialog (gui.py EDITABLE_COLOR_KEYS).
inline const std::vector<std::string> EDITABLE_COLOR_KEYS = {
    "accent", "accent_dark", "accent_soft", "bg", "card", "input",
    "border", "text", "muted", "log_bg", "slider_track", "slider_thumb",
};

struct Settings {
    std::string theme = "light";  // "light" | "dark" | "custom"
    std::map<std::string, std::string> custom_colors = DEFAULT_CUSTOM_COLORS;  // "#RRGGBB" values
    std::string bg_image;   // path to the background image, empty = none
    double bg_dim = 0.35;   // 0.0 .. 0.9
    double bg_blur = 0.0;   // 0 .. 30 px
    std::string output_dir = "downloads";
    std::string proxy;
    std::string mirror = "direct";  // "direct" | "nerinyan" | "catboy" | "beatconnect"
    std::string quick_urls;
    bool open_folder = false;
    std::string links_file;
    std::string collector_ids;
};

// ---------------------------------------------------------------------------
// Download config (downloader.py DownloadConfig)
// ---------------------------------------------------------------------------

struct DownloadConfig {
    std::string output_dir = "downloads";
    std::string proxy;                       // empty = direct connection
    int timeout = 30;                        // seconds
    int retries = 3;
    std::size_t chunk_size = 65536;          // read size in bytes
    bool verify_ssl = true;                  // Python: verify
    MirrorMode mirror_priority = MirrorMode::Direct;
};

}  // namespace osudl
