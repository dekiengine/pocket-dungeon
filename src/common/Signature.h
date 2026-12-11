#pragma once

// A fingerprint of what a frame shows, built from a few numbers (FNV-1a over
// their bytes), to tell whether it changed since the last one.

#include <cstdint>

namespace Dungeon
{

class Signature
{
public:
    Signature& Add(int32_t value)
    {
        for (int i = 0; i < 4; ++i)
        {
            m_Hash = (m_Hash ^ static_cast<uint8_t>(value >> (8 * i))) * 16777619u;
        }
        return *this;
    }

    uint32_t Value() const { return m_Hash; }

private:
    uint32_t m_Hash = 2166136261u;
};

}
