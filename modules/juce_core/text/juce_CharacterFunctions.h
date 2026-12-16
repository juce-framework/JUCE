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

//==============================================================================
#if JUCE_WINDOWS
 /** @cond */
 #define JUCE_NATIVE_WCHAR_IS_UTF8      0
 #define JUCE_NATIVE_WCHAR_IS_UTF16     1
 #define JUCE_NATIVE_WCHAR_IS_UTF32     0
 /** @endcond */
#else
 /** This macro will be set to 1 if the compiler's native wchar_t is an 8-bit type. */
 #define JUCE_NATIVE_WCHAR_IS_UTF8      0
 /** This macro will be set to 1 if the compiler's native wchar_t is a 16-bit type. */
 #define JUCE_NATIVE_WCHAR_IS_UTF16     0
 /** This macro will be set to 1 if the compiler's native wchar_t is a 32-bit type. */
 #define JUCE_NATIVE_WCHAR_IS_UTF32     1
#endif

#if JUCE_NATIVE_WCHAR_IS_UTF32 || DOXYGEN
 /** A platform-independent 32-bit unicode character type. */
 using juce_wchar = wchar_t;
#else
 using juce_wchar = uint32;
#endif

// This macro is deprecated, but preserved for compatibility with old code.
/** @cond */
#define JUCE_T(stringLiteral)   (L##stringLiteral)
/** @endcond */

#if JUCE_DEFINE_T_MACRO
 /** The 'T' macro is an alternative for using the "L" prefix in front of a string literal.

     This macro is deprecated, but available for compatibility with old code if you set
     JUCE_DEFINE_T_MACRO = 1. The fastest, most portable and best way to write your string
     literals is as standard char strings, using escaped utf-8 character sequences for extended
     characters, rather than trying to store them as wide-char strings.
 */
 #define T(stringLiteral)   JUCE_T(stringLiteral)
#endif

/** @cond */
//==============================================================================
// GNU libstdc++ does not have std::make_unsigned
namespace internal
{
    template <typename Type> struct make_unsigned               { using type = Type; };
    template <> struct make_unsigned<signed char>               { using type = unsigned char; };
    template <> struct make_unsigned<char>                      { using type = unsigned char; };
    template <> struct make_unsigned<short>                     { using type = unsigned short; };
    template <> struct make_unsigned<int>                       { using type = unsigned int; };
    template <> struct make_unsigned<long>                      { using type = unsigned long; };
    template <> struct make_unsigned<long long>                 { using type = unsigned long long; };
}
/** @endcond */

//==============================================================================
/**
    A collection of functions for manipulating characters and character strings.

    Most of these methods are designed for internal use by the String and CharPointer
    classes, but some of them may be useful to call directly.

    On Windows, the methods that convert or classify a juce_wchar only know about
    characters up to U+FFFF. A character above that has no upper or lower case, and is
    never classed as whitespace, a digit, a letter or printable.

    @see String, CharPointer_UTF8, CharPointer_UTF16, CharPointer_UTF32

    @tags{Core}
*/
class JUCE_API  CharacterFunctions
{
public:
    //==============================================================================
    /** Converts a character to upper-case. */
    static juce_wchar toUpperCase (juce_wchar character) noexcept;
    /** Converts a character to lower-case. */
    static juce_wchar toLowerCase (juce_wchar character) noexcept;

    /** Checks whether a unicode character is upper-case. */
    static bool isUpperCase (juce_wchar character) noexcept;
    /** Checks whether a unicode character is lower-case. */
    static bool isLowerCase (juce_wchar character) noexcept;

    /** Checks whether a character is whitespace. */
    static bool isWhitespace (char character) noexcept;
    /** Checks whether a character is whitespace. */
    static bool isWhitespace (juce_wchar character) noexcept;

    /** Checks whether a character is a digit. */
    static bool isDigit (char character) noexcept;
    /** Checks whether a character is a digit. */
    static bool isDigit (juce_wchar character) noexcept;

