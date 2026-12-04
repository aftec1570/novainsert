// The update check's one request on Windows (update_check.hpp): WinHTTP, HTTPS GET with the Accept and User-Agent headers,
// 5 s timeouts, the default (configured) proxy only, no auto-discovery that could stall, cancellable, no cookies, no credentials, no redirects. Blocks; a background thread only.
#include "plugin/update_check.hpp"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winhttp.h>
#include <mutex>
#include <vector>

namespace ni::upd {
namespace {
struct Handle {
    HINTERNET h = nullptr;
    explicit Handle(HINTERNET x = nullptr) : h(x) {}
    ~Handle() { if (h) WinHttpCloseHandle(h); }
    Handle(const Handle &) = delete;
    Handle &operator=(const Handle &) = delete;
};
// the request handle, closable from the thread that cancels (closing it makes the blocking WinHTTP call return at once)
struct Slot {
    std::mutex m; HINTERNET h = nullptr;
    void close() { std::lock_guard<std::mutex> l(m); if (h) { WinHttpCloseHandle(h); h = nullptr; } }
};
}

bool fetch_latest_release(const char *plugin_version, std::string &body, Cancel *cancel) {
    const std::string agent8 = std::string("NovaInsert/") + plugin_version;   // ASCII: the version text
    const std::wstring agent(agent8.begin(), agent8.end());
    Handle session(WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.h) return false;
    WinHttpSetTimeouts(session.h, 5000, 5000, 5000, 5000);
    Handle conn(WinHttpConnect(session.h, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0));
    if (!conn.h) return false;
    Slot slot;
    struct Done { Cancel *c; Slot &s; ~Done() { if (c) c->clear_abort(); s.close(); } } done{cancel, slot};   // the abort is gone before the handles are
    {
        std::lock_guard<std::mutex> l(slot.m);
        slot.h = WinHttpOpenRequest(conn.h, L"GET", L"/repos/aftec1570/novainsert/releases/latest", nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
        if (!slot.h) return false;
    }
    if (cancel) cancel->set_abort([&slot] { slot.close(); });
    struct { HINTERNET h; } req{slot.h};     // a closed handle makes every call below fail: the request is over
    DWORD off = WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION | WINHTTP_DISABLE_REDIRECTS;
    WinHttpSetOption(req.h, WINHTTP_OPTION_DISABLE_FEATURE, &off, sizeof off);
    static const wchar_t *hdr = L"Accept: application/vnd.github+json\r\n";
    if (!WinHttpSendRequest(req.h, hdr, static_cast<DWORD>(-1L), WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) return false;
    if (!WinHttpReceiveResponse(req.h, nullptr)) return false;
    DWORD status = 0, sz = sizeof status;
    if (!WinHttpQueryHeaders(req.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &sz, WINHTTP_NO_HEADER_INDEX) || status != 200) return false;
    body.clear();
    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(req.h, &avail)) return false;
        if (avail == 0) break;
        if (body.size() + avail > MAX_BODY) return false;
        std::vector<char> buf(avail);
        DWORD got = 0;
        if (!WinHttpReadData(req.h, buf.data(), avail, &got) || got == 0) return false;
        body.append(buf.data(), got);
    }
    return !body.empty();
}

}  // namespace ni::upd
