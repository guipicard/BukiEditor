#pragma once

#include <string>
#include <vector>

namespace buki
{
    struct ProjectSettings
    {
        std::string startScene = "Menu";
        std::vector<std::string> scenes;

        int referenceWidth = 1920;
        int referenceHeight = 1080;
        std::string aspectMode = "keep";

        bool Load(const std::string& relativePath);
        bool Save(const std::string& relativePath) const;
        bool Contains(const std::string& sceneName) const;
    };
}