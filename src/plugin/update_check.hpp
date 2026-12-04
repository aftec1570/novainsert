// Update check (1.5.1, on by default, switch in SETUP): is there a newer NovaInsert release on GitHub? The logic that is not
// networking, platform-neutral and offline-testable (tests/unit/update_check_test.cpp); the one HTTPS request is made by
// fetch_latest_release (update_fetch_mac.mm: NSURLSession, update_fetch_win.cpp: WinHTTP, update_fetch_linux.cpp: libcurl,
// loaded at run time).
//
// What leaves the machine: one unauthenticated GET of api.github.com/repos/aftec1570/novainsert/releases/latest with
// "NovaInsert/<version>" as the User-Agent (no cookies, no other data; GitHub sees the IP address, as for any request). At
// most one request per 24 h across all instances (a cache file in the data folder). Any failure is silent. It runs on a
// background thread started on the main thread, never on the audio thread. With "Check for updates" off, nothing is sent.
//
// Files in the data folder (<ResourcePath>/NovaInsert/, next to devices.json), all "key=value" lines, written atomically:
//   update-cache.txt  checked=<unix seconds>, tag=<tag_name>, url=<html_url>      (last answer and when it was asked)
//   update-prefs.txt  enabled=0|1 (default 1), dismissed=<version>                (the user's choices; global, not a host parameter)
#pragma once
#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <mutex>
#include <string>
#include <thread>

