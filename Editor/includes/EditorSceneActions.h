#pragma once

#include <string>

namespace buki
{
    struct EditorState;

    void RequestOpenScene(
        EditorState& state,
        const std::string& path);

    void RequestRevertScene(EditorState& state);

    bool SaveCurrentEditorScene(EditorState& state);
}