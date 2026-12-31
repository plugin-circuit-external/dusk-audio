/*
    The user's presets of a DAF plugin in both halves. The original's editor reads and writes them in one flat folder, which here is in the
    page's memory. The module keeps them in the folder that the host gives it (/presets) or, without one, for as long as it lives.

        module, opening():        sendAll()
        page, before the UI:      receive(), so that the UI's constructor finds them
        page, a few times a second: sendChanges()
        module, receive():        receive()

    Main thread only. Frame: u32 length of the name, the name in UTF-8, the contents. Empty contents delete the file.
*/

#pragma once

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace dusk_wclap
{

class UserFiles
{
public:
    /** extension with its dot: nothing else is exchanged. */
    UserFiles (std::string folderPath, std::string fileExtension) : folder (std::move (folderPath)), extension (std::move (fileExtension)) {}

    /** send (const std::vector<uint8_t>& frame) */
    template <typename Send>
    void sendAll (Send&& send)
    {
        known.clear();
        sendChanges (send);
    }

    template <typename Send>
    void sendChanges (Send&& send)
    {
        const auto now = list();
        for (const auto& [name, entry] : now)
        {
            if (const auto before = known.find (name); before != known.end() && before->second == entry)
                continue;
            known[name] = entry;
            if (const auto contents = load (name); ! contents.empty())
                send (frame (name, contents));
        }
        for (auto it = known.begin(); it != known.end();)
        {
            if (now.count (it->first) != 0)
            {
                ++it;
                continue;
            }
            send (frame (it->first, {}));
            it = known.erase (it);
        }
    }

    void receive (const uint8_t* data, size_t size)
    {
        uint32_t length = 0;
        if (size < sizeof (length))
            return;
        std::memcpy (&length, data, sizeof (length));
        data += sizeof (length);
        size -= sizeof (length);
        if (length > size || size - length > maxSize)
            return;
        const std::string name (reinterpret_cast<const char*> (data), length);
        if (! isName (name))
            return;
        const std::string contents (reinterpret_cast<const char*> (data) + length, size - length);

        if (contents.empty())
        {
            unlink (path (name).c_str());
            kept.erase (name);
            known.erase (name);
        }
        else if (write (name, contents))
        {
            kept.erase (name);
            known[name] = describe (name);
        }
        else
        {
            kept[name] = contents;
            known[name] = {};
        }
    }

private:
    using Entry = std::pair<int64_t, int64_t>; // size, time of the last change
    static constexpr size_t maxSize = 1 << 20;

    std::string path (const std::string& name) const { return folder + "/" + name; }

    bool isName (const std::string& name) const
    {
        return name.size() > extension.size() && name.size() <= 255 && name[0] != '.'
            && name.compare (name.size() - extension.size(), extension.size(), extension) == 0
            && name.find ('/') == std::string::npos && name.find ('\0') == std::string::npos;
    }

    Entry describe (const std::string& name) const
    {
        struct stat info {};
        if (stat (path (name).c_str(), &info) != 0)
            return {};
        return { (int64_t) info.st_size, (int64_t) info.st_mtim.tv_sec * 1000000000 + info.st_mtim.tv_nsec };
    }

    std::map<std::string, Entry> list() const
    {
        std::map<std::string, Entry> files;
        if (auto* dir = opendir (folder.c_str()))
        {
            while (const auto* entry = readdir (dir))
            {
                const std::string name = entry->d_name;
                struct stat info {};
                if (isName (name) && stat (path (name).c_str(), &info) == 0 && S_ISREG (info.st_mode) && info.st_size > 0 && (size_t) info.st_size <= maxSize)
                    files[name] = describe (name);
            }
            closedir (dir);
        }
        for (const auto& [name, contents] : kept)
            files[name] = {};
        return files;
    }

    std::string load (const std::string& name) const
    {
        if (const auto found = kept.find (name); found != kept.end())
            return found->second;
        std::string contents;
        if (auto* file = std::fopen (path (name).c_str(), "rb"))
        {
            char chunk[4096];
            while (const auto size = std::fread (chunk, 1, sizeof (chunk), file))
                contents.append (chunk, size);
            std::fclose (file);
        }
        return contents;
    }

    /** Never leaves half a file under the preset's name. */
    bool write (const std::string& name, const std::string& contents) const
    {
        for (auto slash = folder.find ('/', 1); ; slash = folder.find ('/', slash + 1))
        {
            const auto part = folder.substr (0, slash);
            if (mkdir (part.c_str(), 0755) != 0 && errno != EEXIST && slash == std::string::npos)
                return false;
            if (slash == std::string::npos)
                break;
        }
        const auto temporary = folder + "/.receiving";
        auto* file = std::fopen (temporary.c_str(), "wb");
        if (file == nullptr)
            return false;
        const auto written = std::fwrite (contents.data(), 1, contents.size(), file) == contents.size();
        if (std::fclose (file) == 0 && written && std::rename (temporary.c_str(), path (name).c_str()) == 0)
            return true;
        unlink (temporary.c_str());
        return false;
    }

    static std::vector<uint8_t> frame (const std::string& name, const std::string& contents)
    {
        const auto length = (uint32_t) name.size();
        std::vector<uint8_t> bytes (sizeof (length));
        std::memcpy (bytes.data(), &length, sizeof (length));
        bytes.insert (bytes.end(), name.begin(), name.end());
        bytes.insert (bytes.end(), contents.begin(), contents.end());
        return bytes;
    }

    const std::string folder, extension;
    std::map<std::string, Entry> known;      // what the other half has
    std::map<std::string, std::string> kept; // where there is no folder to write to
};

} // namespace dusk_wclap
