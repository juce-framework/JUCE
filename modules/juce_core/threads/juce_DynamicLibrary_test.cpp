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

class DynamicLibraryTests final : public UnitTest
{
public:
    DynamicLibraryTests()
        : UnitTest ("DynamicLibrary", UnitTestCategories::threads) {}

    void runTest() override
    {
       #if JUCE_WINDOWS
        const String libraryName { "kernel32.dll" };
        const String exportedSymbol { "GetTickCount" };
       #else
        // An empty name opens the process itself, which exports the symbols of the C library
        const String libraryName;
        const String exportedSymbol { "strlen" };
       #endif

        const String missingSymbol { "juce_symbol_that_no_library_exports" };

        // The functions are only compared, never called, so this needn't be their real type
        using Function = void (*)();

        testCase ("loadInto assigns a symbol that the library exports", [&]
        {
            DynamicLibrary library { libraryName };
            expect (library.isOpen());

            Function function = nullptr;
            expect (library.loadInto (function, exportedSymbol));
            expect (function != nullptr);
            expect (reinterpret_cast<void*> (function) == library.getFunction (exportedSymbol));
        });

        testCase ("loadInto leaves the pointer unchanged if the library doesn't export the symbol", [&]
        {
            DynamicLibrary library { libraryName };

            Function function = nullptr;
            expect (library.loadInto (function, exportedSymbol));

            const auto exported = function;
            expect (! library.loadInto (function, missingSymbol));
            expect (function == exported);
        });

        testCase ("loadInto finds nothing in a library that isn't open", [&]
        {
            DynamicLibrary library;

            Function function = nullptr;
            expect (! library.loadInto (function, exportedSymbol));
            expect (function == nullptr);
        });
    }
};

static DynamicLibraryTests dynamicLibraryTests;

} // namespace juce
