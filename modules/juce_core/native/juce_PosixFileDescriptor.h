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

class PosixFileDescriptor final
{
public:
    PosixFileDescriptor() = default;
    explicit PosixFileDescriptor (int fdIn) noexcept : fd (fdIn) {}
    PosixFileDescriptor (PosixFileDescriptor&& other) noexcept : fd (other.release()) {}
    PosixFileDescriptor& operator= (PosixFileDescriptor&& other) noexcept;
    ~PosixFileDescriptor();

    int get() const noexcept        { return fd; }
    bool isValid() const noexcept   { return 0 <= fd; }
    int release() noexcept          { return std::exchange (fd, -1); }

    void reset (int fdIn = -1) noexcept;

private:
    int fd = -1;

    JUCE_DECLARE_NON_COPYABLE (PosixFileDescriptor)
};

} // namespace juce::detail
