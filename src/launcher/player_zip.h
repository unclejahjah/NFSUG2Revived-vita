#ifndef LAUNCHER_PLAYER_ZIP_H_
#define LAUNCHER_PLAYER_ZIP_H_

// A mod's zip in the player's mods/downloads. Its path never leaves this class, which only reads it, so nothing can
// write, move or delete it.

#include "../mods/mod.h"
#include "unpack.h"
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace ug2 { namespace launcher {

class PlayerZip
{
public:
    // A zip with every file's SHA-256 pinned.
    static bool accepts(const mods::Archive& archive);
    // The archive's zips in the player's folder, shown name first.
    static std::vector<std::unique_ptr<PlayerZip>> find(const std::string& gameFolder, const mods::Download& download,
                                                        size_t archive);
    // The folder as the pop-up names it.
    static std::string shownFolder(const std::string& gameFolder);

    const std::string& name() const { return m_name; }
    // Why it cannot be used, after its name; empty: usable.
    const std::string& problem() const { return m_problem; }
    void reject(const std::string& problem) { m_problem = problem; }
    bool same(const PlayerZip& other) const;
    // Gone or another file since find.
    bool changed() const;
    // SHA-256 against the pinned one; false: *problem set.
    bool verify(const std::atomic<bool>& abort, std::atomic<uint64_t>* done, std::string* problem) const;
    bool extract(const std::vector<unpack::Entry>& entries, const std::atomic<bool>& abort, std::atomic<uint64_t>* done,
                 std::string* error) const;

    static const char* const Changed;
    static const char* const Unreadable;

private:
    PlayerZip() {}
    static std::unique_ptr<PlayerZip> named(const std::string& folder, const std::string& wanted);
    std::string m_path;
    std::string m_name;
    std::string m_problem;
    std::string m_mismatch;
    std::string m_sha256;
    uint64_t m_bytes = 0;
    int64_t m_modified = 0, m_created = 0;
};

}}

#endif
