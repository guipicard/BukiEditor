#include "EditorDocument.h"
#include <cassert>
#include <stdexcept>
#include <string>


struct Model { int value = 0; };
using Doc = buki::EditorDocument<Model>;
Doc make(std::size_t limit = 128) { return Doc(Model{}, [](const Model& a, const Model& b) {return a.value == b.value; }, limit); }
void edit(Doc& d, int value) { d.BeginEdit("Value"); d.EditData().value = value; d.CommitEdit(); }
int main() {
	auto d = make();
	assert(!d.IsModified() && !d.CanUndo() && !d.CanRedo());
	d.BeginEdit("Drag"); for (int i = 1; i <= 100; ++i)d.EditData().value = i;
	assert(d.IsModified() && !d.CanUndo());
	assert(d.CommitEdit() && d.UndoCount() == 1 && d.UndoLabel() == "Drag");
	assert(d.Undo() && !d.IsModified() && d.Data().value == 0);
	assert(d.Redo() && d.IsModified() && d.Data().value == 100);
	bool called = false;
	assert(!d.Save([&](const Model&) {called = true; return false; }));
	assert(called && d.IsModified());
	assert(d.Save([](const Model&) {return true; }) && !d.IsModified());
	d.Undo(); assert(d.IsModified()); d.Redo(); assert(!d.IsModified());
	d.Undo(); d.BeginEdit("No-op"); assert(!d.CommitEdit() && d.CanRedo());
	edit(d, 20); assert(!d.CanRedo() && d.IsModified());
	d.BeginEdit("Cancel"); d.EditData().value = 90; d.CancelEdit();
	assert(d.Data().value == 20 && d.UndoCount() == 1);
	edit(d, 100); assert(!d.IsModified());
	d.BeginEdit("Protected"); bool rejected = false;
	try { d.Save([](const Model&) {return true; }); }
	catch (const std::logic_error&) { rejected = true; }
	assert(rejected); d.CancelEdit();
	auto before = d.Data().value;
	try { d.Save([](const Model&)->bool {throw std::runtime_error("I/O"); }); }
	catch (const std::runtime_error&) {}
	assert(d.Data().value == before && !d.IsModified());
	d.AcceptLoaded(Model{ 7 }); assert(!d.IsModified() && !d.CanUndo() && !d.CanRedo());
	auto bounded = make(2); edit(bounded, 1); edit(bounded, 2); edit(bounded, 3);
	assert(bounded.UndoCount() == 2); bounded.Undo(); bounded.Undo(); assert(bounded.Data().value == 1 && !bounded.CanUndo());
	auto disabled = make(0); edit(disabled, 1); assert(disabled.IsModified() && !disabled.CanUndo());
	auto guarded = make(); bool blocked = false; try { guarded.EditData(); }
	catch (const std::logic_error&) { blocked = true; }assert(blocked);
	return 0;
}
