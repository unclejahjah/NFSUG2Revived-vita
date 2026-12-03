// Endscript (MaxHwoy, MIT) subset of the Binary port: Launch, EndScriptParser, EndScriptManager and the commands
// Bayview's Best 2.0.1 uses, over a Host that owns every file.
#pragma once
#include "keys.h"
#include <functional>
#include <string>
#include <vector>

namespace ug2 { namespace bin { namespace end {

// The files of a run; paths relative and '/' separated.
class Host
{
public:
    virtual ~Host() {}
    // Mod files, relative to the launch file's folder.
    virtual bool readMod(const std::string& path, Bytes* out, std::string* error) = 0;
    virtual bool modExists(const std::string& path) = 0;
    // Game files as the run has left them so far.
    virtual bool readGame(const std::string& path, Bytes* out, std::string* error) = 0;
    virtual bool gameExists(const std::string& path) = 0;
    virtual bool writeGame(const std::string& path, const Bytes& data, std::string* error) = 0;
    virtual bool copyToGame(const std::string& modPath, const std::string& gamePath, std::string* error) = 0;
    virtual void log(const std::string& line) = 0;
};

struct Link
{
    std::string loadType, pathType, file;
};

struct Launch
{
    std::string usage, game, directory, endscript;
    std::vector<std::string> files;
    std::vector<Link> links;
};

// Launch.Deserialize: "[VERSN1]", then JSON whose backslashes are literal.
bool parseLaunch(const std::string& text, Launch* out, std::string* error);
// CoreExtensions SmartSplitString: spaces outside quotes, quotes stripped.
std::vector<std::string> smartSplit(const std::string& line);
// A script path as a safe relative '/' path.
bool relativePath(const std::string& path, std::string* out);

struct Command
{
    std::string file;               // relative to the script folder, as the parser names it
    int line = 0;
    std::string text;
    std::vector<std::string> words;
};

// EndScriptParser.Read: script relative to the mod root, appends flattened.
bool parseScript(Host& host, const std::string& script, std::vector<Command>* out, std::string* error);

struct Options
{
    Keys* keys = nullptr;           // fresh, with its key list loaded; null: built-in keys only
    std::vector<std::string> skip;  // Launch files neither loaded nor saved, as written there
    std::function<int(const std::string& description, const std::vector<std::string>& options)> combobox;
    std::function<int(const std::string& description)> checkbox;  // 1 enabled, 0 disabled, -1 refused
    std::function<bool(const std::string& step, std::string* error)> check;  // before commands and saves; false fails
    std::function<void(float fraction, const std::string& text)> progress;
};

// Launch, load, script and Save; false at the first error.
bool run(Host& host, const std::string& launchFile, const Options& options, std::string* error);

// Nikki MemoryUnlock: FastUnlock's 16 bytes, LongUnlock's 366.
Bytes fastUnlock();
Bytes longUnlock();

}}}
