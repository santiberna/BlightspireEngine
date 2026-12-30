#include <gtest/gtest.h>

#include "program_env.hpp"

class ProgramArgsTest : public ::testing::Test
{
protected:
    static std::optional<bb::ProgramArgs> Parse(std::initializer_list<std::string_view> arguments)
    {
        std::span<const std::string_view> args { arguments.begin(), arguments.end() };
        return bb::ProgramArgs::Parse(args);
    }
};

// ------------------------------------------------------------ // Program name // ------------------------------------------------------------

TEST_F(ProgramArgsTest, GetProgramReturnsExecutableName)
{
    auto args = Parse({ "program" });

    ASSERT_TRUE(args.has_value());
    EXPECT_EQ(args->GetProgramName(), "program");
}

// ------------------------------------------------------------ // Flags // ------------------------------------------------------------

TEST_F(ProgramArgsTest, GetFlagReturnsTrueForExistingFlag)
{
    auto args = Parse({ "program", "--verbose" });

    ASSERT_TRUE(args.has_value());
    EXPECT_TRUE(args->GetFlag("--verbose"));
}

TEST_F(ProgramArgsTest, GetFlagReturnsFalseForMissingFlag)
{
    auto args = Parse({ "program", "--verbose" });

    ASSERT_TRUE(args.has_value());
    EXPECT_FALSE(args->GetFlag("--missing"));
}

// ------------------------------------------------------------ // Integers // ------------------------------------------------------------

TEST_F(ProgramArgsTest, GetIntegerReturnsParsedInteger)
{
    auto args = Parse({ "program", "--count", "42" });

    ASSERT_TRUE(args.has_value());

    const auto* value = args->GetInteger("--count");

    ASSERT_NE(value, nullptr);
    EXPECT_EQ(*value, 42);
}

TEST_F(ProgramArgsTest, GetIntegerReturnsNegativeInteger)
{
    auto args = Parse({ "program", "--count", "-42" });

    ASSERT_TRUE(args.has_value());

    const auto* value = args->GetInteger("--count");

    ASSERT_NE(value, nullptr);
    EXPECT_EQ(*value, -42);
}

TEST_F(ProgramArgsTest, GetIntegerReturnsNullptrForMissingArgument)
{
    auto args = Parse({ "program" });

    ASSERT_TRUE(args.has_value());
    EXPECT_EQ(args->GetInteger("--count"), nullptr);
}

TEST_F(ProgramArgsTest, GetIntegerReturnsNullptrForWrongType)
{
    auto args = Parse({ "program", "--name", "John" });

    ASSERT_TRUE(args.has_value());
    EXPECT_EQ(args->GetInteger("--name"), nullptr);
}

// ------------------------------------------------------------ // Strings // ------------------------------------------------------------

TEST_F(ProgramArgsTest, GetStringReturnsParsedString)
{
    auto args = Parse({ "program", "--name", "John" });

    ASSERT_TRUE(args.has_value());

    const auto* value = args->GetString("--name");

    ASSERT_NE(value, nullptr);
    EXPECT_EQ(*value, "John");
}

TEST_F(ProgramArgsTest, GetStringReturnsNullptrForMissingArgument)
{
    auto args = Parse({ "program" });

    ASSERT_TRUE(args.has_value());
    EXPECT_EQ(args->GetString("--name"), nullptr);
}

TEST_F(ProgramArgsTest, GetStringReturnsNullptrForWrongType)
{
    auto args = Parse({ "program", "--count", "42" });

    ASSERT_TRUE(args.has_value());
    EXPECT_EQ(args->GetString("--count"), nullptr);
}

// ------------------------------------------------------------ // String arrays // ------------------------------------------------------------

TEST_F(ProgramArgsTest, GetStringArrayReturnsParsedValues)
{
    auto args = Parse({ "program", "--files", "file1.txt", "file2.txt", "file3.txt" });

    ASSERT_TRUE(args.has_value());

    const auto* values = args->GetStringArray("--files");

    ASSERT_NE(values, nullptr);
    ASSERT_EQ(values->size(), 3);

    EXPECT_EQ((*values)[0], "file1.txt");
    EXPECT_EQ((*values)[1], "file2.txt");
    EXPECT_EQ((*values)[2], "file3.txt");
}

TEST_F(ProgramArgsTest, GetStringArrayReturnsNullptrForMissingArgument)
{
    auto args = Parse({ "program" });

    ASSERT_TRUE(args.has_value());
    EXPECT_EQ(args->GetStringArray("--files"), nullptr);
}

TEST_F(ProgramArgsTest, GetStringArrayReturnsSingleElementArray)
{
    auto args = Parse({ "program", "--name", "John" });
    ASSERT_TRUE(args.has_value());

    auto* val = args->GetStringArray("--name");
    ASSERT_TRUE(val);

    EXPECT_EQ(val->front(), "John");
}

// ------------------------------------------------------------ // Multiple arguments // ------------------------------------------------------------

TEST_F(ProgramArgsTest, ParsesMultipleDifferentArguments)
{
    auto args = Parse({ "program", "--verbose", "--count", "42", "--name", "John", "--files", "a.txt", "b.txt" });

    ASSERT_TRUE(args.has_value());

    EXPECT_TRUE(args->GetFlag("--verbose"));

    const auto* count = args->GetInteger("--count");
    ASSERT_NE(count, nullptr);
    EXPECT_EQ(*count, 42);

    const auto* name = args->GetString("--name");
    ASSERT_NE(name, nullptr);
    EXPECT_EQ(*name, "John");

    const auto* files = args->GetStringArray("--files");
    ASSERT_NE(files, nullptr);
    ASSERT_EQ(files->size(), 2);
    EXPECT_EQ((*files)[0], "a.txt");
    EXPECT_EQ((*files)[1], "b.txt");
}

// ------------------------------------------------------------ // Argument lookup // ------------------------------------------------------------

TEST_F(ProgramArgsTest, ArgumentLookupDoesNotDependOnInsertionOrder)
{
    auto args = Parse({ "program", "--first", "one", "--second", "two" });

    ASSERT_TRUE(args.has_value());

    ASSERT_NE(args->GetString("--first"), nullptr);
    ASSERT_NE(args->GetString("--second"), nullptr);

    EXPECT_EQ(*args->GetString("--first"), "one");
    EXPECT_EQ(*args->GetString("--second"), "two");
}

// ------------------------------------------------------------ // Invalid input // ------------------------------------------------------------

TEST_F(ProgramArgsTest, ParseRejectsEmptyArguments)
{
    auto result = Parse({});
    EXPECT_FALSE(result.has_value());
}

TEST_F(ProgramArgsTest, ParseRejectsMissingExecutableName)
{
    auto args = Parse({});
    EXPECT_FALSE(args.has_value());
}

TEST_F(ProgramArgsTest, ParseRejectsArgumentWithoutPrefix)
{
    auto args = Parse({ "program", "verbose" });
    EXPECT_FALSE(args.has_value());
}

// ------------------------------------------------------------ // argc / argv overload // ------------------------------------------------------------
TEST_F(ProgramArgsTest, ParsesArgvOverload)
{
    const char* argv[] = { "program", "--verbose", "--count", "42" };

    auto args = bb::ProgramArgs::Parse(
        static_cast<int>(std::size(argv)),
        argv);

    ASSERT_TRUE(args.has_value());

    EXPECT_TRUE(args->GetFlag("--verbose"));

    const auto* count = args->GetInteger("--count");

    ASSERT_NE(count, nullptr);
    EXPECT_EQ(*count, 42);
}