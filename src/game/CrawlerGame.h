#pragma once

// The rules of the first-person crawler, with no engine in them: the hero's
// moves and turns (each glides over a few frames), monsters that walk toward
// the hero and fight, a bag of things to use, a bog trader who sells more, wishing
// fountains, traps, rooms behind cracked walls and vaults behind locked
// doors, experience and levels, a boss every fifth floor, stairs to the next.
// And the story (Lore.h): echo stones, stone listeners that keep names, the four heart
// shards, the Seam and its Keeper, and the side quests: Puddle's snacks,
// Sigrun, the rubber ducks, the ghost of the last run.
// The Crawler component feeds it keys and time and draws what it says.

#include "common/FixedString.h"
#include "game/CrawlerTextures.h"
#include "game/GameObjects.h"
#include "game/GameTypes.h"
#include "render/Raycaster.h"
#include "world/DungeonMap.h"
#include "world/Lore.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string_view>

namespace Dungeon
{

class CrawlerGame
{
public:
    static constexpr int kMaxMonsters = 12;
    static constexpr int kMaxItems = 12;
    static constexpr int kMaxFeatures = 5;
    static constexpr int kMaxProps = 20;
    static constexpr int kMaxTorches = 8;
    static constexpr int kMaxMenu = 30;
    // of each kind in the bag
    static constexpr int kMaxCarried = 9;
    static constexpr int kMessageLength = 64;
    static constexpr int kSwingMs = 220;

    /// Starts a new run, on depth 1 unless told otherwise.
    void NewRun(uint32_t seed, int depth = 1);
    /// A new visit to the village, where runs start: the well goes down to
    /// depth 1, the lift (once built) deeper.
    void GoHome(uint32_t seed);
    bool IsInVillage() const { return m_InVillage; }
    /// New weapons turn up in the dungeon as runs get deeper: the deepest
    /// floor ever reached each needs (the sword: none).
    static int WeaponUnlockDepth(Weapon weapon);
    bool IsWeaponUnlocked(Weapon weapon) const { return m_Deepest >= WeaponUnlockDepth(weapon); }
    /// The building the hero is inside (a Village::Building), or -1.
    int GetInside() const { return m_Inside; }
    /// Opens the card with the keys on it, and marks it seen for good.
    void ShowControls();
    /// This run's materials, not yet home.
    int GetMaterial(int material) const { return m_Materials[material]; }

    /// One key's worth of play. Ignored while a move is still gliding, and
    /// while dead (except Restart). With a menu open only the Menu actions
    /// count.
    void Act(Action action);

    /// Moves time on: the glides, the swings, the bobs, the hit flashes.
    void Tick(int ms);

    bool IsGliding() const { return m_GlideMs > 0; }
    /// How far through the current glide, 0 to 1024 (1024 when still).
    int GlideProgress() const;
    /// True while the glide is a step (the view bobs), not a turn.
    bool IsStepping() const { return m_GlideMs > 0 && m_Hero != m_HeroFrom; }
    bool IsDead() const { return m_Hp <= 0; }
    /// What the last death left: where, the gold the bank kept and the echo
    /// holds, the materials that went home.
    struct DeathReport
    {
        // 0: the Seam
        int depth = 0;
        int keptGold = 0;
        int echoGold = 0;
        int materials = 0;
        // deeper than ever before
        bool record = false;
        // what that record opened up ("Axes ..."), or null
        const char* unlocked = nullptr;
        // What to work toward at home: the building nearest being built or
        // bettered, and what it still needs. Empty: nothing left to build.
        char goal[2][48] = {};
        // there is enough for it already
        bool goalReady = false;
    };
    const DeathReport& GetDeathReport() const { return m_DeathReport; }
    static constexpr int kMaxEvents = 8;
    /// Copies out what happened since the last call (up to `max`, oldest
    /// first) and forgets it.
    int TakeEvents(Event* out, int max);
    /// What TakeEvents would hand out, left where it is.
    int GetEventCount() const { return m_EventCount; }
    const Event& GetEvent(int i) const { return m_Events[i]; }
    /// How far through the sword's swing, 0 to 1024, or -1 when not swinging.
    int SwingProgress() const { return m_SwingMs > 0 ? 1024 - m_SwingMs * 1024 / kSwingMs : -1; }
    /// > 0 just after a bomb, for the flash.
    int BlastMs() const { return m_BlastMs; }
    /// > 0 just after a spell; `kind` says which (a Spell), for its colour.
    int FlashMs(int& kind) const
    {
        kind = m_FlashKind;
        return m_FlashMs;
    }

