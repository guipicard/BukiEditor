#pragma once
#include <filesystem>
#include <set>
#include <string>
#include <vector>

namespace buki
{
	class Entity;
	struct EditorState;

	class HierarchyPanel
	{
	public:
		void Render(EditorState& state);
		void SaveEntityAsPrefab(Entity* entity, const std::filesystem::path& path);

	private:
		char m_Search[128]{};
		std::set<std::string> m_OpenFolders;
		std::vector<Entity*> m_DragEntities;
		bool m_RenameRequested = false;
		bool m_RenameIsFolder = false;
		std::string m_RenamePath;
		Entity* m_RenameEntity = nullptr;
		char m_RenameBuffer[256]{};
		std::string m_Error;
	};
}
