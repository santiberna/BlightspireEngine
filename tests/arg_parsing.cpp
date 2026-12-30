#include <gtest/gtest.h>

#include "program_env.hpp"

class ArgParsingTest : public ::testing::Test
{
protected:
    static std::optional<bb::ProgramArgs> Parse(std::initializer_list<std::string_view> arguments)
    {
        std::span<const std::string_view> args { arguments.begin(), arguments.end() };
        return bb::ProgramArgs::Parse(args);
    }
};

// ------------------------------------------------------------ // Program name // ------------------------------------------------------------

TEST_F(ArgParsingTest, GetProgramReturnsExecutableName)
{
    auto args = Parse({ "program" });

    ASSERT_TRUE(args.has_value());
    EXPECT_EQ(args->GetProgramName(), "program");
}

// ------------------------------------------------------------ // Flags // ------------------------------------------------------------

TEST_F(ArgParsingTest, GetFlagReturnsTrueForExistingFlag)
{
    auto args = Parse({ "program", "--verbose" });

    ASSERT_TRUE(args.has_value());
    EXPECT_TRUE(args->GetFlag("--verbose"));
}

TEST_F(ArgParsingTest, GetFlagReturnsFalseForMissingFlag)
{
    auto args = Parse({ "program", "--verbose" });

    ASSERT_TRUE(args.has_value());
    EXPECT_FALSE(args->GetFlag("--missing"));
}

// ------------------------------------------------------------ // Integers // ------------------------------------------------------------

TEST_F(ArgParsingTest, GetIntegerReturnsParsedInteger)
{
    auto args = Parse({ "program", "--count", "42" });

    ASSERT_TRUE(args.has_value());

    auto value = args->GetInteger("--count");

    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(*value, 42);
}

TEST_F(ArgParsingTest, GetIntegerReturnsNegativeInteger)
{
    auto args = Parse({ "program", "--count", "-42" });

    ASSERT_TRUE(args.has_value());

    auto value = args->GetInteger("--count");

    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(*value, -42);
}

TEST_F(ArgParsingTest, GetIntegerReturnsNullOptForMissingArgument)
{
    auto args = Parse({ "program" });

    ASSERT_TRUE(args.has_value());
    EXPECT_FALSE(args->GetInteger("--count").has_value());
}

TEST_F(ArgParsingTest, GetIntegerReturnsNullOptForWrongType)
{
    auto args = Parse({ "program", "--name", "John" });

    ASSERT_TRUE(args.has_value());
    EXPECT_FALSE(args->GetInteger("--name").has_value());
}

// ------------------------------------------------------------ // Strings // ------------------------------------------------------------

TEST_F(ArgParsingTest, GetStringReturnsParsedString)
{
    auto args = Parse({ "program", "--name", "John" });

    ASSERT_TRUE(args.has_value());

    auto value = args->GetString("--name");

    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(*value, "John");
}

TEST_F(ArgParsingTest, GetStringReturnsNullOptForMissingArgument)
{
    auto args = Parse({ "program" });

    ASSERT_TRUE(args.has_value());
    EXPECT_FALSE(args->GetString("--count").has_value());
}

TEST_F(ArgParsingTest, GetStringReturnsNullOptForWrongType)
{
    auto args = Parse({ "program", "--count", "42" });

    ASSERT_TRUE(args.has_value());
    EXPECT_FALSE(args->GetString("--count").has_value());
}

// ------------------------------------------------------------ // String arrays // ------------------------------------------------------------

TEST_F(ArgParsingTest, GetStringArrayReturnsParsedValues)
{
    auto args = Parse({ "program", "--files", "file1.txt", "file2.txt", "file3.txt" });

    ASSERT_TRUE(args.has_value());

    auto values = args->GetStringArray("--files");

    ASSERT_TRUE(values.has_value());
    ASSERT_EQ(values->size(), 3);

    EXPECT_EQ((*values)[0], "file1.txt");
    EXPECT_EQ((*values)[1], "file2.txt");
    EXPECT_EQ((*values)[2], "file3.txt");
}

TEST_F(ArgParsingTest, GetStringArrayReturnsNullOptForMissingArgument)
{
    auto args = Parse({ "program" });

    ASSERT_TRUE(args.has_value());
    EXPECT_FALSE(args->GetStringArray("--files").has_value());
}

TEST_F(ArgParsingTest, GetStringArrayReturnsSingleElementArray)
{
    auto args = Parse({ "program", "--name", "John" });
    ASSERT_TRUE(args.has_value());

    auto val = args->GetStringArray("--name");
    ASSERT_TRUE(val.has_value());

    EXPECT_EQ(val->front(), "John");
}

// ------------------------------------------------------------ // Multiple arguments // ------------------------------------------------------------

TEST_F(ArgParsingTest, ParsesMultipleDifferentArguments)
{
    auto args = Parse({ "program", "--verbose", "--count", "42", "--name", "John", "--files", "a.txt", "b.txt" });

    ASSERT_TRUE(args.has_value());

    EXPECT_TRUE(args->GetFlag("--verbose"));

    auto count = args->GetInteger("--count");
    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, 42);

    auto name = args->GetString("--name");
    ASSERT_TRUE(name.has_value());
    EXPECT_EQ(*name, "John");

    auto files = args->GetStringArray("--files");
    ASSERT_TRUE(files.has_value());
    ASSERT_EQ(files->size(), 2);
    EXPECT_EQ((*files)[0], "a.txt");
    EXPECT_EQ((*files)[1], "b.txt");
}

// ------------------------------------------------------------ // Argument lookup // ------------------------------------------------------------

TEST_F(ArgParsingTest, ArgumentLookupDoesNotDependOnInsertionOrder)
{
    auto args = Parse({ "program", "--first", "one", "--second", "two" });

    ASSERT_TRUE(args.has_value());

    ASSERT_TRUE(args->GetString("--first").has_value());
    ASSERT_TRUE(args->GetString("--second").has_value());

    EXPECT_EQ(*args->GetString("--first"), "one");
    EXPECT_EQ(*args->GetString("--second"), "two");
}

// ------------------------------------------------------------ // Invalid input // ------------------------------------------------------------

TEST_F(ArgParsingTest, ParseRejectsEmptyArguments)
{
    auto result = Parse({});
    EXPECT_FALSE(result.has_value());
}

TEST_F(ArgParsingTest, ParseRejectsMissingExecutableName)
{
    auto args = Parse({});
    EXPECT_FALSE(args.has_value());
}

TEST_F(ArgParsingTest, ParseRejectsArgumentWithoutPrefix)
{
    auto args = Parse({ "program", "verbose" });
    EXPECT_FALSE(args.has_value());
}

// ------------------------------------------------------------ // argc / argv overload // ------------------------------------------------------------
TEST_F(ArgParsingTest, ParsesArgvOverload)
{
    const char* argv[] = { "program", "--verbose", "--count", "42" };

    auto args = bb::ProgramArgs::Parse(
        static_cast<int>(std::size(argv)),
        argv);

    ASSERT_TRUE(args.has_value());

    EXPECT_TRUE(args->GetFlag("--verbose"));

    auto count = args->GetInteger("--count");

    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, 42);
}