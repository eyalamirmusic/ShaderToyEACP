#include "Browser.h"

#include <ECodeWidgets/UIText.h>

#include <algorithm>
#include <cctype>
#include <cmath>

using namespace eacp;
using namespace eacp::Graphics;

namespace Gallery
{
namespace
{
std::string lowered(std::string text)
{
    for (auto& character: text)
        character = (char) std::tolower((unsigned char) character);

    return text;
}

// The mark: on a row for a shader somebody marked, and on the toggle that keeps
// only those. Every name is cut to the same width whether or not it is marked,
// so marking the shader on screen moves nothing in the list underneath it.
constexpr auto star = "\xe2\x98\x85";
constexpr auto markWidth = 20.f;

// What the strip says about where the keyboard is: a caret while the arrows
// reach the list, and the key that would bring them here while they do not.
constexpr auto focusMarker = "\xe2\x96\xb8";
constexpr auto markerX = 10.f;
constexpr auto filterX = 24.f;
constexpr auto countGap = 8.f;

constexpr auto nameX = 10.f;
constexpr auto nameMargin = 14.f;
} // namespace

BrowserList::BrowserList(const Vector<Entry>& entriesToShow,
                         const Favorites& favoritesToMark)
    : entries(entriesToShow)
    , favorites(favoritesToMark)
{
    rebuildMatches();
}

void BrowserList::rebuildMatches()
{
    const auto needle = lowered(filter);

    matches.clear();
    matches.reserve(entries.size());

    for (auto index = 0; index < entries.size(); ++index)
    {
        const auto& name = entries[index].name;

        if (favoritesOnly && !favorites.contains(name))
            continue;

        if (needle.empty() || lowered(name).find(needle) != std::string::npos)
            matches.add(index);
    }

    // The cursor follows the shown entry while the shown entry is still in the
    // list, and falls to the top when a filter has excluded it - which is what
    // makes typing a few letters and pressing Return reach the one match.
    cursor = 0;

    for (auto row = 0; row < matches.size(); ++row)
        if (matches[row] == shown)
            cursor = row;

    scrollCursorIntoView();
    repaint();
}

void BrowserList::marksChanged()
{
    rebuildMatches();
}

void BrowserList::setFavoritesOnly(bool value)
{
    if (favoritesOnly == value)
        return;

    favoritesOnly = value;
    rebuildMatches();
}

void BrowserList::setShown(int index)
{
    shown = index;

    for (auto row = 0; row < matches.size(); ++row)
        if (matches[row] == shown)
        {
            cursor = row;
            scrollCursorIntoView();
        }

    repaint();
}

Rect BrowserList::filterArea() const
{
    return bounds().fromTop(Look::filterHeight);
}

// Out at the right of the strip and a fixed size, so it does not move when the
// count beside it goes from three digits to one.
Rect BrowserList::markToggleArea() const
{
    return filterArea().fromRight(26.f, 6.f).inset(0.f, 6.f);
}

Rect BrowserList::listArea() const
{
    auto area = bounds();
    area.removeFromTop(Look::filterHeight);

    return area;
}

Rect BrowserList::rowArea(int row) const
{
    const auto area = listArea();

    return {area.x,
            area.y + (float) (row - firstRow) * Look::rowHeight,
            area.w,
            Look::rowHeight};
}

int BrowserList::rowsOnScreen() const
{
    return std::max(1, (int) (listArea().h / Look::rowHeight));
}

int BrowserList::firstRowIn(const Rect& band) const
{
    const auto above = std::max(0.f, band.y - listArea().y);

    return std::min(matches.size(), firstRow + (int) (above / Look::rowHeight));
}

int BrowserList::lastRowIn(const Rect& band) const
{
    const auto below = std::max(0.f, band.bottom() - listArea().y);

    return std::clamp(
        firstRow + (int) std::ceil(below / Look::rowHeight), 0, matches.size());
}

std::string BrowserList::countText() const
{
    return std::to_string(matches.size()) + "/" + std::to_string(entries.size());
}

void BrowserList::scrollCursorIntoView()
{
    const auto visible = rowsOnScreen();

    firstRow = std::min(firstRow, cursor);
    firstRow = std::max(firstRow, cursor - visible + 1);
    firstRow = std::clamp(firstRow, 0, std::max(0, matches.size() - visible));
}

void BrowserList::layout()
{
    // The list is measured in rows and the widget in points, so the row the
    // cursor is on is only still on screen once the new height has been asked
    // how many rows it holds.
    scrollCursorIntoView();
}

void BrowserList::moveCursor(int by)
{
    if (matches.empty())
        return;

    cursor = std::clamp(cursor + by, 0, matches.size() - 1);
    scrollCursorIntoView();

    // Shown as it is reached rather than on Return, so walking the list here is
    // the same gesture as walking it with the arrows over the shader.
    onPicked(matches[cursor]);
}

int BrowserList::rowAt(Point point) const
{
    const auto area = listArea();

    if (!area.contains(point))
        return -1;

    const auto row = firstRow + (int) ((point.y - area.y) / Look::rowHeight);

    return row < matches.size() ? row : -1;
}

void BrowserList::mouseDown(const MouseEvent& event)
{
    if (markToggleArea().contains(event.pos))
        return setFavoritesOnly(!favoritesOnly);

    const auto row = rowAt(event.pos);

    if (row < 0)
        return;

    cursor = row;
    onPicked(matches[row]);
}

bool BrowserList::mouseWheel(const MouseEvent& event)
{
    // A notched wheel reports lines and a trackpad reports points, so one of
    // them has to be converted before they can be added to the same figure.
    const auto lines =
        event.preciseScrolling ? event.delta.y / Look::rowHeight : event.delta.y;

    firstRow = std::clamp(
        firstRow - (int) lines, 0, std::max(0, matches.size() - rowsOnScreen()));
    repaint();

    return true;
}

bool BrowserList::keyDown(const KeyEvent& event)
{
    if (event.modifiers.command)
        return false;

    if (event.keyCode == KeyCode::UpArrow)
    {
        moveCursor(-1);
        return true;
    }

    if (event.keyCode == KeyCode::DownArrow)
    {
        moveCursor(1);
        return true;
    }

    if (event.keyCode == KeyCode::PageUp)
    {
        moveCursor(-rowsOnScreen());
        return true;
    }

    if (event.keyCode == KeyCode::PageDown)
    {
        moveCursor(rowsOnScreen());
        return true;
    }

    if (event.keyCode == KeyCode::Home)
    {
        moveCursor(-matches.size());
        return true;
    }

    if (event.keyCode == KeyCode::End)
    {
        moveCursor(matches.size());
        return true;
    }

    if (event.keyCode == KeyCode::Return)
    {
        if (!matches.empty())
            onPicked(matches[cursor]);

        onDismissed();
        return true;
    }

    if (event.keyCode == KeyCode::Escape)
    {
        // The filter first, the keyboard second: one Escape undoes the typing
        // and a second hands the keyboard back, so neither needs its own key.
        if (filter.empty())
        {
            onDismissed();
            return true;
        }

        filter.clear();
        rebuildMatches();

        return true;
    }

    if (event.keyCode == KeyCode::Delete)
    {
        if (filter.empty())
            return true;

        filter.pop_back();
        rebuildMatches();

        return true;
    }

    if (event.characters.empty())
        return false;

    const auto typed = event.characters[0];

    if (typed < ' ' || typed >= 0x7f)
        return false;

    filter += event.characters;
    rebuildMatches();

    return true;
}

void BrowserList::prepareFilter(Text::GlyphAtlas& atlas) const
{
    // Both markers, rather than whichever this frame will draw: which one that
    // is depends on a view outside this widget, and a glyph rasterized for a
    // frame that does not draw it costs one lookup.
    ecode::UIText::prepare(atlas, focusMarker);
    ecode::UIText::prepare(atlas, "/");

    ecode::UIText::prepare(atlas, filter.empty() ? "filter" : filter);
    ecode::UIText::prepare(atlas, star);
    ecode::UIText::prepare(atlas, countText());
}

void BrowserList::prepareRows(Text::GlyphAtlas& atlas, const Rect& visible) const
{
    const auto band = listArea().intersection(visible);
    const auto last = lastRowIn(band);

    for (auto row = firstRowIn(band); row < last; ++row)
        ecode::UIText::prepareElided(atlas, entries[matches[row]].name);
}

void BrowserList::prepare(Text::GlyphAtlas& atlas, const Rect& visible)
{
    prepareFilter(atlas);
    prepareRows(atlas, visible);
}

void BrowserList::paintFilter(ecode::PaintContext& context) const
{
    const auto area = filterArea();
    const auto focused = hasKeyboard();
    const auto baseline = ecode::UIText::centredBaseline(context.atlas(), area);

    ecode::UIText::draw(context,
                        focused ? focusMarker : "/",
                        area.x + markerX,
                        baseline,
                        focused ? Look::accent : Look::dimText);

    ecode::UIText::draw(context,
                        filter.empty() ? "filter" : filter,
                        area.x + filterX,
                        baseline,
                        filter.empty() ? Look::dimText : Look::text);

    const auto toggle = markToggleArea();

    context.sprites().fillRect(toggle, favoritesOnly ? Look::shownRow : Look::edge);

    const auto starWidth = ecode::UIText::width(context.atlas(), star);

    ecode::UIText::draw(context,
                        star,
                        toggle.center().x - starWidth / 2.f,
                        ecode::UIText::centredBaseline(context.atlas(), toggle),
                        favoritesOnly ? Look::accent : Look::dimText);

    const auto count = countText();
    const auto width = ecode::UIText::width(context.atlas(), count);

    ecode::UIText::draw(
        context, count, toggle.x - countGap - width, baseline, Look::dimText);

    context.sprites().fillRect(area.fromBottom(1.f), Look::edge);
}

void BrowserList::paintRows(ecode::PaintContext& context) const
{
    const auto band = listArea().intersection(context.clip());
    const auto last = lastRowIn(band);
    const auto focused = hasKeyboard();

    for (auto row = firstRowIn(band); row < last; ++row)
    {
        const auto& entry = entries[matches[row]];
        const auto line = rowArea(row);

        if (matches[row] == shown)
            context.sprites().fillRect(line, Look::shownRow);
        else if (row == cursor && focused)
            context.sprites().fillRect(line, Look::cursorRow);

        const auto baseline = ecode::UIText::centredBaseline(context.atlas(), line);

        const auto name = ecode::UIText::elide(
            context.atlas(), entry.name, line.w - nameMargin - markWidth);

        // The measured half reads second: those are shaders a scan says
        // converted and compiled, and nothing says the frame is right.
        ecode::UIText::draw(context,
                            name,
                            line.x + nameX,
                            baseline,
                            entry.measured && matches[row] != shown ? Look::dimText
                                                                    : Look::text);

        if (!favorites.contains(entry.name))
            continue;

        ecode::UIText::draw(
            context, star, line.right() - markWidth, baseline, Look::accent);
    }
}

void BrowserList::paint(ecode::PaintContext& context)
{
    context.sprites().fillRect(bounds(), Look::panel);

    paintFilter(context);
    paintRows(context);

    context.sprites().fillRect(bounds().fromRight(1.f), Look::edge);
}

Browser::Browser(const Vector<Entry>& entriesToShow,
                 const Favorites& favoritesToMark)
    : list(entriesToShow, favoritesToMark)
{
    list.onPicked = [this](int picked) { onPicked(picked); };
    list.onDismissed = [this] { onDismissed(); };

    // The window's keyboard rather than the host's: the list holds the host's
    // focus for as long as it exists, and what the highlight is about is
    // whether the arrows are reaching the list or the shader beside it.
    list.hasKeyboard = [this] { return hasFocus(); };

    setRoot(list);

    // After setRoot, which clears the focus it is about to be given.
    widgets().setFocus(&list);
}

void Browser::setShown(int index)
{
    list.setShown(index);
}

void Browser::marksChanged()
{
    list.marksChanged();
}
} // namespace Gallery
