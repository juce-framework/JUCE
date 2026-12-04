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

#ifndef JUCE_USE_WEBP
 #define JUCE_USE_WEBP 1
#endif

#ifndef JUCE_INCLUDE_WEBPLIB_CODE
 #define JUCE_INCLUDE_WEBPLIB_CODE 1
#endif

// Unless WEBP_EXTERN is already defined libwebp gives its public functions
// default visibility, which would export them from a binary that is built
// with hidden visibility.
#define WEBP_EXTERN extern

// libwebp includes <intrin.h> on x86 when _MSC_VER is defined. It is included
// here under the same condition so that every libwebp translation unit sees it
// before any SIMD target attribute is applied. Otherwise clang-cl would apply
// the attribute to the declarations in <intrin.h> as well, which conflicts with
// the always_inline definitions in clang's own intrinsic headers.
#if defined (_MSC_VER) && (defined (_M_X64) || defined (_M_IX86))
 #include <intrin.h>
#endif