namespace ni::upd
{
namespace fs = std::filesystem;

inline constexpr const char* API_URL = "https://api.github.com/repos/aftec1570/novainsert/releases/latest";
inline constexpr const char* FALLBACK_URL = "https://github.com/aftec1570/novainsert/releases/latest";
inline constexpr const char* URL_PREFIX = "https://github.com/aftec1570/novainsert";
inline constexpr double CACHE_SECONDS = 24.0 * 3600.0;      // one request per day
inline constexpr double RETRY_SECONDS = 3600.0;             // after a failed request, ask again in an hour
inline constexpr double CLAIM_SECONDS = 60.0;               // a request in flight holds the others off this long
inline constexpr std::size_t MAX_VERSION_TEXT = 16;         // the notice shows at most this many characters of the version
inline constexpr std::size_t MAX_BODY = 256 * 1024, MAX_TAG = 64, MAX_URL = 256;

// "v1.2.3", "1.2", "V2.0.1-beta": the numeric major.minor.patch (missing parts 0; text after '-' or '+' ignored). False when
// it does not start with a digit after an optional v, has an empty or non-numeric part, or a part over 9 digits.
inline bool parse_version(const std::string& s, long v[3])
{
    v[0] = v[1] = v[2] = 0;
    std::size_t i = 0;
    if (i < s.size() && (s[i] == 'v' || s[i] == 'V')) ++i;
    int part = 0; bool digits = false;
    long cur = 0; int n = 0;
    for (; i <= s.size(); ++i)
    {
        const char c = i < s.size() ? s[i] : '\0';
        if (c >= '0' && c <= '9') { cur = cur * 10 + (c - '0'); digits = true; if (++n > 9) return false; continue; }
        if (!digits) return false;
        v[part] = cur; cur = 0; n = 0; digits = false;
        if (c == '.') { if (++part > 2) return false; continue; }
        if (c == '\0' || c == '-' || c == '+') return true;
        return false;
    }
    return true;
}
// `latest` is a newer release than `current`; false if either does not parse.
inline bool version_newer(const std::string& latest, const std::string& current)
{
    long a[3], b[3];
    if (!parse_version(latest, a) || !parse_version(current, b)) return false;
    for (int i = 0; i < 3; ++i) if (a[i] != b[i]) return a[i] > b[i];
    return false;
}
// A release tag as stored: only [0-9A-Za-z.+-] (no line breaks into the cache file), and a version that parses.
inline bool valid_tag(const std::string& t)
{
    if (t.empty() || t.size() > MAX_TAG) return false;
    for (char ch : t)
    {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (!(std::isalnum(c) || c == '.' || c == '+' || c == '-')) return false;
    }
    long v[3];
    return parse_version(t, v);
}
// "1.5.2" for the notice text and the dismissed mark: the numeric part, without a leading v; empty when it does not parse.
inline std::string clean_version(const std::string& s)
{
    long v[3];
    if (!parse_version(s, v)) return std::string();
    return std::to_string(v[0]) + "." + std::to_string(v[1]) + "." + std::to_string(v[2]);
}

// The value of a top-level string member of a JSON object (nested objects and arrays are skipped: the release's author has
// an "html_url" of its own). Escapes \" \\ \/ \n \t \r \b \f are decoded; \uXXXX is stepped over in strings that are skipped
// and refused (false) inside the wanted value; strings longer than `maxlen` or control characters in the value fail. A
// minimal scanner, not a validator.
inline bool json_top_string(const std::string& body, const char* key, std::string& out, std::size_t maxlen)
{
    out.clear();
    if (body.size() > MAX_BODY) return false;
    const std::size_t n = body.size();
    int depth = 0;
    std::size_t i = 0;
    bool had_u = false;
    auto read_string = [&](std::string& s, std::size_t cap) -> bool {      // at the opening quote; leaves i after the closing one
        s.clear(); ++i; had_u = false;
        while (i < n)
        {
            const unsigned char c = static_cast<unsigned char>(body[i]);
            if (c == '"') { ++i; return true; }
            if (c < 0x20) return false;
            if (c == '\\')
            {
                if (++i >= n) return false;
                switch (body[i])
                {
                case '"': s.push_back('"'); break;      case '\\': s.push_back('\\'); break;   case '/': s.push_back('/'); break;
                case 'n': s.push_back('\n'); break;     case 't': s.push_back('\t'); break;    case 'r': s.push_back('\r'); break;
                case 'b': s.push_back('\b'); break;     case 'f': s.push_back('\f'); break;
                case 'u':
                    for (std::size_t k = 1; k <= 4; ++k) if (i + k >= n || !std::isxdigit(static_cast<unsigned char>(body[i + k]))) return false;
                    i += 4; had_u = true; s.push_back('\x01'); break;      // never equals a key, never a valid value
                default: return false;
                }
                ++i;
            }
            else { s.push_back(static_cast<char>(c)); ++i; }
            if (s.size() > cap) return false;
        }
        return false;
    };
    while (i < n)
    {
        const char c = body[i];
        if (c == '{' || c == '[') { ++depth; ++i; }
        else if (c == '}' || c == ']') { --depth; ++i; if (depth < 0) return false; }
        else if (c == '"')
        {
            std::string s;
            if (!read_string(s, MAX_BODY)) return false;             // any string (a release's long "body" text too)
            if (depth != 1 || s != key) continue;
            std::size_t j = i; while (j < n && std::isspace(static_cast<unsigned char>(body[j]))) ++j;
            if (j >= n || body[j] != ':') continue;                  // a string value that equals the key, not a key
            ++j; while (j < n && std::isspace(static_cast<unsigned char>(body[j]))) ++j;
            if (j >= n || body[j] != '"') return false;              // the member is not a string
            i = j;
            return read_string(out, maxlen) && !had_u && !out.empty();
        }
        else ++i;
    }
    return false;
}

// Only https links to this project's GitHub repository are ever opened: "https://github.com/aftec1570/novainsert" itself or
// below it ("/releases/tag/v1.5.2"), a plain path (letters, digits and . _ ~ - / + = ? & #; no "%", so no encoded dots), at
// most MAX_URL characters.
inline bool valid_release_url(const std::string& u)
{
    const std::size_t pl = std::strlen(URL_PREFIX);
    if (u.size() < pl || u.size() > MAX_URL) return false;
    for (std::size_t i = 0; i < pl; ++i) if (std::tolower(static_cast<unsigned char>(u[i])) != URL_PREFIX[i]) return false;
    if (u.size() == pl) return true;
    if (u[pl] != '/') return false;
    for (std::size_t i = pl; i < u.size(); ++i)
    {
        const unsigned char c = static_cast<unsigned char>(u[i]);
        if (!(std::isalnum(c) || (c != 0 && std::strchr("._~-/+=?&#", c)))) return false;
    }
    if (u.find("..") != std::string::npos) return false;
    return true;
}
inline std::string safe_release_url(const std::string& u) { return valid_release_url(u) ? u : std::string(FALLBACK_URL); }

// ---- files in the data folder ----
inline std::string read_text(const fs::path& path, std::size_t cap = 4096)
{
    std::string s;
    std::ifstream f(path, std::ios::binary);
    char b[512];
    while (f && s.size() < cap)
    {
        f.read(b, sizeof b);
        s.append(b, static_cast<std::size_t>(f.gcount()));
    }
    if (s.size() > cap) s.clear();
    return s;
}
// the value of "key=" in a text of lines ("" if absent); control characters never pass
inline std::string kv_get(const std::string& text, const std::string& key)
{
    std::size_t p = 0;
    while (p < text.size())
    {
        std::size_t e = text.find('\n', p); if (e == std::string::npos) e = text.size();
        std::string line = text.substr(p, e - p);
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.size() > key.size() && line.compare(0, key.size(), key) == 0 && line[key.size()] == '=')
        {
            std::string v = line.substr(key.size() + 1);
            for (char ch : v) if (static_cast<unsigned char>(ch) < 0x20) return std::string();
            return v;
        }
        p = e + 1;
    }
    return std::string();
}
// a file written whole and moved over the old one (atomic on all platforms; a failed write leaves the old file). Windows
// refuses to replace a file another process holds open (a virus scan, the indexer): the rename is retried for ~250 ms.
inline bool write_atomic(const fs::path& path, const std::string& text)
{
    static std::atomic<unsigned> seq{0};                  // a name of its own: instances and threads write at the same time
    const fs::path tmp = path.parent_path() / (path.filename().string() + ".tmp"
                         + std::to_string(std::hash<std::thread::id>()(std::this_thread::get_id()) % 1000000007u)
                         + "." + std::to_string(seq.fetch_add(1))
                         + "." + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count() % 1000000007ll));
    std::error_code ec;
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f.write(text.data(), static_cast<std::streamsize>(text.size()));
        f.flush();
        if (!f) { f.close(); fs::remove(tmp, ec); return false; }
    }
    for (int attempt = 0, waitMs = 5; ; ++attempt, waitMs = std::min(waitMs * 2, 80))
    {
        fs::rename(tmp, path, ec);
        if (!ec || attempt >= 6) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(waitMs));
    }
    if (ec) { std::error_code rm; fs::remove(tmp, rm); return false; }
    return true;
}

