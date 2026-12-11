#include "crawler/Looks.h"

#include "render/SmoothText.h"
#include "render/Textures.gen.h"

namespace Dungeon::Looks
{

namespace
{

using namespace Textures;

constexpr std::array<PlaceLook, kZones> kZoneLooks{ {
    { { &kWallStoneTexture }, 1, &kWallCrackedTexture, { &kFloorTexture }, &kCeilingTexture, &kWallEchoStoneTexture },
    { { &kWallBoneTexture, &kWallBone2Texture },
      2,
      &kCrackedBoneTexture,
      { &kFloorBoneTexture },
      &kCeilingBoneTexture,
      &kWallEchoBoneTexture },
    { { &kWallWetTexture, &kWallWet2Texture },
      2,
      &kCrackedWetTexture,
      { &kFloorWetTexture },
      &kCeilingWetTexture,
      &kWallEchoWetTexture },
    { { &kWallForgeTexture, &kWallForge2Texture },
      2,
      &kCrackedForgeTexture,
      { &kFloorForgeTexture },
      &kCeilingForgeTexture,
      &kWallEchoForgeTexture },
} };

constexpr PlaceLook kVillageLook{
    { &kVillageWallTexture }, 1, &kVillageWallTexture, { &kCobbleTexture }, nullptr, nullptr
};

constexpr PlaceLook kInteriorLook{
    { &kInWallTexture }, 1, &kInWallTexture, { &kInFloorTexture }, &kInCeilingTexture, nullptr
};

// Each zone's cracked wall after a blow or two, and after three or four.
constexpr std::array<std::array<const Texture*, 2>, kZones> kBroken{ {
    { &kWallCracked1Texture, &kWallCracked2Texture },
    { &kCrackedBone1Texture, &kCrackedBone2Texture },
    { &kCrackedWet1Texture, &kCrackedWet2Texture },
    { &kCrackedForge1Texture, &kCrackedForge2Texture },
} };

constexpr std::array<const Texture*, kVillageFronts> kFronts{
    &kVBlacksmithTexture, &kVApothecaryTexture, &kVTavernTexture, &kVTowerTexture,
    &kVBankTexture,       &kVLiftTexture,       &kRuinTexture,
};
constexpr std::array<const Texture*, 2> kTops{ &kVTopATexture, &kVTopBTexture };
constexpr std::array<const Texture*, kVillageFronts> kFrontTops{
    nullptr, nullptr, nullptr, &kVTopTowerTexture, nullptr, nullptr, &kVTopRuinTexture,
};

constexpr std::array<const Texture*, kWeapons> kHands{
    &kHandTexture, &kHandAxeTexture, &kHandSpearTexture, &kHandDaggerTexture, &kHandHammerTexture,
};

constexpr std::array<uint16_t, kSpells> kSpellFlash{
    SmoothText::Rgb(255, 140, 40),  SmoothText::Rgb(90, 230, 120), SmoothText::Rgb(140, 200, 255),
    SmoothText::Rgb(190, 120, 255), SmoothText::Rgb(80, 230, 210),
};

// The torch's flame from eight sides, in CrawlerGame::ViewIndex's order.
constexpr std::array<const Texture*, 8> kTorchViews{
    &kTorchATexture,      &kTorchAView1Texture, &kTorchAView2Texture, &kTorchAView3Texture,
    &kTorchAView4Texture, &kTorchAView5Texture, &kTorchAView6Texture, &kTorchAView7Texture,
};

constexpr std::array<const Texture*, 17> kGlowing{
    &kPropBrazierTexture,
    &kPropAnvilTexture,
    &kPropMushroomsTexture,
    &kPropCrystalTexture,
    &kPropCandlesTexture,
    &kTorchATexture,
    &kWallEchoStoneTexture,
    &kWallEchoBoneTexture,
    &kWallEchoWetTexture,
    &kWallEchoForgeTexture,
    // The torch's flame, from every other side.
    kTorchViews[1],
    kTorchViews[2],
    kTorchViews[3],
    kTorchViews[4],
    kTorchViews[5],
    kTorchViews[6],
    kTorchViews[7],
};

constexpr CrawlerTextures MakeBillboardTextures()
{
    CrawlerTextures t{
        { &kDroolblobTexture, &kCandleghoulTexture, &kEyejarTexture, &kEyebatTexture, &kFlamespiderTexture,
          &kBonehoundTexture, &kTeasnailTexture, &kStewpotTexture, &kGrimoireTexture, &kRagmummyTexture,
          &kSlimewizardTexture, &kRockstackTexture, &kGlimmerjellyTexture, &kMimicTexture, &kGrubkingTexture,
          &kHydragonTexture, &kKeeperTexture, &kGhostTexture },
        { &kPotionTexture,   &kGoldTexture,  &kSwordTexture,    &kShieldTexture,  &kHeartTexture,  &kChestTexture,
          &kKeyTexture,      &kScrollTexture, &kBombTexture,    &kWingTexture,    &kElixirTexture, &kPageTexture,
          &kBladeTexture,    &kAxeTexture,   &kSpearTexture,    &kDaggerTexture,  &kHammerTexture, &kShardTexture,
          &kDuckTexture,     &kSnackTexture, &kLockpickTexture, &kGemTexture,     &kGobletTexture, &kNoteTexture,
          &kMossTexture,     &kBoneTexture,  &kShellTexture,    &kOreTexture,     &kWaterTexture,  &kGlowcapTexture,
          &kFishTexture,     &kPearlTexture, &kVialTexture },
        { &kFountainTexture, &kMerchantTexture, &kShrineTexture, &kPortalHomeTexture, &kGrannyTexture, &kKidTexture,
          nullptr, &kFenceTexture, &kBoardTexture },
        { &kPropPackTexture,      &kPropBarrelTexture,    &kPropBushTexture,        &kPropStatueTexture,
          &kPropSkullsTexture,    &kPropCandlesTexture,   &kPropCoffinTexture,      &kPropGraveTexture,
          &kPropCrystalTexture,   &kPropMushroomsTexture, &kPropClamTexture,        &kPropBasketTexture,
          &kPropAnvilTexture,     &kPropBrazierTexture,   &kPropRackTexture,        &kPropCartTexture,
          &kPropBookshelfTexture, &kPropCampTexture,      &kPropLockedChestTexture, &kPropPotTexture,
          &kPropCrateTexture,     &kPropCageTexture,      &kPropOldChestTexture,    &kPropMirrorTexture },
        { &kTorchATexture, &kTorchBTexture },
        &kBoltTexture,
        { &kSpellFireTexture, &kSpellHealTexture, &kSpellFrostTexture, &kSpellBlinkTexture, &kSpellFoldTexture },
    };
    t.pots[0] = &kPropPotUrnTexture;
    t.pots[1] = &kPropPotJarTexture;
    // What things look like used up, by their place in the props' table.
    t.spent[2] = &kPropBushUsedTexture;
    t.spent[3] = &kPropStatueUsedTexture;
    t.spent[5] = &kPropCandlesUsedTexture;
    t.spent[6] = &kPropCoffinUsedTexture;
    t.spent[8] = &kPropCrystalUsedTexture;
    t.spent[9] = &kPropMushroomsUsedTexture;
    t.spent[10] = &kPropClamUsedTexture;
    t.spent[11] = &kPropBasketUsedTexture;
    t.spent[14] = &kPropRackUsedTexture;
    t.spent[17] = &kPropCampUsedTexture;
    t.spent[21] = &kPropCageUsedTexture;
    t.spent[18] = &kPropChestOpenTexture;
    t.spent[22] = &kPropChestOpenTexture;
    t.fountainDry = &kFountainDryTexture;
    for (int i = 0; i < 8; ++i)
    {
        t.torchViews[i] = kTorchViews[i];
    }
    // Each building's keeper, by Village::Building; the lift has none.
    const std::array<const Texture*, Village::kBuildings> keepers{
        &kKeeperSmithTexture, &kKeeperHerbsTexture, &kKeeperBarTexture,
        &kKeeperWizardTexture, &kKeeperBankTexture, nullptr,
    };
    for (int b = 0; b < Village::kBuildings; ++b)
    {
        t.keepers[b] = keepers[b];
    }
    return t;
}

// In flash, like everything else here: worked out while compiling.
constexpr CrawlerTextures kBillboardTextures = MakeBillboardTextures();

}

const PlaceLook& ZoneLook(int zone)
{
    return kZoneLooks[zone];
}

const PlaceLook& VillageLook()
{
    return kVillageLook;
}

const PlaceLook& InteriorLook()
{
    return kInteriorLook;
}

bool IsOtherZonesEcho(const Texture* texture, int zone)
{
    if (texture == kZoneLooks[zone].echo)
    {
        return false;
    }
    for (const PlaceLook& look : kZoneLooks)
    {
        if (look.echo == texture)
        {
            return true;
        }
    }
    return false;
}

const Texture* BrokenWall(int zone, int blows)
{
    return kBroken[zone][blows < 3 ? 0 : 1];
}

std::span<const Texture* const, kVillageFronts> VillageFronts()
{
    return kFronts;
}

std::span<const Texture* const, 2> VillageTops()
{
    return kTops;
}

std::span<const Texture* const, kVillageFronts> VillageFrontTops()
{
    return kFrontTops;
}

const Texture& Sky()
{
    return kSkyTexture;
}

const Texture& Canopy()
{
    return kCanopyTexture;
}

const Texture& Door()
{
    return kDoorTexture;
}

const Texture& StairsHole()
{
    return kFloorHoleTexture;
}

const Texture& Spikes()
{
    return kFloorSpikesTexture;
}

const Texture& Rune()
{
    return kFloorRuneTexture;
}

const Texture& Dust()
{
    return kDustTexture;
}

const Texture* Hand(Weapon weapon)
{
    return kHands[static_cast<int>(weapon)];
}

uint16_t SpellFlash(int spell)
{
    return kSpellFlash[spell % kSpells];
}

std::span<const Texture* const> GlowingTextures()
{
    return kGlowing;
}

const CrawlerTextures& BillboardTextures()
{
    return kBillboardTextures;
}

}
