// Offline tests of the update check's logic (src/plugin/update_check.hpp): version compare, JSON fields, URL validation, the
// cache (expiry, atomic file, failure back-off), the prefs, the notice, cancel. No network: the request is a function the
// test gives. Ported from Nova70's update_check_test.cpp.
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <thread>
#include "plugin/update_check.hpp"

using namespace ni::upd;
namespace fs = std::filesystem;

namespace
{
std::string fmt(const char* f, ...)
{
    char b[512];
    va_list a; va_start(a, f); std::vsnprintf(b, sizeof b, f, a); va_end(a);
    return b;
}
}
// a check with the message the Nova70 tests carried (the message shows when it fails)
#define NCHECK(c, ...) do { INFO(fmt(__VA_ARGS__)); CHECK((c)); } while (0)

namespace
{
// a trimmed copy of what api.github.com answers for a release: the author has an html_url of its own, the body is long
// and holds quotes, the assets are an array of objects with names
const char *SAMPLE =
    "{\"url\":\"https://api.github.com/repos/aftec1570/novainsert/releases/1\",\"html_url\":\"https://github.com/aftec1570/novainsert/releases/tag/v1.0.2\","
    "\"id\":1,\"author\":{\"login\":\"aftec1570\",\"html_url\":\"https://github.com/aftec1570\",\"tag_name\":\"nested\"},"
    "\"tag_name\":\"v1.0.2\",\"name\":\"Nova70 1.0.2\",\"draft\":false,\"body\":\"Fixes \\\"things\\\"\\r\\n- one\\n- two \\\\ done\","
    "\"assets\":[{\"name\":\"a.zip\",\"html_url\":\"x\",\"tag_name\":\"wrong\"}],\"prerelease\":false}";
size_t count_files(const fs::path& dir) { size_t n = 0; for (const auto& e : fs::directory_iterator(dir)) { (void) e; ++n; } return n; }
fs::path fresh(const fs::path& dir)   // an empty case folder
{
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    return dir;
}
fs::path testBase() { return fs::temp_directory_path() / "novainsert-update-check"; }
}

