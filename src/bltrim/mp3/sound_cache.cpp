#include "bltrim/mp3/sound_cache.h"

#include "blcore/blcore.h"
#include "blcore/util/logging.h"

#include <fstream>
#include <optional>
#include <type_traits>
#include <vector>

namespace bltrim {

namespace fs = blcore::fs;

namespace {

struct FileHeader {
    uint32_t version;
    uint32_t quality;

    bool operator==(const FileHeader&) const = default;
};

struct RecordHeader {
    uint64_t ogg_hash;
    uint64_t mp3_size;
};

template <typename T>
requires std::is_trivially_copyable_v<T>
bool read_raw(std::istream& in, T& value) {
    in.read(reinterpret_cast<char*>(&value), sizeof(value));
    return static_cast<bool>(in);
}

bool read_raw(std::istream& in, std::span<uint8_t> bytes) {
    in.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(in);
}

template <typename T>
requires std::is_trivially_copyable_v<T>
void write_raw(std::ostream& out, const T& value) {
    out.write(reinterpret_cast<const char*>(&value), sizeof(value));
}

void write_raw(std::ostream& out, std::span<const uint8_t> bytes) {
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
}

std::optional<FileHeader> read_file_header(const fs::path& path) {
    std::ifstream in{path, std::ios::binary};
    FileHeader header{};
    if (!read_raw(in, header)) {
        return std::nullopt;
    }
    return header;
}

}  // namespace

void SoundCache::open(const fs::path& path, uint32_t quality) {
    constexpr uint32_t VERSION{1};
    const FileHeader expected{.version = VERSION, .quality = quality};

    m_Path = path;
    const std::optional<FileHeader> found = read_file_header(path);
    if (found == expected) {
        build_index();
        return;
    }

    if (found.has_value()) {
        BLCORE_INFO(L"{} is of a different version or quality, recreating cache", path.wstring());
    }
    std::ofstream out{path, std::ios::binary | std::ios::trunc};
    write_raw(out, expected);
}

std::vector<uint8_t> SoundCache::find(uint64_t hash) const {
    const auto it = m_Index.find(hash);
    if (it == m_Index.end()) {
        return std::vector<uint8_t>{};
    }

    const Slot& slot = it->second;
    std::vector<uint8_t> mp3(static_cast<size_t>(slot.size));
    std::ifstream in{m_Path, std::ios::binary};
    in.seekg(static_cast<std::streamoff>(slot.offset));
    return read_raw(in, std::span{mp3}) ? mp3 : std::vector<uint8_t>{};
}

void SoundCache::append(uint64_t hash, std::span<const uint8_t> mp3) {
    std::error_code error{};
    const uint64_t data = fs::file_size(m_Path, error) + sizeof(RecordHeader);

    std::ofstream out{m_Path, std::ios::binary | std::ios::app};
    write_raw(out, RecordHeader{.ogg_hash = hash, .mp3_size = mp3.size()});
    write_raw(out, mp3);
    if (out) {
        m_Index[hash] = Slot{.offset = data, .size = mp3.size()};
    }
}

void SoundCache::build_index() {
    std::error_code error{};
    const uint64_t file_size = fs::file_size(m_Path, error);

    uint64_t end{sizeof(FileHeader)};
    {
        std::ifstream in{m_Path, std::ios::binary};
        in.seekg(sizeof(FileHeader));
        RecordHeader record{};
        while (read_raw(in, record) && end + sizeof(record) + record.mp3_size <= file_size) {
            const uint64_t data = end + sizeof(record);
            m_Index[record.ogg_hash] = Slot{.offset = data, .size = record.mp3_size};
            end = data + record.mp3_size;
            in.seekg(static_cast<std::streamoff>(record.mp3_size), std::ios::cur);
        }
    }

    if (end < file_size) {
        fs::resize_file(m_Path, end, error);
    }
    BLCORE_INFO(L"{}: {} MP3s", m_Path.wstring(), m_Index.size());
}

}  // namespace bltrim
