// The save file off the device: everything it keeps comes back, a value it
// does not name stays as it was, it reads when written by hand, and what is
// not a save is refused.

#include <gtest/gtest.h>

#include "../src/world/Contracts.h"
#include "../src/world/SaveFile.h"

#include <cstring>
#include <string>

using namespace Dungeon;

namespace
{

SaveFile::Data Full()
{
    SaveFile::Data data;
    data.deepest = 19;
    data.pages = 11;
    Legend& legend = data.legend;
    legend.deaths = 7;
    legend.echoes = 0xA5A5;
    legend.ghostDepth = 12;
    legend.ghostGold = 345;
    legend.ducks = 5;
    legend.endings = 3;
    legend.lastEnding = 2;
    legend.marenSaved = 2;
    legend.staff = true;
    legend.disco = true;
    legend.bank = 99999;
    legend.materials[0] = 1;
    legend.materials[3] = 999;
    legend.buildings[2] = 3;
    legend.buildings[5] = 2;
    legend.bosses = 7;
    legend.controlsShown = true;
    for (int c = 0; c < Contracts::kContracts; ++c)
    {
        Contracts::SetState(legend, static_cast<Contracts::Id>(c), Contracts::State::Kept);
    }
    for (int k = 0; k < SaveFile::kKeys; ++k)
    {
        data.keys[k] = 1000000u + static_cast<uint32_t>(k);
    }
    data.volume = 100;
    return data;
}

}  // namespace

TEST(SaveFile, EverythingItKeepsComesBack)
{
    const SaveFile::Data data = Full();
    char text[SaveFile::kMaxBytes];
    const int length = SaveFile::Write(text, sizeof(text), data);
    // The fullest save there can be fits, with room to spare.
    ASSERT_GT(length, 0);
    EXPECT_LT(length, SaveFile::kMaxBytes - 64);
    EXPECT_EQ(text[0], '{');
    EXPECT_EQ(text[length - 1], '}');
    SaveFile::Data read;
    ASSERT_TRUE(SaveFile::Read(text, read));
    EXPECT_EQ(read.deepest, 19);
    EXPECT_EQ(read.pages, 11);
    EXPECT_EQ(read.legend.deaths, 7);
    EXPECT_EQ(read.legend.echoes, 0xA5A5);
    EXPECT_EQ(read.legend.ghostDepth, 12);
    EXPECT_EQ(read.legend.ghostGold, 345);
    EXPECT_EQ(read.legend.ducks, 5);
    EXPECT_EQ(read.legend.endings, 3);
    EXPECT_EQ(read.legend.lastEnding, 2);
    EXPECT_EQ(read.legend.marenSaved, 2);
    EXPECT_TRUE(read.legend.staff);
    EXPECT_TRUE(read.legend.disco);
    EXPECT_EQ(read.legend.bank, 99999);
    EXPECT_EQ(read.legend.materials[0], 1);
    EXPECT_EQ(read.legend.materials[1], 0);
    EXPECT_EQ(read.legend.materials[3], 999);
    EXPECT_EQ(read.legend.buildings[2], 3);
    EXPECT_EQ(read.legend.buildings[5], 2);
    EXPECT_EQ(read.legend.bosses, 7);
    EXPECT_TRUE(read.legend.controlsShown);
    EXPECT_EQ(read.legend.contracts, data.legend.contracts);
    for (int k = 0; k < SaveFile::kKeys; ++k)
    {
        EXPECT_EQ(read.keys[k], data.keys[k]) << "key " << k;
    }
    EXPECT_EQ(read.volume, 100);
}

TEST(SaveFile, AValueItDoesNotNameStaysAsItWas)
{
    // Written by hand, out of order, with spaces and lines of its own; a
    // name it does not know is passed over.
    const char* text = "{\n  \"bank\" : 40,\n  \"somethingNew\": 5,\n  \"deepest\":6,\n  \"materials\": [ 3 , 1 ]\n}\n";
    SaveFile::Data data;
    data.pages = 4;
    data.legend.deaths = 2;
    data.legend.materials[2] = 8;
    data.volume = 75;
    data.keys[0] = 119;
    ASSERT_TRUE(SaveFile::Read(text, data));
    EXPECT_EQ(data.deepest, 6);
    EXPECT_EQ(data.legend.bank, 40);
    EXPECT_EQ(data.legend.materials[0], 3);
    EXPECT_EQ(data.legend.materials[1], 1);
    EXPECT_EQ(data.legend.materials[2], 8) << "a shorter list leaves the rest";
    EXPECT_EQ(data.pages, 4);
    EXPECT_EQ(data.legend.deaths, 2);
    EXPECT_EQ(data.volume, 75);
    EXPECT_EQ(data.keys[0], 119u) << "the keys count only when all are there";
}

TEST(SaveFile, WhatIsNotASaveIsRefusedAndBadValuesAreHeldInBounds)
{
    SaveFile::Data data;
    data.deepest = 3;
    EXPECT_FALSE(SaveFile::Read("9 4 0 0 0", data)) << "the old line of numbers";
    EXPECT_FALSE(SaveFile::Read("", data));
    EXPECT_EQ(data.deepest, 3);
    ASSERT_TRUE(SaveFile::Read("{\"buildings\": [9, -2, 1], \"volume\": 900, \"materials\": [-5]}", data));
    EXPECT_EQ(data.legend.buildings[0], Village::kMaxLevel);
    EXPECT_EQ(data.legend.buildings[1], 0);
    EXPECT_EQ(data.legend.buildings[2], 1);
    EXPECT_EQ(data.volume, 100);
    EXPECT_EQ(data.legend.materials[0], 0);
    // Too small a buffer: nothing half written is handed back.
    char small[32];
    EXPECT_EQ(SaveFile::Write(small, sizeof(small), data), 0);
}
