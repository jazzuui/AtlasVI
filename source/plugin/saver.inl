// saver.inl: writing takes long (a big island: 60 MB with its steps for Undo), and the picture must not wait for it. What is to be written is gathered at once, in memory; a helper thread writes it, one thing after the other, in the order it was asked for.
// Whoever reads or changes the saved files himself calls save_wait() first. The helper touches nothing of the editor: only what it was handed, and files.
struct { std::mutex lock; std::vector<std::function<bool()>> todo; std::thread* hand = nullptr; bool runs = false; std::atomic<bool> busy{false}, failed{false}; bool at_once = false; } Saver; // at_once: nothing goes behind, for the tests; hand: never taken apart by itself, a program that ends early would stumble over it
void saver_work()
{
    for (;;) {
        std::function<bool()> f; { std::lock_guard g(Saver.lock); if (Saver.todo.empty()) { Saver.runs = false; Saver.busy = false; return; } f = std::move(Saver.todo.front()); Saver.todo.erase(Saver.todo.begin()); }
        bool ok = false; try { ok = f(); } catch (...) { ok = false; } if (!ok) Saver.failed = true;
    }
}
void saver_join() { if (Saver.hand) { Saver.hand->join(); delete Saver.hand; Saver.hand = nullptr; } }
bool save_wait() { saver_join(); return !Saver.failed; } // all that was asked for is on the disk now, or could not be written
void behind(std::function<bool()> f)
{
    if (Saver.at_once) { if (!f()) Saver.failed = true; return; }
    { std::lock_guard g(Saver.lock); Saver.todo.push_back(std::move(f)); Saver.busy = true; if (Saver.runs) return; Saver.runs = true; } saver_join(); try { Saver.hand = new std::thread(saver_work); } catch (...) { Saver.hand = nullptr; saver_work(); } // no thread to be had: then the picture waits after all
}