    Weapon GetWeapon() const { return m_Weapon; }
    /// What is just ahead of the hero, for the prompt.
    Target GetTarget() const;
    /// Turns left of a beer's courage: hits harder, misses more, the view
    /// sways.
    int GetTipsy() const { return m_Tipsy; }
    /// True while there is something left to do with a prop.
    bool HasDeeds(const Prop& prop) const;
    /// True once a prop should show its used-up picture.
    bool LooksSpent(const Prop& prop) const;
    /// What someone is saying (Menu::Talk), and a count that goes up with
    /// each line.
    const char* GetSpeech() const { return m_Speech.CStr(); }
    uint32_t GetSpeechCount() const { return m_SpeechCount; }
    /// What a deed just did (Menu::Result): the words, the thing it gave
    /// (an ItemKind, or -1), whether it was shut and is opened slowly, and a
    /// count that goes up with each.
    const char* GetResultText() const { return m_ResultText.CStr(); }
    int GetResultItem() const { return m_ResultItem; }
    Reveal GetReveal() const { return m_Reveal; }
    bool IsResultSlow() const { return m_Reveal == Reveal::Opened; }
    uint32_t GetResultCount() const { return m_ResultCount; }
    /// How loud the sounds are, 0 to 100: a line of the menu steps it.
    int GetSoundVolume() const { return m_SoundVolume; }
    void SetSoundVolume(int percent) { m_SoundVolume = std::clamp(percent, 0, 100); }
    /// What just made a sound that the game's changes do not show: taken
    /// by whatever plays sounds.
    int TakeCues(Cue* out, int max);
    /// Blows the cracked wall ahead has taken: kWallBlows bring it down.
    static constexpr int kWallBlows = 5;
    int GetWallBlows() const { return m_WallBlows; }
    /// What a line of the contracts' list says to do (Menu::Contracts).
    const char* GetContractHint(const MenuEntry& entry) const;
    /// Where the way down the hero stands on leads (Menu::Descend).
    int GetDescendDepth() const { return m_DescendTo; }
    /// True when the menu's way home is open: out in the dungeon, nothing
    /// hunting nearby, no boss in the way.
    bool CanReturnHome() const;
    /// The thing whose choices are open (Menu::Thing): its name, a line
    /// about it, and what the chosen line would do.
    const char* GetThingName() const;
    const char* GetThingAbout() const;
    const char* DeedHint(const MenuEntry& entry) const;
    /// A prop's place in the tables of kPropKinds (CrawlerTextures::props).
    static int PropKindIndex(int zone, int kind)
    {
        return kind < kZoneProps ? zone * kZoneProps + kind : kZones * kZoneProps + kind - kZoneProps;
    }
    /// The same for a prop standing here.
    int PropIndex(const Prop& p) const { return p.fixed || p.any ? p.kind : PropKindIndex(GetZone(), p.kind); }

    /// The book or note open in the Book menu.
    const Lore::Book* GetReading() const { return m_Reading; }
    int GetMp() const { return m_Mp; }
    int GetMaxMp() const { return m_MaxMp; }
    bool KnowsSpell(Spell spell) const { return spell == Spell::Fold ? m_HasStaff : m_Level >= SpellLevel(spell); }
    static const char* SpellName(Spell spell);
    static const char* SpellHelp(Spell spell);
    static int SpellCost(Spell spell);
    // the level it is learned at
    static int SpellLevel(Spell spell);

