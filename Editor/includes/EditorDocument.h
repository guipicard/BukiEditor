#pragma once
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace buki
{
	// T must be a value-only authoring model. Equal compares persisted content.
	// This class is editor-thread only; persistence callbacks must not mutate it.
	template<class T>
	class EditorDocument
	{
	public:
		using Equal = std::function<bool(const T&, const T&)>;
		struct Change { std::string label; T before; T after; };

		EditorDocument(T initial, Equal equal, std::size_t undoLimit = 128)
			: m_Data(std::move(initial)), m_Saved(m_Data),
			m_Equal(std::move(equal)), m_UndoLimit(undoLimit)
		{
			if (!m_Equal) throw std::invalid_argument("An equality function is required");
		}

		const T& Data() const { return m_Data; }
		bool IsModified() const { return !m_Equal(m_Data, m_Saved); }
		bool IsEditing() const { return m_Editing; }
		bool CanUndo() const { return !m_Editing && m_Cursor > 0; }
		bool CanRedo() const { return !m_Editing && m_Cursor < m_History.size(); }
		std::size_t UndoCount() const { return m_Cursor; }
		std::size_t RedoCount() const { return m_History.size() - m_Cursor; }
		std::size_t Revision() const { return m_Revision; }
		std::string UndoLabel() const { return CanUndo() ? m_History[m_Cursor - 1].label : ""; }
		std::string RedoLabel() const { return CanRedo() ? m_History[m_Cursor].label : ""; }

		void BeginEdit(std::string label)
		{
			RequireIdle();
			m_Before = m_Data;
			m_Label = std::move(label);
			m_Editing = true;
		}

		T& EditData()
		{
			if (!m_Editing) throw std::logic_error("BeginEdit must precede EditData");
			return m_Data;
		}

		bool CommitEdit()
		{
			if (!m_Editing) throw std::logic_error("No edit is active");
			const bool changed = !m_Equal(m_Before, m_Data);
			if (changed)
			{
				// A no-op edit must not erase the redo branch.
				m_History.erase(m_History.begin() + m_Cursor, m_History.end());
				if (m_UndoLimit != 0)
				{
					m_History.push_back(Change{ m_Label, m_Before, m_Data });
					if (m_History.size() > m_UndoLimit)
						m_History.erase(m_History.begin());
				}
				m_Cursor = m_History.size();
				++m_Revision;
			}
			m_Editing = false;
			m_Label.clear();
			return changed;
		}

		void CancelEdit()
		{
			if (!m_Editing) return;
			m_Data = m_Before;
			m_Editing = false;
			m_Label.clear();
		}

		bool Undo()
		{
			RequireIdle();
			if (!CanUndo()) return false;
			m_Data = m_History[m_Cursor - 1].before;
			--m_Cursor;
			++m_Revision;
			return true;
		}

		bool Redo()
		{
			RequireIdle();
			if (!CanRedo()) return false;
			m_Data = m_History[m_Cursor].after;
			++m_Cursor;
			++m_Revision;
			return true;
		}

		// Writer returns false on failure and must not mutate this document.
		// Exceptions propagate; the saved baseline is unchanged on failure.
		template<class Writer>
		bool Save(Writer&& writer)
		{
			RequireIdle();
			if (!std::forward<Writer>(writer)(static_cast<const T&>(m_Data)))
				return false;
			m_Saved = m_Data;
			return true;
		}

		// Call only AFTER a complete, successful disk load into a temporary value.
		// Caller owns confirmation, dependency refresh, selection reconciliation.
		void AcceptLoaded(T loaded)
		{
			RequireIdle();
			m_Data = std::move(loaded);
			m_Saved = m_Data;
			m_History.clear();
			m_Cursor = 0;
			++m_Revision;
		}

	private:
		void RequireIdle() const
		{
			if (m_Editing) throw std::logic_error("Finish or cancel the active edit first");
		}
		T m_Data;
		T m_Saved;
		T m_Before{};
		Equal m_Equal;
		std::size_t m_UndoLimit;
		std::vector<Change> m_History;
		std::size_t m_Cursor = 0;
		std::size_t m_Revision = 0;
		bool m_Editing = false;
		std::string m_Label;
	};
}