struct Cache { double checked = 0; std::string tag, url; };
inline fs::path cache_path(const fs::path& dir) { return dir / "update-cache.txt"; }
inline fs::path prefs_path(const fs::path& dir) { return dir / "update-prefs.txt"; }
inline std::string serialize_cache(const Cache& c)
{
    char t[64]; std::snprintf(t, sizeof t, "%.0f", c.checked);
    return std::string("checked=") + t + "\ntag=" + c.tag + "\nurl=" + c.url + "\n";
}
inline bool parse_cache(const std::string& text, Cache& c)
{
    c = Cache();
    const std::string t = kv_get(text, "checked");
    if (t.empty() || t.size() > 16) return false;
    char* end = nullptr; const double d = std::strtod(t.c_str(), &end);
    if (!end || *end || !(d >= 0)) return false;
    c.checked = d;
    c.tag = kv_get(text, "tag"); c.url = kv_get(text, "url");
    if (c.url.size() > MAX_URL || (!c.tag.empty() && !valid_tag(c.tag))) { c = Cache(); return false; }
    return true;
}
// a cache entry younger than a day answers without a request (a time in the future, a clock set back, does not)
inline bool cache_fresh(const Cache& c, double now) { return now >= c.checked && now - c.checked < CACHE_SECONDS; }

// ---- the user's choices (global, in the data folder) ----
// Bumped by every write of the prefs in this process: an open editor of another instance reloads them when it changes.
inline std::atomic<std::uint32_t> prefs_generation{0};
inline bool prefs_enabled(const fs::path& dir) { return kv_get(read_text(prefs_path(dir)), "enabled") != "0"; }
inline std::string prefs_dismissed(const fs::path& dir) { return clean_version(kv_get(read_text(prefs_path(dir)), "dismissed")); }
inline bool prefs_write(const fs::path& dir, bool enabled, const std::string& dismissed)
{
    std::error_code ec;
    fs::create_directories(dir, ec);
    const bool ok = write_atomic(prefs_path(dir), std::string("enabled=") + (enabled ? "1" : "0") + "\ndismissed=" + dismissed + "\n");
    prefs_generation.fetch_add(1);
    return ok;
}
inline bool set_prefs_enabled(const fs::path& dir, bool on) { return prefs_write(dir, on, prefs_dismissed(dir)); }
inline bool set_prefs_dismissed(const fs::path& dir, const std::string& version) { return prefs_write(dir, prefs_enabled(dir), clean_version(version)); }