    /// The shadows on the floor under what stands there (monsters, mid-glide
    /// included, things lying about, props). Returns how many.
    int GetShadows(Raycaster::Shadow* out, int max) const;
    /// The viewer's place and heading for the raycaster, mid-glide included.
    void GetView(Fix& x, Fix& y, int& angle) const;
    /// Fills `out` with what stands on the floor, as seen now. Returns how
    /// many.
    int GetBillboards(const CrawlerTextures& textures, Billboard* out, int max) const
    {
        Fix x = 0;
        Fix y = 0;
        int angle = 0;
        GetView(x, y, angle);
        return GetBillboards(textures, out, max, x, y);
    }
    /// The same, for a viewer at (viewX, viewY): things drawn from eight
    /// sides show the side facing it.
    int GetBillboards(const CrawlerTextures& textures, Billboard* out, int max, Fix viewX, Fix viewY) const;
    /// Which of a thing's eight views (CrawlerTextures::propViews) shows from
    /// (viewX, viewY), for a thing at (x, y) facing `facing`.
    static int ViewIndex(Fix x, Fix y, int facing, Fix viewX, Fix viewY);

    const DungeonMap& GetMap() const { return m_Map; }
    Cell GetHeroCell() const { return m_Hero; }
    // 0 east, 1 south, 2 west, 3 north
    int GetFacing() const { return m_Facing; }
    int GetHp() const { return m_Hp; }
    int GetMaxHp() const { return m_MaxHp; }
    int GetDepth() const { return m_Depth; }
    int GetGold() const { return m_Gold; }
    int GetAttack() const { return m_Attack; }
    int GetDefense() const { return m_Defense; }
    int GetLevel() const { return m_Level; }
    int GetXp() const { return m_Xp; }
    /// Experience the next level needs.
    int GetXpNeeded() const { return m_Level * 8; }
    int GetDeepest() const { return m_Deepest; }
    void SetDeepest(int depth) { m_Deepest = depth; }
    bool IsBossFloor() const { return m_Depth % 5 == 0; }
    /// Which zone this floor is in (0 mossy halls, 1 bone catacombs, 2
    /// flooded caves, 3 ember forge).
    /// The Seam looks like the forge.
    int GetZone() const { return m_InSeam ? 3 : ((m_Depth - 1) / kZoneFloors) % kZones; }
    static const char* ZoneName(int zone);
    /// True once a map scroll showed this floor: the minimap shows the
    /// cracked walls and the traps.
    bool KnowsSecrets() const { return m_KnowsSecrets; }
    const char* GetMessage() const { return m_Message.CStr(); }
    /// Counts up every time a message is said, even the same one again.
    uint32_t GetMessageCount() const { return m_MessageCount; }
    /// Counts up every time something the HUD or a menu shows changes.
    uint32_t GetVersion() const { return m_Version; }

    int GetMonsterCount() const { return kMaxMonsters; }
    const Monster& GetMonster(int i) const { return m_Monsters[i]; }
    const Item& GetItem(int i) const { return m_Items[i]; }
    const Feature& GetFeature(int i) const { return m_Features[i]; }
    /// The monster standing on `c`, or -1.
    int MonsterAt(Cell c) const;
    /// The feature standing on `c`, or -1.
    int FeatureAt(Cell c) const;
    /// The prop standing on `c`, or -1.
    int PropAt(Cell c) const;
    const Prop& GetProp(int i) const { return m_Props[i]; }
    const Torch& GetTorch(int i) const { return m_Torches[i]; }
    /// The trap on `c` the hero knows of (found, or shown by a scroll).
    bool HasKnownTrap(Cell c) const;