TEST_CASE("update check: versions, JSON fields and release URLs")
{
    // ---- versions ----
    NCHECK(version_newer("v1.0.2", "1.0.1") && version_newer("1.1.0", "1.0.9") && version_newer("2.0.0", "1.9.9"), "newer by patch, minor, major");
    NCHECK(!version_newer("v1.0.1", "1.0.1") && !version_newer("1.0.0", "1.0.1") && !version_newer("0.9.9", "1.0.0"), "equal or older is not newer");
    NCHECK(version_newer("1.10.0", "1.9.0") && !version_newer("1.9.0", "1.10.0"), "numeric, not text, compare");
    NCHECK(version_newer("v1.0.2-beta", "1.0.1") && !version_newer("1.0.1+build5", "1.0.1"), "suffixes after - or + are ignored");
    NCHECK(version_newer("1.1", "1.0.9") && !version_newer("1", "1.0.0"), "missing parts are 0");
    NCHECK(!version_newer("latest", "1.0.0") && !version_newer("", "1.0.0") && !version_newer("v", "1.0.0") && !version_newer("1..2", "1.0.0")
          && !version_newer("1.0.0.1", "1.0.0") && !version_newer("1.x", "1.0.0") && !version_newer("99999999999.0.0", "1.0.0") && !version_newer("1.0.2", "junk"),
          "text that is not a version is never newer");
    NCHECK(clean_version("v1.0.2-beta") == "1.0.2" && clean_version("V2") == "2.0.0" && clean_version("x").empty(), "clean_version");

    // ---- JSON ----
    std::string v;
    NCHECK(json_top_string(SAMPLE, "tag_name", v, MAX_TAG) && v == "v1.0.2", "tag_name is the top-level one, not the nested ones (got '%s')", v.c_str());
    NCHECK(json_top_string(SAMPLE, "html_url", v, MAX_URL) && v == "https://github.com/aftec1570/novainsert/releases/tag/v1.0.2", "html_url is the release's (got '%s')", v.c_str());
    NCHECK(json_top_string(SAMPLE, "body", v, 4096) && v == "Fixes \"things\"\r\n- one\n- two \\ done", "escapes are decoded (got '%s')", v.c_str());
    NCHECK(!json_top_string(SAMPLE, "login", v, 64), "a nested member is not found");
    NCHECK(!json_top_string(SAMPLE, "draft", v, 64), "a member that is not a string is not read");
    NCHECK(!json_top_string("{\"tag_name\":\"v1.0.2\"", "missing", v, 64), "a missing member");
    NCHECK(!json_top_string("{\"tag_name\":\"abcdefghij\"}", "tag_name", v, 5), "a value over the length limit fails");
    NCHECK(!json_top_string("{\"tag_name\":\"v1\\u0030\"}", "tag_name", v, 64), "\\u escapes are refused");
    NCHECK(!json_top_string("{\"tag_name\":\"unterminated", "tag_name", v, 64) && !json_top_string("", "tag_name", v, 64) && !json_top_string("not json", "tag_name", v, 64), "broken input fails, no crash");
    NCHECK(!json_top_string("{\"tag_name\":\"\"}", "tag_name", v, 64), "an empty value fails");
    NCHECK(json_top_string("{\"a\":\"tag_name\",\"tag_name\":\"v3\"}", "tag_name", v, 64) && v == "v3", "a value that equals the key name is not the key");
    NCHECK(!json_top_string(std::string(MAX_BODY + 1, ' '), "tag_name", v, 64), "a body over the size limit fails");

    // ---- URLs ----
    NCHECK(valid_release_url("https://github.com/aftec1570/novainsert") && valid_release_url("https://github.com/aftec1570/novainsert/releases/latest")
          && valid_release_url("https://github.com/aftec1570/novainsert/releases/tag/v1.0.2") && valid_release_url("HTTPS://GITHUB.COM/AFTEC1570/NOVAINSERT/releases"), "the project's own links are valid");
    NCHECK(!valid_release_url("http://github.com/aftec1570/novainsert/releases") && !valid_release_url("https://github.com/aftec1570/novainsert-evil")
          && !valid_release_url("https://github.com/aftec1570/novainsertx/releases") && !valid_release_url("https://github.com.evil.com/aftec1570/novainsert/releases")
          && !valid_release_url("https://github.com/other/novainsert") && !valid_release_url("https://github.com@evil.com/aftec1570/novainsert")
          && !valid_release_url("file:///etc/passwd") && !valid_release_url("javascript:alert(1)") && !valid_release_url("") && !valid_release_url("https://github.com/aftec1570"),
          "other schemes, hosts and repositories are not");
    NCHECK(!valid_release_url("https://github.com/aftec1570/novainsert/releases/tag/v1 2") && !valid_release_url("https://github.com/aftec1570/novainsert/a\"b")
          && !valid_release_url("https://github.com/aftec1570/novainsert/../../x") && !valid_release_url("https://github.com/aftec1570/novainsert/a\\b")
          && !valid_release_url("https://github.com/aftec1570/novainsert/a\nb") && !valid_release_url("https://github.com/aftec1570/novainsert/" + std::string(300, 'a')),
          "spaces, quotes, backslashes, control characters, '..' and long links are not");
    NCHECK(safe_release_url("https://evil.example/x") == FALLBACK_URL && safe_release_url("https://github.com/aftec1570/novainsert/releases/tag/v1.0.2") == "https://github.com/aftec1570/novainsert/releases/tag/v1.0.2", "safe_release_url falls back");

}

