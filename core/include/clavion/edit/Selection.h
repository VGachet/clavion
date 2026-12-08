// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Pattern.h"

#include <algorithm>
#include <vector>

namespace clv {

/** Set of selected note ids (sorted vector: small, cache-friendly). */
class Selection
{
public:
    bool empty() const noexcept { return ids_.empty(); }
    std::size_t size() const noexcept { return ids_.size(); }
    const std::vector<NoteId>& ids() const noexcept { return ids_; }

    bool contains(NoteId id) const noexcept { return std::binary_search(ids_.begin(), ids_.end(), id); }

    void add(NoteId id)
    {
        const auto it = std::lower_bound(ids_.begin(), ids_.end(), id);
        if (it == ids_.end() || *it != id)
            ids_.insert(it, id);
    }

    void remove(NoteId id)
    {
        const auto it = std::lower_bound(ids_.begin(), ids_.end(), id);
        if (it != ids_.end() && *it == id)
            ids_.erase(it);
    }

    void toggle(NoteId id) { contains(id) ? remove(id) : add(id); }
    void clear() noexcept { ids_.clear(); }

    void set(std::vector<NoteId> ids)
    {
        ids_ = std::move(ids);
        std::sort(ids_.begin(), ids_.end());
        ids_.erase(std::unique(ids_.begin(), ids_.end()), ids_.end());
    }

    /** Drops ids that no longer exist in the pattern. */
    void prune(const Pattern& p)
    {
        ids_.erase(std::remove_if(ids_.begin(), ids_.end(), [&](NoteId id) { return p.find(id) == nullptr; }),
                   ids_.end());
    }

    bool operator==(const Selection& o) const noexcept { return ids_ == o.ids_; }

private:
    std::vector<NoteId> ids_;
};

/** FL rule used by most commands: the selection if any, else every note. */
std::vector<NoteId> targetIds(const Pattern& p, const Selection& s);

} // namespace clv
