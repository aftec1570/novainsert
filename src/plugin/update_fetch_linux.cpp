// The update check's one request on Linux (update_check.hpp): libcurl, loaded at run time (dlopen "libcurl.so.4", then
// "libcurl.so"), so the plug-in has no link or package dependency on it: without libcurl the check is silently off.
// HTTPS only, no redirects, no cookies, 5 s timeouts, the body capped at MAX_BODY, cancellable (the progress callback
// stops the transfer within about a second). Blocks; a background thread only.
#include "plugin/update_check.hpp"
#include <dlfcn.h>
#include <cstdint>
#include <string>

namespace ni::upd
{
namespace
{
// The few libcurl constants and entry points the request needs, declared here (no curl headers). Values are libcurl's stable ABI.
using CURLcode = int;
using CurlOff = std::int64_t;
constexpr int kOptWriteData = 10001, kOptUrl = 10002, kOptUserAgent = 10018, kOptHttpHeader = 10023, kOptXferInfoData = 10057,
              kOptProtocolsStr = 10318;
constexpr int kOptFollowLocation = 52, kOptNoProgress = 43, kOptNoSignal = 99, kOptHttpGet = 80, kOptTimeoutMs = 155,
              kOptConnectTimeoutMs = 156, kOptProtocols = 181;
constexpr int kOptWriteFunction = 20011, kOptXferInfoFunction = 20219;
constexpr int kInfoResponseCode = 0x200000 + 2;
constexpr long kProtoHttps = 2;

struct Curl
{
    void* lib = nullptr;
    void* (*easy_init)() = nullptr;
    CURLcode (*easy_setopt)(void*, int, ...) = nullptr;
    CURLcode (*easy_perform)(void*) = nullptr;
    CURLcode (*easy_getinfo)(void*, int, ...) = nullptr;
    void (*easy_cleanup)(void*) = nullptr;
    void* (*slist_append)(void*, const char*) = nullptr;
    void (*slist_free_all)(void*) = nullptr;
};

template <class F> bool sym(void* lib, const char* name, F& out)
{
    void* p = dlsym(lib, name);
    if (!p) return false;
    out = reinterpret_cast<F>(p);
    return true;
}

// loaded once per process; stays loaded (never dlclose'd: a curl thread might still be unwinding when a plug-in goes)
const Curl* curl()
{
    static const Curl c = [] {
        Curl k;
        for (const char* name : { "libcurl.so.4", "libcurl.so" })
            if ((k.lib = dlopen(name, RTLD_NOW | RTLD_LOCAL)) != nullptr) break;
        if (!k.lib) return Curl();
        if (!(sym(k.lib, "curl_easy_init", k.easy_init) && sym(k.lib, "curl_easy_setopt", k.easy_setopt)
              && sym(k.lib, "curl_easy_perform", k.easy_perform) && sym(k.lib, "curl_easy_getinfo", k.easy_getinfo)
              && sym(k.lib, "curl_easy_cleanup", k.easy_cleanup) && sym(k.lib, "curl_slist_append", k.slist_append)
              && sym(k.lib, "curl_slist_free_all", k.slist_free_all)))
            return Curl();
        return k;
    }();
    return c.easy_init ? &c : nullptr;
}

struct Sink { std::string* body; bool over = false; };
std::size_t onWrite(char* data, std::size_t size, std::size_t nmemb, void* user)
{
    auto* s = static_cast<Sink*>(user);
    const std::size_t n = size * nmemb;
    if (s->body->size() + n > MAX_BODY) { s->over = true; return 0; }   // fewer bytes taken than given: libcurl aborts the transfer
    s->body->append(data, n);
    return n;
}
int onProgress(void* user, CurlOff, CurlOff, CurlOff, CurlOff)
{
    const auto* c = static_cast<const Cancel*>(user);
    return c && c->cancelled() ? 1 : 0;   // nonzero: abort
}
} // namespace

bool fetch_latest_release(const char* plugin_version, std::string& body, Cancel* cancel)
{
    const Curl* k = curl();
    if (!k) return false;   // libcurl is not installed: no check, no message
    if (cancel && cancel->cancelled()) return false;
    void* h = k->easy_init();
    if (!h) return false;
    body.clear();
    Sink sink{&body};
    const std::string agent = std::string("NovaInsert/") + plugin_version;
    void* headers = k->slist_append(nullptr, "Accept: application/vnd.github+json");
    CURLcode rc = 0;
    rc |= k->easy_setopt(h, kOptUrl, API_URL);
    rc |= k->easy_setopt(h, kOptUserAgent, agent.c_str());
    rc |= k->easy_setopt(h, kOptHttpHeader, headers);
    rc |= k->easy_setopt(h, kOptHttpGet, 1L);
    rc |= k->easy_setopt(h, kOptNoSignal, 1L);                  // no SIGALRM from a resolver timeout in somebody else's process
    rc |= k->easy_setopt(h, kOptFollowLocation, 0L);
    rc |= k->easy_setopt(h, kOptConnectTimeoutMs, 5000L);
    rc |= k->easy_setopt(h, kOptTimeoutMs, 5000L);
    if (k->easy_setopt(h, kOptProtocolsStr, "https") != 0)      // before libcurl 7.85 only the numeric form exists
        rc |= k->easy_setopt(h, kOptProtocols, kProtoHttps);
    rc |= k->easy_setopt(h, kOptWriteFunction, &onWrite);
    rc |= k->easy_setopt(h, kOptWriteData, &sink);
    rc |= k->easy_setopt(h, kOptNoProgress, 0L);
    rc |= k->easy_setopt(h, kOptXferInfoFunction, &onProgress);
    rc |= k->easy_setopt(h, kOptXferInfoData, static_cast<void*>(cancel));   // no cookie engine is switched on (no COOKIEFILE / COOKIEJAR)
    bool ok = false;
    if (rc == 0 && k->easy_perform(h) == 0)
    {
        long status = 0;
        ok = k->easy_getinfo(h, kInfoResponseCode, &status) == 0 && status == 200 && !sink.over && !body.empty();
    }
    k->easy_cleanup(h);
    if (headers) k->slist_free_all(headers);
    if (!ok) body.clear();
    return ok && !(cancel && cancel->cancelled());
}

} // namespace ni::upd
