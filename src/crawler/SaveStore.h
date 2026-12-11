#pragma once

// Where the save lives: a file on the SD card (the board's external storage;
// on a computer, the engine's folder for it). What is in it is SaveFile's.

#include "world/SaveFile.h"

namespace Dungeon::SaveStore
{

/// Reads the save into `data`: what it does not name stays as it is. False
/// when there is no save, or the file is not one.
bool Load(SaveFile::Data& data);

/// Writes `data` as the save.
void Save(const SaveFile::Data& data);

}
