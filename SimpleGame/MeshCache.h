#pragma once
#include "RenderMetrics.h"
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace game
{
using RectMesh = std::vector<RectInstance>;

class MeshCache
{
  public:
    void Initialize(std::wstring directory, std::function<void(const std::string &)> log);
    const RectMesh &Get(const std::string &key, const std::function<RectMesh()> &build);
    void RecordReuse();
    const MeshCacheStats &Stats() const;

  private:
    bool Load(const std::wstring &path, const std::string &key, RectMesh &mesh);
    bool Save(const std::wstring &path, const std::string &key, const RectMesh &mesh);

    std::wstring directory_;
    bool diskAvailable_ = false;
    std::map<std::string, RectMesh> meshes_;
    std::function<void(const std::string &)> log_;
    MeshCacheStats stats_;
};
} // namespace game
