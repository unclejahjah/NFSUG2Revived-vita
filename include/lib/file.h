#ifndef LIB_FILE_H_
#define LIB_FILE_H_

#include <lib/winapp.h>
#include <winapi/types.h>
#include <map>
#include <string>
#include <vector>


namespace win32
{

enum
{
    FILE_SHARE_READ                 = 0x00000001,
    FILE_SHARE_WRITE                = 0x00000002,
    FILE_SHARE_DELETE               = 0x00000004,

    CREATE_NEW                      = 1,
    CREATE_ALWAYS                   = 2,
    OPEN_EXISTING                   = 3,
    OPEN_ALWAYS                     = 4,
    TRUNCATE_EXISTING               = 5,

    FILE_READ_DATA                  = 0x00000001,
    FILE_WRITE_DATA                 = 0x00000002,
    FILE_APPEND_DATA                = 0x00000004,
    GENERIC_ALL                     = 0x10000000,
    GENERIC_WRITE                   = 0x40000000,
    GENERIC_READ                    = 0x80000000,


    FILE_ATTRIBUTE_READONLY         = 0x0001,
    FILE_ATTRIBUTE_HIDDEN           = 0x0002,
    FILE_ATTRIBUTE_SYSTEM           = 0x0004,
    FILE_ATTRIBUTE_ARCHIVE          = 0x0020,
    FILE_ATTRIBUTE_NORMAL           = 0x0080,
    FILE_ATTRIBUTE_TEMPORARY        = 0x0100,
    FILE_ATTRIBUTE_OFFLINE          = 0x1000,
    FILE_ATTRIBUTE_ENCRYPTED        = 0x4000,

    FILE_FLAG_OPEN_NO_RECALL        = 0x00100000,
    FILE_FLAG_OPEN_REPARSE_POINT    = 0x00200000,
    FILE_FLAG_SESSION_AWARE         = 0x00800000,
    FILE_FLAG_POSIX_SEMANTICS       = 0x01000000,
    FILE_FLAG_BACKUP_SEMANTICS      = 0x02000000,
    FILE_FLAG_DELETE_ON_CLOSE       = 0x04000000,
    FILE_FLAG_SEQUENTIAL_SCAN       = 0x08000000,
    FILE_FLAG_RANDOM_ACCESS         = 0x10000000,
    FILE_FLAG_NO_BUFFERING          = 0x20000000,
    FILE_FLAG_OVERLAPPED            = 0x40000000,
    FILE_FLAG_WRITE_THROUGH         = 0x80000000
};

struct Splice;

class FileEnumerator : public GenericResource
{
public:
    FileEnumerator(const char* filename);
    ~FileEnumerator();

    bool findNext(WIN32_FIND_DATAA* data);

private:
    std::string                     m_pattern;
    std::vector<WIN32_FIND_DATAA>   m_files;
    int                             m_index;
};

class File : public GenericResource
{
public:
    // Edits data just read: offset is the data's position in the file. Any thread.
    typedef void (*ReadFilter)(x86::reg32 offset, x86::reg8* data, x86::reg32 length);

    File(int file, const char* name);
    File(const File& other);
    File(const char* path, x86::reg32 mode, x86::reg32 flags, x86::reg32 creationFlags);
    ~File();

    x86::reg32 seek(x86::reg32 mode, x86::sreg32 offset);
    x86::reg32 read(void* buffer, x86::reg32 max, x86::reg32* totalRead);
    x86::reg32 write(const void *buffer, x86::reg32 max, x86::reg32* totalWritten);
    x86::reg32 truncate();
    x86::reg32 size() const;
    // Makes the data durable: fsync, and for a save file the replacement of the old one. False if it failed.
    bool flush();
    int error() const { return m_error; }       // errno of the last failed open, read or write
    bool existed() const { return m_existed; }  // the file was there before the open

    static std::string getCurrentDirectory();
    // False if the directory does not exist.
    static bool setCurrentDirectory(const char* path);
    static void setDataDirectory(const char* path);
    static void setCdDirectory(const char* path);
    // Reads of these files (lower-case relative: host path) open there.
    static void setOverlay(const std::map<std::string, std::string>& files);
    static x86::reg32 remove(const char* filename);
    // Closes the read-only files kept open after their close.
    static void dropParked();
    // Opens a read-only data file on a worker thread and keeps it with the files kept open, so the game's own open of
    // it later costs nothing (free roam: a friend's car's files, before its load). Missing files are remembered too.
    static void prewarm(const char* guestPath);
    // Size and free space of the volume holding the data folder, in bytes. False if unknown.
    static bool diskSpace(x86::reg64* total, x86::reg64* free);
    // Guest path's host path, no trailing separator; optionally the overlay's.
    static std::string hostPath(const char* path, bool overlay = false);
    // False for a host path in the read-only CD folder (host build).
    static bool writable(const std::string& hostPath);
    // Logs one save-folder operation when save_log is on; a null path is always logged.
    static void logSave(const char* guestPath, const char* format, ...) __attribute__((format(printf, 2, 3)));
    // Save files committed (temporary file renamed over the target) so far.
    static unsigned saveCommits();
    // Applies the filter to reads of files opened later whose host path ends with the suffix (lower case).
    // Before guest code runs.
    static void setReadFilter(const char* pathSuffix, ReadFilter filter);
    // Asked at each open of a game file a mod pack changes (relative path, lower case): false reads the game's own.
    static void setSpliceGate(bool (*gate)(const char* relative));
    // Whether a mod pack is there for this game file (relative path, lower case) and fits it.
    static bool hasSplice(const char* relative);

    operator void*() { return reinterpret_cast<void*>(static_cast<intptr_t>(m_file)+1); }
private:
    void initReadFilter();

    int m_file;
    std::string m_filename;
    ReadFilter m_readFilter;
    bool m_readOnly = false;    // opened for reading only: a failed read opens it again (reopenAt)
    off_t m_position = 0;       // file position after the last seek or read of a read-only file
    bool m_seekPending = false; // read-only file: m_position not yet set on the host file
    bool m_parkable = false;    // read-only data file: kept open after close for the next open
    mutable bool m_sizeKnown = false;
    mutable x86::reg32 m_size = 0;

    bool reopenAt(off_t position);
    // lseek to position; a failed one of a read-only file opens it again there (reopenAt), with retries.
    bool seekTo(off_t position);
    static const int ReopenTries = 4;               // a failed read or seek: opened again up to this many times
    static const unsigned ReopenWaitUs = 2000;      // before each, this times the attempt number
    // A game file a mod pack changes (MODPACKS/<mod>/..., VINYLPACKS/...): its reads are the pack's.
    void attachSplice(const char* guestPath);
    x86::reg32 readSplice(void* buffer, x86::reg32 max, x86::reg32* totalRead);
    const Splice* m_splice = nullptr;

    std::string m_target;       // save file written through a temporary file: where it goes on close
    bool m_save = false;        // a file in the save folder
    bool m_dirty = false;       // written since the last fsync
    bool m_existed = false;
    int m_error = 0;
};

}

#endif