    /** Checks whether a character is alphabetic. */
    static bool isLetter (char character) noexcept;
    /** Checks whether a character is alphabetic. */
    static bool isLetter (juce_wchar character) noexcept;

    /** Checks whether a character is alphabetic or numeric. */
    static bool isLetterOrDigit (char character) noexcept;
    /** Checks whether a character is alphabetic or numeric. */
    static bool isLetterOrDigit (juce_wchar character) noexcept;

    /** Checks whether a character is a printable character, i.e. alphabetic, numeric,
        a punctuation character or a space.
    */
    static bool isPrintable (char character) noexcept;

    /** Checks whether a character is a printable character, i.e. alphabetic, numeric,
        a punctuation character or a space.
    */
    static bool isPrintable (juce_wchar character) noexcept;

    /** Returns 0 to 16 for '0' to 'F", or -1 for characters that aren't a legal hex digit. */
    static int getHexDigitValue (juce_wchar digit) noexcept;

    /** Converts a byte of Windows 1252 codepage to unicode. */
    static juce_wchar getUnicodeCharFromWindows1252Codepage (uint8 windows1252Char) noexcept;

    /** Returns true if a unicode code point is part of the basic multilingual plane.

        @see isAscii, isNonSurrogateCodePoint
    */
    static constexpr bool isPartOfBasicMultilingualPlane (juce_wchar character) noexcept
    {
        return (uint32) character < 0x10000;
    }

    /** Returns true if a unicode code point is in the range os ASCII characters.

        @see isAsciiControlCharacter, isPartOfBasicMultilingualPlane
    */
    static constexpr bool isAscii (juce_wchar character) noexcept
    {
        return (uint32) character < 128;
    }

    /** Returns true if a unicode code point is in the range of ASCII control characters.

        @see isAscii
    */
    static constexpr bool isAsciiControlCharacter (juce_wchar character) noexcept
    {
        return (uint32) character < 32;
    }

    /** Returns true if a unicode code point is in the range of UTF-16 surrogate code units.

        @see isHighSurrogate, isLowSurrogate
    */
    static constexpr bool isSurrogate (juce_wchar character) noexcept
    {
        const auto n = (uint32) character;
        return 0xd800 <= n && n <= 0xdfff;
    }

    /** Returns true if a unicode code point is in the range of UTF-16 high surrogate code units.

        @see isLowSurrogate, isSurrogate
    */
    static constexpr bool isHighSurrogate (juce_wchar character) noexcept
    {
        const auto n = (uint32) character;
        return 0xd800 <= n && n <= 0xdbff;
    }

    /** Returns true if a unicode code point is in the range of UTF-16 low surrogate code units.

        @see isHighSurrogate, isSurrogate
    */
    static constexpr bool isLowSurrogate (juce_wchar character) noexcept
    {
        const auto n = (uint32) character;
        return 0xdc00 <= n && n <= 0xdfff;
    }

    /** Returns true if a unicode code point is in the range of valid unicode code points. */
    static constexpr bool isNonSurrogateCodePoint (juce_wchar character) noexcept
    {
        const auto n = (uint32) character;
        return n <= 0x10ffff && ! isSurrogate (character);
    }

