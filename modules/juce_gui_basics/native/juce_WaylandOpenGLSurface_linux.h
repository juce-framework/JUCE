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

#pragma once

struct wl_display;
struct wl_surface;

namespace juce
{

class JUCE_API  WaylandOpenGLSurface
{
public:
    struct BoundsUpdate
    {
        Point<int> bufferSize;
        bool visible = false;
    };

    virtual ~WaylandOpenGLSurface() = default;

    virtual wl_display* getDisplay() const noexcept = 0;
    virtual wl_surface* getSurface() const noexcept = 0;

    virtual BoundsUpdate updateBounds (Point<int> attachedBufferSize) = 0;

    virtual void applyViewport (Point<int> bufferSize) = 0;

    // Called from the GL thread to request the compositor's next frame opportunity.
    // The callback is invoked later on the message thread.
    virtual bool requestFrameCallback (std::function<void()> callback) = 0;

    // The callback is invoked on the message thread when a window that is embedded in another
    // one is clipped differently by it, after which updateBounds() returns a different result.
    virtual void setVisibleAreaChangedCallback (std::function<void()> callback) = 0;
};

JUCE_API bool isWaylandComponentPeer (const ComponentPeer*);
JUCE_API std::unique_ptr<WaylandOpenGLSurface> createWaylandOpenGLSurface (Component&);

} // namespace juce