// ---- one check ----
// A running request can be called off from another thread (the plug-in is destroyed, the check is switched off): cancel()
// sets the flag and calls the abort the request has registered (closing its connection), which makes the blocking fetch return.
struct Cancel
{
    std::atomic<bool> flag{false};
    std::mutex m; std::function<void()> abort_fn;
    bool cancelled() const { return flag.load(); }
    void set_abort(std::function<void()> f)
    {
        { std::lock_guard<std::mutex> l(m); abort_fn = std::move(f); }
        if (flag.load()) call_abort();                      // cancelled before the request had registered
    }
    void clear_abort() { std::lock_guard<std::mutex> l(m); abort_fn = nullptr; }
    void cancel() { flag.store(true); call_abort(); }
    void reset() { flag.store(false); }
private:
    void call_abort() { std::lock_guard<std::mutex> l(m); if (abort_fn) abort_fn(); }
};
// A request that never answers (NI_UPDATE_CHECK=hang, for the tests): returns false when cancelled or after `seconds`.
inline bool hang_until_cancelled(Cancel* c, double seconds)
{
    std::mutex m; std::condition_variable cv; bool woken = false;
    if (c) c->set_abort([&] { std::lock_guard<std::mutex> l(m); woken = true; cv.notify_all(); });
    {
        std::unique_lock<std::mutex> l(m);
        cv.wait_for(l, std::chrono::milliseconds(static_cast<long long>(seconds * 1000)), [&] { return woken; });
    }
    if (c) c->clear_abort();
    return false;
}
struct Result { bool known = false; std::string tag, url; bool requested = false; };   // known: an answer (fresh or cached)
using Fetch = std::function<bool(std::string& body)>;
// The answer for `now` (unix seconds): the cache when it is fresh, else one request through `fetch` (its body is read with
// the limits above); a good answer is cached, a failure only moves the next try to an hour from now and leaves the old
// answer in place. Nothing is reported on a failure. Any thread; the data folder must exist or is created.
inline Result check(const fs::path& dir, double now, const Fetch& fetch, const Cancel* cancel = nullptr)
{
    Result r; Cache c;
    const bool have = parse_cache(read_text(cache_path(dir)), c);
    if (have && cache_fresh(c, now)) { r.known = !c.tag.empty(); r.tag = c.tag; r.url = c.url; return r; }
    if (cancel && cancel->cancelled()) return r;
    r.requested = true;
    { std::error_code ec; fs::create_directories(dir, ec); }
    {   // a claim: the others see a check in flight and wait (the old answer stays, the next try is CLAIM_SECONDS away)
        Cache claim = have ? c : Cache();
        claim.checked = now - (CACHE_SECONDS - CLAIM_SECONDS);
        write_atomic(cache_path(dir), serialize_cache(claim));
    }
    std::string body, tag, url;
    const bool fetched = fetch && fetch(body);
    if (cancel && cancel->cancelled()) { r.requested = false; return r; }   // called off: nothing is cached, nothing shown
    if (fetched && json_top_string(body, "tag_name", tag, MAX_TAG) && valid_tag(tag)
        && json_top_string(body, "html_url", url, MAX_URL))
    {
        c.checked = now; c.tag = tag; c.url = safe_release_url(url);
    }
    else
    {
        if (!have) c = Cache();
        c.checked = now - (CACHE_SECONDS - RETRY_SECONDS);
    }
    write_atomic(cache_path(dir), serialize_cache(c));
    r.known = !c.tag.empty(); r.tag = c.tag; r.url = c.url;
    return r;
}

// What the cache holds when it is fresh, with no request and no file written (NI_UPDATE_CHECK=0: the tests and diagnostics).
inline Result cached(const fs::path& dir, double now)
{
    Result r; Cache c;
    if (parse_cache(read_text(cache_path(dir)), c) && cache_fresh(c, now)) { r.known = !c.tag.empty(); r.tag = c.tag; r.url = c.url; }
    return r;
}

// The notice for an answer: a release newer than the running one and not dismissed. `version` is "1.5.2" (no v).
struct Notice { bool show = false; std::string version, url; };
inline Notice notice_for(const Result& r, const std::string& running, const std::string& dismissed)
{
    Notice n;
    if (!r.known || !version_newer(r.tag, running)) return n;
    n.version = clean_version(r.tag);
    if (n.version.empty() || n.version.size() > MAX_VERSION_TEXT || n.version == clean_version(dismissed)) return n;
    n.url = safe_release_url(r.url);
    n.show = true;
    return n;
}
inline double unix_now() { return static_cast<double>(std::time(nullptr)); }

// The request itself (update_fetch_mac.mm, update_fetch_win.cpp, update_fetch_linux.cpp): GET API_URL, Accept
// application/vnd.github+json, User-Agent "NovaInsert/<version>", about 5 s timeout, no cookies, no credentials, no
// redirects; the body (at most MAX_BODY bytes) of a 200 answer. False on anything else (on Linux also: libcurl not
// installed). Blocks; call it on a background thread.
// `cancel` (may be null) lets another thread abort it: the request registers an abort that closes its connection.
bool fetch_latest_release(const char* plugin_version, std::string& body, Cancel* cancel = nullptr);

} // namespace ni::upd
