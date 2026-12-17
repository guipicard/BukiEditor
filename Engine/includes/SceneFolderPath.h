#pragma once
#include <string>
#include <cctype>

namespace buki::SceneFolderPath
{
    inline bool ValidName(const std::string& name)
    {
        if (name.empty() || name == "." || name == "..") return false;
        if (std::isspace(static_cast<unsigned char>(name.front())) ||
            std::isspace(static_cast<unsigned char>(name.back()))) return false;
        for (unsigned char c : name)
            if (c < 32 || c == 127 || c == '/' || c == '\\') return false;
        return true;
    }

    inline bool Valid(const std::string& path)
    {
        if (path.empty()) return true;
        size_t start = 0;
        while (true)
        {
            const size_t slash = path.find('/', start);
            if (!ValidName(path.substr(start, slash == std::string::npos ? slash : slash - start)))
                return false;
            if (slash == std::string::npos) return true;
            start = slash + 1;
        }
    }

    inline std::string Parent(const std::string& path)
    {
        const size_t slash = path.rfind('/');
        return slash == std::string::npos ? std::string{} : path.substr(0, slash);
    }

    inline std::string Name(const std::string& path)
    {
        const size_t slash = path.rfind('/');
        return slash == std::string::npos ? path : path.substr(slash + 1);
    }

    inline std::string Join(const std::string& parent, const std::string& name)
    {
        return parent.empty() ? name : parent + "/" + name;
    }

    inline bool Within(const std::string& path, const std::string& root)
    {
        return path == root || (!root.empty() && path.size() > root.size() &&
            path.compare(0, root.size(), root) == 0 && path[root.size()] == '/');
    }
}