TEST_CASE("update check: cache, back-off, notice, prefs, hardening")
{
    const fs::path base = testBase();
    // ---- cache file ----
    Cache c; c.checked = 1000; c.tag = "v1.0.2"; c.url = "https://github.com/aftec1570/novainsert/releases/tag/v1.0.2";
    Cache r;
    NCHECK(parse_cache(serialize_cache(c), r) && r.checked == 1000 && r.tag == c.tag && r.url == c.url, "the cache round-trips");
    NCHECK(!parse_cache("", r) && !parse_cache("checked=abc\n", r) && !parse_cache("tag=v1\n", r) && !parse_cache("checked=-5\n", r), "a bad cache is refused");
    NCHECK(cache_fresh(c, 1000) && cache_fresh(c, 1000 + CACHE_SECONDS - 1) && !cache_fresh(c, 1000 + CACHE_SECONDS) && !cache_fresh(c, 1000 + 3 * CACHE_SECONDS), "a cache is fresh for 24 h");
    NCHECK(!cache_fresh(c, 500), "a clock set back does not keep a cache fresh");

    // ---- one check: request, cache, back-off ----
    int calls = 0; bool good = true; std::string reply = SAMPLE;
    Fetch fetch = [&](std::string &b) { ++calls; if (!good) return false; b = reply; return true; };
    const fs::path d = fresh(base / "case1");
    const double t0 = 1.8e9;
    Result a = check(d, t0, fetch);
    NCHECK(calls == 1 && a.known && a.requested && a.tag == "v1.0.2" && a.url.find("/releases/tag/v1.0.2") != std::string::npos, "the first check asks once (calls %d)", calls);
    a = check(d, t0 + 3600, fetch); NCHECK(calls == 1 && a.known && !a.requested && a.tag == "v1.0.2", "within 24 h the cache answers, no request (calls %d)", calls);
    a = check(d, t0 + CACHE_SECONDS - 5, fetch); NCHECK(calls == 1, "still no request just under 24 h (calls %d)", calls);
    reply = "{\"tag_name\":\"v1.0.3\",\"html_url\":\"https://github.com/aftec1570/novainsert/releases/tag/v1.0.3\"}";
    a = check(d, t0 + CACHE_SECONDS + 5, fetch); NCHECK(calls == 2 && a.tag == "v1.0.3", "after 24 h one new request (calls %d, tag %s)", calls, a.tag.c_str());
    // a failure: silent, the old answer stays, the next try in an hour (not on every start)
    good = false; const double t1 = t0 + 3 * CACHE_SECONDS;
    a = check(d, t1, fetch); NCHECK(calls == 3 && a.known && a.tag == "v1.0.3" && a.requested, "a failed request keeps the old answer (calls %d, tag '%s')", calls, a.tag.c_str());
    a = check(d, t1 + 1800, fetch); NCHECK(calls == 3, "no retry within the hour after a failure (calls %d)", calls);
    a = check(d, t1 + 3700, fetch); NCHECK(calls == 4, "a retry after the hour (calls %d)", calls);
    // a failure with no cache: nothing known, nothing reported
    const fs::path d2 = fresh(base / "case2");
    calls = 0; a = check(d2, t0, fetch); NCHECK(calls == 1 && !a.known && a.tag.empty(), "a failure with no cache knows nothing");
    // garbage answers are failures, not notices
    good = true;
    for (const char *bad : {"<html>rate limited</html>", "{\"message\":\"Not Found\"}", "{\"tag_name\":\"nightly\",\"html_url\":\"https://github.com/aftec1570/novainsert\"}", "{\"tag_name\":\"v9.0.0\"}"}) {
        const fs::path d3 = fresh(base / "case3");
        reply = bad; a = check(d3, t0, fetch);
        NCHECK(!a.known, "an unusable answer is no answer: %.30s", bad);
    }
    // a foreign link in the answer is replaced by the release page
    {   const fs::path d3 = fresh(base / "case4");
        reply = "{\"tag_name\":\"v5.0.0\",\"html_url\":\"https://evil.example/download\"}"; a = check(d3, t0, fetch);
        NCHECK(a.known && a.url == FALLBACK_URL, "a link off the project's repository becomes the releases page (got '%s')", a.url.c_str()); }
    // the cache file is whole after writes (atomic: no leftover temp file)
    NCHECK(count_files(d) == 1, "the data folder holds only the cache file (%zu entries)", count_files(d));

    // ---- the notice ----
    Result known; known.known = true; known.tag = "v1.0.2"; known.url = "https://github.com/aftec1570/novainsert/releases/tag/v1.0.2";
    Notice nt = notice_for(known, "1.0.1", "");
    NCHECK(nt.show && nt.version == "1.0.2" && nt.url == known.url, "a newer release shows a notice");
    NCHECK(!notice_for(known, "1.0.2", "").show && !notice_for(known, "1.1.0", "").show, "the same or a newer running version shows none");
    NCHECK(!notice_for(known, "1.0.1", "1.0.2").show && !notice_for(known, "1.0.1", "v1.0.2").show, "a dismissed version shows none");
    known.tag = "v1.0.3"; NCHECK(notice_for(known, "1.0.1", "1.0.2").show, "a still newer release shows again after a dismissal");
    known.url = "https://evil.example"; NCHECK(notice_for(known, "1.0.1", "").url == FALLBACK_URL, "the notice's link is checked too");
    NCHECK(!notice_for(Result(), "1.0.1", "").show, "no answer, no notice");

    // ---- prefs ----
    const fs::path dp = fresh(base / "prefs");
    NCHECK(prefs_enabled(dp) && prefs_dismissed(dp).empty(), "by default the check is on and nothing is dismissed");
    NCHECK(set_prefs_enabled(dp, false) && !prefs_enabled(dp), "the check can be turned off");
    NCHECK(set_prefs_dismissed(dp, "v1.0.2") && prefs_dismissed(dp) == "1.0.2" && !prefs_enabled(dp), "dismissing keeps the switch");
    NCHECK(set_prefs_enabled(dp, true) && prefs_enabled(dp) && prefs_dismissed(dp) == "1.0.2", "switching on keeps the dismissed version");
    NCHECK(count_files(dp) == 1, "one prefs file, no temp file left");


    // ---- review fixes (1.0.1) ----
    // links: no encoded characters (an encoded ".." could climb out of the repository), no backslashes
    NCHECK(!valid_release_url("https://github.com/aftec1570/novainsert/%2e%2e/other/releases") && !valid_release_url("https://github.com/aftec1570/novainsert/%2E%2e/x")
          && !valid_release_url("https://github.com/aftec1570/novainsert/releases/tag/v1%2e0") && !valid_release_url("https://github.com/aftec1570/novainsert\\..\\x")
          && !valid_release_url("https://github.com/aftec1570/novainsert/a\\b") && !valid_release_url("https://github.com/aftec1570/novainsert/../x"), "encoded or backslash path tricks are refused");
    NCHECK(valid_release_url("https://github.com/aftec1570/novainsert/releases/tag/v1.0.2"), "the plain release link is still fine");
    // tags: only [0-9A-Za-z.+-]
    NCHECK(valid_tag("v1.0.2") && valid_tag("1.0.2-beta+7") && !valid_tag("v1.0.2\nurl=https://evil") && !valid_tag("v1.0.2 ") && !valid_tag("v1.0.2/x") && !valid_tag("") && !valid_tag("nightly"), "tag characters");
    {   const fs::path dt = fresh(base / "tag");
        std::string tagBody = "{\"tag_name\":\"v5.0.0\\nurl=https://evil\",\"html_url\":\"https://github.com/aftec1570/novainsert\"}";
        Result x = check(dt, 1000, [&](std::string &b) { b = tagBody; return true; });
        NCHECK(!x.known && read_text(cache_path(dt)).find("evil") == std::string::npos, "a tag with a line break is no answer and never reaches the cache file");
        Cache tc; tc.checked = 5; tc.tag = "v1.0.2"; tc.url = "x";
        NCHECK(!parse_cache("checked=5\ntag=v1.0.2 evil\nurl=x\n", tc), "a cache file with a bad tag is not read"); }
    // JSON: \uXXXX in a skipped string is stepped over; in the wanted value it is refused
    {   std::string o;
        const char *b1 = "{\"body\":\"caf\\u00e9 \\\"x\\\" \\u0022 more\",\"tag_name\":\"v1.2.3\",\"html_url\":\"u\"}";
        NCHECK(json_top_string(b1, "tag_name", o, 64) && o == "v1.2.3", "a \\u escape in another string does not end the scan (got '%s')", o.c_str());
        NCHECK(!json_top_string("{\"tag_name\":\"v1.\\u0032.3\"}", "tag_name", o, 64), "a \\u escape in the wanted value is refused");
        NCHECK(!json_top_string("{\"body\":\"bad \\u00zz\",\"tag_name\":\"v1\"}", "tag_name", o, 64), "a malformed \\u escape is a failure");
        NCHECK(!json_top_string("{\"t\\u0061g_name\":\"v1.2.3\"}", "tag_name", o, 64), "an escaped key never matches"); }
    // the notice: a version that is too long to fit its line is not shown
    {   Result k; k.known = true; k.tag = "v100000000.200000000.300000000"; k.url = FALLBACK_URL;
        NCHECK(!notice_for(k, "1.0.1", "").show, "an overlong version shows no notice"); }
    // a claim is written before the request (others see a check in flight), then replaced by the answer
    {   const fs::path dc = fresh(base / "claim");
        std::string seen;
        Result x = check(dc, 1000000, [&](std::string &b) { seen = read_text(cache_path(dc)); b = SAMPLE; return true; });
        Cache cc; NCHECK(parse_cache(seen, cc) && cache_fresh(cc, 1000001) && !cache_fresh(cc, 1000000 + CLAIM_SECONDS + 1), "while the request runs the cache holds a claim of about a minute");
        NCHECK(x.known && read_text(cache_path(dc)).find("v1.0.2") != std::string::npos && count_files(dc) == 1, "the answer replaces the claim, no temp file stays");
        // a second instance during the claim makes no request of its own
        const fs::path dc2 = fresh(base / "claim2");
        int inner = 0;
        check(dc2, 1000000, [&](std::string &b) {
            check(dc2, 1000010, [&](std::string &) { ++inner; return false; });
            b = SAMPLE; return true; });
        NCHECK(inner == 0, "an instance that looks during another's request does not ask"); }
}

