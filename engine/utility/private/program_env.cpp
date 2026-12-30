#include "program_env.hpp"

#include <spdlog/spdlog.h>

namespace
{

bb::usize GetArgumentSection(std::span<const std::string_view> args, bb::usize index)
{
    if (index < args.size())
    {
        std::string_view name = args[index];
        if (!name.starts_with("--"))
        {
            return 0;
        }

        bb::usize count = 1;
        while (index + count < args.size())
        {
            std::string_view next_name = args[index + count];
            if (next_name.starts_with("--"))
            {
                break;
            }
            else
            {
                count++;
            }
        }
        return count;
    }
    assert(false && "Unreachable");
    return 0;
}

std::optional<bb::i32> ParseInt(std::string_view str)
{
    bb::i32 v;
    auto [ptr, ec] = std::from_chars(
        str.data(),
        str.data() + str.size(),
        v);

    if (ec == std::errc {} && ptr == str.data() + str.size())
    {
        return v;
    }
    return std::nullopt;
}

};

std::optional<bb::ProgramArgs> bb::ProgramArgs::Parse(int argc, const char* argv[])
{
    std::vector<std::string_view> views;
    views.reserve(argc);

    for (int i = 0; i < argc; i++)
    {
        views.push_back(argv[i]);
    }

    return Parse(views);
}

std::optional<bb::ProgramArgs> bb::ProgramArgs::Parse(std::span<const std::string_view> args)
{
    if (args.size() == 0)
    {
        spdlog::error("Command line arguments: no arguments provided.");
        return std::nullopt;
    }

    bb::ProgramArgs out;
    out._executableName = args[0];

    bb::usize index = 1;
    while (index < args.size())
    {
        bb::usize section_size = GetArgumentSection(args, index);
        if (section_size == 0)
        {
            spdlog::error("Command line arguments: expected argument {} to start with '--'.", args[index]);
            return std::nullopt;
        }

        std::string name { args[index] };

        if (out._argsMap.contains(name))
        {
            index++;
            spdlog::warn("Command line arguments: found a duplicate {} argument. Skipping.", args[index]);
            continue;
        }

        ArgValue value;

        switch (section_size)
        {
        // --name
        case 1:
        {
            value = { std::monostate() };
            break;
        }
        // --name int | string
        case 2:
        {
            if (auto integer = ParseInt(args[index + 1]))
            {
                value = { integer.value() };
            }
            else
            {
                value = std::vector<std::string> { std::string(args[index + 1]) };
            }
            break;
        }
        // --name val1 val2 val3...
        default:
        {
            std::vector<std::string> list;
            list.reserve(section_size - 1);

            for (bb::usize i = 1; i < section_size; i++)
            {
                list.push_back(std::string(args[index + i]));
            }

            value = { list };
            break;
        }
        }

        out._argsMap.insert(std::make_pair(std::move(name), std::move(value)));
        index += section_size;
    }

    return out;
}

std::string_view bb::ProgramArgs::GetProgramName() const
{
    return _executableName;
}

bool bb::ProgramArgs::GetFlag(std::string_view arg) const
{
    auto it = _argsMap.find(arg);
    if (it != _argsMap.end())
    {
        return std::get_if<std::monostate>(&it->second);
    }
    return false;
}

std::optional<bb::i32> bb::ProgramArgs::GetInteger(std::string_view arg) const
{
    auto it = _argsMap.find(arg);
    if (it != _argsMap.end())
    {
        auto* v = std::get_if<bb::i32>(&it->second);
        return v ? std::optional<bb::i32>(*v) : std::nullopt;
    }
    return std::nullopt;
}

std::optional<std::string_view> bb::ProgramArgs::GetString(std::string_view arg) const
{
    auto strings = GetStringArray(arg);
    bool correct_size = (strings && strings->size() == 1);
    return correct_size ? std::optional<std::string_view>(strings->front()) : std::nullopt;
}

std::optional<std::span<const std::string>> bb::ProgramArgs::GetStringArray(std::string_view arg) const
{
    auto it = _argsMap.find(arg);
    if (it != _argsMap.end())
    {
        if (auto* v = std::get_if<std::vector<std::string>>(&it->second))
        {
            std::span<const std::string> span { v->begin(), v->end() };
            return span;
        }
        return std::nullopt;
    }
    return std::nullopt;
}