#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <wincrypt.h>

#include "../src/hp_reader.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <thread>

namespace fs = std::filesystem;
using namespace monster_info;
using Clock = std::chrono::steady_clock;
constexpr wchar_t game_path[] = LR"(C:\SteamLibrary\steamapps\common\Monster Hunter World\MonsterHunterWorld.exe)";

std::string executable_hash(const fs::path& path) {
    std::ifstream input(path, std::ios::binary);
    HCRYPTPROV provider{};
    HCRYPTHASH hash{};
    if (!input || !CryptAcquireContextW(&provider, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
        return {};
    bool ok = CryptCreateHash(provider, CALG_SHA_256, 0, 0, &hash) != FALSE;
    std::array<BYTE, 65536> buffer{};
    while (ok && input) {
        input.read(reinterpret_cast<char*>(buffer.data()), buffer.size());
        ok = CryptHashData(hash, buffer.data(), static_cast<DWORD>(input.gcount()), 0) != FALSE;
    }
    std::array<BYTE, 32> digest{};
    DWORD size = static_cast<DWORD>(digest.size());
    ok = ok && input.eof() && !input.bad() && CryptGetHashParam(hash, HP_HASHVAL, digest.data(), &size, 0);
    if (hash) CryptDestroyHash(hash);
    CryptReleaseContext(provider, 0);
    if (!ok || size != digest.size()) return {};
    std::string hex;
    constexpr char digits[] = "0123456789abcdef";
    for (BYTE value : digest) {
        hex += digits[value >> 4];
        hex += digits[value & 15];
    }
    return hex;
}

class GameSource final : public SampleSource {
public:
    GameSource(HANDLE process, std::uint64_t base) : process_(process), base_(base) {}
    mutable QuestSample last{};
    mutable unsigned reads{};
    mutable unsigned failures{};
    bool copy(std::uint64_t address, void* out, std::size_t size) const override {
        SIZE_T bytes{};
        ++reads;
        if (ReadProcessMemory(process_, reinterpret_cast<const void*>(address), out, size, &bytes)
            && bytes == size) return true;
        ++failures;
        return false;
    }
    QuestSample quest() const override {
        std::uint64_t ptr{}, check{};
        std::array<int, 3> fields{};
        last = {};
        if (copy(base_ + 0x0500ed30, &ptr, sizeof(ptr)) && ptr >= 0x10000 &&
            ptr < 0x800000000000 - 0x60 && copy(ptr + 0x4c, fields.data(), sizeof(fields)) &&
            copy(base_ + 0x0500ed30, &check, sizeof(check)) && ptr == check)
            last = {fields[0], fields[2], ptr};
        return last;
    }
private:
    HANDLE process_;
    std::uint64_t base_;
};

int run(HANDLE process, DWORD pid) {
    wchar_t path[32768]{};
    DWORD length = static_cast<DWORD>(std::size(path));
    if (!QueryFullProcessImageNameW(process, 0, path, &length) || _wcsicmp(path, game_path)) {
        std::cerr << "Unexpected game path.\n";
        return 1;
    }
    const auto hash = executable_hash(path);
    if (hash != supported_executable_sha256) {
        std::cerr << "Unsupported executable digest.\n";
        return 1;
    }
    HMODULE image{};
    DWORD needed{};
    if (!EnumProcessModules(process, &image, sizeof(image), &needed) || !image || needed < sizeof(image))
        return 1;
    GameSource source(process, reinterpret_cast<std::uint64_t>(image));
    HealthPanel panel;
    std::cout << "{\"profile\":\"421810\",\"pid\":" << pid << ",\"period_ms\":200}\n";
    const auto start = Clock::now();
    const auto end = start + std::chrono::seconds(60);
    for (auto next = start; next < end && Clock::now() < end; ) {
        if (WaitForSingleObject(process, 0) != WAIT_TIMEOUT) return 2;
        source.reads = source.failures = 0;
        sample_health(panel, source, hash, reinterpret_cast<std::uint64_t>(image), true);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start);
        std::cout << "{\"elapsed_ms\":" << ms.count() << ",\"quest\":[" << source.last.id << ','
                  << source.last.state << "],\"reads\":" << source.reads << ",\"failed_reads\":"
                  << source.failures << ",\"monsters\":[";
        bool comma = false;
        for (const auto& row : panel.rows()) {
            const auto& r = row.reading;
            if (comma) std::cout << ',';
            comma = true;
            std::cout << "{\"instance\":\"0x" << std::hex << r.instance << std::dec
                      << "\",\"monster_id\":" << r.species << ",\"name\":\"" << row.name
                      << "\",\"hp\":" << std::setprecision(9) << r.current << ",\"max_hp\":" << r.maximum << '}';
        }
        std::cout << "]}\n" << std::flush;
        if (!std::cout) return 1;
        do { next += std::chrono::milliseconds(200); } while (next <= Clock::now());
        std::this_thread::sleep_until(std::min(next, end));
    }
    std::cout << "{\"finished_at_ms\":" <<
        std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count() << "}\n";
    return 0;
}

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) return 1;
    wchar_t* tail{};
    const DWORD pid = wcstoul(argv[1], &tail, 10);
    if (!pid || *tail) return 1;
    HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | SYNCHRONIZE, FALSE, pid);
    if (!process) return 1;
    const int result = run(process, pid);
    CloseHandle(process);
    return result;
}
