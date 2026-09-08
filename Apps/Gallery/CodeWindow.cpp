#include "CodeWindow.h"

#include <ECodeSyntax/SyntaxHighlighter.h>
#include <ECodeWidgets/UIText.h>

using namespace eacp;
using namespace eacp::Graphics;

namespace Gallery
{
namespace
{
constexpr auto headerHeight = 26.f;
constexpr auto labelMargin = 12.f;

std::string joined(std::span<const std::string_view> lines)
{
    auto count = std::size_t {};

    for (const auto& line: lines)
        count += line.size() + 1;

    auto text = std::string {};
    text.reserve(count);

    for (const auto& line: lines)
    {
        text.append(line);
        text += '\n';
    }

    return text;
}

WindowOptions codeWindowOptions()
{
    auto options = WindowOptions {};

    options.width = 1120;
    options.height = 760;
    options.minWidth = 420;
    options.minHeight = 260;
    options.title = "Shader source";
    options.backgroundColor = Look::panel;

    // Closing this one is a way of putting the code away, not of leaving the
    // gallery - and the state it leaves behind (the scroll position in a file
    // somebody was reading) is worth keeping for the next time a button is
    // pressed.
    options.isPrimary = false;
    options.hidesOnClose = true;

    return options;
}

// C++'s grammar over both texts, which is not a mistake for the GLSL one.
// Shadertoy GLSL is close enough to C that tree-sitter's C++ parser reads the
// declarations, the calls and the literals correctly; the handful of words it
// has and C++ does not - `in`, `out`, the vector types - come out as plain
// identifiers rather than wrong. A GLSL grammar would be better and is not
// something to hold up a code view for.
OwningPointer<ecode::Highlighter> highlighter()
{
    auto syntax = makeOwned<ecode::SyntaxHighlighter>(
        ecode::SyntaxHighlighter::frameParseBudget);

    if (!syntax->isValid())
        return {};

    return OwningPointer<ecode::Highlighter> {std::move(syntax)};
}
} // namespace

HeaderLabel::HeaderLabel(std::string kindToShow)
    : kind(std::move(kindToShow))
{
}

void HeaderLabel::setLabel(std::string text)
{
    if (label == text)
        return;

    label = std::move(text);
    repaint();
}

void HeaderLabel::prepare(Text::GlyphAtlas& atlas, const Rect&)
{
    ecode::UIText::prepare(atlas, label);
    ecode::UIText::prepare(atlas, kind);
}

void HeaderLabel::paint(ecode::PaintContext& context)
{
    const auto area = bounds();

    context.sprites().fillRect(area, Look::panel);

    const auto baseline = ecode::UIText::centredBaseline(context.atlas(), area);

    ecode::UIText::draw(context, label, area.x + labelMargin, baseline, Look::text);

    const auto width = ecode::UIText::width(context.atlas(), kind);

    ecode::UIText::draw(
        context, kind, area.right() - width - labelMargin, baseline, Look::dimText);

    context.sprites().fillRect(area.fromBottom(1.f), Look::edge);
}

PaneHeader::PaneHeader(std::string kindToShow)
    : root(std::move(kindToShow))
{
    setRoot(root);
}

void PaneHeader::setLabel(std::string text)
{
    root.setLabel(std::move(text));
    repaint();
}

CodePane::CodePane(std::string kindToShow, std::string extensionToShow)
    : extension(std::move(extensionToShow))
    , header(std::move(kindToShow))
{
    editor.setReadOnly(true);
    editor.setHighlighter(highlighter());

    addChildren({header, editor});
}

void CodePane::show(const std::string& shaderName,
                    std::span<const std::string_view> lines)
{
    header.setLabel(shaderName + extension);
    editor.setText(joined(lines));
}

void CodePane::resized()
{
    auto bounds = getLocalBounds();

    header.setBounds(bounds.removeFromTop(headerHeight));
    editor.setBounds(bounds);
}

CodeWindow::Panes::Panes()
{
    addChildren({glsl, edsl});
}

void CodeWindow::Panes::resized()
{
    auto bounds = getLocalBounds();

    // Down the middle, with a line's worth between them: the two texts are the
    // same shader said twice, so neither half has a claim on more room than the
    // other. The gap is the window's own background, which is why nothing here
    // draws it.
    glsl.setBounds(bounds.removeFromLeft((bounds.w - 1.f) / 2.f));
    bounds.removeFromLeft(1.f);
    edsl.setBounds(bounds);
}

CodeWindow::CodeWindow()
    : window(codeWindowOptions())
{
    window.setContentView(panes);
}

void CodeWindow::setShader(const std::string& name,
                           const Shadertoy::Listing* listing)
{
    panes.glsl.show(name,
                    listing != nullptr ? listing->glsl
                                       : std::span<const std::string_view> {});
    panes.edsl.show(name,
                    listing != nullptr ? listing->edsl
                                       : std::span<const std::string_view> {});

    window.setTitle(name + "  -  source and generated EDSL");
}

void CodeWindow::setOpen(bool shouldBeOpen)
{
    window.setVisible(shouldBeOpen);
}

bool CodeWindow::isOpen()
{
    return window.isVisible();
}
} // namespace Gallery
