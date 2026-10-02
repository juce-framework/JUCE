/*
  ==============================================================================

   This file is part of the JUCE framework.
   Copyright (c) Raw Material Software Limited

   JUCE is an open source framework subject to commercial or open source
   licensing.

   By downloading, installing, or using the JUCE framework, or combining the
   JUCE framework with any other source code, object code, content or any other
   copyrightable work, you agree to the terms of the JUCE End User Licence
   Agreement, and all incorporated terms including the JUCE Privacy Policy and
   the JUCE Website Terms of Service, as applicable, which will bind you. If you
   do not agree to the terms of these agreements, we will not license the JUCE
   framework to you, and you must discontinue the installation or download
   process and cease use of the JUCE framework.

   JUCE End User Licence Agreement: https://juce.com/legal/juce-9-licence/
   JUCE Privacy Policy: https://juce.com/juce-privacy-policy
   JUCE Website Terms of Service: https://juce.com/juce-website-terms-of-service/

   Or:

   You may also use this code under the terms of the AGPLv3:
   https://www.gnu.org/licenses/agpl-3.0.en.html

   THE JUCE FRAMEWORK IS PROVIDED "AS IS" WITHOUT ANY WARRANTY, AND ALL
   WARRANTIES, WHETHER EXPRESSED OR IMPLIED, INCLUDING WARRANTY OF
   MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE, ARE DISCLAIMED.

  ==============================================================================
*/

namespace juce
{

WaylandSubsurfaceBounds getWaylandSubsurfaceBounds (Point<int> logicalPosition,
                                                    int surfaceWidth,
                                                    int surfaceHeight,
                                                    Rectangle<int> parentVisibleLogicalBounds,
                                                    Rectangle<int> parentVisibleSurfaceBounds,
                                                    WaylandSubsurfaceClip clip)
{
    const auto position = WaylandSurfaceScale::mapLogicalRectToSurface ({ logicalPosition.x, logicalPosition.y, 0, 0 },
                                                                        parentVisibleLogicalBounds,
                                                                        parentVisibleSurfaceBounds).getPosition();
    const Rectangle<int> surfaceBounds { position.x, position.y, surfaceWidth, surfaceHeight };

    if (clip == WaylandSubsurfaceClip::no)
        return { surfaceBounds, surfaceBounds };

    return { surfaceBounds, surfaceBounds.getIntersection (parentVisibleSurfaceBounds) };
}

std::unique_ptr<WaylandSubsurface> WaylandSubsurface::create (wl_surface& surface,
                                                              wl_surface& parent)
{
    auto* subcompositor = WaylandWindowSystem::getInstance()->getSubcompositor();

    if (subcompositor == nullptr || &surface == &parent)
        return {};

    SubsurfaceHandle handle { WaylandProtocol::wlSubcompositorGetSubsurface (subcompositor,
                                                                             &surface,
                                                                             &parent) };

    if (handle == nullptr)
        return {};

    auto result = std::unique_ptr<WaylandSubsurface> { new WaylandSubsurface (std::move (handle)) };
    result->setDesync();
    return result;
}

WaylandSubsurface::WaylandSubsurface (SubsurfaceHandle handle)
    : subsurface (std::move (handle))
{
}

void WaylandSubsurface::setPosition (Point<int> position)
{
    WaylandProtocol::wlSubsurfaceSetPosition (subsurface.get(), position.x, position.y);
}

void WaylandSubsurface::setSync()
{
    WaylandProtocol::wlSubsurfaceSetSync (subsurface.get());
}

void WaylandSubsurface::setDesync()
{
    WaylandProtocol::wlSubsurfaceSetDesync (subsurface.get());
}

//==============================================================================
#if JUCE_UNIT_TESTS

class WaylandSubsurfaceBoundsTests final : public UnitTest
{
public:
    WaylandSubsurfaceBoundsTests()
        : UnitTest ("WaylandSubsurfaceBounds", UnitTestCategories::gui) {}

