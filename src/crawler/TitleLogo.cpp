#include "crawler/TitleLogo.h"

#include "render/PixelText.h"

#include <array>
#include <string_view>

namespace Dungeon::TitleLogo
{

namespace
{

// The letters, top row to bottom: cream to deep orange.
constexpr std::array<uint16_t, 10> kGradient{ 0xFFF7, 0xFF54, 0xFEEC, 0xFE44, 0xFD83,
                                              0xFCA2, 0xF3C1, 0xD2E1, 0xB241, 0x91A1 };

struct Word
{
    std::string_view text;
    int y;
};
constexpr std::array<Word, 2> kWords{ { { "POCKET", 72 }, { "DUNGEON", 122 } } };

}

void Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int width)
{
    PixelText::Style logo;
    logo.scale = 5;
    logo.gradient = kGradient.data();
    logo.outlined = true;
    logo.outline = 0x2800;
    logo.shadowed = true;
    logo.shadow = 0x0000;
    for (const Word& word : kWords)
    {
        const int x = (width - PixelText::Width(word.text, logo.scale)) / 2;
        PixelText::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, x, word.y, word.text, logo);
    }
}

}
