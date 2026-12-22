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

namespace juce::detail
{

PosixFileDescriptor& PosixFileDescriptor::operator= (PosixFileDescriptor&& other) noexcept
{
    reset (other.release());
    return *this;
}

PosixFileDescriptor::~PosixFileDescriptor()
{
    reset();
}

void PosixFileDescriptor::reset (int fdIn) noexcept
{
    if (const auto old = std::exchange (fd, fdIn); 0 <= old)
        ::close (old);
}

//==============================================================================
//==============================================================================
#if JUCE_UNIT_TESTS

class PosixFileDescriptorTests final : public UnitTest
{
public:
    PosixFileDescriptorTests()
        : UnitTest ("PosixFileDescriptor", UnitTestCategories::files)
    {}

    void runTest() override
    {
        testCase ("A default-constructed descriptor is invalid", [&]
        {
            const PosixFileDescriptor descriptor;
            expect (! descriptor.isValid());
            expectEquals (descriptor.get(), -1);
        });

        testCase ("The descriptor is closed on destruction", [&]
        {
            const TestPipe pipe;

            {
                const PosixFileDescriptor descriptor { pipe.writeEnd };
                expect (descriptor.isValid());
                expect (pipe.isWriteEndOpen());
            }

            expect (! pipe.isWriteEndOpen());
        });

        testCase ("Resetting closes the previous descriptor", [&]
        {
            const TestPipe first, second;

            PosixFileDescriptor descriptor { first.writeEnd };
            descriptor.reset (second.writeEnd);
            expect (! first.isWriteEndOpen());
            expect (second.isWriteEndOpen());
            expectEquals (descriptor.get(), second.writeEnd);

            descriptor.reset();
            expect (! second.isWriteEndOpen());
            expect (! descriptor.isValid());
        });

        testCase ("Releasing leaves the descriptor open", [&]
        {
            const TestPipe pipe;

            PosixFileDescriptor descriptor { pipe.writeEnd };
            const PosixFileDescriptor released { descriptor.release() };
            expect (! descriptor.isValid());
            expectEquals (released.get(), pipe.writeEnd);
            expect (pipe.isWriteEndOpen());
        });

        testCase ("Moving transfers ownership", [&]
        {
            const TestPipe first, second;

            PosixFileDescriptor source { first.writeEnd };
            PosixFileDescriptor destination { std::move (source) };
            expect (! source.isValid());
            expectEquals (destination.get(), first.writeEnd);
            expect (first.isWriteEndOpen());

            destination = PosixFileDescriptor { second.writeEnd };
            expectEquals (destination.get(), second.writeEnd);
            expect (! first.isWriteEndOpen());
            expect (second.isWriteEndOpen());

            auto& alias = destination;
            destination = std::move (alias);
            expectEquals (destination.get(), second.writeEnd);
            expect (second.isWriteEndOpen());
        });
    }

private:
    // Another thread can reuse the number of a closed descriptor, so the tests look at the other
    // end of a pipe instead.
    struct TestPipe
    {
        TestPipe()
        {
            int handles[] { -1, -1 };
            [[maybe_unused]] const auto result = ::pipe (handles);
            jassert (result == 0);

            readEnd.reset (handles[0]);
            writeEnd = handles[1];
            fcntl (readEnd.get(), F_SETFL, O_NONBLOCK);
        }

        bool isWriteEndOpen() const
        {
            char c = 0;
            return ::read (readEnd.get(), &c, 1) != 0;
        }

        PosixFileDescriptor readEnd;
        int writeEnd = -1;
    };
};

static PosixFileDescriptorTests posixFileDescriptorTests;

#endif

} // namespace juce::detail
