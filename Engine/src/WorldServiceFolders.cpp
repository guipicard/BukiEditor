#include "WorldService.h"
#include "Entity.h"
#include "SceneFolderPath.h"
#include <algorithm>

namespace fp = buki::SceneFolderPath;

bool buki::WorldService::EnsureSceneFolder(const std::string& path)
{
    if (!fp::Valid(path)) return false;
    if (path.empty()) return true;
    std::string prefix;
    size_t start = 0;
    while (true)
    {
        const size_t slash = path.find('/', start);
        prefix = fp::Join(prefix, path.substr(start,
            slash == std::string::npos ? slash : slash - start));
        m_SceneFolders.insert(prefix);
        if (slash == std::string::npos) break;
        start = slash + 1;
    }
    return true;
}

std::string buki::WorldService::CreateSceneFolder(
    const std::string& parent, const std::string& baseName)
{
    if (!fp::ValidName(baseName) ||
        (!parent.empty() && m_SceneFolders.count(parent) == 0)) return {};
    std::string name = baseName;
    int suffix = 1;
    while (m_SceneFolders.count(fp::Join(parent, name)))
        name = baseName + " (" + std::to_string(suffix++) + ")";
    const std::string path = fp::Join(parent, name);
    m_SceneFolders.insert(path);
    return path;
}

bool buki::WorldService::SetEntitySceneFolder(Entity* entity, const std::string& path)
{
    if (entity == nullptr ||
        std::find(m_EntityInWorld.begin(), m_EntityInWorld.end(), entity) == m_EntityInWorld.end() ||
        (!path.empty() && m_SceneFolders.count(path) == 0)) return false;
    if (entity->GetSceneFolder() == path) return false;
    entity->SetSceneFolder(path);
    return true;
}

bool buki::WorldService::RelocateSceneFolder(
    const std::string& source, const std::string& destination)
{
    if (source.empty() || !fp::Valid(destination) || destination.empty() ||
        m_SceneFolders.count(source) == 0 || source == destination ||
        fp::Within(destination, source)) return false;
    const std::string parent = fp::Parent(destination);
    if (!parent.empty() && m_SceneFolders.count(parent) == 0) return false;

    auto replacement = m_SceneFolders;
    for (const std::string& path : m_SceneFolders)
    {
        if (!fp::Within(path, source)) continue;
        const std::string target = destination + path.substr(source.size());
        if (m_SceneFolders.count(target) && !fp::Within(target, source)) return false;
        replacement.erase(path);
        replacement.insert(target);
    }
    m_SceneFolders.swap(replacement);
    for (Entity* entity : m_EntityInWorld)
    {
        if (entity != nullptr && fp::Within(entity->GetSceneFolder(), source))
            entity->SetSceneFolder(destination + entity->GetSceneFolder().substr(source.size()));
    }
    return true;
}

bool buki::WorldService::RenameSceneFolder(
    const std::string& source, const std::string& name)
{
    return fp::ValidName(name) &&
        RelocateSceneFolder(source, fp::Join(fp::Parent(source), name));
}

bool buki::WorldService::MoveSceneFolder(
    const std::string& source, const std::string& parent)
{
    if (!parent.empty() && m_SceneFolders.count(parent) == 0) return false;
    return RelocateSceneFolder(source, fp::Join(parent, fp::Name(source)));
}

bool buki::WorldService::DeleteSceneFolder(const std::string& source)
{
    if (source.empty() || m_SceneFolders.count(source) == 0) return false;
    const std::string parent = fp::Parent(source);
    for (Entity* entity : m_EntityInWorld)
        if (entity != nullptr && fp::Within(entity->GetSceneFolder(), source))
            entity->SetSceneFolder(parent);
    for (auto it = m_SceneFolders.begin(); it != m_SceneFolders.end();)
        if (fp::Within(*it, source)) it = m_SceneFolders.erase(it);
        else ++it;
    return true;
}
