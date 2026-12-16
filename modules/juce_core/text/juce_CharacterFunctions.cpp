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

// A wint_t is too small to hold every character on Windows, and passing part of a character to
// one of the wide-character functions gives the result for a different character.
static bool fitsInWideInt (juce_wchar character) noexcept
{
    return (juce_wchar) (wint_t) character == character;
}

JUCE_BEGIN_IGNORE_WARNINGS_MSVC (4514 4996)

juce_wchar CharacterFunctions::toUpperCase (const juce_wchar character) noexcept
{
    return fitsInWideInt (character) ? (juce_wchar) towupper ((wint_t) character) : character;
}

juce_wchar CharacterFunctions::toLowerCase (const juce_wchar character) noexcept
{
    return fitsInWideInt (character) ? (juce_wchar) towlower ((wint_t) character) : character;
}

bool CharacterFunctions::isUpperCase (const juce_wchar character) noexcept
{
   #if JUCE_WINDOWS
    return fitsInWideInt (character) && iswupper ((wint_t) character) != 0;
   #else
    return toLowerCase (character) != character;
   #endif
}

bool CharacterFunctions::isLowerCase (const juce_wchar character) noexcept
{
   #if JUCE_WINDOWS
    return fitsInWideInt (character) && iswlower ((wint_t) character) != 0;
   #else
    return toUpperCase (character) != character;
   #endif
}

JUCE_END_IGNORE_WARNINGS_MSVC

//==============================================================================
bool CharacterFunctions::isWhitespace (const char character) noexcept
{
    return character == ' ' || (character <= 13 && character >= 9);
}

bool CharacterFunctions::isWhitespace (const juce_wchar character) noexcept
{
    return fitsInWideInt (character) && iswspace ((wint_t) character) != 0;
}

bool CharacterFunctions::isDigit (const char character) noexcept
{
    return (character >= '0' && character <= '9');
}

bool CharacterFunctions::isDigit (const juce_wchar character) noexcept
{
    return fitsInWideInt (character) && iswdigit ((wint_t) character) != 0;
}

bool CharacterFunctions::isLetter (const char character) noexcept
{
    return (character >= 'a' && character <= 'z')
        || (character >= 'A' && character <= 'Z');
}

bool CharacterFunctions::isLetter (const juce_wchar character) noexcept
{
    return fitsInWideInt (character) && iswalpha ((wint_t) character) != 0;
}

bool CharacterFunctions::isLetterOrDigit (const char character) noexcept
{
    return (character >= 'a' && character <= 'z')
        || (character >= 'A' && character <= 'Z')
        || (character >= '0' && character <= '9');
}

bool CharacterFunctions::isLetterOrDigit (const juce_wchar character) noexcept
{
    return fitsInWideInt (character) && iswalnum ((wint_t) character) != 0;
}

bool CharacterFunctions::isPrintable (const char character) noexcept
{
    return (character >= ' ' && character <= '~');
}

bool CharacterFunctions::isPrintable (const juce_wchar character) noexcept
{
    return fitsInWideInt (character) && iswprint ((wint_t) character) != 0;
}

int CharacterFunctions::getHexDigitValue (const juce_wchar digit) noexcept
{
    auto d = (unsigned int) (digit - '0');

    if (d < (unsigned int) 10)
        return (int) d;

    d += (unsigned int) ('0' - 'a');

    if (d < (unsigned int) 6)
        return (int) d + 10;

    d += (unsigned int) ('a' - 'A');

    if (d < (unsigned int) 6)
        return (int) d + 10;

    return -1;
}

double CharacterFunctions::readDoubleValue (const char* text, const char*& end) noexcept
{
    constexpr auto inf = std::numeric_limits<double>::infinity();

    const auto isNegative = *text == '-';
    const auto* afterSign = text + ((isNegative || *text == '+') ? 1 : 0);

    // Setting bit 5 converts an ASCII letter to lowercase, so word must be lowercase letters
    const auto startsWithIgnoringCase = [afterSign] (const char* word)
    {
        for (auto* p = afterSign; *word != 0; ++p, ++word)
            if ((*p | 0x20) != *word)
                return false;

        return true;
    };

    if (startsWithIgnoringCase ("nan"))
    {
        end = afterSign + 3;
        return std::numeric_limits<double>::quiet_NaN();
    }

    if (startsWithIgnoringCase ("inf"))
    {
        end = afterSign + 3;
        return isNegative ? -inf : inf;
    }

    // strtod accepts hexadecimal numbers, but this function only reads the leading zero
    if (afterSign[0] == '0' && (afterSign[1] | 0x20) == 'x')
    {
        end = afterSign + 1;
        return isNegative ? -0.0 : 0.0;
    }

    char* strtodEnd = nullptr;

   #if JUCE_WINDOWS
    static _locale_t locale = _create_locale (LC_ALL, "C");
    const auto result = _strtod_l (text, &strtodEnd, locale);
   #else
    static locale_t locale = newlocale (LC_ALL_MASK, "C", nullptr);
    const auto result = strtod_l (text, &strtodEnd, locale);
   #endif

    end = strtodEnd;
    return result;
}

