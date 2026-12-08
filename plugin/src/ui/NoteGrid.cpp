// SPDX-License-Identifier: GPL-3.0-or-later
#include "NoteGrid.h"

#include "../PluginEditor.h"
#include "../platform/NativeKeys.h"
#include "clavion/model/Scale.h"

namespace ui {

namespace {

bool leftShift(const juce::MouseEvent& e)
{
    // Without native side info, any Shift counts as the left one.
    return e.mods.isShiftDown() && ! clv::native::isRightShiftDown();
}

bool rightShift(const juce::MouseEvent& e)
{
    return e.mods.isShiftDown() && clv::native::isRightShiftDown();
}

} // namespace

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------
juce::Rectangle<float> NoteGrid::noteRect(const clv::Note& n) const
{
    // 1 px gap before each note and above it: a 13 px row holds a 12 px note.
    const auto& v = ed_.view;
    const float x0 = v.tickToX(static_cast<double>(n.start));
    const float x1 = v.tickToX(static_cast<double>(n.end()));
    return { x0 + 1.0f, v.keyToY(n.key) + 1.0f, std::max(2.0f, x1 - x0 - 1.0f), std::max(2.0f, v.keyHeight - 1.0f) };
}

namespace {

/** Chrome note: reflection gradient, light rim, dark bottom edge, inner
    highlight and a 1 px drop shadow. */
void drawChromeNote(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour b, float alpha)
{
    const auto a = [alpha](juce::Colour c) { return c.withMultipliedAlpha(alpha); };
    g.setColour(a(juce::Colours::black));
    g.fillRect(r.withY(r.getBottom()).withHeight(1.0f));

    auto grad = theme::noteReflection(b, r.getY(), r.getBottom());
    grad.multiplyOpacity(alpha);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(r, 1.0f);

    if (r.getWidth() < 3.0f || r.getHeight() < 4.0f)
        return;
    g.setColour(a(theme::mix(b, juce::Colours::white, 0.75f)));
    g.fillRect(r.withHeight(1.0f).reduced(1.0f, 0.0f));
    g.fillRect(r.withWidth(1.0f).withTrimmedTop(1.0f).withTrimmedBottom(1.0f));
    g.fillRect(r.withLeft(r.getRight() - 1.0f).withTrimmedTop(1.0f).withTrimmedBottom(1.0f));
    g.setColour(a(theme::mix(b, juce::Colours::black, 0.60f)));
    g.fillRect(r.withTop(r.getBottom() - 1.0f).reduced(1.0f, 0.0f));
    g.setColour(a(juce::Colours::white.withAlpha(0.7f)));
    g.fillRect(juce::Rectangle<float>(r.getX() + 1.0f, r.getY() + 1.0f, r.getWidth() - 2.0f, 1.0f));
}

} // namespace

void NoteGrid::paint(juce::Graphics& g)
{
    const auto& v = ed_.view;
    const auto& doc = ed_.proc.doc();
    const auto& sel = ed_.proc.selection();
    const float w = static_cast<float>(getWidth());
    const float h = static_cast<float>(getHeight());
    const int lo = std::max(0, v.yToKey(h));
    const int hi = std::min(clv::kMaxKey, v.yToKey(0.0f));
    const auto& scale = doc.scale;

    // 1. Key rows and their separators
    g.fillAll(theme::rowOutOfScale);
    for (int k = lo; k <= hi; ++k)
    {
        juce::Colour c = theme::isBlackKey(k) ? theme::rowBlack : theme::rowWhite;
        if (scale.type != 0 && scale.shading != 1)
        {
            if (! clv::inScale(k, scale.root, scale.type))
                c = theme::rowOutOfScale;
            else if (k % 12 == scale.root)
                c = theme::mix(c, juce::Colours::white, 0.05f);
        }
        const float y = v.keyToY(k);
        g.setColour(c);
        g.fillRect(0.0f, y, w, v.keyHeight);
        g.setColour(k % 12 == 0 ? theme::rowLineC : theme::rowLine);
        g.fillRect(0.0f, y + v.keyHeight - 1.0f, w, 1.0f);
    }

    // 2. Steps, beats, bars
    const auto line = ed_.lineGrid();
    const auto bar = clv::ticksPerBar(doc.tsNumerator, doc.tsDenominator);
    const auto beat = clv::kPPQ * 4 / std::max<int>(1, doc.tsDenominator);
    const auto first = static_cast<clv::Tick>(v.scrollTick) / line * line;
    const auto last = static_cast<clv::Tick>(v.xToTickExact(w)) + line;
    for (auto t = first; t <= last; t += line)
    {
        g.setColour(t % bar == 0 ? theme::gridBar : (t % beat == 0 ? theme::gridBeat : theme::gridStep));
        g.fillRect(std::floor(v.tickToX(static_cast<double>(t))), 0.0f, 1.0f, h);
    }

    // 3. Past the pattern end, then the loop end line
    const float endX = std::floor(v.tickToX(static_cast<double>(doc.pattern.length())));
    if (endX < w)
    {
        g.setColour(theme::outOfLoop);
        g.fillRect(juce::Rectangle<float>(std::max(0.0f, endX), 0.0f, w - std::max(0.0f, endX), h));
        g.setColour(theme::text);
        g.fillRect(endX, 0.0f, 1.0f, h);
    }

    // 4-5. Notes: unselected by colour, then selected on top
    std::vector<const clv::Note*> visible;
    visible.reserve(doc.pattern.notes().size());
    for (const auto& n : doc.pattern.notes())
    {
        if (n.key < lo || n.key > hi)
            continue;
        const auto r = noteRect(n);
        if (r.getRight() < 0.0f || r.getX() > w)
            continue;
        visible.push_back(&n);
    }
    std::stable_sort(visible.begin(), visible.end(), [&sel](const clv::Note* a, const clv::Note* b) {
        const bool sa = sel.contains(a->id), sb = sel.contains(b->id);
        if (sa != sb)
            return sb;
        return ! sa && a->color < b->color;
    });

    const bool showLabels = v.keyHeight >= 10.0f;
    const auto labelFont = theme::ui(std::min(8.5f, v.keyHeight - 3.5f), theme::Weight::Bold);
    for (const auto* np : visible)
    {
        const auto& n = *np;
        const auto r = noteRect(n);
        const bool selected = sel.contains(n.id);
        const auto base = selected ? theme::selected : theme::noteColour(n.color);
        const float alpha = n.muted ? 0.35f : 1.0f;
        drawChromeNote(g, r, base, alpha);

        const auto ink = theme::mix(base, juce::Colours::black, 0.85f).withMultipliedAlpha(alpha);
        if (n.slide || n.porta)
        {
            juce::Path p;
            const float s = std::min(r.getHeight() - 4.0f, 7.0f);
            const float right = r.getRight() - 3.0f;
            if (n.slide)
                p.addTriangle(right - s, r.getBottom() - 2.0f, right, r.getBottom() - 2.0f, right, r.getBottom() - 2.0f - s);
            else
                p.addEllipse(right - s * 0.7f, r.getCentreY() - s * 0.35f, s * 0.7f, s * 0.7f);
            g.setColour(ink.withMultipliedAlpha(0.7f));
            g.fillPath(p);
        }
        if (n.repeats > 0)
        {
            const auto step = clv::repeatLength(n.repeats);
            g.setColour(ink.withMultipliedAlpha(0.45f));
            for (auto t = n.start + step; t < n.end() && step > 0; t += step)
                g.fillRect(std::floor(v.tickToX(static_cast<double>(t))), r.getY() + 2.0f, 1.0f, r.getHeight() - 4.0f);
        }
        if (n.group != 0)
        {
            g.setColour(ink.withMultipliedAlpha(0.6f));
            g.fillPath(theme::diamond({ r.getRight() - 4.5f, r.getY() + 4.0f }, 3.0f));
        }
        if (showLabels && r.getWidth() > 22.0f)
        {
            g.setColour(ink);
            g.setFont(labelFont);
            g.drawText(clv::keyName(n.key), r.withTrimmedLeft(3.0f).withTrimmedRight(2.0f),
                       juce::Justification::centredLeft, false);
        }
    }

    // 6. Gesture overlays and playhead
    if (gesture_ == Gesture::RectSelect || gesture_ == Gesture::ZoomRect)
    {
        const auto r = juce::Rectangle<float>(downPos_, getMouseXYRelative().toFloat());
        const auto c = gesture_ == Gesture::ZoomRect ? theme::secondary : theme::selected;
        g.setColour(c.withAlpha(0.10f));
        g.fillRect(r);
        g.setColour(c);
        g.drawRect(r, 1.0f);
    }
    if (gesture_ == Gesture::SliceLine)
    {
        const auto t = ed_.snapNearest(static_cast<clv::Tick>(downTick_), false);
        const float x = v.tickToX(static_cast<double>(t));
        const auto m = getMouseXYRelative().toFloat();
        g.setColour(theme::bright);
        g.drawLine(x, downPos_.y, x, m.y, 2.0f);
    }

    const double ph = ed_.playheadTick();
    if (ph >= 0.0)
    {
        g.setColour(theme::playhead.withAlpha(0.9f));
        g.fillRect(std::floor(v.tickToX(ph)), 0.0f, 1.0f, h);
    }
}

// ---------------------------------------------------------------------------
// Hit testing
// ---------------------------------------------------------------------------
const clv::Note* NoteGrid::noteAt(juce::Point<float> p) const
{
    const auto& notes = ed_.proc.doc().pattern.notes();
    const auto& sel = ed_.proc.selection();
    const clv::Note* best = nullptr;
    for (const auto& n : notes)
    {
        if (! noteRect(n).expanded(0.0f, 1.0f).contains(p))
            continue;
        if (best == nullptr || (sel.contains(n.id) && ! sel.contains(best->id)) || n.start >= best->start)
            best = &n;
    }
    return best;
}

bool NoteGrid::nearRightEdge(const clv::Note& n, juce::Point<float> p) const
{
    const auto r = noteRect(n);
    return p.x >= r.getRight() - std::min(7.0f, r.getWidth() * 0.35f);
}

bool NoteGrid::nearLeftEdge(const clv::Note& n, juce::Point<float> p) const
{
    const auto r = noteRect(n);
    return ed_.resizeFromLeft && p.x <= r.getX() + std::min(6.0f, r.getWidth() * 0.25f);
}

void NoteGrid::mouseMove(const juce::MouseEvent& e)
{
    const auto* n = noteAt(e.position);
    auto cursor = juce::MouseCursor::NormalCursor;
    switch (ed_.tool)
    {
        case Tool::Draw:
        case Tool::Paint:
            if (n != nullptr)
                cursor = nearRightEdge(*n, e.position) || nearLeftEdge(*n, e.position)
                           ? juce::MouseCursor::LeftRightResizeCursor
                           : juce::MouseCursor::DraggingHandCursor;
            else
                cursor = juce::MouseCursor::CrosshairCursor;
            break;
        case Tool::Slice: cursor = juce::MouseCursor::IBeamCursor; break;
        case Tool::Zoom: cursor = juce::MouseCursor::UpDownLeftRightResizeCursor; break;
        case Tool::Delete: cursor = juce::MouseCursor::CrosshairCursor; break;
        default: break;
    }
    setMouseCursor(cursor);

    const auto key = ed_.view.yToKey(e.position.y);
    const auto t = ed_.view.xToTick(e.position.x);
    if (n != nullptr)
        ed_.setStatus(juce::String(clv::keyName(n->key)) + "  " + juce::String(clv::formatProperty(ed_.laneProperty,
                          clv::getNormalized(*n, ed_.laneProperty))));
    else
        ed_.setStatus(juce::String(clv::keyName(std::clamp(key, 0, clv::kMaxKey))) + "  bar "
                      + juce::String(static_cast<double>(t) / static_cast<double>(clv::ticksPerBar()) + 1.0, 2));
}

// ---------------------------------------------------------------------------
// Mouse down: choose the gesture
// ---------------------------------------------------------------------------
void NoteGrid::startMoveLike(Gesture g, const clv::Note& anchor, const juce::MouseEvent& e)
{
    auto& proc = ed_.proc;
    auto& sel = proc.selection();
    anchor_ = anchor;
    ids_ = sel.contains(anchor.id) ? sel.ids() : clv::Ids { anchor.id };
    ids_ = clv::expandToGroups(proc.doc().pattern, ids_);
    if (! sel.contains(anchor.id))
        sel.clear();

    baseNotes_.clear();
    for (auto id : ids_)
        if (const auto* n = proc.doc().pattern.find(id))
            baseNotes_.push_back(*n);

    gesture_ = g;
    proc.beginGesture();

    // Last touched note becomes the brush (length + properties, PR-WIN-12).
    ed_.brush = anchor;
    ed_.brush.id = clv::kInvalidNoteId;
    if (g == Gesture::Move || g == Gesture::Clone)
    {
        lastAuditionKey_ = anchor.key;
        proc.auditionNoteOn(anchor.key, anchor.velocity);
    }
    juce::ignoreUnused(e);
}

void NoteGrid::mouseDown(const juce::MouseEvent& e)
{
    auto& proc = ed_.proc;
    if (proc.inGesture())
        return; // a tool panel preview owns the document

    downPos_ = e.position;
    downTick_ = std::max(0.0, ed_.view.xToTickExact(e.position.x));
    downKey_ = std::clamp(ed_.view.yToKey(e.position.y), 0, clv::kMaxKey);
    collected_.clear();
    painted_.clear();
    rightButton_ = e.mods.isRightButtonDown();
    const auto* hit = noteAt(e.position);
    const bool ctrl = e.mods.isCommandDown() || ed_.selectModeButton;
    const bool alt = e.mods.isAltDown();
    grabKeyboardFocus();

    // Middle button: pan the view (M-7).
    if (e.mods.isMiddleButtonDown() || (rightButton_ && leftShift(e)))
    {
        gesture_ = Gesture::Pan;
        panStartTick_ = ed_.view.scrollTick;
        panStartKey_ = ed_.view.topKey;
        return;
    }

    // Right-Shift + click: slice in any tool (SL-4).
    if (rightShift(e) && ed_.tool != Tool::Slice)
    {
        const auto at = ed_.snapNearest(static_cast<clv::Tick>(downTick_), alt);
        if (rightButton_)
            proc.edit("Slice", [&](clv::Pattern& p) { clv::sliceDeleteSmallest(p, at, downKey_, downKey_); });
        else
            proc.edit("Slice", [&](clv::Pattern& p) { clv::sliceAt(p, at, downKey_, downKey_); });
        return;
    }

    if (rightButton_)
    {
        if (ctrl)
        {
            gesture_ = Gesture::ZoomRect; // ZO-2
            return;
        }
        if (alt)
        {
            gesture_ = Gesture::Audition; // M-6
            const int key = hit != nullptr ? hit->key : downKey_;
            lastAuditionKey_ = key;
            proc.auditionNoteOn(key, hit != nullptr ? hit->velocity : ed_.brush.velocity);
            return;
        }
        if (ed_.tool == Tool::Zoom)
        {
            ed_.view.zoomAt(0.5, e.position.x);
            ed_.viewChanged();
            return;
        }
        if (ed_.tool == Tool::Select)
        {
            ed_.select({});
            return;
        }
        if (hit == nullptr)
        {
            if (! proc.selection().empty())
                ed_.select({}); // M-12: right click on empty deselects
            gesture_ = Gesture::Delete;
            proc.beginGesture();
            return;
        }
        gesture_ = Gesture::Delete;
        proc.beginGesture();
        collectUnder(e.position);
        return;
    }

    // ---- left button ----
    if (ctrl || ed_.tool == Tool::Select)
    {
        auto& sel = proc.selection();
        if (hit != nullptr && ed_.tool != Tool::Select && ! e.mods.isShiftDown())
        {
            // Ctrl+click on a note selects it (M-12)
            ed_.select(clv::expandToGroups(proc.doc().pattern, { hit->id }));
            return;
        }
        if (hit == nullptr && ctrl && e.getNumberOfClicks() == 1 && ! e.mods.isShiftDown())
            sel.clear();
        if (hit != nullptr && ed_.tool == Tool::Select)
        {
            const auto group = clv::expandToGroups(proc.doc().pattern, { hit->id });
            if (e.mods.isShiftDown())
                for (auto id : group)
                    sel.toggle(id);
            else if (! sel.contains(hit->id))
                ed_.select(group);
            // Select tool: dragging a selected note moves it.
            startMoveLike(Gesture::Move, *hit, e);
            ed_.documentChanged();
            return;
        }
        gesture_ = Gesture::RectSelect;
        rectToggle_ = e.mods.isShiftDown();
        rectBase_ = rectToggle_ ? sel.ids() : std::vector<clv::NoteId> {};
        ed_.documentChanged();
        return;
    }

    switch (ed_.tool)
    {
        case Tool::Zoom:
            gesture_ = Gesture::ZoomRect;
            return;

        case Tool::Playback:
            gesture_ = Gesture::Scrub;
            updateScrub(downTick_);
            return;

        case Tool::Delete:
            gesture_ = Gesture::Delete;
            proc.beginGesture();
            collectUnder(e.position);
            return;

        case Tool::Mute:
            gesture_ = Gesture::Mute;
            proc.beginGesture();
            collectUnder(e.position);
            return;

        case Tool::Slice:
            if (e.mods.isShiftDown())
            {
                const auto at = ed_.snapNearest(static_cast<clv::Tick>(downTick_), alt);
                proc.edit("Slice", [&](clv::Pattern& p) { clv::sliceAt(p, at, downKey_, downKey_); });
                return;
            }
            gesture_ = Gesture::SliceLine;
            return;

        case Tool::PaintDrum:
            if (hit != nullptr)
            {
                proc.edit("Mute", [&](clv::Pattern& p) { clv::toggleMuted(p, { hit->id }); });
                return;
            }
            gesture_ = Gesture::PaintDrum;
            proc.beginGesture();
            paintStep(e);
            return;

        case Tool::Paint:
            if (hit == nullptr || e.mods.isShiftDown())
            {
                gesture_ = Gesture::Paint;
                proc.beginGesture();
                paintStep(e);
                return;
            }
            [[fallthrough]];

        case Tool::Draw:
        case Tool::Interpolate:
        default:
            break;
    }

    // Draw tool
    if (hit != nullptr)
    {
        if (nearLeftEdge(*hit, e.position))
            startMoveLike(Gesture::ResizeLeft, *hit, e);
        else if (nearRightEdge(*hit, e.position))
            startMoveLike(rightShift(e) ? Gesture::StretchSelection : Gesture::Resize, *hit, e);
        else if (e.mods.isShiftDown())
            startMoveLike(Gesture::Clone, *hit, e); // M-4
        else
            startMoveLike(Gesture::Move, *hit, e);
        ed_.documentChanged();
        return;
    }

    // New note (D-1 .. D-3)
    proc.selection().clear();
    proc.beginGesture();
    gesture_ = leftShift(e) ? Gesture::NewNoteStretch : Gesture::NewNote;
    newId_ = proc.gestureBase().nextId();
    anchor_ = ed_.brush;
    anchor_.id = clv::kInvalidNoteId;
    anchor_.key = static_cast<std::uint8_t>(ed_.snapKey(downKey_));
    anchor_.start = ed_.snapFloor(static_cast<clv::Tick>(downTick_), alt);
    anchor_.color = ed_.currentColor;
    anchor_.slide = ed_.slideToggle;
    anchor_.porta = ed_.portaToggle;
    anchor_.muted = false;
    anchor_.group = 0;
    if (gesture_ == Gesture::NewNoteStretch)
        anchor_.length = std::max<clv::Tick>(1, ed_.snapGridTicks());
    proc.auditionNoteOn(anchor_.key, anchor_.velocity);
    lastAuditionKey_ = anchor_.key;
    updateGesture(e);
}

// ---------------------------------------------------------------------------
// Drag
// ---------------------------------------------------------------------------
void NoteGrid::collectUnder(juce::Point<float> p)
{
    const auto* n = noteAt(p);
    if (n == nullptr || collected_.count(n->id) != 0)
        return;
    collected_.insert(n->id);
    const clv::Ids ids(collected_.begin(), collected_.end());
    if (gesture_ == Gesture::Delete)
        ed_.proc.updateGesture([ids](clv::Pattern& pat) { clv::deleteNotes(pat, ids); });
    else if (gesture_ == Gesture::Mute)
    {
        // a single click toggles, a sweep mutes (MU-1)
        if (ids.size() == 1)
            ed_.proc.updateGesture([ids](clv::Pattern& pat) { clv::toggleMuted(pat, ids); });
        else
            ed_.proc.updateGesture([ids](clv::Pattern& pat) { clv::setMuted(pat, ids, true); });
    }
}

void NoteGrid::paintStep(const juce::MouseEvent& e)
{
    const bool alt = e.mods.isAltDown();
    const auto t = ed_.snapFloor(std::max<clv::Tick>(0, ed_.view.xToTick(e.position.x)), gesture_ == Gesture::Paint && alt);
    const int key = gesture_ == Gesture::PaintDrum ? downKey_ : ed_.snapKey(std::clamp(ed_.view.yToKey(e.position.y), 0, clv::kMaxKey));
    for (const auto& c : painted_)
        if (c.first == t)
            return;
    painted_.push_back({ t, key });

    clv::Note brush = ed_.brush;
    brush.id = clv::kInvalidNoteId;
    brush.color = ed_.currentColor;
    brush.muted = false;
    brush.group = 0;
    brush.slide = ed_.slideToggle;
    brush.porta = ed_.portaToggle;
    if (gesture_ == Gesture::PaintDrum)
        brush.length = std::max<clv::Tick>(1, alt ? ed_.snapGridTicks() / 2 : ed_.snapGridTicks());

    const bool mono = gesture_ == Gesture::Paint && ! e.mods.isShiftDown();
    const auto cells = painted_;
    ed_.proc.updateGesture([cells, brush, mono](clv::Pattern& p) {
        for (const auto& [start, k] : cells)
        {
            auto n = brush;
            n.start = start;
            n.key = static_cast<std::uint8_t>(k);
            if (mono)
            {
                clv::Ids overlap;
                for (const auto& o : p.notes())
                    if (o.start < n.end() && o.end() > n.start)
                        overlap.push_back(o.id);
                clv::deleteNotes(p, overlap);
            }
            p.add(n);
        }
    });
    if (lastAuditionKey_ != key)
    {
        ed_.proc.auditionNoteOff(lastAuditionKey_);
        ed_.proc.auditionNoteOn(key, brush.velocity);
        lastAuditionKey_ = key;
    }
}

void NoteGrid::updateScrub(double tick)
{
    std::set<int> now;
    for (const auto& n : ed_.proc.doc().pattern.notes())
        if (! n.muted && static_cast<double>(n.start) <= tick && static_cast<double>(n.end()) > tick && n.key <= clv::kMaxMidiKey)
            now.insert(n.key);
    for (int k : scrubKeys_)
        if (now.count(k) == 0)
            ed_.proc.auditionNoteOff(k);
    for (int k : now)
        if (scrubKeys_.count(k) == 0)
            ed_.proc.auditionNoteOn(k, 0.8f);
    scrubKeys_ = std::move(now);
}

void NoteGrid::updateGesture(const juce::MouseEvent& e)
{
    auto& proc = ed_.proc;
    const bool alt = e.mods.isAltDown();
    const double tickExact = std::max(0.0, ed_.view.xToTickExact(e.position.x));
    const double rawDt = tickExact - downTick_;
    const int curKey = std::clamp(ed_.view.yToKey(e.position.y), 0, clv::kMaxKey);

    switch (gesture_)
    {
        case Gesture::Move:
        case Gesture::Clone:
        {
            // M-2: Shift locks the pitch (after the click), Ctrl locks the time.
            const bool lockKey = gesture_ == Gesture::Move && e.mods.isShiftDown();
            const bool lockTime = e.mods.isCommandDown();
            clv::Tick dt = 0;
            if (! lockTime)
            {
                const auto target = ed_.snapNearest(anchor_.start + static_cast<clv::Tick>(std::llround(rawDt)), alt);
                dt = target - anchor_.start;
            }
            int dkey = lockKey ? 0 : curKey - downKey_;
            clv::Tick minStart = anchor_.start;
            int minKey = anchor_.key, maxKey = anchor_.key;
            for (const auto& n : baseNotes_)
            {
                minStart = std::min(minStart, n.start);
                minKey = std::min<int>(minKey, n.key);
                maxKey = std::max<int>(maxKey, n.key);
            }
            dt = std::max(dt, -minStart);
            dkey = std::clamp(dkey, -minKey, clv::kMaxKey - maxKey);

            const auto ids = ids_;
            const bool clone = gesture_ == Gesture::Clone;
            const auto scale = proc.doc().scale;
            clv::Ids copies;
            proc.updateGesture([&](clv::Pattern& p) {
                clv::Ids target = ids;
                if (clone)
                    target = copies = clv::duplicate(p, ids, 0);
                clv::moveNotes(p, target, dt, dkey);
                if (scale.snapNotes && dkey != 0)
                    clv::snapKeysToScale(p, target, scale.root, scale.type);
            });
            if (clone)
                proc.selection().set(copies);

            const int newKey = ed_.snapKey(anchor_.key + dkey);
            if (newKey != lastAuditionKey_)
            {
                proc.auditionNoteOff(lastAuditionKey_);
                proc.auditionNoteOn(newKey, anchor_.velocity);
                lastAuditionKey_ = newKey;
            }
            ed_.setStatus(juce::String(clv::keyName(newKey)) + "  " + (dt >= 0 ? "+" : "")
                          + juce::String(static_cast<double>(dt) / clv::kPPQ, 3) + " beats");
            break;
        }

        case Gesture::Resize:
        case Gesture::ResizeLeft:
        {
            const bool left = gesture_ == Gesture::ResizeLeft;
            const auto edge = left ? anchor_.start : anchor_.end();
            const auto target = ed_.snapNearest(edge + static_cast<clv::Tick>(std::llround(rawDt)), alt);
            const auto delta = target - edge;
            const auto base = baseNotes_;
            proc.updateGesture([&](clv::Pattern& p) {
                for (auto n : base)
                {
                    if (left)
                    {
                        const auto end = n.end();
                        n.start = std::clamp<clv::Tick>(n.start + delta, 0, end - 1);
                        n.length = end - n.start;
                    }
                    else
                        n.length = std::max<clv::Tick>(1, n.length + delta);
                    p.update(n);
                }
            });
            const auto* a = proc.doc().pattern.find(anchor_.id);
            if (a != nullptr)
            {
                ed_.brush.length = a->length;
                ed_.setStatus("Length: " + juce::String(static_cast<double>(a->length) / clv::kPPQ, 3) + " beats");
            }
            break;
        }

        case Gesture::StretchSelection:
        {
            clv::Tick s0 = anchor_.start, s1 = anchor_.end();
            for (const auto& n : baseNotes_)
            {
                s0 = std::min(s0, n.start);
                s1 = std::max(s1, n.end());
            }
            const double span = static_cast<double>(std::max<clv::Tick>(1, s1 - s0));
            double f = std::max(0.05, (span + rawDt) / span);
            if (alt)
                f = std::max(0.25, std::round(f * 4.0) / 4.0); // M-5: 25 % steps
            const auto base = baseNotes_;
            proc.updateGesture([&](clv::Pattern& p) {
                for (auto n : base)
                {
                    n.start = s0 + static_cast<clv::Tick>(std::llround(static_cast<double>(n.start - s0) * f));
                    n.length = std::max<clv::Tick>(1, static_cast<clv::Tick>(std::llround(static_cast<double>(n.length) * f)));
                    p.update(n);
                }
            });
            ed_.setStatus("Stretch: " + juce::String(f * 100.0, 0) + "%");
            break;
        }

        case Gesture::NewNote:
        case Gesture::NewNoteStretch:
        {
            auto n = anchor_;
            n.id = newId_;
            if (gesture_ == Gesture::NewNoteStretch)
            {
                const auto end = ed_.snapNearest(static_cast<clv::Tick>(tickExact), alt);
                n.length = std::max<clv::Tick>(alt ? 1 : ed_.snapGridTicks(), end - n.start);
            }
            else
            {
                n.start = std::max<clv::Tick>(0, ed_.snapNearest(anchor_.start + static_cast<clv::Tick>(std::llround(rawDt)), alt));
                n.key = static_cast<std::uint8_t>(ed_.snapKey(curKey));
            }
            proc.updateGesture([n](clv::Pattern& p) { p.add(n); });
            proc.selection().clear();
            if (n.key != lastAuditionKey_)
            {
                proc.auditionNoteOff(lastAuditionKey_);
                proc.auditionNoteOn(n.key, n.velocity);
                lastAuditionKey_ = n.key;
            }
            ed_.setStatus(juce::String(clv::keyName(n.key)));
            break;
        }

        case Gesture::Paint:
        case Gesture::PaintDrum:
            paintStep(e);
            break;

        case Gesture::Delete:
        case Gesture::Mute:
            collectUnder(e.position);
            break;

        case Gesture::RectSelect:
        {
            const auto t0 = ed_.view.xToTick(std::min(downPos_.x, e.position.x));
            const auto t1 = ed_.view.xToTick(std::max(downPos_.x, e.position.x));
            const int k0 = ed_.view.yToKey(std::max(downPos_.y, e.position.y));
            const int k1 = ed_.view.yToKey(std::min(downPos_.y, e.position.y));
            auto inRect = clv::selectInRect(proc.doc().pattern, t0, t1, k0, k1);
            clv::Selection s;
            s.set(rectBase_);
            for (auto id : inRect)
                rectToggle_ ? s.toggle(id) : s.add(id);
            proc.selection() = s;
            ed_.documentChanged();
            break;
        }

        case Gesture::ZoomRect:
        case Gesture::SliceLine:
            repaint();
            break;

        case Gesture::Pan:
        {
            const auto d = e.position - downPos_;
            ed_.view.scrollTick = std::max(0.0, panStartTick_ - d.x / ed_.view.pxPerTick);
            ed_.view.topKey = panStartKey_ + d.y / ed_.view.keyHeight;
            ed_.viewChanged();
            break;
        }

        case Gesture::Audition:
            break;

        case Gesture::Scrub:
            updateScrub(tickExact);
            break;

        case Gesture::None:
            break;
    }
}

void NoteGrid::mouseDrag(const juce::MouseEvent& e)
{
    if (gesture_ == Gesture::None)
        return;
    updateGesture(e);

    // auto-scroll at the edges while dragging notes
    if (gesture_ != Gesture::Pan && gesture_ != Gesture::Scrub)
    {
        if (e.position.x > static_cast<float>(getWidth()) - 10.0f)
            ed_.view.scrollTick += 12.0 / ed_.view.pxPerTick;
        else if (e.position.x < 10.0f && ed_.view.scrollTick > 0.0)
            ed_.view.scrollTick = std::max(0.0, ed_.view.scrollTick - 12.0 / ed_.view.pxPerTick);
        else
            return;
        ed_.viewChanged();
    }
}

void NoteGrid::stopAudition()
{
    if (lastAuditionKey_ >= 0)
        ed_.proc.auditionNoteOff(lastAuditionKey_);
    lastAuditionKey_ = -1;
    for (int k : scrubKeys_)
        ed_.proc.auditionNoteOff(k);
    scrubKeys_.clear();
}

void NoteGrid::mouseUp(const juce::MouseEvent& e)
{
    auto& proc = ed_.proc;
    stopAudition();
    const auto g = gesture_;
    gesture_ = Gesture::None;

    switch (g)
    {
        case Gesture::Move: proc.commitGesture("Move"); break;
        case Gesture::Clone: proc.commitGesture("Clone"); break;
        case Gesture::Resize:
        case Gesture::ResizeLeft: proc.commitGesture("Resize"); break;
        case Gesture::StretchSelection: proc.commitGesture("Stretch"); break;
        case Gesture::NewNote:
        case Gesture::NewNoteStretch:
            proc.commitGesture("Add note");
            if (const auto* n = proc.doc().pattern.find(newId_))
            {
                ed_.brush.length = n->length;
                ed_.brush.key = n->key;
            }
            break;
        case Gesture::Paint:
        case Gesture::PaintDrum: proc.commitGesture("Paint"); break;
        case Gesture::Delete: proc.commitGesture("Delete"); break;
        case Gesture::Mute: proc.commitGesture("Mute"); break;
        case Gesture::SliceLine:
        {
            const auto at = ed_.snapNearest(static_cast<clv::Tick>(downTick_), e.mods.isAltDown());
            const int k0 = std::clamp(ed_.view.yToKey(e.position.y), 0, clv::kMaxKey);
            proc.edit("Slice", [&](clv::Pattern& p) { clv::sliceAt(p, at, std::min(k0, downKey_), std::max(k0, downKey_)); });
            break;
        }
        case Gesture::ZoomRect:
        {
            if (e.getDistanceFromDragStart() < 4)
            {
                // ZO-1: click on the background zooms out
                ed_.view.zoomAt(0.5, e.position.x);
                ed_.viewChanged();
                break;
            }
            const auto t0 = ed_.view.xToTick(std::min(downPos_.x, e.position.x));
            const auto t1 = ed_.view.xToTick(std::max(downPos_.x, e.position.x));
            const int k0 = ed_.view.yToKey(std::max(downPos_.y, e.position.y));
            const int k1 = ed_.view.yToKey(std::min(downPos_.y, e.position.y));
            ed_.zoomToRange(t0, t1, k0, k1);
            break;
        }
        default: break;
    }
    ed_.documentChanged();
}

bool NoteGrid::cancelGesture()
{
    if (gesture_ == Gesture::None)
        return false;
    stopAudition();
    gesture_ = Gesture::None;
    ed_.proc.cancelGesture();
    ed_.documentChanged();
    return true;
}

void NoteGrid::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu())
        if (const auto* n = noteAt(e.position))
            if (ed_.tool == Tool::Draw || ed_.tool == Tool::Paint || ed_.tool == Tool::Select)
                ed_.openNoteProperties(n->id);
}