    /// How many of `kind` the bag holds.
    int Carried(ItemKind kind) const { return m_Bag[static_cast<int>(kind)]; }
    /// Puts `count` of a thing in the bag, for tests and previews.
    void SetCarried(ItemKind kind, int count) { m_Bag[static_cast<int>(kind)] = count; }

    /// The open menu, its lines and the line chosen. The line after the last
    /// entry is "close".
    Menu GetMenu() const { return m_Menu; }
    int GetMenuCount() const { return m_MenuCount; }
    const MenuEntry& GetMenuEntry(int i) const { return m_MenuEntries[i]; }
    int GetMenuCursor() const { return m_MenuCursor; }

    /// Diary pages read so far, over every run (the Crawler keeps it on the
    /// SD card). The next page found is the one after them.
    int GetPagesKnown() const { return m_PagesKnown; }
    void SetPagesKnown(int pages) { m_PagesKnown = std::min(pages, kLorePages); }
    /// The page open in the Page menu (1-based), and a page's text.
    int GetPageShown() const { return m_PageShown; }
    static const char* PageText(int page);

    /// The story so far, over every run (the Crawler keeps it on the SD
    /// card), and a count that goes up whenever it changes.
    const Legend& GetLegend() const { return m_Legend; }
    void SetLegend(const Legend& legend) { m_Legend = legend; }
    uint32_t GetLegendVersion() const { return m_LegendVersion; }
    /// Heart shards carried this run.
    int GetShards() const { return m_Shards; }
    /// Puts pieces of the heart in hand, for tests and previews.
    void SetShards(int shards) { m_Shards = shards; }
    bool HasStaff() const { return m_HasStaff; }
    int GetSnacksGiven() const { return m_SnacksGiven; }
    /// True in the Seam, the fold under every floor where the Keeper waits.
    bool IsInSeam() const { return m_InSeam; }
    /// True once an ending was chosen: the run is over, its story told.
    bool IsRunWon() const { return m_RunWon; }
    /// The echo open in the Echo menu (Lore::GetEcho), an ending included.
    int GetEchoShown() const { return m_EchoShown; }

