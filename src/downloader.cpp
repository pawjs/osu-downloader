#include "downloader.hpp"
#include <windows.h>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <ctime>
#include <cwchar>
#include <algorithm>
#include <cctype>

namespace {

std::wstring nowStamp() {
    std::time_t t = std::time(nullptr);
    std::tm tmv{};
    localtime_s(&tmv, &t);
    wchar_t buf[64];
    std::wcsftime(buf, 64, L"%Y-%m-%d %H:%M:%S", &tmv);
    return buf;
}

// Parse a JSON integer value starting at s[pos] (skips spaces).
bool parseNumberAt(const std::string& s, size_t pos, long long& out) {
    while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\r' || s[pos] == '\n')) ++pos;
    if (pos >= s.size() || !(s[pos] == '-' || (s[pos] >= '0' && s[pos] <= '9'))) return false;
    bool neg = false;
    if (s[pos] == '-') { neg = true; ++pos; }
    long long v = 0; bool any = false;
    while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9') { v = v * 10 + (s[pos] - '0'); ++pos; any = true; }
    if (!any) return false;
    out = neg ? -v : v;
    return true;
}

// Extract beatmapset IDs from an osu!collector collection JSON.
// The collection JSON looks like:
//   {"id":2527,...,"beatmapsets":[{"id":1834,"beatmaps":[...]},...], ...}
// We walk the "beatmapsets" array and read the first "id" of each element.
std::vector<int> parseCollectionIds(const std::string& body) {
    std::vector<int> ids;
    size_t key = body.find("\"beatmapsets\"");
    if (key == std::string::npos) return ids;

    size_t arr = body.find('[', key);
    if (arr == std::string::npos) return ids;

    int depth = 0;
    bool elementStarted = false;
    size_t elementPos = 0;

    for (size_t i = arr; i < body.size(); ++i) {
        char c = body[i];
        if (c == '[') { ++depth; continue; }
        if (c == ']') {
            --depth;
            if (depth == 0) break;  // end of beatmapsets array
            continue;
        }
        if (c == '{') {
            ++depth;
            // First object inside the array (depth becomes 2) is a beatmapset element.
            if (depth == 2 && !elementStarted) {
                elementStarted = true;
                elementPos = i;
            }
            continue;
        }
        if (c == '}') {
            --depth;
            if (depth == 1) {
                elementStarted = false;
            }
            continue;
        }
        if (depth == 2 && elementStarted && c == '"') {
            // Look for the first "id" key of this element object.
            const std::string needle = "\"id\"";
            if (body.compare(i, needle.size(), needle) == 0) {
                size_t colon = body.find(':', i + needle.size());
                if (colon != std::string::npos) {
                    long long v = 0;
                    if (parseNumberAt(body, colon + 1, v) && v > 0 && v < 100000000LL) {
                        ids.push_back((int)v);
                    }
                }
                elementStarted = false;  // only the first "id" of each element
            }
        }
    }
    return ids;
}

}  // namespace

void Downloader::log(const std::wstring& s) const {
    std::wstring line = L"[" + nowStamp() + L"] " + s + L"\n";
    std::wstring path = (fs::path(L"logs") / L"downloader.log").wstring();
    std::wofstream f(path.c_str(), std::ios::app);
    if (f) f << line;
}

std::vector<std::wstring> Downloader::urls(int id) const {
    std::vector<std::wstring> result;
    const std::wstring sid = std::to_wstring(id);

    // osu.direct is the verified working mirror (no VPN/bot detection).
    if (opt_.mirror == L"auto" || opt_.mirror == L"direct")
        result.push_back(L"https://osu.direct/api/d/" + sid);
    if (opt_.mirror == L"auto" || opt_.mirror == L"nerinyan")
        result.push_back(L"https://api.nerinyan.moe/d/" + sid);
    if (opt_.mirror == L"auto" || opt_.mirror == L"catboy")
        result.push_back(L"https://catboy.best/d/" + sid);
    if (opt_.mirror == L"auto" || opt_.mirror == L"beatconnect")
        result.push_back(L"https://beatconnect.io/b/" + sid);

    return result;
}

