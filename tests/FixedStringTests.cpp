#include "../src/common/FixedString.h"

#include <gtest/gtest.h>

#include <string_view>

using Dungeon::FixedString;

TEST(FixedStringTests, StartsEmpty)
{
    const FixedString<8> text;
    EXPECT_TRUE(text.Empty());
    EXPECT_EQ(text.Length(), 0u);
    EXPECT_STREQ(text.CStr(), "");
}

TEST(FixedStringTests, ComposesWordsLettersAndNumbers)
{
    FixedString<64> text;
    const char* name = "rat";
    text.Compose("The ", name, " hits you for ", 3, '!', " HP ", -2, ".");
    EXPECT_EQ(text.View(), std::string_view("The rat hits you for 3! HP -2."));
    EXPECT_EQ(text.Length(), text.View().size());
}

TEST(FixedStringTests, CutsOffWhatDoesNotFit)
{
    FixedString<6> text("Pocket Dungeon");
    EXPECT_EQ(text.View(), std::string_view("Pocke"));
    EXPECT_STREQ(text.CStr(), "Pocke");
    text.Append("more");
    EXPECT_EQ(text.View(), std::string_view("Pocke"));
}

TEST(FixedStringTests, ComposeStartsAfresh)
{
    FixedString<16> text("old words");
    text.Compose("B", 12);
    EXPECT_EQ(text.View(), std::string_view("B12"));
}

TEST(FixedStringTests, NumbersAtTheirLimits)
{
    FixedString<32> text;
    text.AppendNumber(-2147483648LL).Append(' ').AppendNumber(4294967295LL);
    EXPECT_EQ(text.View(), std::string_view("-2147483648 4294967295"));
}
