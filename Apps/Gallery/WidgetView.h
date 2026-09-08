#pragma once

#include "Look.h"

#include <ECodeRender/FontSettings.h>
#include <ECodeWidgets/WidgetHost.h>

#include <eacp/Core/Core.h>
#include <eacp/GPU/GPU.h>
#include <eacp/Sprites/Sprites.h>

#include <optional>

namespace Gallery
{
// A piece of the gallery's chrome, drawn on the GPU out of ECode widgets.
//
// Everything the app puts around a running shader - the sidebar, the strip
// under it, the header over the code - is a widget tree inside one of these
// rather than a native 2D view, because the 2D tier exists only where
// EACP_HAS_CONTEXT is on and the shaders themselves already draw through the
// GPU everywhere.
//
// It owns the GPU resources and nothing else: the atlas cannot be built before
// the view is on a display, has to be rebuilt when it moves to one with a
// different scale, and must be filled and uploaded before the first draw of the
// frame rather than during it. That sequence is the whole reason this class
// exists; the widget tree above it is plain logic over rectangles.
class WidgetView : public eacp::GPU::GPUView
{
public:
    // For an owner that holds the tree beside the view. A subclass whose root
    // is one of its own members must use the default constructor and call
    // setRoot from its own body instead - a member handed to a base class is
    // not constructed yet, and setRoot touches it.
    explicit WidgetView(ecode::Widget& root);

    WidgetView();

    // Which widget the keyboard goes to once the window has given this view
    // focus. The host is also how an owner asks what is hovered.
    ecode::WidgetHost& widgets() { return host; }

protected:
    // Attaches the tree, points its repaint at this view, and sizes it. Safe to
    // call again with a different root.
    void setRoot(ecode::Widget& root);

private:
    // Rasterizes the chrome atlas, and rebuilds it when the display's scale has
    // moved since the last frame. Null until the view is on a display, which
    // every widget tolerates by drawing nothing.
    void ensureRenderer();

    // Sizes the sprite renderer, the glyph batch and the widget tree to the
    // drawable as it stands.
    //
    // Called from render() as well as from resized(), and that is not belt and
    // braces: setBounds hands the new frame to the platform view, and the
    // resized() that follows arrives on the platform's own schedule - a view
    // rendered straight after being sized has not had one at all, and draws a
    // correct background with nothing on it.
    void ensureSurface();

    void resized() override;
    void backingScaleChanged() override;
    void render(eacp::GPU::Frame& frame) override;

    void mouseDown(const eacp::Graphics::MouseEvent& event) override;
    void mouseDragged(const eacp::Graphics::MouseEvent& event) override;
    void mouseUp(const eacp::Graphics::MouseEvent& event) override;
    void mouseMoved(const eacp::Graphics::MouseEvent& event) override;
    void mouseExited(const eacp::Graphics::MouseEvent&) override;
    void mouseWheel(const eacp::Graphics::MouseEvent& event) override;
    void keyDown(const eacp::Graphics::KeyEvent& event) override;

    ecode::WidgetHost host;

    ecode::FontSettings fontSettings {Look::chromeFont()};

    // What the atlas was actually built for, so a frame can tell whether the
    // scale has moved since. The font is compared whole: an atlas answers for
    // one family at one size and the two are only right together.
    ecode::FontSettings builtFont;
    float builtAtScale = 1.f;

    // What the sprite renderer was sized for. Two floats rather than a Rect
    // because Rect has no equality operator, and a SpriteRenderer bakes its
    // logical size at construction, so a resize means a new one.
    float surfaceWidth = 0.f;
    float surfaceHeight = 0.f;

    std::optional<eacp::Sprites::SpriteRenderer> sprites;
    eacp::OwningPointer<eacp::Text::GlyphAtlas> atlas;
    std::optional<eacp::Text::GlyphRenderer> glyphs;
};
} // namespace Gallery
