#pragma once

#include <string>
#include <vector>

namespace buki
{
    struct ProjectSettings
    {
        static std::string SceneFilePath(const std::string& sceneName);
        static bool SceneFileExists(const std::string& sceneName);
        static std::vector<std::string> ScanSceneFolder();
        static bool IsBuildableScenePath(const std::string& assetRelativePath);


        bool Load(const std::string& relativePath);
        bool Save(const std::string& relativePath) const;
        bool Contains(const std::string& sceneName) const;

        std::string startScene = "Menu";
        std::vector<std::string> scenes;

        int referenceWidth = 1920;
        int referenceHeight = 1080;
        std::string aspectMode = "keep";

    };
}