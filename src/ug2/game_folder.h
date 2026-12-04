#ifndef UG2_GAME_FOLDER_H_
#define UG2_GAME_FOLDER_H_

#include <sys/stat.h>
#include <string>

// The game folder on the Vita: ux0:data/NFSU2REVD, named after this port's title ID so it no longer shares
// danos' NFSU2VITA folder. Folders of older builds still work until moved: ux0:data/NeedForSpeedUnderground2,
// then the short ux0:data/NFSU2 (issue #26). The launcher and the game both choose it, by the same rule.

namespace ug2 {

const char FolderName[] = "NFSU2REVD";
const char LongFolderName[] = "NeedForSpeedUnderground2";   // before NFSU2REVD, shared with danos' app
const char ShortFolderName[] = "NFSU2";

inline bool isFolder(const std::string& path)
{
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
}

// The first of NFSU2REVD, NeedForSpeedUnderground2, NFSU2 that holds SPEED2.EXE (so a half-copied or add-on-only
// NFSU2REVD does not hide a working older folder), else the first that exists, else NFSU2REVD (made on first start).
inline std::string findGameFolder(const std::string& root)
{
    const char* const names[] = { FolderName, LongFolderName, ShortFolderName };
    struct stat info;
    for (const char* name : names)
        if (stat((root + "/" + name + "/SPEED2.EXE").c_str(), &info) == 0 && S_ISREG(info.st_mode))
            return root + "/" + name;
    for (const char* name : names)
        if (isFolder(root + "/" + name))
            return root + "/" + name;
    return root + "/" + FolderName;
}

// True when the game runs from an older folder (not NFSU2REVD): the log says how to move it.
inline bool isOldGameFolder(const std::string& folder)
{
    const size_t slash = folder.rfind('/');
    return folder.compare(slash == std::string::npos ? 0 : slash + 1, std::string::npos, FolderName) != 0;
}

// The Vita's game folder, chosen once per process.
inline const std::string& gameFolder()
{
    static const std::string folder = findGameFolder("ux0:data");
    return folder;
}

}

#endif /* !UG2_GAME_FOLDER_H_ */
