#pragma once

#include "WidgetView.h"

#include <ECodeWidgets/Widget.h>

#include <string>

namespace Gallery
{
// A button that either latches or does not, drawn rather than assembled out of
// layers - there are three of them and they all look the same.
class Button final : public ecode::Widget
{
public:
    explicit Button(std::string labelToShow);

    // A latching button says whether the thing it names is on; a momentary one
    // has nothing to stay lit about.
    Button& latching();

    void setOn(bool value);
    bool isOn() const { return on; }

    bool wantsMouse() const override { return true; }

    void prepare(eacp::Text::GlyphAtlas& atlas,
                 const eacp::Graphics::Rect& visible) override;
    void paint(ecode::PaintContext& context) override;

    void mouseDown(const eacp::Graphics::MouseEvent& event) override;
    void mouseUp(const eacp::Graphics::MouseEvent& event) override;
    void mouseMoved(const eacp::Graphics::MouseEvent& event) override;
    void mouseExited() override;

    std::function<void()> onClick = [] {};

private:
    std::string label;

    bool latches = false;
    bool on = false;
    bool pressed = false;

    // Tracked here rather than asked of the host: a move only ever reaches the
    // widget under the pointer, and mouseExited is the host telling this one
    // that the pointer has gone somewhere else.
    bool hovered = false;
};

// The strip along the bottom: the three buttons, and where in the corpus the
// gallery is.
class ToolbarRoot final : public ecode::Widget
{
public:
    ToolbarRoot(Button& codeToShow, Button& restartToShow, Button& favoriteToShow);

    void setStatus(std::string text);

    void layout() override;

    void prepare(eacp::Text::GlyphAtlas& atlas,
                 const eacp::Graphics::Rect& visible) override;
    void paint(ecode::PaintContext& context) override;

private:
    Button& code;
    Button& restart;
    Button& favorite;

    std::string status;
};

// The code window, the shader's clock, whether the shader on screen is one
// somebody marked, and how far through the corpus we are.
class Toolbar final : public WidgetView
{
public:
    Toolbar();

    void setStatus(std::string text);

    Button code {"Show Code"};
    Button restart {"Restart"};
    Button favorite {"Favorite"};

private:
    // Declared after the buttons it holds by reference, and handed to the base
    // from this class's body rather than its initialiser list - a member is
    // not constructed when a base's constructor runs.
    ToolbarRoot root {code, restart, favorite};
};
} // namespace Gallery