// ---------------------------------------------------------------------------
// Wheel
// ---------------------------------------------------------------------------
void NoteGrid::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    auto& proc = ed_.proc;
    const bool ctrl = e.mods.isCommandDown();
    const bool alt = e.mods.isAltDown();
    const bool shift = e.mods.isShiftDown();
    const float dy = w.deltaY != 0.0f ? w.deltaY : w.deltaX;

    // PROP-6: Alt+wheel on a note edits the lane property (Ctrl+Alt: fine).
    if (alt && ! shift)
    {
        if (const auto* n = noteAt(e.position))
        {
            const auto prop = ed_.laneProperty;
            auto ids = proc.selection().contains(n->id) ? proc.selection().ids() : clv::Ids { n->id };
            const float step = (ctrl ? 0.005f : 0.04f) * (dy > 0 ? 1.0f : -1.0f);
            const float value = std::clamp(clv::getNormalized(*n, prop) + step, 0.0f, 1.0f);
            proc.edit(clv::propertyName(prop), [&](clv::Pattern& p) {
                for (auto id : ids)
                    if (const auto* m = p.find(id))
                    {
                        auto c = *m;
                        clv::setNormalized(c, prop, std::clamp(clv::getNormalized(c, prop) + step, 0.0f, 1.0f));
                        p.update(c);
                    }
            });
            ed_.setStatus(clv::formatProperty(prop, value));
            return;
        }
    }

    // M-14: Shift+Alt+wheel nudges the selection.
    if (shift && alt && ! proc.selection().empty())
    {
        const auto step = std::max<clv::Tick>(1, ed_.snapGridTicks());
        const auto ids = proc.selection().ids();
        proc.edit("Nudge", [&](clv::Pattern& p) { clv::shiftTime(p, ids, dy > 0 ? step : -step); });
        return;
    }

    if (ctrl)
    {
        ed_.view.zoomAt(std::pow(1.15, static_cast<double>(dy) * 4.0), e.position.x);
    }
    else if (shift || std::abs(w.deltaX) > std::abs(w.deltaY))
    {
        const float d = std::abs(w.deltaX) > std::abs(w.deltaY) ? -w.deltaX : -w.deltaY;
        ed_.view.scrollTick = std::max(0.0, ed_.view.scrollTick + d * 400.0 / ed_.view.pxPerTick);
    }
    else
    {
        ed_.view.topKey += w.deltaY * 12.0f;
    }
    ed_.viewChanged();
}

void NoteGrid::mouseMagnify(const juce::MouseEvent& e, float scaleFactor)
{
    ed_.view.zoomAt(static_cast<double>(scaleFactor), e.position.x);
    ed_.viewChanged();
}

} // namespace ui
