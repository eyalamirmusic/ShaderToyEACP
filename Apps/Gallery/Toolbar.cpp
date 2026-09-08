#include "Toolbar.h"

#include <ECodeWidgets/UIText.h>

using namespace eacp;
using namespace eacp::Graphics;

namespace Gallery
{
namespace
{
constexpr auto buttonWidth = 96.f;
constexpr auto buttonGap = 8.f;
constexpr auto statusMargin = 12.f;
} // namespace

Button::Button(std::string labelToShow)
    : label(std::move(labelToShow))
{
}

Button& Button::latching()
{
    latches = true;
    return *this;
}

void Button::setOn(bool value)
{
    if (on == value)
        return;

    on = value;
    repaint();
}

void Button::mouseDown(const MouseEvent&)
{
    pressed = true;
    hovered = true;
    repaint();
}

void Button::mouseUp(const MouseEvent& event)
{
    pressed = false;

    // The host routes a drag to whoever the press landed on, so nothing else
    // would notice the pointer having left the button before it was released.
    hovered = bounds().contains(event.pos);

    repaint();

    // A press that wandered off the button before it was let go is a press
    // somebody changed their mind about.
    if (hovered)
        onClick();
}

void Button::mouseMoved(const MouseEvent&)
{
    if (hovered)
        return;

    hovered = true;
    repaint();
}

void Button::mouseExited()
{
    if (!hovered)
        return;

    hovered = false;
    repaint();
}

void Button::prepare(Text::GlyphAtlas& atlas, const Rect&)
{
    ecode::UIText::prepare(atlas, label);
}

void Button::paint(ecode::PaintContext& context)
{
    const auto area = bounds();

    auto fill = Look::edge;

    if (latches && on)
        fill = Look::shownRow;

    if (hovered)
        fill = fill.brighter(0.06f);

    if (pressed)
        fill = fill.brighter(0.12f);

    context.sprites().fillRect(area, fill);

    const auto width = ecode::UIText::width(context.atlas(), label);
    const auto baseline = ecode::UIText::centredBaseline(context.atlas(), area);

    ecode::UIText::draw(context,
                        label,
                        area.center().x - width / 2.f,
                        baseline,
                        latches && on ? Look::text : Look::dimText);
}

ToolbarRoot::ToolbarRoot(Button& codeToShow,
                         Button& restartToShow,
                         Button& favoriteToShow)
    : code(codeToShow)
    , restart(restartToShow)
    , favorite(favoriteToShow)
{
    addChild(code);
    addChild(restart);
    addChild(favorite);
}

void ToolbarRoot::setStatus(std::string text)
{
    if (status == text)
        return;

    status = std::move(text);
    repaint();
}

void ToolbarRoot::layout()
{
    auto area = bounds().inset(8.f, 6.f);

    code.setBounds(area.removeFromLeft(buttonWidth));
    area.removeFromLeft(buttonGap);

    restart.setBounds(area.removeFromLeft(buttonWidth));
    area.removeFromLeft(buttonGap);

    favorite.setBounds(area.removeFromLeft(buttonWidth));
}

void ToolbarRoot::prepare(Text::GlyphAtlas& atlas, const Rect&)
{
    ecode::UIText::prepare(atlas, status);
}

void ToolbarRoot::paint(ecode::PaintContext& context)
{
    const auto area = bounds();

    context.sprites().fillRect(area.fromTop(1.f), Look::edge);

    const auto width = ecode::UIText::width(context.atlas(), status);
    const auto baseline = ecode::UIText::centredBaseline(context.atlas(), area);

    ecode::UIText::draw(context,
                        status,
                        area.right() - width - statusMargin,
                        baseline,
                        Look::dimText);
}

Toolbar::Toolbar()
{
    code.latching();
    favorite.latching();

    setRoot(root);
}

void Toolbar::setStatus(std::string text)
{
    root.setStatus(std::move(text));
}
} // namespace Gallery