    //==============================================================================
    /** Parses a character string to read a floating-point number.
        Note that this will advance the pointer that is passed in, leaving it at
        the end of the number.
    */
    template <typename CharPointerType>
    static double readDoubleValue (CharPointerType& text) noexcept
    {
        const auto start = text.findEndOfWhitespace();

        if constexpr (std::is_same_v<typename CharPointerType::CharType, char>)
        {
            const char* end = nullptr;
            const auto result = readDoubleValue (start.getAddress(), end);
            text = CharPointerType (end);
            return result;
        }
        else
        {
            // Copy the characters that could be part of a number into a buffer,
            // then advance by however many of them were read. They're all
            // ASCII, so each is a single code unit that can be read directly.
            const auto* const source = start.getAddress();

            const auto isNumberChar = [] (juce_wchar c)
            {
                // Setting bit 5 converts an ASCII letter to lowercase, and the only other
                // character it maps to a given letter is that letter's uppercase form
                const auto lower = c | 0x20;

                return (c >= '0' && c <= '9')   // Digits
                    || c == '+'                 // Sign of the number or its exponent
                    || c == '-'                 // Sign of the number or its exponent
                    || c == '.'                 // Decimal point
                    || lower == 'e'             // Exponent
                    || lower == 'n'             // The n in nan or inf
                    || lower == 'a'             // The a in nan
                    || lower == 'i'             // The i in inf
                    || lower == 'f';            // The f in inf
            };

            size_t length = 0;

            while (isNumberChar ((juce_wchar) source[length]))
                ++length;

            const auto copyAndRead = [&] (char* buffer)
            {
                for (size_t i = 0; i < length; ++i)
                    buffer[i] = (char) source[i];

                buffer[length] = 0;

                const char* end = nullptr;
                const auto result = readDoubleValue (buffer, end);
                text = CharPointerType (source + (end - buffer));
                return result;
            };

            if (length == 0)
            {
                text = start;
                return 0.0;
            }

            if (char stackBuffer[64]; length < std::size (stackBuffer))
                return copyAndRead (stackBuffer);

            std::vector<char> heapBuffer (length + 1);
            return copyAndRead (heapBuffer.data());
        }
    }

    /** Parses a character string, to read a floating-point value. */
    template <typename CharPointerType>
    static double getDoubleValue (CharPointerType text) noexcept
    {
        return readDoubleValue (text);
    }

    //==============================================================================
    /** Parses a character string, to read an integer value. */
    template <typename IntType, typename CharPointerType>
    static IntType getIntValue (const CharPointerType text) noexcept
    {
        using UIntType = typename internal::make_unsigned<IntType>::type;

        UIntType v = 0;
        auto s = text.findEndOfWhitespace();
        const bool isNeg = *s == '-';

        if (isNeg)
            ++s;

        for (;;)
        {
            auto c = s.getAndAdvance();

            if (c >= '0' && c <= '9')
                v = v * 10 + (UIntType) (c - '0');
            else
                break;
        }

        // Negating the unsigned value is well-defined even for the magnitude of the lowest IntType
        return (IntType) (isNeg ? (UIntType) 0 - v : v);
    }

    /** Parses a character string, to read a hexadecimal value. */
    template <typename ResultType>
    struct HexParser
    {
        static_assert (std::is_unsigned_v<ResultType>, "ResultType must be unsigned because "
                                                       "left-shifting a negative value is UB");

        template <typename CharPointerType>
        static ResultType parse (CharPointerType t) noexcept
        {
            ResultType result = 0;

            while (! t.isEmpty())
            {
                auto hexValue = CharacterFunctions::getHexDigitValue (t.getAndAdvance());

                if (hexValue >= 0)
                    result = static_cast<ResultType> (result << 4) | static_cast<ResultType> (hexValue);
            }

            return result;
        }
    };

    //==============================================================================
    /** Counts the number of characters in a given string, stopping if the count exceeds
        a specified limit. */
    template <typename CharPointerType>
    static size_t lengthUpTo (CharPointerType text, const size_t maxCharsToCount) noexcept
    {
        size_t len = 0;

        while (len < maxCharsToCount && text.getAndAdvance() != 0)
            ++len;

        return len;
    }

    /** Calls a function with each character in a range, in order, stopping early at a null
        character.

        Nothing at or after the end of the range is read. A character that the end of the
        range cuts short is read as though a null character followed it.
    */
    template <typename CharPointerType, typename Callback>
    static void forEachCharacterInRange (CharPointerType start, const CharPointerType end, Callback&& callback)
    {
        using CharType = typename CharPointerType::CharType;

        // No encoding needs more than four bytes for a character
        constexpr size_t maxCodeUnitsPerCharacter = 4 / sizeof (CharType);

        const auto getNumCodeUnitsLeft = [&]
        {
            return start < end ? (size_t) (end.getAddress() - start.getAddress()) : (size_t) 0;
        };

        while (maxCodeUnitsPerCharacter <= getNumCodeUnitsLeft())
        {
            const auto c = start.getAndAdvance();

            if (c == 0)
                return;

            callback (c);
        }

        const auto numCodeUnitsLeft = getNumCodeUnitsLeft();

        if (numCodeUnitsLeft == 0)
            return;

        // Reading a character can look at the code units after its first one, so the last
        // few are read from a copy that ends in a null.
        CharType lastCodeUnits[maxCodeUnitsPerCharacter] {};
        memcpy (lastCodeUnits, start.getAddress(), numCodeUnitsLeft * sizeof (CharType));

        for (CharPointerType t (lastCodeUnits);;)
        {
            const auto c = t.getAndAdvance();

            if (c == 0)
                return;

            callback (c);
        }
    }

