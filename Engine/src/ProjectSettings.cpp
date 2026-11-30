#include "ProjectSettings.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <filesystem>
#include <fstream>

using json = nlohmann::json;
namespace fs = std::filesystem;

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