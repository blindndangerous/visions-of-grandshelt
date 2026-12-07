#pragma once

#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

namespace resonance {

enum class ReaderStart { Waiting, Ready, Unsupported, Failed };

// Reads the reader log from its first byte. Each line starts with the
// GetTickCount64 value it was written at; only lines at or after `started`
// count, so lines from an earlier launch kept in the file are ignored.
inline ReaderStart reader_start(const std::filesystem::path& log, std::uint64_t started) {
    std::ifstream file(log, std::ios::binary);
    std::string line;
    while (std::getline(file, line)) {
        std::uint64_t tick{};
        const auto parsed = std::from_chars(line.data(), line.data() + line.size(), tick);
        if (parsed.ec != std::errc{} || tick < started) continue;
        if (line.find("HOOK native Unreal bindings verified on the game thread") != std::string::npos)
            return ReaderStart::Ready;
        if (line.find("ERROR unsupported game executable") != std::string::npos) return ReaderStart::Unsupported;
        if (line.find(" ERROR ") != std::string::npos) return ReaderStart::Failed;
    }
    return ReaderStart::Waiting;
}

}