TEST_CASE("update check: concurrent writes, cancel, cached(), prefs generation")
{
    const fs::path base = testBase();
    // temp names are unique (two threads writing the same file at once never share one)
    {   const fs::path dw = fresh(base / "write");
        std::thread t1([&] { for (int i = 0; i < 200; ++i) write_atomic(dw / "f.txt", "aaaaaaaaaaaaaaaaaaaaaaaa\n"); });
        std::thread t2([&] { for (int i = 0; i < 200; ++i) write_atomic(dw / "f.txt", "bbbbbbbbbbbbbbbbbbbbbbbb\n"); });
        t1.join(); t2.join();
        const std::string f = read_text(dw / "f.txt");
        NCHECK((f == "aaaaaaaaaaaaaaaaaaaaaaaa\n" || f == "bbbbbbbbbbbbbbbbbbbbbbbb\n") && count_files(dw) == 1, "concurrent writers leave one whole file (%zu entries)", count_files(dw)); }
    // cancel: a request that hangs returns when it is called off; nothing is cached or shown
    {   const fs::path dk = fresh(base / "cancel");
        Cancel cancel; Result x; bool returned = false;
        std::thread t([&] { x = check(dk, 1000000, [&](std::string &) { return hang_until_cancelled(&cancel, 30.0); }, &cancel); returned = true; });
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        NCHECK(!returned, "the hanging request is still waiting");
        const auto t0c = std::chrono::steady_clock::now();
        cancel.cancel();
        t.join();
        const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0c).count();
        NCHECK(returned && took < 0.5, "a cancelled request returns within 0.5 s (%.3f s)", took);
        Cache c;
        NCHECK(!x.known && !x.requested && (!parse_cache(read_text(cache_path(dk)), c) || c.tag.empty()), "a cancelled check reports and caches no answer");
        Cancel pre; pre.cancel(); int calls2 = 0;
        check(fresh(base / "cancel2"), 1000000, [&](std::string &) { ++calls2; return false; }, &pre);
        NCHECK(calls2 == 0, "a check that is cancelled before it starts sends nothing");
        Cancel early; early.cancel(); const auto t1c = std::chrono::steady_clock::now();
        hang_until_cancelled(&early, 30.0);
        NCHECK(std::chrono::duration<double>(std::chrono::steady_clock::now() - t1c).count() < 0.5, "an abort registered after the cancel runs at once"); }
    // cached(): the fresh cache answers, nothing is written (NOVAINSERT_UPDATE_CHECK=0)
    {   const fs::path dn = fresh(base / "cached");
        NCHECK(!cached(dn, 1000).known && count_files(dn) == 0, "no cache: no answer, no file written");
        Cache c; c.checked = 1000; c.tag = "v1.0.9"; c.url = FALLBACK_URL; write_atomic(cache_path(dn), serialize_cache(c));
        Result x = cached(dn, 1500);
        NCHECK(x.known && x.tag == "v1.0.9" && count_files(dn) == 1 && !cached(dn, 1000 + CACHE_SECONDS + 1).known, "a fresh cache answers, a stale one does not; nothing is rewritten"); }
    // prefs writes bump the generation other editors poll
    {   const fs::path dg = fresh(base / "gen");
        const uint32_t g0 = prefs_generation.load();
        set_prefs_enabled(dg, false); set_prefs_dismissed(dg, "1.0.5");
        NCHECK(prefs_generation.load() == g0 + 2, "each prefs write moves the generation"); }

}
