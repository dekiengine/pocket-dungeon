#include "world/SaveFile.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace Dungeon::SaveFile
{

namespace
{

// Appends to a buffer, remembering whether it all fitted.
struct Writer
{
    char* out;
    int size;
    int length = 0;
    bool fits = true;

    void Add(const char* format, ...)
    {
        if (!fits)
        {
            return;
        }
        va_list args;
        va_start(args, format);
        const int more = std::vsnprintf(out + length, static_cast<size_t>(size - length), format, args);
        va_end(args);
        fits = more >= 0 && more < size - length;
        length += fits ? more : 0;
    }

    void Number(const char* name, long value) { Add("\"%s\": %ld, ", name, value); }

    template <typename T>
    void List(const char* name, const T* values, int count)
    {
        Add("\"%s\": [", name);
        for (int i = 0; i < count; ++i)
        {
            Add(i == 0 ? "%ld" : ", %ld", static_cast<long>(values[i]));
        }
        Add("], ");
    }
};

// Where the value named `name` starts in `text` (past its colon), or null.
const char* ValueOf(const char* text, const char* name)
{
    const size_t length = std::strlen(name);
    for (const char* p = std::strchr(text, '"'); p; p = std::strchr(p + 1, '"'))
    {
        if (std::strncmp(p + 1, name, length) != 0 || p[1 + length] != '"')
        {
            continue;
        }
        const char* after = p + 2 + length;
        while (*after == ' ' || *after == '\t' || *after == '\n' || *after == '\r')
        {
            ++after;
        }
        if (*after == ':')
        {
            return after + 1;
        }
    }
    return nullptr;
}

// The number named `name`, or `fallback` when the text has none.
long NumberOf(const char* text, const char* name, long fallback)
{
    const char* at = ValueOf(text, name);
    if (!at)
    {
        return fallback;
    }
    char* end = nullptr;
    const long value = std::strtol(at, &end, 10);
    return end != at ? value : fallback;
}

// The list named `name` into `out` (up to `count`); returns how many it had.
int ListOf(const char* text, const char* name, long* out, int count)
{
    const char* at = ValueOf(text, name);
    while (at && (*at == ' ' || *at == '\t' || *at == '\n' || *at == '\r'))
    {
        ++at;
    }
    if (!at || *at != '[')
    {
        return 0;
    }
    ++at;
    int read = 0;
    while (read < count)
    {
        char* end = nullptr;
        const long value = std::strtol(at, &end, 10);
        if (end == at)
        {
            break;
        }
        out[read++] = value;
        at = end;
        while (*at == ' ' || *at == ',' || *at == '\t' || *at == '\n' || *at == '\r')
        {
            ++at;
        }
    }
    return read;
}

long Within(long value, long low, long high)
{
    return value < low ? low : (value > high ? high : value);
}

}  // namespace

int Write(char* out, int size, const Data& data)
{
    const Legend& legend = data.legend;
    Writer w{ out, size };
    w.Add("{");
    w.Number("deepest", data.deepest);
    w.Number("pages", data.pages);
    // What the story remembers.
    w.Number("deaths", legend.deaths);
    w.Number("echoes", legend.echoes);
    w.Number("ghostDepth", legend.ghostDepth);
    w.Number("ghostGold", legend.ghostGold);
    w.Number("ducks", legend.ducks);
    w.Number("endings", legend.endings);
    w.Number("lastEnding", legend.lastEnding);
    w.Number("sigrunSaved", legend.marenSaved);
    w.Number("staff", legend.staff ? 1 : 0);
    w.Number("disco", legend.disco ? 1 : 0);
    // The village.
    w.Number("bank", legend.bank);
    w.List("materials", legend.materials, Village::kMaterials);
    w.List("buildings", legend.buildings, Village::kBuildings);
    w.Number("bosses", legend.bosses);
    w.Number("contracts", legend.contracts);
    w.Number("controlsShown", legend.controlsShown ? 1 : 0);
    // The player's own settings.
    w.List("keys", data.keys, kKeys);
    w.Add("\"volume\": %d}", data.volume);
    return w.fits ? w.length : 0;
}

bool Read(const char* text, Data& data)
{
    const char* open = text;
    while (*open == ' ' || *open == '\t' || *open == '\n' || *open == '\r')
    {
        ++open;
    }
    if (*open != '{')
    {
        return false;
    }
    Legend& legend = data.legend;
    data.deepest = static_cast<int>(NumberOf(text, "deepest", data.deepest));
    data.pages = static_cast<int>(NumberOf(text, "pages", data.pages));
    legend.deaths = static_cast<int>(NumberOf(text, "deaths", legend.deaths));
    legend.echoes = static_cast<uint16_t>(NumberOf(text, "echoes", legend.echoes));
    legend.ghostDepth = static_cast<int>(NumberOf(text, "ghostDepth", legend.ghostDepth));
    legend.ghostGold = static_cast<int>(NumberOf(text, "ghostGold", legend.ghostGold));
    legend.ducks = static_cast<uint8_t>(NumberOf(text, "ducks", legend.ducks));
    legend.endings = static_cast<uint8_t>(NumberOf(text, "endings", legend.endings));
    legend.lastEnding = static_cast<uint8_t>(NumberOf(text, "lastEnding", legend.lastEnding));
    legend.marenSaved = static_cast<int>(NumberOf(text, "sigrunSaved", legend.marenSaved));
    legend.staff = NumberOf(text, "staff", legend.staff ? 1 : 0) != 0;
    legend.disco = NumberOf(text, "disco", legend.disco ? 1 : 0) != 0;
    legend.bank = static_cast<int>(NumberOf(text, "bank", legend.bank));
    long list[kKeys] = {};
    const int materials = ListOf(text, "materials", list, Village::kMaterials);
    for (int m = 0; m < materials; ++m)
    {
        legend.materials[m] = static_cast<int>(list[m] > 0 ? list[m] : 0);
    }
    const int buildings = ListOf(text, "buildings", list, Village::kBuildings);
    for (int b = 0; b < buildings; ++b)
    {
        legend.buildings[b] = static_cast<uint8_t>(Within(list[b], 0, Village::kMaxLevel));
    }
    legend.bosses = static_cast<uint8_t>(NumberOf(text, "bosses", legend.bosses));
    legend.contracts = static_cast<uint16_t>(NumberOf(text, "contracts", legend.contracts));
    legend.controlsShown = NumberOf(text, "controlsShown", legend.controlsShown ? 1 : 0) != 0;
    // The keys count only when all of them are there.
    if (ListOf(text, "keys", list, kKeys) == kKeys)
    {
        for (int k = 0; k < kKeys; ++k)
        {
            data.keys[k] = static_cast<uint32_t>(list[k] > 0 ? list[k] : 0);
        }
    }
    data.volume = static_cast<int>(Within(NumberOf(text, "volume", data.volume), -1, 100));
    return true;
}

}  // namespace Dungeon::SaveFile
