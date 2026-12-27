// ahead.hpp: the game opens each of its loose files once, one after the other, and Windows looks each one over first: 4 ms, so tens of thousands of files are minutes of black picture. A file that was looked at
// a moment ago takes 0.05 ms. So some helpers open them all ahead of the game; they read 16 bytes and close them again, nothing else. No folder "stream" beside the list, or an empty one: nothing happens.
// Windows forgets after a minute or so (still known after 20 s, no more after 97 s). The game may take the files in much later, after "press a button": so whenever it asks for a loose file and the
// last look is too long ago, they are looked over once more, at most three times in all.
// The helpers never end while the game runs, they sleep when there is nothing to do. To set a hook, VISE holds every thread of the game still, and a thread that is just ending cannot be held: the hook is
// refused. 1.0.0's helpers ended in the game's first second, when the hooks are set, and in one start of a handful the far ground stayed white.
#pragma once
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>
#include <windows.h>

class Ahead {
public:
    static constexpr uint32_t kHelpers = 12, kTimes = 3;
    uint32_t remembers = 35000; // ms
    // list: the full path of heights.txt; told(files, not opened, seconds) is called once by the last helper
    bool begin(const wchar_t* list, void (*told)(size_t, uint32_t, double) noexcept) noexcept
    {
        if (running_.exchange(true)) return false;
        const wchar_t* const slash = std::wcsrchr(list, L'\\');
        if (!slash) return running_ = false;
        folder_.assign(list, slash + 1).append(L"stream\\"); told_ = told; stop_ = false; times_ = 0;
        return start();
    }
    void wanted() noexcept // the game takes in a loose file
    {
        if (times_.load(std::memory_order_relaxed) == 0 || times_.load(std::memory_order_relaxed) >= kTimes || running_.load(std::memory_order_relaxed) || GetTickCount64() - ended_.load(std::memory_order_relaxed) < remembers || stop_) return;
        if (!running_.exchange(true)) (void)start();
    }
    void stop() noexcept { stop_ = true; for (int i = 0; i < 300 && running_.load(); ++i) Sleep(10); } // before the plugin goes: the work is put down, the helpers sleep on
    void send_home() noexcept // and here they do end: only for the tests, the game's own end takes them along
    {
        stop(); if (helpers_ == 0) return;
        home_ = true; ReleaseSemaphore(work_, static_cast<LONG>(helpers_), nullptr); WaitForMultipleObjects(helpers_, thread_, TRUE, 5000);
        while (helpers_) CloseHandle(thread_[--helpers_]);
        CloseHandle(work_); work_ = nullptr; home_ = false;
    }
    [[nodiscard]] bool running() const noexcept { return running_.load(); }
    [[nodiscard]] uint32_t times() const noexcept { return times_.load(); }
    [[nodiscard]] uint32_t helpers() const noexcept { return helpers_; }

private:
    bool start() noexcept // running_ is ours already, so nobody else is in here
    {
        if (!work_) work_ = CreateSemaphoreW(nullptr, 0, 2 * kHelpers, nullptr);
        while (work_ && helpers_ < kHelpers) {
            const HANDLE t = CreateThread(nullptr, 0, &helper, this, 0, nullptr);
            if (!t) break;
            SetThreadPriority(t, THREAD_PRIORITY_BELOW_NORMAL); thread_[helpers_++] = t;
        }
        if (helpers_ == 0) return running_ = false;
        names_.clear(); next_ = 0; bad_ = 0; began_ = GetTickCount64(); ++times_; left_ = helpers_; list_ = true;
        ReleaseSemaphore(work_, 1, nullptr); return true; // the first one lists the folder and wakes the others
    }
    static DWORD WINAPI helper(void* me) noexcept
    {
        Ahead& a = *static_cast<Ahead*>(me);
        while (WaitForSingleObject(a.work_, INFINITE) == WAIT_OBJECT_0 && !a.home_) {
            if (a.list_.exchange(false)) { a.list(); if (a.helpers_ > 1) ReleaseSemaphore(a.work_, static_cast<LONG>(a.helpers_ - 1), nullptr); }
            a.some();
        }
        return 0;
    }
    void list() noexcept
    {
        WIN32_FIND_DATAW f; const HANDLE h = FindFirstFileExW((folder_ + L"*").c_str(), FindExInfoBasic, &f, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
        if (h == INVALID_HANDLE_VALUE) return;
        do if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) names_.emplace_back(f.cFileName); while (!stop_ && FindNextFileW(h, &f));
        FindClose(h);
    }
    void some() noexcept
    {
        for (uint32_t i; !stop_ && (i = next_.fetch_add(1)) < names_.size();) {
            const HANDLE f = CreateFileW((folder_ + names_[i]).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (f == INVALID_HANDLE_VALUE) { ++bad_; continue; }
            char t[16]; DWORD got; ReadFile(f, t, sizeof t, &got, nullptr); CloseHandle(f);
        }
        if (left_.fetch_sub(1) != 1) return; // the last one says how it went
        if (!stop_ && !names_.empty() && told_) told_(names_.size(), bad_.load(), static_cast<double>(GetTickCount64() - began_) / 1000.0);
        std::vector<std::wstring>().swap(names_); ended_ = GetTickCount64(); running_ = false;
    }
    std::wstring folder_; std::vector<std::wstring> names_; std::atomic<uint32_t> next_{0}, left_{0}, bad_{0}, times_{0}; std::atomic<ULONGLONG> ended_{0};
    std::atomic<bool> stop_{false}, running_{false}, home_{false}, list_{false}; void (*told_)(size_t, uint32_t, double) noexcept = nullptr; ULONGLONG began_ = 0;
    HANDLE work_ = nullptr, thread_[kHelpers]{}; uint32_t helpers_ = 0;
};
