#pragma once
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

#include "common.hpp"

namespace bb
{

struct StringHash
{
    using is_transparent = void;

    size_t operator()(std::string_view sv) const noexcept
    {
        return std::hash<std::string_view> {}(sv);
    }
};

template <typename T>
using StringMap = std::unordered_map<std::string, T, StringHash, std::equal_to<>>;

// Holder for command line arguments
// Arguments can only be passed to the program in the form of EXECUTABLE --arg_name argvalue1 argvalue2 --int_arg 3
// Valid command line types: flags (monostate), integers, strings and arrays of strings
struct ProgramArgs
{
    ProgramArgs() = default;
    static std::optional<ProgramArgs> Parse(int argc, const char* argv[]);
    static std::optional<ProgramArgs> Parse(std::span<const std::string_view> args);

    bool GetFlag(std::string_view arg) const;
    std::optional<bb::i32> GetInteger(std::string_view arg) const;
    std::optional<std::string_view> GetString(std::string_view arg) const;
    std::optional<std::span<const std::string>> GetStringArray(std::string_view arg) const;
    std::string_view GetProgramName() const;

private:
    std::string _executableName;
    using ArgValue = std::variant<std::monostate, bb::i32, std::vector<std::string>>;
    StringMap<ArgValue> _argsMap;
};

}
