#include "WidgetView.h"

using namespace eacp;

namespace Gallery
{
WidgetView::WidgetView()
{
    // Chrome text is grayscale-antialiased in the atlas already, so
    // multisampling the surface buys nothing and costs bandwidth. eacp
    // defaults to 4.
    setSampleCount(1);

    setHandlesMouseEvents(true);
    setGrabsFocusOnMouseDown(true);
}

WidgetView::WidgetView(ecode::Widget& root)
    : WidgetView()
{
    setRoot(root);
}

void WidgetView::setRoot(ecode::Widget& root)
{
    host.setRoot(root);

    // The host attaches nothing itself, so this is what turns a widget's
    // repaint() into a frame.
    root.onRepaintNeeded = [this] { repaint(); };

    host.setBounds(getLocalBounds());

    repaint();
}

void WidgetView::ensureRenderer()
{
    const auto scale = backingScale();

    if (atlas && builtAtScale == scale && builtFont == fontSettings)
        return;

    auto built = ecode::makeGlyphAtlas(fontSettings, scale);

    // A family that resolved to nothing at all. Everything below tolerates a
    // null atlas by drawing nothing, which is better than drawing at a size
    // that answers for the wrong display.
    if (!built)
        return;

    atlas = std::move(built);

    builtFont = fontSettings;
    builtAtScale = scale;

    // Independent of the atlas - one is named at flush time - but it needs a
    // device, so it is made once there is one.
    if (!glyphs)
        glyphs.emplace();
}

void WidgetView::ensureSurface()
{
    const auto bounds = getLocalBounds();

    if (bounds.w <= 0.f || bounds.h <= 0.f)
        return;

    if (sprites && surfaceWidth == bounds.w && surfaceHeight == bounds.h)
        return;

    sprites.emplace(Graphics::Point {bounds.w, bounds.h}, sampleCount());

    surfaceWidth = bounds.w;
    surfaceHeight = bounds.h;

    if (glyphs)
        glyphs->setViewportSize({bounds.w, bounds.h});

    host.setBounds(bounds);
}

void WidgetView::resized()
{
    GPUView::resized();

    ensureSurface();
    repaint();
}

void WidgetView::backingScaleChanged()
{
    GPUView::backingScaleChanged();

    // Glyphs cached for the old display are the wrong size now.
    ensureRenderer();
    repaint();
}

void WidgetView::render(GPU::Frame& frame)
{
    ensureSurface();
    ensureRenderer();

    auto pass = frame.beginPass({Look::panel});

    // The pass still cleared to the panel colour, so a view whose atlas could
    // not be built shows empty chrome rather than whatever was on the drawable.
    if (!sprites || !atlas || !glyphs)
        return;

    const auto bounds = getLocalBounds();

    glyphs->setViewportSize({bounds.w, bounds.h});

    // Every glyph the frame needs is rasterized before the first draw, then
    // uploaded once. Uploading mid-pass would mutate a texture the earlier
    // draws have already bound, and the symptom is the previous frame's text
    // appearing in this one - which is why measuring a string is a prepare()
    // job and never a paint() one.
    host.prepare(*atlas);
    atlas->commit();

    auto context =
        ecode::PaintContext {pass, *sprites, *glyphs, *atlas, bounds, builtAtScale};

    host.paint(context);
}

// --- input ------------------------------------------------------------------
//
// Straight through to the host, which does the routing, the capture and the
// focus. Nothing is decided here.

void WidgetView::mouseDown(const Graphics::MouseEvent& event)
{
    host.mouseDown(event);
}

void WidgetView::mouseDragged(const Graphics::MouseEvent& event)
{
    host.mouseDragged(event);
}

void WidgetView::mouseUp(const Graphics::MouseEvent& event)
{
    host.mouseUp(event);

    // A release away from where the pointer started has to settle the cursor
    // shape. Nothing else would until the pointer moved again, and macOS sends
    // no move for a button release.
    setMouseCursor(host.cursorAt(event.pos));
}

void WidgetView::mouseMoved(const Graphics::MouseEvent& event)
{
    host.mouseMoved(event);

    // There is exactly one cursor for the whole view, so a widget can only say
    // what it wants and the view is what applies it.
    setMouseCursor(host.cursorAt(event.pos));
}

void WidgetView::mouseExited(const Graphics::MouseEvent&)
{
    host.mouseExited();
}

void WidgetView::mouseWheel(const Graphics::MouseEvent& event)
{
    host.mouseWheel(event);
}

void WidgetView::keyDown(const Graphics::KeyEvent& event)
{
    host.keyDown(event);
}
} // namespace Gallery
