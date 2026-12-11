#include "crawler/SaveStore.h"

#include <deki/LogSystem.h>
#include <deki/Storage.h>
#include <deki/providers/FileSystem.h>

#include <array>
#include <string>

namespace Dungeon::SaveStore
{

namespace
{

constexpr const char* kFileName = "pocketdungeon.json";

std::string SavePath()
{
    return Deki::Storage::BuildPath(Deki::Storage::External, kFileName);
}

// An open file, closed when it goes.
class OpenFile
{
public:
    OpenFile(Deki::IFileSystem& fs, const std::string& path, Deki::IFileSystem::OpenMode mode)
        : m_Fs(fs), m_Handle(fs.OpenFile(path.c_str(), mode))
    {
    }
    OpenFile(const OpenFile&) = delete;
    OpenFile& operator=(const OpenFile&) = delete;
    ~OpenFile()
    {
        if (m_Handle)
        {
            m_Fs.CloseFile(m_Handle);
        }
    }

    explicit operator bool() const { return m_Handle != nullptr; }
    size_t Read(void* buffer, size_t size) { return m_Fs.ReadFile(m_Handle, buffer, size); }
    size_t Write(const void* buffer, size_t size) { return m_Fs.WriteFile(m_Handle, buffer, size); }

private:
    Deki::IFileSystem& m_Fs;
    Deki::IFileSystem::FileHandle m_Handle;
};

}

bool Load(SaveFile::Data& data)
{
    const std::string path = SavePath();
    Deki::IFileSystem* fs = Deki::FileSystem::GetFileSystemForPath(path.c_str());
    if (!fs || !fs->FileExists(path.c_str()))
    {
        return false;
    }
    // Ends in a '\0' however much is read: one byte is kept for it.
    std::array<char, SaveFile::kMaxBytes> text{};
    {
        OpenFile file(*fs, path, Deki::IFileSystem::OpenMode::ReadBinary);
        if (!file)
        {
            return false;
        }
        file.Read(text.data(), text.size() - 1);
    }
    if (!SaveFile::Read(text.data(), data))
    {
        DEKI_LOG_WARNING("Crawler: %s is not a save; starting anew", path.c_str());
        return false;
    }
    return true;
}

void Save(const SaveFile::Data& data)
{
    const std::string path = SavePath();
    Deki::IFileSystem* fs = Deki::FileSystem::GetFileSystemForPath(path.c_str());
    if (!fs)
    {
        return;
    }
    std::array<char, SaveFile::kMaxBytes> text{};
    const int length = SaveFile::Write(text.data(), static_cast<int>(text.size()), data);
    if (length <= 0)
    {
        DEKI_LOG_WARNING("Crawler: the save does not fit %d bytes; not written", SaveFile::kMaxBytes);
        return;
    }
    OpenFile file(*fs, path, Deki::IFileSystem::OpenMode::WriteBinary);
    if (file)
    {
        file.Write(text.data(), static_cast<size_t>(length));
    }
}

}
