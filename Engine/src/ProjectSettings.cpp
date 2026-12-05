#include "ProjectSettings.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>

using json = nlohmann::json;
namespace fs = std::filesystem;

std::string buki::ProjectSettings::SceneFilePath(const std::string& sceneName)
{
    return "../Deployment/Scenes/" + sceneName + ".scene";
}

bool buki::ProjectSettings::SceneFileExists(const std::string& sceneName)
{
    std::error_code errorCode;
    return fs::exists(fs::absolute(SceneFilePath(sceneName)), errorCode);
}

std::vector<std::string> buki::ProjectSettings::ScanSceneFolder()
{
    std::vector<std::string> names;
    std::error_code errorCode;

    const fs::path folder = fs::absolute("../Deployment/Scenes");

    for (const fs::directory_entry& entry : fs::directory_iterator(folder, errorCode))
    {
        if (!entry.is_regular_file() || entry.path().extension() != ".scene")
        {
            continue;
        }

        const std::string name = entry.path().stem().string();

        if (name.rfind("__", 0) == 0)
        {
            continue;
        }

        names.push_back(name);
    }

    std::sort(names.begin(), names.end());
    return names;
}

bool buki::ProjectSettings::IsBuildableScenePath(const std::string& assetRelativePath)
{
    if (assetRelativePath.empty())
    {
        return false;
    }

    const std::string name = fs::path(assetRelativePath).stem().string();
    const fs::path candidate = fs::absolute(fs::path("../Deployment") / assetRelativePath);
    const fs::path expected = fs::absolute(SceneFilePath(name));

    std::error_code errorCode;
    return fs::exists(candidate, errorCode) && fs::equivalent(candidate, expected, errorCode);
}

bool buki::ProjectSettings::Load(const std::string& relativePath)
{
    std::ifstream file(fs::absolute(fs::path("../Deployment") / relativePath));

    if (!file.is_open())
    {
        return false;
    }

    json doc;

    try
    {
        file >> doc;
    }
    catch (const std::exception&)
    {
        return false;
    }

    startScene = doc.value("startScene", startScene);
    scenes.clear();

    if (doc.contains("scenes") && doc["scenes"].is_array())
    {
        for (const json& entry : doc["scenes"])
        {
            if (entry.is_string())
            {
                scenes.push_back(entry.get<std::string>());
            }
        }
    }

    if (doc.contains("display") && doc["display"].is_object())
    {
        const json& display = doc["display"];
        referenceWidth = display.value("referenceWidth", referenceWidth);
        referenceHeight = display.value("referenceHeight", referenceHeight);
        aspectMode = display.value("aspectMode", aspectMode);
    }

    return true;
}

bool buki::ProjectSettings::Save(const std::string& relativePath) const
{
    json doc;
    doc["startScene"] = startScene;
    doc["scenes"] = scenes;
    doc["display"]["referenceWidth"] = referenceWidth;
    doc["display"]["referenceHeight"] = referenceHeight;
    doc["display"]["aspectMode"] = aspectMode;

    std::ofstream file(fs::absolute(fs::path("../Deployment") / relativePath));

    if (!file.is_open())
    {
        return false;
    }

    file << doc.dump(4);
    return true;
}

bool buki::ProjectSettings::Contains(const std::string& sceneName) const
{
    return std::find(scenes.begin(), scenes.end(), sceneName) != scenes.end();
}
