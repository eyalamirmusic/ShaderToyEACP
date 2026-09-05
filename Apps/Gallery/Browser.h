#pragma once

#include "Corpus.h"
#include "Favorites.h"
#include "Look.h"

#include <eacp/Graphics/Graphics.h>

namespace Gallery
{
// The corpus by name, down the left of the window: type to narrow it, arrows to
// walk what is left, click or Return to show one. The star beside the count
// narrows it the other way, to the shaders somebody marked - two filters over
// one list, which is why the count above the rows reports both at once.
//
// It opens on the marks. Two hundred shaders is a list nobody opens looking for
// all of them, and the handful somebody kept is the one they came back for -
// so the star starts lit, and clicking it is how the rest is asked for.
//
// It draws its rows rather than holding a view per entry. There are close to
// two hundred of them and a filter changes which ones exist on every keystroke,
// so a view each would mean building and destroying a subtree per character
// typed - where this way only the twenty rows actually on screen cost anything.
class Browser final : public eacp::Graphics::View
{
public:
    Browser(const eacp::Vector<Entry>& entriesToShow,
            const Favorites& favoritesToMark);

    // Points the list at the entry the gallery is showing and scrolls it into
    // view. Deliberately does not call onPicked: this is the gallery saying
    // where it went, which is the direction the callback does not run in.
    void setShown(int index);

    // A mark was made or taken back somewhere else. The list is rebuilt rather
    // than repainted, because a mark is one of the two things deciding which
    // rows exist at all.
    void marksChanged();

    void paint(eacp::Graphics::Context&) override;
    void mouseDown(const eacp::Graphics::MouseEvent&) override;
    void mouseWheel(const eacp::Graphics::MouseEvent&) override;
    void keyDown(const eacp::Graphics::KeyEvent&) override;
    void resized() override;

    // Somebody chose an entry, by index into the corpus.
    std::function<void(int)> onPicked = [](int) {};

    // Escape with an empty filter, or Return: the browser is finished with the
    // keyboard and whoever handed it over should take it back.
    std::function<void()> onDismissed = [] {};

private:
    // The corpus indices whose names contain the filter, in corpus order.
    // Rebuilt on every keystroke, which for two hundred short strings is far
    // below what a frame would notice.
    void rebuildMatches();

    // Where in `matches` the keyboard is. Moving it shows that entry, so the
    // arrows walk the corpus here the way they do over the shader itself.
    void moveCursor(int by);

    void scrollCursorIntoView();

    eacp::Graphics::Rect listArea() const;

    // The star in the filter strip, which is a button drawn rather than a view:
    // one control in a strip that already draws two other things. Clicking it
    // is the only thing that sets the second filter, so both are private.
    eacp::Graphics::Rect markToggleArea() const;

    void setFavoritesOnly(bool value);

    int rowsOnScreen() const;

    // Which row of `matches` a point in the list is over, or -1 for none.
    int rowAt(eacp::Graphics::Point point) const;

    void paintFilter(eacp::Graphics::Context&, eacp::Graphics::Rect area) const;
    void paintRows(eacp::Graphics::Context&, eacp::Graphics::Rect area) const;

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

    eacp::Graphics::Font font {Look::listFont()};
};
} // namespace Gallery
