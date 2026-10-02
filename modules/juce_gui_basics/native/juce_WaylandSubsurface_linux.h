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

// The area a subsurface would cover if all of it were shown, and the part of that area which is
// shown, both in the surface coordinates of its parent.
struct WaylandSubsurfaceBounds
{
    Rectangle<int> surfaceBounds;
    Rectangle<int> visibleSurfaceBounds;

    bool isClipped() const noexcept { return visibleSurfaceBounds != surfaceBounds; }

    auto tie() const { return std::tie (surfaceBounds, visibleSurfaceBounds); }
    bool operator== (const WaylandSubsurfaceBounds& other) const { return tie() == other.tie(); }
    bool operator!= (const WaylandSubsurfaceBounds& other) const { return tie() != other.tie(); }
};

enum class WaylandSubsurfaceClip { no, yes };

// The logical position is relative to the parent's logical origin. The parent bounds describe
// the visible part of the parent, which is the whole of it unless the parent is a clipped
// subsurface.
WaylandSubsurfaceBounds getWaylandSubsurfaceBounds (Point<int> logicalPosition,
                                                    int surfaceWidth,
                                                    int surfaceHeight,
                                                    Rectangle<int> parentVisibleLogicalBounds,
                                                    Rectangle<int> parentVisibleSurfaceBounds,
                                                    WaylandSubsurfaceClip clip);

//==============================================================================
class WaylandSubsurface final
{
public:
    static std::unique_ptr<WaylandSubsurface> create (wl_surface& surface, wl_surface& parent);

    void setPosition (Point<int>);
    void setSync();
    void setDesync();

private:
    using SubsurfaceHandle = std::unique_ptr<wl_subsurface,
                                             FunctionPointerDestructor<WaylandProtocol::wlSubsurfaceDestroy>>;

    explicit WaylandSubsurface (SubsurfaceHandle);

    SubsurfaceHandle subsurface;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaylandSubsurface)
    JUCE_DECLARE_NON_MOVEABLE (WaylandSubsurface)
};

} // namespace juce
