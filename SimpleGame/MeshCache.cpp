#include "stdafx.h"
#include "MeshCache.h"
#include "RuntimePaths.h"
#include <cmath>
#include <chrono>
#include <utility>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace game
{
namespace
{
static_assert(sizeof(RectInstance) == 7 * sizeof(float), "Cache requires packed float records.");
static_assert(sizeof(float) == 4, "Cache requires 32-bit floats.");
const char Magic[8] = {'P', 'X', 'R', 'E', 'C', 'T', '0', '1'};
const std::uint32_t Version = 1;
const std::uint32_t MaxRects = 1024 * 1024;

std::uint64_t Hash(const void *data, std::size_t size)
{
    auto bytes = static_cast<const unsigned char *>(data);
    std::uint64_t result = 14695981039346656037ull;
    for (std::size_t i = 0; i < size; ++i)
    {
        result ^= bytes[i];
        result *= 1099511628211ull;
    }
    return result;
}

template <class T> void Write(std::ostream &stream, const T &value)
{
    stream.write(reinterpret_cast<const char *>(&value), sizeof(value));
}

template <class T> void Read(std::istream &stream, T &value)
{
    stream.read(reinterpret_cast<char *>(&value), sizeof(value));
}
} // namespace

void MeshCache::Initialize(std::wstring directory, std::function<void(const std::string &)> log)
{
    directory_ = std::move(directory);
    log_ = std::move(log);
    diskAvailable_ = EnsureDirectory(directory_);
    log_(std::string("mesh_cache_directory ") + Utf8Path(directory_) +
         (diskAvailable_ ? " disk=enabled" : " disk=unavailable memory_only=true"));
}

bool MeshCache::Load(const std::wstring &path, const std::string &key, RectMesh &mesh)
{
    std::ifstream file(path.c_str(), std::ios::binary);
    if (!file)
    {
        return false;
    }

    char magic[8] = {};
    std::uint32_t version = 0, keySize = 0, count = 0;
    std::uint64_t checksum = 0;
    file.read(magic, sizeof(magic));
    Read(file, version);
    Read(file, keySize);
    Read(file, count);
    Read(file, checksum);
    bool valid = file && !std::memcmp(magic, Magic, sizeof(Magic)) && version == Version &&
                 keySize == key.size() && keySize > 0 && keySize <= 4096 && count <= MaxRects;
    if (valid)
    {
        std::string storedKey(keySize, '\0');
        file.read(&storedKey[0], keySize);
        valid = file && storedKey == key;
    }

    if (valid)
    {
        mesh.resize(count);
        file.read(reinterpret_cast<char *>(mesh.data()), count * sizeof(RectInstance));
        valid = file && Hash(mesh.data(), mesh.size() * sizeof(RectInstance)) == checksum &&
                file.peek() == std::char_traits<char>::eof();
        for (const auto &r : mesh)
        {
            valid = valid && std::isfinite(r.x) && std::isfinite(r.y) &&
                    std::isfinite(r.halfWidth) && std::isfinite(r.halfHeight) &&
                    std::isfinite(r.r) && std::isfinite(r.g) && std::isfinite(r.b) &&
                    r.halfWidth >= 0 && r.halfHeight >= 0;
        }
    }

    if (!valid)
    {
        mesh.clear();
        ++stats_.invalid;
        log_("cache_invalid key=" + key + " action=rebuild");
    }
    return valid;
}

bool MeshCache::Save(const std::wstring &path, const std::string &key, const RectMesh &mesh)
{
    if (key.size() > 4096 || mesh.size() > MaxRects)
    {
        return false;
    }
    const std::wstring temporary = path + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    std::ofstream file(temporary.c_str(), std::ios::binary | std::ios::trunc);
    if (!file)
    {
        return false;
    }

    file.write(Magic, sizeof(Magic));
    Write(file, Version);
    Write(file, static_cast<std::uint32_t>(key.size()));
    Write(file, static_cast<std::uint32_t>(mesh.size()));
    Write(file, Hash(mesh.data(), mesh.size() * sizeof(RectInstance)));
    file.write(key.data(), key.size());
    file.write(reinterpret_cast<const char *>(mesh.data()), mesh.size() * sizeof(RectInstance));
    file.flush();
    const bool written = static_cast<bool>(file);
    file.close();
    if (!written || file.fail())
    {
        DeleteFileW(temporary.c_str());
        return false;
    }
    if (!MoveFileExW(
            temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        DeleteFileW(temporary.c_str());
        return false;
    }
    return true;
}

const RectMesh &MeshCache::Get(const std::string &key, const std::function<RectMesh()> &build)
{
    auto found = meshes_.find(key);
    if (found != meshes_.end())
    {
        RecordReuse();
        return found->second;
    }

    const auto start = std::chrono::steady_clock::now();
    std::wostringstream filename;
    filename << std::hex << std::setw(16) << std::setfill(L'0') << Hash(key.data(), key.size());
    const std::wstring path = directory_ + L"/" + filename.str() + L".pxmesh";
    RectMesh mesh;
    const bool loaded = diskAvailable_ && Load(path, key, mesh);
    if (loaded)
    {
        ++stats_.loads;
    }
    else
    {
        mesh = build();
        ++stats_.builds;
        if (diskAvailable_ && Save(path, key, mesh))
        {
            ++stats_.writes;
        }
        else
        {
            ++stats_.failures;
            log_("cache_write_failed key=" + key + " action=use_memory");
        }
    }

    stats_.residentBytes += mesh.size() * sizeof(RectInstance);
    const double ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    log_(std::string(loaded ? "cache_load" : "cache_build") + " key=" + key +
         " rectangles=" + std::to_string(mesh.size()) + " ms=" + std::to_string(ms));
    return meshes_.emplace(key, std::move(mesh)).first->second;
}

void MeshCache::RecordReuse()
{
    ++stats_.hits;
}

const MeshCacheStats &MeshCache::Stats() const
{
    return stats_;
}
} // namespace game