    /** Counts the number of characters in a given string, stopping if the count exceeds
        a specified end-pointer. */
    template <typename CharPointerType>
    static size_t lengthUpTo (CharPointerType start, const CharPointerType end) noexcept
    {
        size_t len = 0;
        forEachCharacterInRange (start, end, [&] (juce_wchar) { ++len; });

        return len;
    }

    /** Returns the number of bytes needed to represent a string in the encoding of the
        destination type, not including the terminating null character.

        The source is read one character at a time, and the result is the sum of the
        sizes of those characters in the destination encoding.
    */
    template <typename DestCharPointerType, typename SrcCharPointerType>
    static size_t getBytesRequiredFor (SrcCharPointerType src) noexcept
    {
        size_t numBytes = 0;

        while (auto c = src.getAndAdvance())
            numBytes += DestCharPointerType::getBytesRequiredFor (c);

        return numBytes;
    }

    /** Copies null-terminated characters from one string to another. */
    template <typename DestCharPointerType, typename SrcCharPointerType>
    static void copyAll (DestCharPointerType& dest, SrcCharPointerType src) noexcept
    {
        while (auto c = src.getAndAdvance())
            dest.write (c);

        dest.writeNull();
    }

    /** Copies characters from one string to another, up to a null terminator
        or a given byte size limit.

        If the limit is too small to hold a terminating null character, nothing is written
        and zero is returned.
    */
    template <typename DestCharPointerType, typename SrcCharPointerType>
    static size_t copyWithDestByteLimit (DestCharPointerType& dest, SrcCharPointerType src, size_t maxBytesToWrite) noexcept
    {
        if (maxBytesToWrite < sizeof (typename DestCharPointerType::CharType))
            return 0;

        auto startAddress = dest.getAddress();
        auto maxBytes = (ssize_t) maxBytesToWrite;
        maxBytes -= (ssize_t) sizeof (typename DestCharPointerType::CharType); // (allow for a terminating null)

        for (;;)
        {
            auto c = src.getAndAdvance();
            auto bytesNeeded = (ssize_t) DestCharPointerType::getBytesRequiredFor (c);
            maxBytes -= bytesNeeded;

            if (c == 0 || maxBytes < 0)
                break;

            dest.write (c);
        }

        dest.writeNull();

        return (size_t) getAddressDifference (dest.getAddress(), startAddress)
                 + sizeof (typename DestCharPointerType::CharType);
    }

    /** Copies characters from one string to another, up to a null terminator
        or a given maximum number of characters.

        The limit includes the terminating null character, so nothing is written if it
        is less than one.
    */
    template <typename DestCharPointerType, typename SrcCharPointerType>
    static void copyWithCharLimit (DestCharPointerType& dest, SrcCharPointerType src, int maxChars) noexcept
    {
        if (maxChars < 1)
            return;

        while (--maxChars > 0)
        {
            auto c = src.getAndAdvance();

            if (c == 0)
                break;

            dest.write (c);
        }

        dest.writeNull();
    }

    /** Compares two characters. */
    static int compare (juce_wchar char1, juce_wchar char2) noexcept
    {
        if (auto diff = static_cast<int> (char1) - static_cast<int> (char2))
            return diff < 0 ? -1 : 1;

        return 0;
    }

