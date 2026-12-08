// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/edit/History.h"
#include "clavion/edit/Selection.h"

#include <unordered_map>

namespace clv {

std::vector<NoteId> targetIds(const Pattern& p, const Selection& s)
{
    std::vector<NoteId> ids;
    if (! s.empty())
    {
        for (auto id : s.ids())
            if (p.find(id) != nullptr)
                ids.push_back(id);
        if (! ids.empty())
            return ids;
    }

    ids.reserve(p.size());
    for (const auto& n : p.notes())
        ids.push_back(n.id);
    return ids;
}

Edit diffPatterns(const Pattern& before, const Pattern& after, std::string name)
{
    Edit e;
    e.name = std::move(name);
    e.lengthBefore = before.length();
    e.lengthAfter = after.length();

    std::unordered_map<NoteId, const Note*> old;
    old.reserve(before.size());
    for (const auto& n : before.notes())
        old.emplace(n.id, &n);

    for (const auto& n : after.notes())
    {
        const auto it = old.find(n.id);
        if (it == old.end())
            e.changes.push_back({ std::nullopt, n });
        else
        {
            if (! (*it->second == n))
                e.changes.push_back({ *it->second, n });
            old.erase(it);
        }
    }

    for (const auto& n : before.notes())
        if (old.count(n.id) != 0)
            e.changes.push_back({ n, std::nullopt });

    return e;
}

void applyEdit(Pattern& p, const Edit& e, bool forward)
{
    for (const auto& c : e.changes)
    {
        const auto& from = forward ? c.before : c.after;
        const auto& to = forward ? c.after : c.before;

        if (from && ! to)
            p.remove(from->id);
        else if (! from && to)
            p.add(*to);
        else if (from && to)
            p.update(*to);
    }
    p.setLength(forward ? e.lengthAfter : e.lengthBefore);
}

void History::push(Edit e)
{
    if (e.empty())
        return;

    while (edits_.size() > cursor_)
    {
        bytes_ -= edits_.back().bytes();
        edits_.pop_back();
    }

    bytes_ += e.bytes();
    edits_.push_back(std::move(e));
    cursor_ = edits_.size();

    while (bytes_ > maxBytes_ && edits_.size() > 1)
    {
        bytes_ -= edits_.front().bytes();
        edits_.erase(edits_.begin());
        --cursor_;
    }
}

std::string History::undo(Pattern& p)
{
    if (! canUndo())
        return {};
    const auto& e = edits_[--cursor_];
    applyEdit(p, e, false);
    return e.name;
}

std::string History::redo(Pattern& p)
{
    if (! canRedo())
        return {};
    const auto& e = edits_[cursor_++];
    applyEdit(p, e, true);
    return e.name;
}

} // namespace clv
