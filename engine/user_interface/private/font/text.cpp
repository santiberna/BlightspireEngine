#include "font/text.hpp"

bb::unicode::String bb::unicode::FromASCII(std::string_view ascii)
{
    String out {};
    out.reserve(ascii.size());

    for (auto c : ascii)
    {
        out.push_back(static_cast<Codepoint>(c));
    }

    return out;
}

std::wstring bb::unicode::ToWideString(const unicode::String& unicode)
{
    std::wstring out;
    for (auto c : unicode)
    {
        out.push_back(static_cast<wchar_t>(c));
    }
    return out;
}