    /** Compares two null-terminated character strings. */
    template <typename CharPointerType1, typename CharPointerType2>
    static int compare (CharPointerType1 s1, CharPointerType2 s2) noexcept
    {
        using Char1 = typename CharPointerType1::CharType;
        using Char2 = typename CharPointerType2::CharType;

        if constexpr (std::is_same_v<Char1, char> && std::is_same_v<Char2, char>)
        {
            return strcmp (s1.getAddress(), s2.getAddress());
        }
        else if constexpr (std::is_same_v<Char1, wchar_t> && std::is_same_v<Char2, wchar_t>)
        {
            return wcscmp (s1.getAddress(), s2.getAddress());
        }
        else
        {
            for (;;)
            {
                auto c1 = s1.getAndAdvance();

                if (auto diff = compare (c1, s2.getAndAdvance()))
                    return diff;

                if (c1 == 0)
                    break;
            }

            return 0;
        }
    }

    /** Compares two null-terminated character strings, up to a given number of characters. */
    template <typename CharPointerType1, typename CharPointerType2>
    static int compareUpTo (CharPointerType1 s1, CharPointerType2 s2, int maxChars) noexcept
    {
        // Must not be negative!
        jassert (maxChars >= 0);

        while (--maxChars >= 0)
        {
            auto c1 = s1.getAndAdvance();

            if (auto diff = compare (c1, s2.getAndAdvance()))
                return diff;

            if (c1 == 0)
                break;
        }

        return 0;
    }

    /** Compares two characters, using a case-independant match. */
    static int compareIgnoreCase (juce_wchar char1, juce_wchar char2) noexcept
    {
        return char1 != char2 ? compare (toUpperCase (char1), toUpperCase (char2)) : 0;
    }

    /** Compares two null-terminated character strings, using a case-independant match. */
    template <typename CharPointerType1, typename CharPointerType2>
    static int compareIgnoreCase (CharPointerType1 s1, CharPointerType2 s2) noexcept
    {
        for (;;)
        {
            auto c1 = s1.getAndAdvance();

            if (auto diff = compareIgnoreCase (c1, s2.getAndAdvance()))
                return diff;

            if (c1 == 0)
                break;
        }

        return 0;
    }

    /** Compares two null-terminated character strings, using a case-independent match. */
    template <typename CharPointerType1, typename CharPointerType2>
    static int compareIgnoreCaseUpTo (CharPointerType1 s1, CharPointerType2 s2, int maxChars) noexcept
    {
        while (--maxChars >= 0)
        {
            auto c1 = s1.getAndAdvance();

            if (auto diff = compareIgnoreCase (c1, s2.getAndAdvance()))
                return diff;

            if (c1 == 0)
                break;
        }

        return 0;
    }

    /** Finds the character index of a given substring in another string.
        Returns -1 if the substring is not found.
    */
    template <typename CharPointerType1, typename CharPointerType2>
    static int indexOf (CharPointerType1 textToSearch, const CharPointerType2 substringToLookFor) noexcept
    {
        int index = 0;
        auto substringLength = (int) substringToLookFor.length();

        for (;;)
        {
            if (textToSearch.compareUpTo (substringToLookFor, substringLength) == 0)
                return index;

            if (textToSearch.getAndAdvance() == 0)
                return -1;

            ++index;
        }
    }

    /** Returns a pointer to the first occurrence of a substring in a string.
        If the substring is not found, this will return a pointer to the string's
        null terminator.
    */
    template <typename CharPointerType1, typename CharPointerType2>
    static CharPointerType1 find (CharPointerType1 textToSearch, const CharPointerType2 substringToLookFor) noexcept
    {
        auto substringLength = (int) substringToLookFor.length();

        while (textToSearch.compareUpTo (substringToLookFor, substringLength) != 0
                 && ! textToSearch.isEmpty())
            ++textToSearch;

        return textToSearch;
    }