bool Downloader::download(int setId, std::wstring& message, std::function<void(int)> progress) {
    const fs::path file = opt_.folder / (std::to_wstring(setId) + L".osz");
    const fs::path part = file.wstring() + L".part";

    for (const auto& url : urls(setId)) {
        log(L"[" + std::to_wstring(setId) + L"] trying " + url);
        HttpClient client(opt_.http);
        HttpResponse resp = client.get(url);

        if (resp.status == 200 && !resp.body.empty()) {
            // Reject HTML / JSON error payloads served with HTTP 200.
            const bool looksZip = resp.body.size() >= 4 && resp.body[0] == 'P' && resp.body[1] == 'K';
            if (!looksZip) {
                message = L"Response is not a ZIP (blocked/error payload) from " + url;
                log(L"[" + std::to_wstring(setId) + L"] " + message);
                continue;
            }

            {
                std::ofstream f(part, std::ios::binary | std::ios::trunc);
                if (!f) {
                    message = L"Cannot write " + part.wstring();
                    log(message);
                    continue;
                }
                f.write(reinterpret_cast<const char*>(resp.body.data()),
                        static_cast<std::streamsize>(resp.body.size()));
            }

            ValidationResult v = validateOsz(part.wstring());
            if (v.ok) {
                std::error_code ec;
                fs::rename(part, file, ec);
                if (ec) {
                    message = L"Cannot rename temp file: " + std::wstring(ec.message().begin(), ec.message().end());
                    log(message);
                    fs::remove(part);
                    continue;
                }
                message = L"Downloaded " + std::to_wstring(setId) + L" (" + std::to_wstring(resp.body.size()) + L" bytes)";
                log(L"[" + std::to_wstring(setId) + L"] OK - " + std::wstring(v.reason.begin(), v.reason.end()));
                if (progress) progress(100);
                return true;
            }

            message = L"Invalid OSZ: " + std::wstring(v.reason.begin(), v.reason.end());
            log(L"[" + std::to_wstring(setId) + L"] " + message + L" (from " + url + L")");
            std::error_code ec;
            fs::remove(part, ec);
        } else if (resp.status == 429) {
            message = L"Rate limited by " + url + L", retrying later";
            log(message);
            Sleep(1500);
        } else {
            message = L"HTTP " + std::to_wstring(resp.status) + L" from " + url;
            log(L"[" + std::to_wstring(setId) + L"] " + message);
        }
    }

    message = L"All mirrors failed for " + std::to_wstring(setId);
    log(message);
    return false;
}

std::vector<int> Downloader::collection(int id, std::wstring& diagnostic) {
    std::vector<int> result;
    const std::wstring url = L"https://osucollector.com/api/collections/" + std::to_wstring(id);

    log(L"Fetching osu!collector collection " + std::to_wstring(id));
    HttpClient client(opt_.http);
    HttpResponse resp = client.get(url);

    if (resp.status != 200) {
        diagnostic = L"Cannot fetch collection " + std::to_wstring(id) +
                     L" (HTTP " + std::to_wstring(resp.status) + L")";
        log(diagnostic);
        return result;
    }

    std::string body(resp.body.begin(), resp.body.end());
    result = parseCollectionIds(body);

    diagnostic = L"Collection " + std::to_wstring(id) + L": " +
                 std::to_wstring(result.size()) + L" beatmapsets";
    log(diagnostic);
    return result;
}

bool Downloader::diagnostic(int setId, const std::vector<int>& collectionIds, std::wstring& out) {
    std::wostringstream o;
    o << L"Diagnostic report\n"
      << L"Set ID: " << setId << L"\n"
      << L"Collections loaded: " << collectionIds.size() << L"\n"
      << L"Mirror mode: " << opt_.mirror << L"\n"
      << L"Output folder: " << opt_.folder.wstring() << L"\n";

    HttpClient client(opt_.http);
    for (const auto& url : urls(setId)) {
        HttpResponse resp = client.get(url);
        o << L"\nURL: " << url << L"\n"
          << L"Status: " << resp.status << L"\n"
          << L"Bytes: " << resp.body.size() << L"\n";
        if (!resp.error.empty()) o << L"Error: " << resp.error << L"\n";
    }

    out = o.str();
    return true;
}
