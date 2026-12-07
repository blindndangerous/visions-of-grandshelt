#include "ReaderLog.hpp"

#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void write(const std::filesystem::path& file, const std::string& text) {
    std::ofstream(file, std::ios::binary | std::ios::trunc) << text;
}
}

int main() {
    namespace fs = std::filesystem;
    using resonance::ReaderStart;
    using resonance::reader_start;
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = fs::temp_directory_path() / ("resonance-reader-log-" + std::to_string(stamp));
    const auto log = dir / "ResonanceAccess.log";
    fs::create_directory(dir);
    try {
        const std::string ready = "HOOK native Unreal bindings verified on the game thread\n";
        // A long log from the last launch, then the new short log of this launch.
        std::string old_session = "500 2026-12-06 20:00:00 START Visions of Grandshelt\n500 " + ready;
        while (old_session.size() < 4000) old_session += "600 NAV replan\n";
        write(log, old_session);
        const std::uint64_t started = 1000;
        check(reader_start(log, started) == ReaderStart::Waiting, "A line from an earlier launch counted as ready.");
        write(log, "1001 2026-12-07 11:00:00 START Visions of Grandshelt\n");
        check(reader_start(log, started) == ReaderStart::Waiting, "The reader was ready before its ready line.");
        write(log, "1001 2026-12-07 11:00:00 START Visions of Grandshelt\n1002 " + ready);
        check(reader_start(log, started) == ReaderStart::Ready, "A new log shorter than the last one hid the ready line.");
        write(log, old_session + "1001 START Visions of Grandshelt\n1003 " + ready);
        check(reader_start(log, started) == ReaderStart::Ready, "A log kept from the last launch hid the ready line.");
        write(log, "900 ERROR old failure\n1001 START\n1002 ERROR unsupported game executable\n");
        check(reader_start(log, started) == ReaderStart::Unsupported, "An unsupported executable was not reported.");
        write(log, "900 ERROR old failure\n1001 START\n1002 ERROR hook failed\n");
        check(reader_start(log, started) == ReaderStart::Failed, "A reader error was not reported.");
        write(log, "900 ERROR old failure\n1001 START\n");
        check(reader_start(log, started) == ReaderStart::Waiting, "An error from an earlier launch was reported.");
        check(reader_start(dir / "missing.log", started) == ReaderStart::Waiting, "A missing log was not treated as waiting.");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        fs::remove_all(dir);
        return 1;
    }
    fs::remove_all(dir);
    return 0;
}
