#pragma once
// A hook with patience. VISE stops all threads of the game for the moment in which it writes a hook. When one of them is just ending, that cannot be done, and VISE answers
// VISE_ERR_UNAVAILABLE: "could not be written just now; retry". So that answer is asked again, 20 times, 10 ms apart. Every other refusal is final and comes back at once.
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include "vise.h"

namespace hook {
constexpr int kTries = 20;
constexpr DWORD kPause = 10; // ms
inline bool set(const vise_host_api_v1* host, const char* who, const vise_hook_desc_v1& d, vise_handle_t* handle)
{
    if (!host->register_hook) return false;
    vise_status_t s = VISE_ERR_UNAVAILABLE;
    int n = 0;
    while (n < kTries) {
        if (n) Sleep(kPause);
        ++n;
        s = host->register_hook(host->ctx, &d, handle);
        if (s != VISE_ERR_UNAVAILABLE) break;
    }
    if (n > 1 && host->log) {
        char t[160];
        const int len = s == VISE_OK ? std::snprintf(t, sizeof t, "%s: the hook at image+0x%llx went in at try %d", who, static_cast<unsigned long long>(d.target_rva), n)
                                     : std::snprintf(t, sizeof t, "%s: the hook at image+0x%llx did not go in, %d tries; starting the game again may help", who, static_cast<unsigned long long>(d.target_rva), n);
        if (len > 0) host->log(host->ctx, s == VISE_OK ? VISE_LOG_INFO : VISE_LOG_WARN, {t, static_cast<size_t>(len) < sizeof t ? static_cast<size_t>(len) : sizeof t - 1});
    }
    return s == VISE_OK;
}
}