    static const char* ItemName(ItemKind kind);
    /// What a thing does, in a few words.
    static const char* ItemHelp(ItemKind kind);
    static const char* MonsterName(MonsterKind kind);
    static bool IsBoss(MonsterKind kind);

private:
    DungeonMap m_Map;
    Random m_Random;
    uint32_t m_Seed = 1;
    int m_Depth = 1;
    int m_Deepest = 1;
    Cell m_Hero;
    Cell m_HeroFrom;
    int m_Facing = 0;
    int m_FacingFrom = 0;
    int m_GlideMs = 0;
    int m_GlideLength = 1;
    int m_Hp = 20;
    int m_MaxHp = 20;
    int m_Attack = 2;
    int m_Defense = 0;
    int m_Level = 1;
    int m_Xp = 0;
    int m_Gold = 0;
    int m_ShakeMs = 0;
    int m_SwingMs = 0;
    std::array<Event, kMaxEvents> m_Events;
    int m_EventCount = 0;
    // the hit being dealt is a critical
    bool m_Critical = false;
    void AddEvent(EventKind kind, int amount, const Monster& monster);
    void AddBreak(Cell at, int prop);
    void AddChip(Cell wall);
    int m_BlastMs = 0;
    uint32_t m_TimeMs = 0;
    bool m_KnowsSecrets = false;
    bool m_FallPending = false;
    // The step being glided went through an impossible door: this one.
    bool m_Through = false;
    Portal m_ThroughPortal;
    std::array<Monster, kMaxMonsters> m_Monsters;
    std::array<Item, kMaxItems> m_Items;
    std::array<Feature, kMaxFeatures> m_Features;
    std::array<Prop, kMaxProps> m_Props;
    std::array<Torch, kMaxTorches> m_Torches;
    // Traps per tile: 0 none, 1 spikes, 2 trapdoor; found ones have bit 4.
    std::array<std::array<uint8_t, kMapWidth>, kMapHeight> m_Traps{};
    std::array<int, kItemKinds> m_Bag{};
    int m_PagesKnown = 0;
    int m_PageShown = 1;
    Weapon m_Weapon = Weapon::Blade;
    int m_Mp = 8;
    int m_MaxMp = 8;
    int m_MpSteps = 0;
    int m_FlashMs = 0;
    int m_FlashKind = 0;
    // A fire bolt flying, for the view: from, to, how long.
    struct Bolt
    {
        Fix fromX = 0;
        Fix fromY = 0;
        Fix toX = 0;
        Fix toY = 0;
        int ms = 0;
        int total = 1;
    };
    Bolt m_Bolt;
    // Puddle's goods on this floor.
    std::array<MenuEntry, 4> m_Goods;
    int m_GoodsCount = 0;
    Menu m_Menu = Menu::None;
    std::array<MenuEntry, kMaxMenu> m_MenuEntries;
    int m_MenuCount = 0;
    int m_MenuCursor = 0;
    FixedString<kMessageLength> m_Message;
    FixedString<kMessageLength> m_Speech;
    uint32_t m_MessageCount = 0;
    uint32_t m_SpeechCount = 0;
    uint32_t m_Version = 0;
    // The story: kept over runs, then this run's part.
    Legend m_Legend;
    uint32_t m_LegendVersion = 0;
    int m_Shards = 0;
    // which zones' shards were found this run
    uint8_t m_ShardBits = 0;
    bool m_ShardHere = false;
    int m_SnacksGiven = 0;
    bool m_HasStaff = false;
    // names given to a stone listener this run, a bit each
    uint16_t m_WordsUsed = 0;
    bool m_InSeam = false;
    // it called for help, once
    bool m_KeeperCalled = false;
    // it fell: the ending's choice comes once the turn is done
    bool m_EndingPending = false;
    bool m_RunWon = false;
    bool m_DeathRecorded = false;
    // the echo this floor's stone holds
    int m_EchoOnFloor = -1;
    int m_EchoShown = 0;
    Cell m_KnockAt;
    int m_WallBlows = 0;
    // the cracked wall was bumped into, and said so
    bool m_HollowSaid = false;
    int m_DescendTo = 1;
    // since the hero came to stand where they are
    bool m_DescendAsked = false;
    // The thing whose choices are open: a prop, a fountain, or food out of
    // the bag (an ItemKind).
    int m_ThingProp = -1;
    int m_ThingFeature = -1;
    int m_ThingItem = -1;
    FixedString<kMessageLength> m_ResultText;
    Reveal m_Reveal = Reveal::Now;
    int m_ResultItem = -1;
    uint32_t m_ResultCount = 0;
    // the last thing gained, for the result to show
    int m_Gained = -1;
    int m_SoundVolume = 50;

public:
    static constexpr int kMaxCues = 6;

private:
    std::array<Cue, kMaxCues> m_Cues{};
    int m_CueCount = 0;
    void Sound(Cue cue);
    int m_Tipsy = 0;
    bool m_InVillage = false;
    // Someone speaking several lines: those still to come, and what follows
    // the last (0 nothing; 1 + a contract: it is taken; 101 + one: kept).
    std::span<const char* const> m_SpeechLines;
    int m_AfterSpeech = 0;
    // a contract just done below, still to be shown
    int m_ContractNews = -1;
    // which kept contracts the town has spoken of
    uint8_t m_Gossiped = 0;
    void SpeakLines(std::span<const char* const> lines, int after);
    bool NextSpeech();
    void AfterSpeech();
    /// True when `giver` (a Contracts::Giver) has a contract to offer or to
    /// pay.
    bool HasWord(int giver) const;
    /// `giver` speaks of their contract: offers it, pays it, or with
    /// `remind` says what is still to do. False when there is nothing to say.
    bool TalkOfContract(int giver, bool remind);
    void ContractFound(int contract);
    bool ShowContractNews();
    int FencePrice(int material) const;
    const char* Gossip();
    void FillContractsMenu();
    void PlaceNamed();
    // lines heard from each villager
    std::array<int, Village::kVillagers> m_Talks{};
    int m_FenceTalks = 0;
    // the building the hero is in, or -1
    int m_Inside = -1;
    DeathReport m_DeathReport;
    // the deepest floor reached before this run
    int m_RecordBefore = 0;
    std::array<int, Village::kBuildings> m_KeeperTalks{};
    std::array<int, Village::kMaterials> m_Materials{};
    // What GetTarget says about the village's buildings, written as it asks.
    mutable FixedString<32> m_TargetName;
    mutable FixedString<56> m_TargetDetail;
    const Lore::Book* m_Reading = nullptr;
    // this run's, a bit each: each teaches once
    uint16_t m_BooksRead = 0;
    // Notes read this run, to read again from the menu.
    static constexpr int kMaxNotes = 6;
    std::array<const Lore::Book*, kMaxNotes> m_Notes{};
    int m_NoteCount = 0;