juce_wchar CharacterFunctions::getUnicodeCharFromWindows1252Codepage (const uint8 c) noexcept
{
    if (c < 0x80 || c >= 0xa0)
        return (juce_wchar) c;

    static const uint16 lookup[] = { 0x20AC, 0x0007, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
                                     0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x0007, 0x017D, 0x0007,
                                     0x0007, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
                                     0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x0007, 0x017E, 0x0178 };

    return (juce_wchar) lookup[c - 0x80];
}


//==============================================================================
//==============================================================================
#if JUCE_UNIT_TESTS

#define QUOTE(x) #x
#define STR(value) QUOTE(value)
#define ASYM_CHARPTR_DOUBLE_PAIR(str, value) std::pair<const char*, double> (STR(str), value)
#define CHARPTR_DOUBLE_PAIR(value) ASYM_CHARPTR_DOUBLE_PAIR(value, value)
#define CHARPTR_DOUBLE_PAIR_COMBOS(value) \
    CHARPTR_DOUBLE_PAIR(value), \
    CHARPTR_DOUBLE_PAIR(-value), \
    ASYM_CHARPTR_DOUBLE_PAIR(+value, value), \
    ASYM_CHARPTR_DOUBLE_PAIR(000000 ## value, value), \
    ASYM_CHARPTR_DOUBLE_PAIR(+000 ## value, value), \
    ASYM_CHARPTR_DOUBLE_PAIR(-0 ## value, -value)

namespace characterFunctionsTests
{

template <typename CharPointerType>
MemoryBlock memoryBlockFromCharPtr (const typename CharPointerType::CharType* charPtr)
{
    using CharType = typename CharPointerType::CharType;

    MemoryBlock result;
    CharPointerType source (charPtr);

    result.setSize (CharPointerType::getBytesRequiredFor (source) + sizeof (CharType));
    CharPointerType dest { (CharType*) result.getData() };
    dest.writeAll (source);
    return result;
}

template <typename FromCharPointerType, typename ToCharPointerType>
MemoryBlock convert (const MemoryBlock& source, bool removeNullTerminator = false)
{
    using ToCharType   = typename ToCharPointerType  ::CharType;
    using FromCharType = typename FromCharPointerType::CharType;

    FromCharPointerType sourcePtr { (FromCharType*) source.getData() };

    std::vector<juce_wchar> sourceChars;
    size_t requiredSize = 0;
    juce_wchar c;

    while ((c = sourcePtr.getAndAdvance()) != '\0')
    {
        requiredSize += ToCharPointerType::getBytesRequiredFor (c);
        sourceChars.push_back (c);
    }

    if (! removeNullTerminator)
        requiredSize += sizeof (ToCharType);

    MemoryBlock result;
    result.setSize (requiredSize);

    ToCharPointerType dest { (ToCharType*) result.getData() };

    for (auto wc : sourceChars)
        dest.write (wc);

    if (! removeNullTerminator)
        dest.writeNull();

    return result;
}

struct SeparatorStrings
{
    std::vector<MemoryBlock> terminals, nulls;
};

template <typename CharPointerType>
SeparatorStrings getSeparators()
{
    jassertfalse;
    return {};
}

template <>
SeparatorStrings getSeparators<CharPointer_ASCII>()
{
    SeparatorStrings result;

    const CharPointer_ASCII::CharType* terminalCharPtrs[] = {
        "", "-", "+", "e", "e+", "E-", "f", " ", ",", ";", "<", "'", "\"", "_", "k",
        " +", " -", " -e", "-In ", " +n", "n", "  r"
    };

    for (auto ptr : terminalCharPtrs)
        result.terminals.push_back (memoryBlockFromCharPtr<CharPointer_ASCII> (ptr));

    const CharPointer_ASCII::CharType* nullCharPtrs[] = { "." };

    result.nulls = result.terminals;

    for (auto ptr : nullCharPtrs)
        result.nulls.push_back (memoryBlockFromCharPtr<CharPointer_ASCII> (ptr));

    return result;
}

template <>
SeparatorStrings getSeparators<CharPointer_UTF8>()
{
    auto result = getSeparators<CharPointer_ASCII>();

    const CharPointer_UTF8::CharType* terminalCharPtrs[] = {
        "\xe2\x82\xac",                      // €
        "\xf0\x90\x90\xB7",                  // 𐐷
        "\xf0\x9f\x98\x83",                  // 😃
        "\xf0\x9f\x8f\x81\xF0\x9F\x9A\x97"   // 🏁🚗
    };

    for (auto ptr : terminalCharPtrs)
    {
        auto block = memoryBlockFromCharPtr<CharPointer_UTF8> (ptr);

        for (auto vec : { &result.terminals, &result.nulls })
            vec->push_back (block);
    }

    return result;
}

template <typename CharPointerType, typename StorageType>
SeparatorStrings prefixWithAsciiSeparators (const std::vector<std::vector<StorageType>>& terminalCharPtrs)
{
    auto asciiSeparators = getSeparators<CharPointer_ASCII>();

    SeparatorStrings result;

    for (const auto& block : asciiSeparators.terminals)
        result.terminals.push_back (convert<CharPointer_ASCII, CharPointerType> (block));

    for (const auto& block : asciiSeparators.nulls)
        result.nulls.push_back (convert<CharPointer_ASCII, CharPointerType> (block));

    for (auto& t : terminalCharPtrs)
    {
        const auto block = memoryBlockFromCharPtr<CharPointerType> ((typename CharPointerType::CharType*) t.data());

        for (auto vec : { &result.terminals, &result.nulls })
            vec->push_back (block);
    }

    return result;
}

template <>
SeparatorStrings getSeparators<CharPointer_UTF16>()
{
    const std::vector<std::vector<char16_t>> terminalCharPtrs {
        { 0x0                                 },
        { 0x0076, 0x0                         },   // v
        { 0x20ac, 0x0                         },   // €
        { 0xd801, 0xdc37, 0x0                 },   // 𐐷
        { 0x0065, 0xd83d, 0xde03, 0x0         },   // e😃
        { 0xd83c, 0xdfc1, 0xd83d, 0xde97, 0x0 }    // 🏁🚗
    };

    return prefixWithAsciiSeparators<CharPointer_UTF16> (terminalCharPtrs);
}

template <>
SeparatorStrings getSeparators<CharPointer_UTF32>()
{
    const std::vector<std::vector<char32_t>> terminalCharPtrs = {
        { 0x00000076, 0x0             },   // v
        { 0x000020aC, 0x0             },   // €
        { 0x00010437, 0x0             },   // 𐐷
        { 0x00000065, 0x0001f603, 0x0 },   // e😃
        { 0x0001f3c1, 0x0001f697, 0x0 }    // 🏁🚗
    };

    return prefixWithAsciiSeparators<CharPointer_UTF32> (terminalCharPtrs);
}

template <typename CharPointerType>
class CharacterFunctionsTests final : public UnitTest
{
public:
    using CharType = typename CharPointerType::CharType;

    CharacterFunctionsTests()
        : UnitTest ("CharacterFunctions", UnitTestCategories::text)
    {}

    void runTest() override
    {
        static constexpr auto inf = std::numeric_limits<double>::infinity();
        static constexpr auto nan = std::numeric_limits<double>::quiet_NaN();

        const auto asciiToMemoryBlock = [] (const std::string& ascii, bool removeNullTerminator)
        {
            auto block = memoryBlockFromCharPtr<CharPointer_ASCII> (ascii.c_str());
            return convert<CharPointer_ASCII, CharPointerType> (block, removeNullTerminator);
        };

        const auto separators = getSeparators<CharPointerType>();

        const auto expectSameDouble = [&] (double result, double expected)
        {
            if (std::isnan (expected))
            {
                expect (std::isnan (result));
                return;
            }

            expectEquals (result, expected);
            expect (std::signbit (result) == std::signbit (expected));
        };

        const auto expectReads = [&] (std::initializer_list<std::pair<const char*, double>> trials)
        {
            for (const auto& [text, value] : trials)
            {
                for (const auto& terminal : separators.terminals)
                {
                    MemoryBlock data { asciiToMemoryBlock (text, true) };
                    data.append (terminal.getData(), terminal.getSize());

                    CharPointerType charPtr { (CharType*) data.getData() };
                    expectEquals (CharacterFunctions::readDoubleValue (charPtr), value);
                    expect (*charPtr == *(CharPointerType ((CharType*) terminal.getData())));
                }
            }
        };

        const auto expectReadsWithAnySign = [&] (const std::vector<std::string>& texts, double value)
        {
            for (const auto& text : texts)
            {
                for (const auto* sign : { "", "+", "-" })
                {
                    const auto expected = *sign == '-' ? -value : value;

                    for (const auto& terminal : separators.terminals)
                    {
                        MemoryBlock data { asciiToMemoryBlock (sign + text, true) };
                        data.append (terminal.getData(), terminal.getSize());

                        CharPointerType charPtr { (CharType*) data.getData() };
                        expectSameDouble (CharacterFunctions::readDoubleValue (charPtr), expected);
                        expect (*charPtr == *(CharPointerType ((CharType*) terminal.getData())));
                    }
                }
            }
        };

        struct StopTrial
        {
            const char* text;
            double value;
            int numCharsRead;
        };

        const auto expectStops = [&] (std::initializer_list<StopTrial> trials)
        {
            for (const auto& trial : trials)
            {
                const auto data = asciiToMemoryBlock (trial.text, false);
                const CharPointerType start { (CharType*) data.getData() };
                auto charPtr = start;
                expectSameDouble (CharacterFunctions::readDoubleValue (charPtr), trial.value);
                expectEquals ((int) start.lengthUpTo (charPtr), trial.numCharsRead);
            }
        };

        const auto zeros = [] (size_t n) { return std::string (n, '0'); };

        testCase ("readDoubleValue reads integers", [&]
        {
            expectReads ({
                CHARPTR_DOUBLE_PAIR_COMBOS (0),
                CHARPTR_DOUBLE_PAIR_COMBOS (3),
                CHARPTR_DOUBLE_PAIR_COMBOS (4931),
                CHARPTR_DOUBLE_PAIR_COMBOS (5000),
                CHARPTR_DOUBLE_PAIR_COMBOS (9862097),
            });
        });

        testCase ("readDoubleValue reads numbers with a decimal point", [&]
        {
            expectReads ({
                CHARPTR_DOUBLE_PAIR_COMBOS (0.),
                CHARPTR_DOUBLE_PAIR_COMBOS (9.),
                CHARPTR_DOUBLE_PAIR_COMBOS (7.000),
                CHARPTR_DOUBLE_PAIR_COMBOS (0.2),
                CHARPTR_DOUBLE_PAIR_COMBOS (.298630),
                CHARPTR_DOUBLE_PAIR_COMBOS (1.118),
                CHARPTR_DOUBLE_PAIR_COMBOS (0.9000),
                CHARPTR_DOUBLE_PAIR_COMBOS (0.0000001),
                CHARPTR_DOUBLE_PAIR_COMBOS (500.0000001),
                CHARPTR_DOUBLE_PAIR_COMBOS (9862098.2398604),
            });
        });

        testCase ("readDoubleValue reads numbers with an exponent", [&]
        {
            expectReads ({
                CHARPTR_DOUBLE_PAIR_COMBOS (0e0),
                CHARPTR_DOUBLE_PAIR_COMBOS (0.e0),
                CHARPTR_DOUBLE_PAIR_COMBOS (0.00000e0),
                CHARPTR_DOUBLE_PAIR_COMBOS (.0e7),
                CHARPTR_DOUBLE_PAIR_COMBOS (0e-5),
                CHARPTR_DOUBLE_PAIR_COMBOS (2E0),
                CHARPTR_DOUBLE_PAIR_COMBOS (4.E0),
                CHARPTR_DOUBLE_PAIR_COMBOS (1.2000000E0),
                CHARPTR_DOUBLE_PAIR_COMBOS (1.2000000E6),
                CHARPTR_DOUBLE_PAIR_COMBOS (.398e3),
                CHARPTR_DOUBLE_PAIR_COMBOS (10e10),
                CHARPTR_DOUBLE_PAIR_COMBOS (1.4962e+2),
                CHARPTR_DOUBLE_PAIR_COMBOS (3198693.0973e4),
                CHARPTR_DOUBLE_PAIR_COMBOS (10973097.2087E-4),
                CHARPTR_DOUBLE_PAIR_COMBOS (1.3986e00006),
                CHARPTR_DOUBLE_PAIR_COMBOS (2087.3087e+00006),
                CHARPTR_DOUBLE_PAIR_COMBOS (6.0872e-00006),
            });
        });

        testCase ("readDoubleValue reads the largest and smallest normal doubles", [&]
        {
            expectReads ({
                CHARPTR_DOUBLE_PAIR_COMBOS (1.7976931348623157e+308),
                CHARPTR_DOUBLE_PAIR_COMBOS (2.2250738585072014e-308),
            });
        });

        testCase ("readDoubleValue rounds numbers with more digits than a double holds", [&]
        {
            expectReads ({
                CHARPTR_DOUBLE_PAIR_COMBOS (17654321098765432.9),
                CHARPTR_DOUBLE_PAIR_COMBOS (183456789012345678.9),
                CHARPTR_DOUBLE_PAIR_COMBOS (1934567890123456789.9),
                CHARPTR_DOUBLE_PAIR_COMBOS (20345678901234567891.9),
                CHARPTR_DOUBLE_PAIR_COMBOS (10000000000000000303786028427003666890752.000000),
                CHARPTR_DOUBLE_PAIR_COMBOS (10000000000000000303786028427003666890752e3),
                CHARPTR_DOUBLE_PAIR_COMBOS (10000000000000000303786028427003666890752e100),
                CHARPTR_DOUBLE_PAIR_COMBOS (10000000000000000303786028427003666890752.000000e-5),
                CHARPTR_DOUBLE_PAIR_COMBOS (10000000000000000303786028427003666890752.000005e-40),
                CHARPTR_DOUBLE_PAIR_COMBOS (1.23456789012345678901234567890),
                CHARPTR_DOUBLE_PAIR_COMBOS (1.23456789012345678901234567890e-111),
            });
        });

        testCase ("readDoubleValue ignores leading zeros after the decimal point", [&]
        {
            expectReads ({
                CHARPTR_DOUBLE_PAIR_COMBOS (0.0000000000000000000001),
                CHARPTR_DOUBLE_PAIR_COMBOS (0.000000000000000000000123456789012345678901234567890),
            });
        });

        testCase ("readDoubleValue rounds using every digit", [&]
        {
            // Halfway between two doubles until the final digit
            expectReads ({ CHARPTR_DOUBLE_PAIR_COMBOS (9007199254740993.00000000000000000000000000000000001) });
        });

        testCase ("readDoubleValue reads nan", [&]
        {
            expectReadsWithAnySign ({ "NaN", "nan", "NAN", "naN" }, nan);
        });

        testCase ("readDoubleValue reads infinity", [&]
        {
            expectReadsWithAnySign ({ "Inf", "inf", "INF", "InF" }, inf);
        });

        testCase ("readDoubleValue returns infinity for numbers too large for a double", [&]
        {
            expectReadsWithAnySign ({ "1.0E1024", "1.23456789012345678901234567890e123456789" }, inf);
        });

        testCase ("readDoubleValue returns infinity for exponents near or beyond the int limit", [&]
        {
            expectReadsWithAnySign ({ "1.0E2147483648",
                                      "1.0E4294967296",
                                      "1.0E99999999999999999999",
                                      "1e40666666666",
                                      "12345678901234567890123e2147483647" }, inf);
        });

        testCase ("readDoubleValue returns infinity for integers with too many digits", [&]
        {
            const std::string nines (1100, '9');

            expectReadsWithAnySign ({ std::string (1018, '9'),
                                      nines,
                                      std::string (25320, '9'),
                                      nines + ".5",
                                      "1" + std::string (1099, '0') }, inf);
        });

        testCase ("readDoubleValue returns zero for numbers too small for a double", [&]
        {
            expectReadsWithAnySign ({ "1.0E-400", "1.23456789012345678901234567890e-123456789" }, 0.0);
        });

        testCase ("readDoubleValue returns zero for negative exponents near or beyond the int limit", [&]
        {
            expectReadsWithAnySign ({ "1.0E-2147483649",
                                      "1.0E-4294967296",
                                      "1.0E-99999999999999999999",
                                      "1e-40666666666",
                                      "12345678901234567890123e-2147483647" }, 0.0);
        });

        testCase ("readDoubleValue reads zero with any exponent", [&]
        {
            expectReadsWithAnySign ({ "0", "0.0", "0e0", "0e400", "0.0E99999999999999999999" }, 0.0);
        });

        testCase ("readDoubleValue reads the largest power of ten written out in full", [&]
        {
            expectReadsWithAnySign ({ "1" + zeros (308) }, 1.0e308);
        });

        testCase ("readDoubleValue reads long numbers whose exponent cancels out their digits", [&]
        {
            expectReadsWithAnySign ({ "1" + zeros (1000) + "e-1000",
                                      "0." + zeros (999) + "1e1000" }, 1.0);
        });

        testCase ("readDoubleValue reads numbers around 64 characters long", [&]
        {
            expectReadsWithAnySign ({ "1." + zeros (60),
                                      "1." + zeros (61),
                                      "1." + zeros (62),
                                      "1." + zeros (63) }, 1.0);
        });

        testCase ("readDoubleValue reads only the first three letters of inf and nan", [&]
        {
            expectStops ({ { "infinity",  inf,  3 },
                           { "-Infinity", -inf, 4 },
                           { "nan(1)",    nan,  3 } });
        });

        testCase ("readDoubleValue keeps the sign of negative zero", [&]
        {
            expectStops ({ { "-0",      -0.0, 2 },
                           { "-0.0e10", -0.0, 7 } });
        });

        testCase ("readDoubleValue reads only the leading zero of a hexadecimal number", [&]
        {
            expectStops ({ { "0x1p3", 0.0,  1 },
                           { "0X10",  0.0,  1 },
                           { "-0x10", -0.0, 2 } });
        });

        testCase ("readDoubleValue stops at a character that can't continue the number", [&]
        {
            expectStops ({ { "1.5.5",  1.5,   3 },
                           { "1e5e5",  1.0e5, 3 },
                           { "1-2",    1.0,   1 },
                           { "1e+x",   1.0,   1 },
                           { "+.5",    0.5,   3 },
                           { "  -.5x", -0.5,  5 } });
        });

        testCase ("readDoubleValue reads nothing from a malformed number", [&]
        {
            expectStops ({ { "+-5", 0.0, 0 },
                           { "-+5", 0.0, 0 },
                           { "--1", 0.0, 0 },
                           { "- 5", 0.0, 0 },
                           { ".e5", 0.0, 0 },
                           { "e5",  0.0, 0 } });
        });

        testCase ("readDoubleValue reads nothing from text without a number", [&]
        {
            for (const auto& n : separators.nulls)
            {
                MemoryBlock data { n.getData(), n.getSize() };
                CharPointerType charPtr { (CharType*) data.getData() };
                expectEquals (CharacterFunctions::readDoubleValue (charPtr), 0.0);
                expect (charPtr == CharPointerType { (CharType*) data.getData() }.findEndOfWhitespace());
            }
        });

        testCase ("readDoubleValue is independent of the global locale", [&]
        {
            if (const auto germanLocale = detail::tryToCreateScopedGlobalLocale ("de_DE.UTF-8"))
            {
                for (const auto& [text, value] : { std::pair { "1.5,5", 1.5 }, std::pair { "1.5e1,5", 15.0 } })
                {
                    const auto data = asciiToMemoryBlock (text, false);
                    CharPointerType charPtr { (CharType*) data.getData() };
                    expectEquals (CharacterFunctions::readDoubleValue (charPtr), value);
                    expect (*charPtr == ',');
                }
            }
            else
            {
                logMessage ("The de_DE.UTF-8 locale is unavailable, skipping test");
            }
        });

        testCase ("getIntValue reads integers up to the limits of the type", [&]
        {
            const auto expectReadsInt = [&] (const char* text, auto expected)
            {
                const auto data = asciiToMemoryBlock (text, false);
                const CharPointerType charPtr { (CharType*) data.getData() };
                expectEquals (CharacterFunctions::getIntValue<decltype (expected)> (charPtr), expected);
            };

            expectReadsInt ("0", 0);
            expectReadsInt ("-0", 0);
            expectReadsInt ("-123", -123);
            expectReadsInt ("2147483647", std::numeric_limits<int>::max());
            expectReadsInt ("-2147483647", -std::numeric_limits<int>::max());
            expectReadsInt ("-2147483648", std::numeric_limits<int>::min());

            expectReadsInt ("-123", (int64) -123);
            expectReadsInt ("9223372036854775807", std::numeric_limits<int64>::max());
            expectReadsInt ("-9223372036854775807", -std::numeric_limits<int64>::max());
            expectReadsInt ("-9223372036854775808", std::numeric_limits<int64>::min());
        });
    }
};

static CharacterFunctionsTests<CharPointer_ASCII> characterFunctionsTestsAscii;
static CharacterFunctionsTests<CharPointer_UTF8>  characterFunctionsTestsUtf8;
static CharacterFunctionsTests<CharPointer_UTF16> characterFunctionsTestsUtf16;
static CharacterFunctionsTests<CharPointer_UTF32> characterFunctionsTestsUtf32;

class LargeCharacterTests final : public UnitTest
{
public:
    LargeCharacterTests()
        : UnitTest ("CharacterFunctions with characters above U+FFFF", UnitTestCategories::text)
    {}

    void runTest() override
    {
        testCase ("A character isn't classified or converted by its lowest sixteen bits", [&]
        {
            // Without the bits above the lowest sixteen these are A, a, 0, a space, a null and a
            // new line. None of them has a case, is a digit or is whitespace.
            const juce_wchar characters[] { 0x10041, 0x10061, 0x10030, 0x10020, 0x20000, 0x2000a };

            for (const auto character : characters)
            {
                expect (CharacterFunctions::toUpperCase (character) == character);
                expect (CharacterFunctions::toLowerCase (character) == character);
                expect (! CharacterFunctions::isUpperCase (character));
                expect (! CharacterFunctions::isLowerCase (character));
                expect (! CharacterFunctions::isDigit (character));
                expect (! CharacterFunctions::isWhitespace (character));
            }

            // These haven't been assigned to anything, so no platform takes them for a letter
            // or a printable character. Without the bits above the lowest sixteen they are A, 0
            // and a space.
            const juce_wchar unassignedCharacters[] { 0x50041, 0x50030, 0x50020 };

            for (const auto character : unassignedCharacters)
            {
                expect (! CharacterFunctions::isLetter (character));
                expect (! CharacterFunctions::isLetterOrDigit (character));
                expect (! CharacterFunctions::isPrintable (character));
            }
        });

        testCase ("A comparison that ignores case stops at the end of the shorter string", [&]
        {
            // U+20000 is a null in its lowest sixteen bits.
            const juce_wchar longer[] { 'a', 0x20000, 0 };

            // What follows the end of the shorter string mustn't affect the result.
            const juce_wchar shorterThenNull[]   { 'a', 0, 0,   0 };
            const juce_wchar shorterThenLetter[] { 'a', 0, 'Z', 0 };

            for (const auto* shorter : { shorterThenNull, shorterThenLetter })
            {
                const CharPointer_UTF32 a (longer), b (shorter);

                expect (0 < CharacterFunctions::compareIgnoreCase (a, b));
                expect (CharacterFunctions::compareIgnoreCase (b, a) < 0);
                expect (0 < CharacterFunctions::compareIgnoreCaseUpTo (a, b, 3));
                expect (CharacterFunctions::compareIgnoreCaseUpTo (b, a, 3) < 0);
            }

            expect (! String (CharPointer_UTF32 (longer)).equalsIgnoreCase ("a"));

            const juce_wchar notUpperCaseA[] { 0x10041, 0 };
            expect (! String (CharPointer_UTF32 (notUpperCaseA)).equalsIgnoreCase ("A"));
        });
    }
};

static LargeCharacterTests largeCharacterTests;

class SizeAndCopyTests final : public UnitTest
{
public:
    SizeAndCopyTests()
        : UnitTest ("CharacterFunctions sizes and copies", UnitTestCategories::text)
    {}

    void runTest() override
    {
        testCase ("Lengths, sizes and copies agree for well-formed and malformed strings", [&]
        {
            const std::string ascii[]
            {
                "",
                "JUCE",
                "\xe9\xff"
            };

            const std::string utf8[]
            {
                "",
                "JUCE",
                "\xc3\xa9\xe2\x82\xac\xf0\x9f\x98\x83",
                "\xc2\x81\x81\x81\x81",    // more continuation bytes than the lead byte asks for
                "\x80\x80\x80",            // continuation bytes with no lead byte
                "\xe2\x82",                // fewer continuation bytes than the lead byte asks for
                "\xf0\x9f\x98",
                "\xc2" "JUCE",
                "\xc0\x80",                // overlong encodings
                "\xf0\x80\x80\x80",
                "\xed\xa0\x80",            // an encoded surrogate
                "\xf4\x90\x80\x80",        // a character above U+10FFFF
                "\xff\xfe"                 // bytes that can't appear in UTF-8
            };

            const std::u16string utf16[]
            {
                u"",
                u"JUCE",
                u"\xe9\x20ac\xd83d\xde03",
                u"\xd83d",                 // a high surrogate with no low surrogate
                u"\xd83d" u"JUCE",
                u"\xde03",                 // a low surrogate with no high surrogate
                u"\xde03\xd83d"
            };

            const std::u32string utf32[]
            {
                U"",
                U"JUCE",
                U"\xe9\x20ac\x1f603",
                U"\xd83d",                 // a surrogate
                U"\x10ffff",
                U"\x110000"                // a character above U+10FFFF
            };

            for (const auto& source : ascii)
                testSource<CharPointer_ASCII> (source);

            for (const auto& source : utf8)
                testSource<CharPointer_UTF8> (source);

            for (const auto& source : utf16)
                testSource<CharPointer_UTF16> (source);

            for (const auto& source : utf32)
                testSource<CharPointer_UTF32> (source);
        });

        testCase ("Lengths, sizes and copies agree for strings of random code units", [&]
        {
            auto random = getRandom();

            for (auto i = 0; i < 100; ++i)
            {
                std::string utf8;
                std::u16string utf16;
                std::u32string utf32;

                for (auto numCodeUnits = random.nextInt (12); 0 < numCodeUnits; --numCodeUnits)
                {
                    utf8.push_back ((char) random.nextInt ({ 1, 0x100 }));
                    utf16.push_back ((char16_t) random.nextInt (random.nextBool() ? Range<int> { 0xd800, 0xe000 }
                                                                                 : Range<int> { 1, 0x10000 }));
                    utf32.push_back ((char32_t) random.nextInt ({ 1, 0x200000 }));
                }

                testSource<CharPointer_UTF8> (utf8);
                testSource<CharPointer_UTF16> (utf16);
                testSource<CharPointer_UTF32> (utf32);
            }
        });
    }

private:
    template <typename Src, typename SourceString>
    void testSource (const SourceString& source)
    {
        const Src text (reinterpret_cast<const typename Src::CharType*> (source.c_str()));

        expectEquals ((int) text.length(), (int) CharacterFunctions::lengthUpTo (text, std::numeric_limits<size_t>::max()));

        expectRangesAreReadWithinBounds<Src> (source);
        expectSteppingBackVisitsEachCharacter<Src> (source);

        testCopies<CharPointer_ASCII> (text, source.size());
        testCopies<CharPointer_UTF8>  (text, source.size());
        testCopies<CharPointer_UTF16> (text, source.size());
        testCopies<CharPointer_UTF32> (text, source.size());
    }

    template <typename Src, typename SourceString>
    void expectRangesAreReadWithinBounds (const SourceString& source)
    {
        using SrcChar = typename Src::CharType;

        for (size_t numCodeUnits = 0; numCodeUnits <= source.size(); ++numCodeUnits)
        {
            std::vector<SrcChar> terminated (numCodeUnits + 1);
            memcpy (terminated.data(), source.data(), numCodeUnits * sizeof (SrcChar));
            const Src terminatedStart (terminated.data()), terminatedEnd (terminated.data() + numCodeUnits);

            std::vector<juce_wchar> expectedCharacters;

            for (auto t = terminatedStart; t.isNotEmpty();)
                expectedCharacters.push_back (t.getAndAdvance());

            const auto expectRangeIsReadWithinBounds = [&] (Src start, Src end)
            {
                std::vector<juce_wchar> characters;
                CharacterFunctions::forEachCharacterInRange (start, end, [&] (juce_wchar character) { characters.push_back (character); });

                expect (characters == expectedCharacters);
                expectEquals ((int) CharacterFunctions::lengthUpTo (start, end), (int) expectedCharacters.size());

                String appended ("x"), expectedAppended ("x");
                appended.appendCharPointer (start, end);
                expectedAppended.appendCharPointer (terminatedStart, terminatedEnd);
                expect (appended == expectedAppended);

                if constexpr (! std::is_same_v<Src, CharPointer_ASCII>)
                    expect (String (start, end) == String (terminatedStart, terminatedEnd));
            };

            // This range ends where its allocation does, so that a memory checker reports
            // any read past the end of it.
            const auto exactRange = std::make_unique<SrcChar[]> (numCodeUnits);
            memcpy (exactRange.get(), source.data(), numCodeUnits * sizeof (SrcChar));
            expectRangeIsReadWithinBounds (Src (exactRange.get()), Src (exactRange.get() + numCodeUnits));

            // This range is followed by the rest of the text, which must not affect the result
            const Src sourceStart (reinterpret_cast<const SrcChar*> (source.data()));
            expectRangeIsReadWithinBounds (sourceStart, Src (sourceStart.getAddress() + numCodeUnits));

            if constexpr (std::is_same_v<Src, CharPointer_UTF8>)
                expect (String (source.substr (0, numCodeUnits)) == String (terminatedStart));
        }
    }

    template <typename Src, typename SourceString>
    void expectSteppingBackVisitsEachCharacter (const SourceString& source)
    {
        using SrcChar = typename Src::CharType;

        // Code units before the text, so that a read before its start stays inside the buffer
        constexpr size_t numCodeUnitsBeforeText = 4;
        std::vector<SrcChar> buffer (numCodeUnitsBeforeText + source.size() + 1);
        memcpy (buffer.data() + numCodeUnitsBeforeText, source.data(), source.size() * sizeof (SrcChar));

        std::vector<Src> characters;
        Src text (buffer.data() + numCodeUnitsBeforeText);

        for (; text.isNotEmpty(); ++text)
            characters.push_back (text);

        for (auto character = characters.rbegin(); character != characters.rend(); ++character)
        {
            --text;
            expect (text == *character);
        }
    }

    template <typename Dest, typename Src>
    void testCopies (Src text, size_t numSourceCodeUnits)
    {
        // A code unit of the source yields at most one character, and no encoding needs more
        // than four bytes for a character, so this is large enough whatever the source holds.
        constexpr size_t maxBytesPerCharacter = 4;
        const auto bufferSize = numSourceCodeUnits * maxBytesPerCharacter / sizeof (typename Dest::CharType) + 1;

        expectSizeMatchesCopy<Dest> (text, bufferSize);
        expectCopiesStayWithinLimit<Dest> (text, bufferSize);
    }

    template <typename Dest, typename Src>
    void expectSizeMatchesCopy (Src text, size_t bufferSize)
    {
        std::vector<typename Dest::CharType> buffer (bufferSize);

        const auto getNumBytesWritten = [&] (auto&& copy)
        {
            Dest dest (buffer.data());
            copy (dest);
            return (size_t) getAddressDifference (dest.getAddress(), buffer.data());
        };

        expectEquals ((int) CharacterFunctions::getBytesRequiredFor<Dest> (text),
                      (int) getNumBytesWritten ([&] (Dest& dest) { CharacterFunctions::copyAll (dest, text); }));
        expectEquals ((int) Dest::getBytesRequiredFor (text),
                      (int) getNumBytesWritten ([&] (Dest& dest) { dest.writeAll (text); }));
    }

    template <typename Dest, typename Src>
    void expectCopiesStayWithinLimit (Src text, size_t bufferSize)
    {
        using DestChar = typename Dest::CharType;

        constexpr auto unwritten = (DestChar) 0x55;
        constexpr size_t bytesPerCodeUnit = sizeof (DestChar);
        const auto requiredSize = Dest::getBytesRequiredFor (text) + bytesPerCodeUnit;
        const auto numChars = text.length();

        const auto expectWritten = [&] (const std::vector<DestChar>& buffer, size_t numBytes)
        {
            const auto firstUnwritten = buffer.begin() + (ptrdiff_t) (numBytes / bytesPerCodeUnit);

            expect (numBytes % bytesPerCodeUnit == 0);
            expect (numBytes == 0 || *std::prev (firstUnwritten) == 0);
            expect (std::all_of (firstUnwritten, buffer.end(), [&] (DestChar c) { return c == unwritten; }));
        };

        for (size_t maxBytes = 0; maxBytes <= requiredSize + bytesPerCodeUnit; ++maxBytes)
        {
            std::vector<DestChar> buffer (bufferSize, unwritten);
            const auto numBytes = Dest (buffer.data()).writeWithDestByteLimit (text, maxBytes);

            expect (numBytes <= maxBytes);
            expect (numBytes == requiredSize || maxBytes < requiredSize);
            expectWritten (buffer, numBytes);
        }

        for (int maxChars = -1; maxChars <= (int) numChars + 2; ++maxChars)
        {
            std::vector<DestChar> buffer (bufferSize, unwritten);
            Dest dest (buffer.data());
            dest.writeWithCharLimit (text, maxChars);

            const auto numBytesBeforeNull = (size_t) getAddressDifference (dest.getAddress(), buffer.data());

            const auto expectedNumBytesBeforeNull = std::invoke ([&]
            {
                size_t numBytes = 0;
                auto t = text;

                for (auto i = 1; i < maxChars && t.isNotEmpty(); ++i)
                    numBytes += Dest::getBytesRequiredFor (t.getAndAdvance());

                return numBytes;
            });

            expectEquals ((int) numBytesBeforeNull, (int) expectedNumBytesBeforeNull);
            expectWritten (buffer, maxChars < 1 ? 0 : numBytesBeforeNull + bytesPerCodeUnit);
        }
    }
};

static SizeAndCopyTests sizeAndCopyTests;

}

#endif

} // namespace juce
