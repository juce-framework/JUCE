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

struct RectangleUnitTest final : public UnitTest
{
    RectangleUnitTest() : UnitTest ("Rectangle", UnitTestCategories::graphics) {}

    void runTest() override
    {
        beginTest ("Rectangle/string conversions can be round-tripped");
        {
            const Rectangle<float> a (0.1f, 0.2f, 0.3f, 0.4f);
            expect (Rectangle<float>::fromString (a.toString()) == a);

            const Rectangle<double> b (0.1, 0.2, 0.3, 0.4);
            expect (Rectangle<double>::fromString (b.toString()) == b);

            const Rectangle<int> c (1, 2, 3, 4);
            expect (Rectangle<int>::fromString (c.toString()) == c);
        }

        beginTest ("contains() treats the right and bottom edges as outside the rectangle");
        {
            const Rectangle<int> r (2, 3, 10, 20);

            expect (r.contains (r.getTopLeft()));
            expect (! r.contains (r.getTopRight()));
            expect (! r.contains (r.getBottomLeft()));
            expect (! r.contains (r.getBottomRight()));
            expect (r.contains (r.getRight() - 1, r.getBottom() - 1));
        }

        beginTest ("A point on the edge shared by two rectangles is inside only one of them");
        {
            const Rectangle<float> left (0.0f, 0.0f, 10.0f, 10.0f);
            const auto right = left.withX (left.getRight());
            const Point<float> onSharedEdge (left.getRight(), left.getCentreY());

            expect (! left.contains (onSharedEdge));
            expect (right.contains (onSharedEdge));
        }

        beginTest ("A rectangle contains itself and rectangles that share its edges");
        {
            const Rectangle<float> outer (0.0f, 0.0f, 10.0f, 10.0f);
            const auto inner = outer.withTrimmedLeft (5.0f);

            expect (outer.contains (outer));
            expect (outer.contains (inner));
            expect (! inner.contains (outer));
        }

        beginTest ("containsIncludingEdges() accepts points on every edge");
        {
            const Rectangle<float> r (2.0f, 3.0f, 10.0f, 20.0f);
            const auto step = 0.5f;

            for (const auto& corner : { r.getTopLeft(), r.getTopRight(), r.getBottomLeft(), r.getBottomRight() })
                expect (r.containsIncludingEdges (corner));

            expect (r.containsIncludingEdges (r.getCentre()));

            expect (! r.containsIncludingEdges (r.getTopLeft().translated (-step, 0.0f)));
            expect (! r.containsIncludingEdges (r.getTopLeft().translated (0.0f, -step)));
            expect (! r.containsIncludingEdges (r.getBottomRight().translated (step, 0.0f)));
            expect (! r.containsIncludingEdges (r.getBottomRight().translated (0.0f, step)));
        }

        beginTest ("getConstrainedPoint() returns the nearest point inside the rectangle or on one of its edges");
        {
            const Rectangle<int> r (2, 3, 10, 20);
            const auto outside = r.expanded (5);

            expect (r.getConstrainedPoint (outside.getTopLeft()) == r.getTopLeft());
            expect (r.getConstrainedPoint (outside.getTopRight()) == r.getTopRight());
            expect (r.getConstrainedPoint (outside.getBottomLeft()) == r.getBottomLeft());
            expect (r.getConstrainedPoint (outside.getBottomRight()) == r.getBottomRight());
            expect (r.getConstrainedPoint (r.getCentre()) == r.getCentre());
        }

        beginTest ("A line along any edge of a rectangle intersects it");
        {
            const Rectangle<float> r (2.0f, 3.0f, 10.0f, 20.0f);
            const auto margin = 1.0f;
            const auto inset = r.reduced (margin);
            const auto outside = r.expanded (margin);

            expect (r.intersects (Line<float> ({ inset.getX(), r.getY() },      { inset.getRight(), r.getY() })));
            expect (r.intersects (Line<float> ({ r.getRight(), inset.getY() },  { r.getRight(), inset.getBottom() })));
            expect (r.intersects (Line<float> ({ inset.getX(), r.getBottom() }, { inset.getRight(), r.getBottom() })));
            expect (r.intersects (Line<float> ({ r.getX(), inset.getY() },      { r.getX(), inset.getBottom() })));

            expect (! r.intersects (Line<float> ({ outside.getRight(), inset.getY() },  { outside.getRight(), inset.getBottom() })));
            expect (! r.intersects (Line<float> ({ inset.getX(), outside.getBottom() }, { inset.getRight(), outside.getBottom() })));
        }
    }
};

static RectangleUnitTest rectangleUnitTest;

} // namespace juce
