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

template <typename TestFunction>
void withAllPrefixesAndSuffixes (const std::vector<MemoryBlock>& prefixes,
                                 const std::vector<MemoryBlock>& suffixes,
                                 const std::vector<MemoryBlock>& testValues,
                                 TestFunction&& test)
{
    for (const auto& prefix : prefixes)
    {
        for (const auto& testValue : testValues)
        {
            MemoryBlock testBlock = prefix;
            testBlock.append (testValue.getData(), testValue.getSize());

            for (const auto& suffix : suffixes)
            {
                MemoryBlock data = testBlock;
                data.append (suffix.getData(), suffix.getSize());

                test (data, suffix);
            }
        }
    }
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
        beginTest ("readDoubleValue");

        const std::pair<const char*, double> trials[] =
        {
            // Integers
            CHARPTR_DOUBLE_PAIR_COMBOS (0),
            CHARPTR_DOUBLE_PAIR_COMBOS (3),
            CHARPTR_DOUBLE_PAIR_COMBOS (4931),
            CHARPTR_DOUBLE_PAIR_COMBOS (5000),
            CHARPTR_DOUBLE_PAIR_COMBOS (9862097),

            // Floating point numbers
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

            // Exponents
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

            CHARPTR_DOUBLE_PAIR_COMBOS (1.7976931348623157e+308),
            CHARPTR_DOUBLE_PAIR_COMBOS (2.2250738585072014e-308),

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

            // Leading zeros after the decimal point aren't significant
            CHARPTR_DOUBLE_PAIR_COMBOS (0.0000000000000000000001),
            CHARPTR_DOUBLE_PAIR_COMBOS (0.000000000000000000000123456789012345678901234567890),

            // Halfway between two doubles until the final digit, so it only rounds correctly if every digit is read
            CHARPTR_DOUBLE_PAIR_COMBOS (9007199254740993.00000000000000000000000000000000001),
        };

        auto asciiToMemoryBlock = [] (const char* asciiPtr, bool removeNullTerminator)
        {
            auto block = memoryBlockFromCharPtr<CharPointer_ASCII> (asciiPtr);
            return convert<CharPointer_ASCII, CharPointerType> (block, removeNullTerminator);
        };

        const auto separators = getSeparators<CharPointerType>();

        for (const auto& trial : trials)
        {
            for (const auto& terminal : separators.terminals)
            {
                MemoryBlock data { asciiToMemoryBlock (trial.first, true) };
                data.append (terminal.getData(), terminal.getSize());

                CharPointerType charPtr { (CharType*) data.getData() };
                expectEquals (CharacterFunctions::readDoubleValue (charPtr), trial.second);
                expect (*charPtr == *(CharPointerType ((CharType*) terminal.getData())));
            }
        }

        auto asciiToMemoryBlocks = [&] (const std::vector<const char*>& asciiPtrs, bool removeNullTerminator)
        {
            std::vector<MemoryBlock> result;

            for (auto* ptr : asciiPtrs)
                result.push_back (asciiToMemoryBlock (ptr, removeNullTerminator));

            return result;
        };

        std::vector<const char*> prefixCharPtrs = { "" , "+", "-" };
        const auto prefixes = asciiToMemoryBlocks (prefixCharPtrs, true);

        {
            std::vector<const char*> nanCharPtrs = { "NaN", "nan", "NAN", "naN" };
            auto nans = asciiToMemoryBlocks (nanCharPtrs, true);

            withAllPrefixesAndSuffixes (prefixes, separators.terminals, nans, [this] (const MemoryBlock& data,
                                                                                      const MemoryBlock& suffix)
            {
                CharPointerType charPtr { (CharType*) data.getData() };
                expect (std::isnan (CharacterFunctions::readDoubleValue (charPtr)));
                expect (*charPtr == *(CharPointerType ((CharType*) suffix.getData())));
            });
        }

        {
            // Too many integer digits to fit in a double, at lengths from issue #1805
            const std::string nines1018 (1018, '9'), nines1100 (1100, '9'), nines25320 (25320, '9');
            const auto nines1100WithFraction = nines1100 + ".5";
            const auto oneFollowedBy1099Zeros = "1" + std::string (1099, '0');

            std::vector<const char*> infCharPtrs = { "Inf", "inf", "INF", "InF", "1.0E1024", "1.23456789012345678901234567890e123456789",
                                                     // Exponents that don't fit in an int, from issue #1804
                                                     "1.0E2147483648", "1.0E4294967296", "1.0E99999999999999999999", "1e40666666666",
                                                     // More digits than are kept, with an exponent close to the int limit
                                                     "12345678901234567890123e2147483647",
                                                     nines1018.c_str(), nines1100.c_str(), nines25320.c_str(),
                                                     nines1100WithFraction.c_str(), oneFollowedBy1099Zeros.c_str() };
            auto infs = asciiToMemoryBlocks (infCharPtrs, true);

            withAllPrefixesAndSuffixes (prefixes, separators.terminals, infs, [this] (const MemoryBlock& data,
                                                                                      const MemoryBlock& suffix)
            {
                CharPointerType charPtr { (CharType*) data.getData() };
                auto expected = charPtr[0] == '-' ? -std::numeric_limits<double>::infinity()
                                                  :  std::numeric_limits<double>::infinity();
                expectEquals (CharacterFunctions::readDoubleValue (charPtr), expected);
                expect (*charPtr == *(CharPointerType ((CharType*) suffix.getData())));
            });
        }

        {
            std::vector<const char*> zeroCharPtrs = { "1.0E-400", "1.23456789012345678901234567890e-123456789",
                                                      // Exponents that don't fit in an int
                                                      "1.0E-2147483649", "1.0E-4294967296", "1.0E-99999999999999999999", "1e-40666666666",
                                                      // More digits than are kept, with an exponent close to the int limit
                                                      "12345678901234567890123e-2147483647",
                                                      // Zero with an exponent beyond the range of a double
                                                      "0e400", "0.0E99999999999999999999",
                                                      // Zero
                                                      "0", "0.0", "0e0" };
            auto zeros = asciiToMemoryBlocks (zeroCharPtrs, true);

            withAllPrefixesAndSuffixes (prefixes, separators.terminals, zeros, [this] (const MemoryBlock& data,
                                                                                       const MemoryBlock& suffix)
            {
                CharPointerType charPtr { (CharType*) data.getData() };
                const auto expected = charPtr[0] == '-' ? -0.0 : 0.0;
                const auto result = CharacterFunctions::readDoubleValue (charPtr);
                expectEquals (result, expected);
                expect (std::signbit (result) == std::signbit (expected));
                expect (*charPtr == *(CharPointerType ((CharType*) suffix.getData())));
            });
        }

        {
            for (const auto& n : separators.nulls)
            {
                MemoryBlock data { n.getData(), n.getSize() };
                CharPointerType charPtr { (CharType*) data.getData() };
                expectEquals (CharacterFunctions::readDoubleValue (charPtr), 0.0);
                expect (charPtr == CharPointerType { (CharType*) data.getData() }.findEndOfWhitespace());
            }
        }

        beginTest ("readDoubleValue with many digits");
        {
            const auto zeros = [] (size_t n) { return std::string (n, '0'); };

            const std::pair<std::string, double> longTrials[] =
            {
                // The largest power of ten that fits in a double, written out in full
                { "1" + zeros (308), 1.0e308 },

                // Many digits that are cancelled out by the exponent
                { "1" + zeros (1000) + "e-1000", 1.0 },
                { "0." + zeros (999) + "1e1000", 1.0 },

                // Numbers either side of 64 characters long
                { "1." + zeros (60), 1.0 },
                { "1." + zeros (61), 1.0 },
                { "1." + zeros (62), 1.0 },
                { "1." + zeros (63), 1.0 },
            };

            for (const auto& [text, value] : longTrials)
            {
                for (const auto* prefix : { "", "+", "-" })
                {
                    for (const auto& terminal : separators.terminals)
                    {
                        MemoryBlock data { asciiToMemoryBlock ((prefix + text).c_str(), true) };
                        data.append (terminal.getData(), terminal.getSize());

                        CharPointerType charPtr { (CharType*) data.getData() };
                        expectEquals (CharacterFunctions::readDoubleValue (charPtr), *prefix == '-' ? -value : value);
                        expect (*charPtr == *(CharPointerType ((CharType*) terminal.getData())));
                    }
                }
            }
        }

        beginTest ("readDoubleValue stops at the end of the number");
        {
            constexpr auto inf = std::numeric_limits<double>::infinity();
            constexpr auto nan = std::numeric_limits<double>::quiet_NaN();

            struct StopTrial
            {
                const char* text;
                double value;
                int numCharsRead;
            };

            const StopTrial stopTrials[] =
            {
                // Only the first three letters of inf and nan are read
                { "infinity",  inf,  3 },
                { "-Infinity", -inf, 4 },
                { "nan(1)",    nan,  3 },

                // Negative zero keeps its sign
                { "-0",      -0.0, 2 },
                { "-0.0e10", -0.0, 7 },

                // Hexadecimal numbers aren't supported, so only the leading zero is read
                { "0x1p3", 0.0,  1 },
                { "0X10",  0.0,  1 },
                { "-0x10", -0.0, 2 },

                // Characters that can't continue the number
                { "1.5.5",  1.5,   3 },
                { "1e5e5",  1.0e5, 3 },
                { "1-2",    1.0,   1 },
                { "1e+x",   1.0,   1 },
                { "+.5",    0.5,   3 },
                { "  -.5x", -0.5,  5 },

                // No number
                { "+-5", 0.0, 0 },
                { "-+5", 0.0, 0 },
                { "--1", 0.0, 0 },
                { "- 5", 0.0, 0 },
                { ".e5", 0.0, 0 },
                { "e5",  0.0, 0 },
            };

            for (const auto& trial : stopTrials)
            {
                const auto data = asciiToMemoryBlock (trial.text, false);
                const CharPointerType start { (CharType*) data.getData() };
                auto charPtr = start;
                const auto result = CharacterFunctions::readDoubleValue (charPtr);

                if (std::isnan (trial.value))
                {
                    expect (std::isnan (result));
                }
                else
                {
                    expectEquals (result, trial.value);
                    expect (std::signbit (result) == std::signbit (trial.value));
                }

                expectEquals ((int) start.lengthUpTo (charPtr), trial.numCharsRead);
            }
        }

        beginTest ("readDoubleValue is independent of the global locale");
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
        }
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

}

#endif

} // namespace juce