    /** Returns a pointer to the first occurrence of a substring in a string.
        If the substring is not found, this will return a pointer to the string's
        null terminator.
    */
    template <typename CharPointerType>
    static CharPointerType find (CharPointerType textToSearch, const juce_wchar charToLookFor) noexcept
    {
        for (;; ++textToSearch)
        {
            auto c = *textToSearch;

            if (c == charToLookFor || c == 0)
                break;
        }

        return textToSearch;
    }

    /** Finds the character index of a given substring in another string, using
        a case-independent match.
        Returns -1 if the substring is not found.
    */
    template <typename CharPointerType1, typename CharPointerType2>
    static int indexOfIgnoreCase (CharPointerType1 haystack, const CharPointerType2 needle) noexcept
    {
        int index = 0;
        auto needleLength = (int) needle.length();

        for (;;)
        {
            if (haystack.compareIgnoreCaseUpTo (needle, needleLength) == 0)
                return index;

            if (haystack.getAndAdvance() == 0)
                return -1;

            ++index;
        }
    }

    /** Finds the character index of a given character in another string.
        Returns -1 if the character is not found.
    */
    template <typename Type>
    static int indexOfChar (Type text, const juce_wchar charToFind) noexcept
    {
        int i = 0;

        while (! text.isEmpty())
        {
            if (text.getAndAdvance() == charToFind)
                return i;

            ++i;
        }

        return -1;
    }

    /** Finds the character index of a given character in another string, using
        a case-independent match.
        Returns -1 if the character is not found.
    */
    template <typename Type>
    static int indexOfCharIgnoreCase (Type text, juce_wchar charToFind) noexcept
    {
        charToFind = CharacterFunctions::toLowerCase (charToFind);
        int i = 0;

        while (! text.isEmpty())
        {
            if (text.toLowerCase() == charToFind)
                return i;

            ++text;
            ++i;
        }

        return -1;
    }

    /** Given a CharacterPointer range and a predicate, returns a pointer to the first
        character in the range that does not satisfy the predicate.
    */
    template <typename Type, typename Predicate>
    static Type trimBegin (Type begin, const Type end, Predicate&& shouldTrim)
    {
        while (begin != end && shouldTrim (begin))
            ++begin;

        return begin;
    }

    /** Given a CharacterPointer range and a predicate, returns a pointer one-past the
        last character in the range that does not satisfy the predicate.
    */
    template <typename Type, typename Predicate>
    static Type trimEnd (const Type begin, Type end, Predicate&& shouldTrim)
    {
        while (end > begin)
        {
            if (! shouldTrim (--end))
            {
                ++end;
                break;
            }
        }

        return end;
    }

    /** Increments a pointer until it points to the first non-whitespace character
        in a string.

        If the string contains only whitespace, the pointer will point to the
        string's null terminator.
    */
    template <typename Type>
    static void incrementToEndOfWhitespace (Type& text) noexcept
    {
        while (text.isWhitespace())
            ++text;
    }

    /** Returns a pointer to the first non-whitespace character in a string.
        If the string contains only whitespace, this will return a pointer
        to its null terminator.
    */
    template <typename Type>
    static Type findEndOfWhitespace (Type text) noexcept
    {
        incrementToEndOfWhitespace (text);
        return text;
    }

    /** Returns a pointer to the first character in the string which is found in
        the breakCharacters string.
    */
    template <typename Type, typename BreakType>
    static Type findEndOfToken (Type text, BreakType breakCharacters, Type quoteCharacters)
    {
        juce_wchar currentQuoteChar = 0;

        while (! text.isEmpty())
        {
            auto c = text.getAndAdvance();

            if (currentQuoteChar == 0 && breakCharacters.indexOf (c) >= 0)
            {
                --text;
                break;
            }

            if (quoteCharacters.indexOf (c) >= 0)
            {
                if (currentQuoteChar == 0)
                    currentQuoteChar = c;
                else if (currentQuoteChar == c)
                    currentQuoteChar = 0;
            }
        }

        return text;
    }

private:
    /*  Reads a number from text that has no leading whitespace, setting end to the
        character after it, or to text if there's no number.
    */
    static double readDoubleValue (const char* text, const char*& end) noexcept;
};

} // namespace juce
