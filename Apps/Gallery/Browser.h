#pragma once

#include "Corpus.h"
#include "Favorites.h"
#include "WidgetView.h"

#include <ECodeWidgets/Widget.h>

#include <string>

namespace Gallery
{
// The filter strip and the rows under it, as one widget rather than two.
//
// They are one state machine: what has been typed decides which rows exist, an
// arrow moves the cursor the count in the strip reports, and the star beside
// that count is the second filter over the same list. Two widgets here would be
// two widgets sharing every member either of them reads.
//
// It draws its rows rather than holding a widget per entry. There are close to
// two hundred of them and a filter changes which ones exist on every keystroke,
// so a widget each would mean building and destroying a subtree per character
// typed - where this way only the twenty rows actually on screen cost anything.
class BrowserList final : public ecode::Widget
{
public:
    BrowserList(const eacp::Vector<Entry>& entriesToShow,
                const Favorites& favoritesToMark);

    // Points the list at the entry the gallery is showing and scrolls it into
    // view. Deliberately does not call onPicked: this is the gallery saying
    // where it went, which is the direction the callback does not run in.
    void setShown(int index);

    // A mark was made or taken back somewhere else. The list is rebuilt rather
    // than repainted, because a mark is one of the two things deciding which
    // rows exist at all.
    void marksChanged();

    bool wantsMouse() const override { return true; }
    bool acceptsFocus() const override { return true; }

    void layout() override;

    void prepare(eacp::Text::GlyphAtlas& atlas,
                 const eacp::Graphics::Rect& visible) override;
    void paint(ecode::PaintContext& context) override;

    void mouseDown(const eacp::Graphics::MouseEvent& event) override;
    bool mouseWheel(const eacp::Graphics::MouseEvent& event) override;
    bool keyDown(const eacp::Graphics::KeyEvent& event) override;

    // Somebody chose an entry, by index into the corpus.
    std::function<void(int)> onPicked = [](int) {};

    // Escape with an empty filter, or Return: the browser is finished with the
    // keyboard and whoever handed it over should take it back.
    std::function<void()> onDismissed = [] {};

    // Whether the window's keyboard is on the view this widget is drawn in.
    //
    // Asked of the view rather than kept here, because the widget-level focus
    // never moves: this is the only widget in its host and it holds that focus
    // from the moment it is attached, while what the cursor row and the marker
    // report is which of the gallery's views the arrows are reaching.
    std::function<bool()> hasKeyboard = [] { return false; };

private:
    // The corpus indices whose names contain the filter, in corpus order.
    // Rebuilt on every keystroke, which for two hundred short strings is far
    // below what a frame would notice.
    void rebuildMatches();

    // Where in `matches` the keyboard is. Moving it shows that entry, so the
    // arrows walk the corpus here the way they do over the shader itself.
    void moveCursor(int by);

    void scrollCursorIntoView();

    void setFavoritesOnly(bool value);

    eacp::Graphics::Rect filterArea() const;
    eacp::Graphics::Rect listArea() const;

    // The star in the filter strip, which is drawn rather than a widget of its
    // own: one control in a strip that already draws two other things. Clicking
    // it is the only thing that sets the second filter, so both are private.
    eacp::Graphics::Rect markToggleArea() const;

    eacp::Graphics::Rect rowArea(int row) const;

    int rowsOnScreen() const;

    // Which row of `matches` a point in the list is over, or -1 for none.
    int rowAt(eacp::Graphics::Point point) const;

    // The half-open range of rows meeting `band`, clamped to the rows that
    // exist. Prepare and paint ask the same question of the same rectangle,
    // which is what keeps every glyph a row draws rasterized before the pass
    // that draws it begins.
    int firstRowIn(const eacp::Graphics::Rect& band) const;
    int lastRowIn(const eacp::Graphics::Rect& band) const;

    // The two numbers both filters are for: how many names they left, out of
    // how many there are.
    std::string countText() const;

    void prepareFilter(eacp::Text::GlyphAtlas& atlas) const;
    void prepareRows(eacp::Text::GlyphAtlas& atlas,
                     const eacp::Graphics::Rect& visible) const;

    void paintFilter(ecode::PaintContext& context) const;
    void paintRows(ecode::PaintContext& context) const;

    const eacp::Vector<Entry>& entries;

    // Read on every row that is drawn rather than copied into the rows, so a
    // mark made over the shader shows up here the moment the gallery repaints.
    const Favorites& favorites;

    std::string filter;

    // The other filter. Not part of `filter`, because one is text somebody
    // types and the other is a state that survives clearing the text.
    bool favoritesOnly = true;

    eacp::Vector<int> matches;

    // Both an index into the corpus: the row the gallery is drawing, and the
    // row the keyboard is on. They agree until the list is filtered down to
    // something the shown entry is not in.
    int shown = 0;
    int cursor = 0;

    // The first row of `matches` drawn, in rows rather than points, so a resize
    // cannot leave the list scrolled to half a line.
    int firstRow = 0;
};

// The corpus by name, down the left of the window: type to narrow it, arrows to
// walk what is left, click or Return to show one. The star beside the count
// narrows it the other way, to the shaders somebody marked - two filters over
// one list, which is why the count above the rows reports both at once.
//
// It opens on the marks. Two hundred shaders is a list nobody opens looking for
// all of them, and the handful somebody kept is the one they came back for -
// so the star starts lit, and clicking it is how the rest is asked for.
class Browser final : public WidgetView
{
public:
    Browser(const eacp::Vector<Entry>& entriesToShow,
            const Favorites& favoritesToMark);

    void setShown(int index);
    void marksChanged();

    std::function<void(int)> onPicked = [](int) {};
    std::function<void()> onDismissed = [] {};

private:
    // Handed to the base from this class's body rather than its initialiser
    // list - a member is not constructed when a base's constructor runs.
    BrowserList list;
};
} // namespace Gallery