    void runTest() override
    {
        constexpr auto width = 200;
        constexpr auto height = 100;
        const Rectangle<int> parentBounds { 400, 300 };
        const Point<int> inside { 30, 40 };
        const Point<int> overhang { 50, 20 };

        const auto getBounds = [&] (Point<int> position, WaylandSubsurfaceClip clip = WaylandSubsurfaceClip::yes)
        {
            return getWaylandSubsurfaceBounds (position, width, height, parentBounds, parentBounds, clip);
        };

        testCase ("A subsurface inside its parent is placed at its position and shown whole", [&]
        {
            const auto bounds = getBounds (inside);

            expect (bounds.surfaceBounds == Rectangle<int> { inside.x, inside.y, width, height });
            expect (! bounds.isClipped());
        });

        testCase ("The parent's surface scaling is applied to the position", [&]
        {
            const auto scaledBounds = parentBounds * 0.8;
            const auto bounds = getWaylandSubsurfaceBounds (inside, width, height, parentBounds, scaledBounds,
                                                            WaylandSubsurfaceClip::yes);

            expect (bounds.surfaceBounds == Rectangle<int> { 24, 32, width, height });
            expect (! bounds.isClipped());
        });

        testCase ("A fractional surface position is rounded to the nearest pixel", [&]
        {
            const auto bounds = getWaylandSubsurfaceBounds ({ 5, 7 }, width, height, parentBounds, parentBounds * 1.25,
                                                            WaylandSubsurfaceClip::yes);

            expect (bounds.surfaceBounds.getPosition() == Point<int> { 6, 9 });
        });

        testCase ("A subsurface crossing its parent's top left corner is clipped to the parent", [&]
        {
            const auto bounds = getBounds (-overhang);

            expect (bounds.surfaceBounds == Rectangle<int> { -overhang.x, -overhang.y, width, height });
            expect (bounds.visibleSurfaceBounds == Rectangle<int> { 0, 0, width - overhang.x, height - overhang.y });
        });

        testCase ("A subsurface crossing its parent's bottom right corner is clipped to the parent", [&]
        {
            const Point<int> position { parentBounds.getWidth() - width + overhang.x,
                                        parentBounds.getHeight() - height + overhang.y };
            const auto bounds = getBounds (position);

            expect (bounds.surfaceBounds == Rectangle<int> { position.x, position.y, width, height });
            expect (bounds.visibleSurfaceBounds == Rectangle<int> { position.x, position.y,
                                                                    width - overhang.x, height - overhang.y });
        });

        testCase ("A subsurface outside its parent has no visible part", [&]
        {
            expect (getBounds ({ parentBounds.getWidth(), inside.y }).visibleSurfaceBounds.isEmpty());
            expect (getBounds ({ inside.x, -height }).visibleSurfaceBounds.isEmpty());
        });

        testCase ("A subsurface that can't be clipped is shown whole", [&]
        {
            const auto crossing = getBounds (-overhang, WaylandSubsurfaceClip::no);

            expect (crossing.surfaceBounds == Rectangle<int> { -overhang.x, -overhang.y, width, height });
            expect (! crossing.isClipped());

            const auto outside = getBounds ({ parentBounds.getWidth(), inside.y }, WaylandSubsurfaceClip::no);

            expect (outside.visibleSurfaceBounds == outside.surfaceBounds);
        });

        testCase ("A subsurface of a clipped parent is placed relative to the parent's visible part", [&]
        {
            const auto visibleLogicalBounds = parentBounds.withTrimmedLeft (overhang.x).withTrimmedTop (overhang.y);
            const auto visibleSurfaceBounds = visibleLogicalBounds.withZeroOrigin();

            const auto getBoundsInClippedParent = [&] (Point<int> position)
            {
                return getWaylandSubsurfaceBounds (position, width, height, visibleLogicalBounds, visibleSurfaceBounds,
                                                   WaylandSubsurfaceClip::yes);
            };

            const auto insideVisiblePart = getBoundsInClippedParent (overhang + inside);

            expect (insideVisiblePart.surfaceBounds == Rectangle<int> { inside.x, inside.y, width, height });
            expect (! insideVisiblePart.isClipped());

            const auto crossing = getBoundsInClippedParent ({});

            expect (crossing.surfaceBounds == Rectangle<int> { -overhang.x, -overhang.y, width, height });
            expect (crossing.visibleSurfaceBounds == Rectangle<int> { 0, 0, width - overhang.x, height - overhang.y });
        });
    }
};

static WaylandSubsurfaceBoundsTests waylandSubsurfaceBoundsTests;

#endif

} // namespace juce
