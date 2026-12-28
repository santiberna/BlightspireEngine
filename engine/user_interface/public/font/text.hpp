#pragma once

#include <string>
#include <string_view>

namespace bb::unicode
{

using Codepoint = char32_t;
using CodepointPair = std::pair<char32_t, char32_t>;

using String = std::basic_string<Codepoint>;
using StringView = std::basic_string_view<Codepoint>;
using InputStringStream = std::basic_istringstream<Codepoint>;

constexpr Codepoint SPACE_CODEPOINT = 0x20;
constexpr Codepoint LINEBREAK_CODEPOINT = 0x0A;
constexpr Codepoint MISSING_CODEPOINT = 0x3F;
constexpr Codepoint BACKSPACE_CODEPOINT = 0x2408;

constexpr std::pair<Codepoint, Codepoint> ASCII_CODESET = { 0x0, 0x7F };
constexpr std::pair<Codepoint, Codepoint> LATIN_SUPPLEMENT_CODESET = { 0x80, 0xFF };

String FromASCII(std::string_view ascii);
// String FromUTF8(const std::string& utf8);
std::wstring ToWideString(const bb::unicode::String& unicode);

}

// Relevant specializations

namespace std
{

template <>
struct hash<bb::unicode::CodepointPair>
{
    std::size_t operator()(const bb::unicode::CodepointPair& k) const noexcept
    {
        return ((size_t)(k.first) << 32) | k.second;
    }
};

template <>
struct equal_to<bb::unicode::CodepointPair>
{
    bool operator()(const bb::unicode::CodepointPair& lhs, const bb::unicode::CodepointPair& rhs) const noexcept
    {
        return lhs.first == rhs.first && lhs.second == rhs.second;
    }
};

}