    void ActOnce(Action action);
    /// A card is open (a page, an echo, a book, the keys, someone talking,
    /// what a deed did): the key goes to it. False when none is.
    bool ActOnCard(Action action);
    /// A menu is open: the key moves through it, chooses or shuts it. False
    /// when none is.
    bool ActInMenu(Action action);
    /// A step the way `action` goes, or whatever stands there used or
    /// fought. True when it took a turn.
    bool WalkOrUse(Action action);
    void UseFeature(int feature);
    /// Hilde (0) or Leif (1) talks.
    void TalkToVillager(int villager);
    void ResetRun(uint32_t seed);
    void SayRunStart();
    void EnterVillage();
    /// Empties the place of monsters, things, props, torches and traps.
    void ClearPlace();
    void EnterBuilding(int building);
    void LeaveBuilding();
    void TalkToKeeper();
    void StartRun(int depth);
    void ReturnHome();
    void TryUpgrade(int building);
    void BankMaterials();
    void EnterFloor(int depth);
    void EnterSeam();
    void RecordDeath();
    void PlaceLore();
    bool PlaceEchoStone();
    int NextEcho() const;
    void ReadEcho(Cell at);
    void GiveSnack();
    void ChooseEnding(int choice);
    Cell FarthestFloor();
    /// GetTarget's parts: inside a building, and out in the village (false
    /// when nothing there is ahead), and a feature ahead.
    bool TargetIndoors(Cell ahead, Target& t) const;
    bool TargetInVillage(Cell ahead, Target& t) const;
    Target FeatureTarget(const Feature& f) const;
    /// GetBillboards' parts: a monster's billboard, `t` through the glide,
    /// and a feature's.
    void DressMonster(Billboard& b, const Monster& m, const CrawlerTextures& textures, int t) const;
    void DressFeature(Billboard& b, const Feature& f, const CrawlerTextures& textures) const;
    void Say(std::string_view text);
    void StepTo(Cell to);
    void HeroAttacks(int monster);
    void HurtMonster(int index, int damage, const char* how);
    /// The Keeper, hurt and still standing: it taunts, and once calls for
    /// help.
    void KeeperHurt(Monster& keeper);
    /// What a fallen monster leaves behind.
    void DropLoot(const Monster& m);
    bool CastSpell(Spell spell);
    /// Each spell, its MP already paid. False when it could not be cast.
    bool CastFireBolt();
    bool CastHeal();
    bool CastFrost();
    bool CastBlink(int cost);
    bool CastFold();
    void MonstersAct();
    /// A gilt wisp's turn: it slips away, or runs from the hero.
    void RunAway(Monster& m, uint16_t distance);
    /// `m`, next to the hero, strikes. True when the hero falls.
    bool StrikeHero(Monster& m);
    void PickUp() { PickUpAt(m_Hero); }
    void PickUpAt(Cell at);
    void UseProp(int index);
    void UseFountain(int feature);
    void UseShrine(int feature);
    /// Which name a stone listener would be given next (0 Puddle's, 1
    /// Halvard's, 2 Sigrun's, 3 the ducks' once all are found), or -1.
    int NextName() const;
    /// Blocking things never stand there: in a corridor, in a doorway, or
    /// before a cracked wall or a locked door.
    bool InTheWay(Cell c) const;
    /// Food out of the bag: eat it, or throw it.
    void UseFood(ItemKind kind);
    void ThrowFood(ItemKind kind);
    /// What eating a cave mushroom does: anything.
    void EatGlowcap();
    /// A new prop's choices all open, and what it holds decided.
    void SetUpProp(Prop& prop);
    /// The deed a prop's choice stands for, or None once it is used up.
    Deed PropDeed(const Prop& prop, int choice) const;
    Deed ThingDeed(int choice) const;
    void FillThingMenu();
    void DoDeed(const MenuEntry& entry);
    void DoDeedNow(const MenuEntry& entry);
    /// Someone says `line`: shown until a key.
    void Speak(std::string_view line);
    /// Shows what was just said as what happened.
    void ShowResult(Reveal reveal);
    /// The weapon swung at whatever is ahead, or at the air: a turn.
    void Swing();
    void StrikeWall(Cell at);
    /// Asks whether to go down, when the hero stands on a way down that is
    /// open. False when it is not one.
    bool AskDescend();
    void Descend();
    void BuyMaterial(int material);
    /// What a pot, a crate or a barrel held: said after `from`, or `empty`.
    void LootContainer(const char* from, const char* empty);
    void SearchProp(Prop& prop, const char* name);
    void ReadBook();
    void ReadNote();
    void Sleep();
    bool PickLock();
    void PullBrick(Cell at);
    void SellValuables();
    bool PlaceLooseBrick();
    /// Stands a prop of `kind` by a wall of room `room`, beside `near` when
    /// that is a tile (a second pot by the first). False when it found no
    /// place.
    bool TryPlaceProp(int kind, int room, Cell near = { -1, -1 }, bool any = false);
    /// Stands a chest (a thing that stays, and may not be a chest) on `at`.
    /// False when it would be in the way there.
    bool PlaceChest(Cell at);
    /// Pillars in the corners of some big rooms.
    void PlacePillars();
    /// One room dressed as something: a library, a crypt, a storeroom.
    void PlaceThemedRoom();
    void BreakProp(Prop& prop);
    int ValuablesWorth() const;
    void Gain(ItemKind kind, const char* from);
    void GainXp(int xp);
    bool Carry(ItemKind kind, int count, const char* from);
    bool IsFree(Cell c) const;
    bool IsEmptyFloor(Cell c) const;
    bool PlaceMonster(MonsterKind kind, Cell at);
    bool PlaceItem(ItemKind kind, Cell at);
    bool PlaceFeature(FeatureKind kind);
    bool CutsNothingOff(Cell c);
    void PlaceProps();
    void PlaceTorches();
    void PlaceTraps();
    void StockShop();
    MonsterKind PickKind();
    ItemKind PickLoot(bool chest);
    /// `kind`, or a whetstone in place of a weapon not unlocked yet.
    ItemKind Unlocked(ItemKind kind) const;
    /// What a record of `now` opened that `before` had not, or null.
    static const char* UnlockedBetween(int before, int now);
    void FillGoal(DeathReport& report) const;
    bool BossAlive() const;
    void DrinkFountain(Feature& fountain);
    void Pray(Feature& shrine);
    void ReadPage();
    void OpenMenu(Menu menu);
    void FillMenu();
    void ChooseInMenu();
    // 0: not used, 1: used (a turn passes), 2: used and the floor changed.
    int UseItem(ItemKind kind);
    void Blast();
    void TurnEnds();
    static Cell Ahead(Cell from, int facing, int steps);
};

}
