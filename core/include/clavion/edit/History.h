// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Pattern.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace clv {

/** One note before/after an edit. before = nullopt: added. after = nullopt: removed. */
struct NoteChange
{
    std::optional<Note> before;
    std::optional<Note> after;
};

/** A reversible edit stored as a diff (memory proportional to the change). */
struct Edit
{
    std::string name;
    std::vector<NoteChange> changes;
    Tick lengthBefore = 0;
    Tick lengthAfter = 0;

    bool empty() const noexcept { return changes.empty() && lengthBefore == lengthAfter; }
    std::size_t bytes() const noexcept { return sizeof(Edit) + changes.size() * sizeof(NoteChange) + name.size(); }
};

/** Diff between two states of the same pattern (notes matched by id). */
Edit diffPatterns(const Pattern& before, const Pattern& after, std::string name);

/** Applies an edit forward (redo) or backward (undo). */
void applyEdit(Pattern& p, const Edit& e, bool forward);

/** Undo/redo history. Lives in the processor so it survives editor close. */
class History
{
public:
    explicit History(std::size_t maxBytes = 64u << 20) : maxBytes_(maxBytes) {}

    /** Records an edit (ignored if empty). Clears the redo branch. */
    void push(Edit e);

    bool canUndo() const noexcept { return cursor_ > 0; }
    bool canRedo() const noexcept { return cursor_ < edits_.size(); }

    /** Returns the name of the undone edit, or empty if nothing to undo. */
    std::string undo(Pattern& p);
    std::string redo(Pattern& p);

    std::string undoName() const { return canUndo() ? edits_[cursor_ - 1].name : std::string(); }
    std::string redoName() const { return canRedo() ? edits_[cursor_].name : std::string(); }

    std::size_t size() const noexcept { return edits_.size(); }
    std::size_t bytes() const noexcept { return bytes_; }
    void clear() noexcept { edits_.clear(); cursor_ = 0; bytes_ = 0; }

private:
    std::vector<Edit> edits_;
    std::size_t cursor_ = 0;
    std::size_t bytes_ = 0;
    std::size_t maxBytes_;
};

} // namespace clv
