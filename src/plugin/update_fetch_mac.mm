// The update check's one request on macOS (update_check.hpp): NSURLSession with an ephemeral configuration (no cookies, no
// credential or cache storage), a GET with the Accept and User-Agent headers, about 5 s. Blocks; a background thread only.
#import <Foundation/Foundation.h>
#if ! __has_feature(objc_arc)
#error "update_fetch_mac.mm needs ARC (-fobjc-arc, src/CMakeLists.txt): without it the response body is used after NSURLSession frees it"
#endif
#include "plugin/update_check.hpp"

namespace ni::upd {

bool fetch_latest_release(const char *plugin_version, std::string &body, Cancel *cancel) {
    @autoreleasepool {
        NSURLSessionConfiguration *cfg = [NSURLSessionConfiguration ephemeralSessionConfiguration];
        cfg.timeoutIntervalForRequest = 5.0; cfg.timeoutIntervalForResource = 5.0;
        cfg.HTTPCookieStorage = nil; cfg.HTTPShouldSetCookies = NO; cfg.URLCredentialStorage = nil; cfg.URLCache = nil;
        cfg.requestCachePolicy = NSURLRequestReloadIgnoringLocalAndRemoteCacheData;
        NSString *api = [NSString stringWithUTF8String:API_URL];
        NSURL *url = api ? [NSURL URLWithString:api] : nil;
        if (!url) return false;
        NSMutableURLRequest *req = [NSMutableURLRequest requestWithURL:url];
        req.HTTPMethod = @"GET"; req.HTTPShouldHandleCookies = NO; req.timeoutInterval = 5.0;
        [req setValue:@"application/vnd.github+json" forHTTPHeaderField:@"Accept"];
        [req setValue:[NSString stringWithFormat:@"NovaInsert/%s", plugin_version] forHTTPHeaderField:@"User-Agent"];
        NSURLSession *session = [NSURLSession sessionWithConfiguration:cfg];
        dispatch_semaphore_t done = dispatch_semaphore_create(0);
        __block NSData *data = nil; __block NSInteger status = 0;
        NSURLSessionDataTask *task = [session dataTaskWithRequest:req completionHandler:^(NSData *d, NSURLResponse *resp, NSError *err) {
            if (!err && [resp isKindOfClass:[NSHTTPURLResponse class]]) { status = ((NSHTTPURLResponse *)resp).statusCode; data = d; }
            dispatch_semaphore_signal(done);
        }];
        if (cancel) cancel->set_abort([session, done] { [session invalidateAndCancel]; dispatch_semaphore_signal(done); });   // wakes the wait at once
        struct Clear { Cancel *c; ~Clear() { if (c) c->clear_abort(); } } clear{cancel};
        [task resume];
        const bool timed_out = dispatch_semaphore_wait(done, dispatch_time(DISPATCH_TIME_NOW, 7 * NSEC_PER_SEC)) != 0;
        if (timed_out || (cancel && cancel->cancelled())) { [task cancel]; [session invalidateAndCancel]; return false; }
        [session finishTasksAndInvalidate];
        if (status != 200 || !data || data.length == 0 || data.length > MAX_BODY) return false;
        body.assign(static_cast<const char *>(data.bytes), data.length);
        return true;
    }
}

}  // namespace ni::upd
