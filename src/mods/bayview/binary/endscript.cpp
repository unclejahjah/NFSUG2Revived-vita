// Endscript Core/Launch.cs, EndScriptParser.cs, EndScriptManager.cs, Profiles/BaseProfile.cs and Commands/*.cs.
#include "endscript.h"
#include "cartypeinfos.h"
#include "database.h"
#include "dbparts.h"
#include "fngroups.h"
#include "gcareer.h"
#include "materials.h"
#include "presetrides.h"
#include "slottypes.h"
#include "strblocks.h"
#include "suninfos.h"
#include "tpkblocks.h"
#include "tracks.h"
#include "acid.h"
#include <cstring>
#include <memory>

namespace ug2 { namespace bin { namespace end {

namespace {

std::string upper(std::string s)
{
    for (char& c : s)
        if (c >= 'a' && c <= 'z')
            c = char(c - 32);
    return s;
}

bool space(char c)
{
    const uint8_t u = uint8_t(c);
    return u == ' ' || (u >= 9 && u <= 13) || u == 0x85 || u == 0xA0;
}

std::string trim(const std::string& s)
{
    size_t a = 0, b = s.size();
    while (a < b && space(s[a]))
        ++a;
    while (b > a && space(s[b - 1]))
        --b;
    return s.substr(a, b - a);
}

bool startsWith(const std::string& s, const char* p)
{
    return s.compare(0, strlen(p), p) == 0;
}

// File.ReadAllText's UTF-8 decode as Nikki's byte-wide chars, BOM dropped.
std::string narrow(const Bytes& b)
{
    size_t at = b.size() >= 3 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF ? 3 : 0;
    return nikkiText(std::string(b.begin() + long(at), b.end()));
}

// File.ReadAllLines: \r\n, \n and \r end a line.
std::vector<std::string> lines(const std::string& text)
{
    std::vector<std::string> out;
    size_t at = 0;
    while (at < text.size())
    {
        size_t end = at;
        while (end < text.size() && text[end] != '\r' && text[end] != '\n')
            ++end;
        out.push_back(text.substr(at, end - at));
        at = end;
        if (at < text.size() && text[at] == '\r' && ++at < text.size() && text[at] == '\n')
            ++at;
        else if (at < text.size() && text[at] == '\n')
            ++at;
    }
    return out;
}

std::string join(const std::string& dir, const std::string& path)
{
    return dir.empty() ? path : dir + "/" + path;
}

std::string folderOf(const std::string& path)
{
    const size_t slash = path.rfind('/');
    return slash == std::string::npos ? std::string() : path.substr(0, slash);
}

// Minimal JSON reader for Launch: strings literal, comments skipped, trailing commas allowed.
struct Json
{
    const std::string& s;
    size_t at = 0;
    std::string error;

    void blank()
    {
        for (;;)
        {
            while (at < s.size() && space(s[at]))
                ++at;
            if (s.compare(at, 2, "//") == 0)
                while (at < s.size() && s[at] != '\n')
                    ++at;
            else if (s.compare(at, 2, "/*") == 0)
            {
                const size_t end = s.find("*/", at + 2);
                at = end == std::string::npos ? s.size() : end + 2;
            }
            else
                return;
        }
    }
    bool eat(char c)
    {
        blank();
        if (at < s.size() && s[at] == c)
        {
            ++at;
            return true;
        }
        return false;
    }
    bool text(std::string* out)
    {
        if (!eat('"'))
            return fail("a string");
        const size_t end = s.find('"', at);
        if (end == std::string::npos)
            return fail("the end of a string");
        *out = s.substr(at, end - at);
        at = end + 1;
        return true;
    }
    bool fail(const char* what)
    {
        if (error.empty())
            error = std::string("Launch: expected ") + what + " at offset " + std::to_string(at);
        return false;
    }
    template <typename F>
    bool list(char open, char close, F item)
    {
        if (!eat(open))
            return fail(open == '{' ? "an object" : "an array");
        for (;;)
        {
            if (eat(close))
                return true;
            if (!item())
                return false;
            if (eat(','))
                continue;
            if (eat(close))
                return true;
            return fail("',' or the end of a list");
        }
    }
    bool skipValue()
    {
        blank();
        if (at < s.size() && s[at] == '"')
        {
            std::string t;
            return text(&t);
        }
        if (at < s.size() && s[at] == '{')
            return list('{', '}', [&] { std::string k; return text(&k) && eat(':') ? skipValue() : fail("':'"); });
        if (at < s.size() && s[at] == '[')
            return list('[', ']', [&] { return skipValue(); });
        const size_t from = at;
        while (at < s.size() && !space(s[at]) && s[at] != ',' && s[at] != '}' && s[at] != ']')
            ++at;
        return at > from || fail("a value");
    }
};

class Run;

enum class Kind { Exec, Optional, End, If, Checkbox, Combobox };

struct Node
{
    Command cmd;
    Kind kind = Kind::Exec;
    std::vector<std::string> options;   // selectables: option names in Choice order
    std::vector<int> starts;
    int last = -1;
    std::string description;
};

const char* const Supported[] = {
    "unlock_memory", "speedreflect", "import", "move_file", "update_collection", "add_or_replace_texture",
    "copy_incareer", "add_incareer", "update_incareer", "new", "delete", "add_or_update_string",
};

// eCommandType names the port does not run.
const char* const Unsupported[] = {
    "add_collection", "add_string", "add_texture", "bind_textures", "copy_collection", "copy_texture", "create_file",
    "create_folder", "erase_file", "erase_folder", "import_all", "pack_stream", "remove_collection",
    "remove_incareer", "remove_string", "remove_texture", "replace_texture", "static", "stop_errors",
    "unpack_stream", "update_string", "update_texture", "version", "watermark",
};

bool known(const std::string& word, const char* const* list, size_t n)
{
    for (size_t i = 0; i < n; ++i)
        if (word == list[i])
            return true;
    return false;
}

bool importType(const std::string& s, ImportType* out)
{
    if (s == "negate")
        *out = ImportType::Negate;
    else if (s == "override")
        *out = ImportType::Override;
    else if (s == "synchronize")
        *out = ImportType::Synchronize;
    else
        return false;
    return true;
}

bool count(const Command& c, std::initializer_list<size_t> sizes, std::string* error)
{
    for (size_t n : sizes)
        if (c.words.size() == n)
            return true;
    *error = "Invalid number of arguments: " + std::to_string(c.words.size());
    return false;
}

// Each command's Prepare: argument counts and enums.
bool prepare(Node& n, std::string* error)
{
    const Command& c = n.cmd;
    const std::string& w = c.words[0];
    ImportType t;
    if (w == "end")
    {
        n.kind = Kind::End;
        return count(c, { 1 }, error);
    }
    if (w == "checkbox")
    {
        n.kind = Kind::Checkbox;
        n.options = { "disabled", "enabled" };
        n.last = 0;
        if (!count(c, { 2 }, error))
            return false;
        n.description = c.words[1];
    }
    else if (w == "combobox")
    {
        n.kind = Kind::Combobox;
        n.last = 0;
        if (c.words.size() < 4)
        {
            *error = "Expected at least 4 arguments, got " + std::to_string(c.words.size());
            return false;
        }
        n.options.assign(c.words.begin() + 1, c.words.end() - 1);
        n.description = c.words.back();
    }
    else if (w == "if")
    {
        n.kind = Kind::If;
        n.options = { "else", "do" };
        if (c.words.size() < 2)
        {
            *error = "Expected at least 2 tokens in an if-statement";
            return false;
        }
        const std::string& logic = c.words[1];
        if (logic == "collection_exists")
            return count(c, { 5 }, error);
        if (logic == "file_exists")
        {
            if (!count(c, { 4 }, error))
                return false;
            if (c.words[2] != "relative" && c.words[2] != "absolute")
            {
                *error = "Path type " + c.words[2] + " is an invalid type";
                return false;
            }
            return true;
        }
        return true;
    }
    else if (!known(w, Supported, sizeof Supported / sizeof *Supported))
    {
        if (!known(w, Unsupported, sizeof Unsupported / sizeof *Unsupported))
            n.kind = Kind::Optional;
        return true;
    }
    if (n.kind != Kind::Exec)
        return true;
    if (w == "unlock_memory" || w == "speedreflect" || w == "delete")
        return count(c, { 2 }, error);
    if (w == "new" || w == "import")
    {
        if (!count(c, { size_t(w == "new" ? 3 : 5) }, error))
            return false;
        if (!importType(c.words[1], &t))
        {
            *error = "Unable to recognize " + c.words[1] + " serialization type";
            return false;
        }
        return true;
    }
    if (w == "move_file")
    {
        if (!count(c, { 6 }, error))
            return false;
        if (!importType(c.words[1], &t))
        {
            *error = "Unable to recognize " + c.words[1] + " serialization type";
            return false;
        }
        for (int i : { 2, 3 })
            if (c.words[size_t(i)] != "relative" && c.words[size_t(i)] != "absolute")
            {
                *error = "Path type " + c.words[size_t(i)] + " is an invalid type";
                return false;
            }
        return true;
    }
    if (w == "update_collection" || w == "update_incareer")
        return w == "update_collection" ? count(c, { 6, 8 }, error) : count(c, { 8, 10 }, error);
    if (w == "add_incareer")
        return count(c, { 6 }, error);
    return count(c, { 7 }, error);
}

struct Sdb
{
    std::string name;                   // SynchronizedDatabase.Filename: upper case, as the scripts name it
    std::string path;                   // the game file
    std::unique_ptr<Database> db;
};

// Datamap.Tracks DriftType == DOWNHILL; an id's first track wins.
std::function<bool(uint16_t)> downhillOf(const Database* db)
{
    auto table = std::make_shared<std::vector<std::pair<uint16_t, int32_t>>>();
    auto done = std::make_shared<bool>(false);
    return [db, table, done](uint16_t id) {
        if (!*done)
        {
            *done = true;
            const Bytes& f = db->file();
            for (size_t at : blockOffsets(f, TracksId))
            {
                uint32_t size;
                memcpy(&size, &f[at + 4], 4);
                for (size_t r = at + 8; r + 0x128 <= at + 8 + size && r + 0x128 <= f.size(); r += 0x128)
                {
                    uint16_t track;
                    int32_t drift;
                    memcpy(&track, &f[r + 0x8A], 2);
                    memcpy(&drift, &f[r + 0x80], 4);
                    bool seen = false;
                    for (auto& t : *table)
                        seen = seen || t.first == track;
                    if (!seen)
                        table->emplace_back(track, drift);
                }
            }
        }
        for (auto& t : *table)
            if (t.first == id)
                return t.second == 1;
        return false;
    };
}

Registry ug2Registry()
{
    Registry r;
    r.add("STRBlocks", makeSTRBlocks);
    r.add("Materials", [](Keys& k) { return makeMaterials(&k); });
    r.add("TPKBlocks", makeTPKBlocks);
    r.add("CarTypeInfos", [](Keys& k) { return makeCarTypeInfos(&k); });
    r.add("SlotTypes", [](Keys& k) { return std::unique_ptr<Manager>(makeSlotTypes(&k).release()); });
    r.add("DBModelParts", [](Keys& k) { return makeDBModelParts(&k); });
    r.add("Tracks", [](Keys& k) { return makeTracks(&k); });
    r.add("SunInfos", [](Keys& k) { return makeSunInfos(&k); });
    r.add("AcidEmitters", [](Keys& k) { return makeAcidEmitters(&k); });
    r.add("AcidEffects", [](Keys& k) { return makeAcidEffects(&k); });
    r.add("GCareers", [](Keys& k) { return std::unique_ptr<Manager>(makeGCareers(&k).release()); });
    r.add("PresetRides", [](Keys& k) { return std::unique_ptr<Manager>(makePresetRides(&k).release()); });
    r.add("FNGroups", makeFNGroups);
    return r;
}

class Run
{
public:
    Run(Host& host, const Options& options, Keys& keys) : m_host(host), m_options(options), m_keys(keys),
        m_registry(ug2Registry()) {}

    bool launch(const std::string& launchFile, std::string* error);
    bool script(std::string* error);
    bool save(std::string* error);

private:
    Sdb* find(const std::string& name);
    std::unique_ptr<Database> database();
    bool loadFile(Sdb& s, std::string* error);
    bool saveFile(Sdb& s, std::string* error);
    Manager* manager(const std::string& file, const std::string& name, std::string* error);
    Manager* collection(const std::string& file, const std::string& name, const std::string& cname, std::string* error);
    int evaluate(const Node& n, std::string* error);
    bool execute(const Node& n, std::string* error);
    bool gamePath(const std::string& path, std::string* out, std::string* error);
    bool modPath(const std::string& path, std::string* out, std::string* error);
    void progress(float f, const std::string& text)
    {
        if (m_options.progress)
            m_options.progress(f, text);
    }

    Host& m_host;
    const Options& m_options;
    Keys& m_keys;
    Registry m_registry;
    Launch m_launch;
    std::string m_root;                 // the launch file's folder: mod paths are relative to it
    std::string m_dir;                  // the main endscript's folder, relative to m_root
    std::vector<Node> m_nodes;
    std::vector<Sdb> m_profile;
};

Sdb* Run::find(const std::string& name)
{
    for (Sdb& s : m_profile)
        if (s.name == upper(name))
            return &s;
    return nullptr;
}

std::unique_ptr<Database> Run::database()
{
    std::unique_ptr<Database> db(new Database(m_keys, m_registry));
    static_cast<GCareers*>(db->manager("GCareers"))->setDownhill(downhillOf(db.get()));
    return db;
}

bool Run::gamePath(const std::string& path, std::string* out, std::string* error)
{
    if (relativePath(path, out))
        return true;
    *error = "Unsafe game path " + path;
    return false;
}

bool Run::modPath(const std::string& path, std::string* out, std::string* error)
{
    std::string rel;
    if (!relativePath(path, &rel))
    {
        *error = "Unsafe mod path " + path;
        return false;
    }
    *out = join(m_dir, rel);
    return true;
}

bool Run::loadFile(Sdb& s, std::string* error)
{
    Bytes data;
    std::string why;
    if (!m_host.readGame(s.path, &data, &why) || !s.db->load(data, &why))
    {
        *error = "Error when loading file " + s.name + " -> " + why;
        return false;
    }
    return true;
}

bool Run::saveFile(Sdb& s, std::string* error)
{
    std::string why;
    if (m_options.check && !m_options.check("save " + s.path, &why))
    {
        *error = "Error when saving file " + s.name + " -> " + why;
        return false;
    }
    Bytes out;
    if (!s.db->save(&out, &why) || !m_host.writeGame(s.path, out, &why))
    {
        *error = "Error when saving file " + s.name + " -> " + why;
        return false;
    }
    return true;
}

bool Run::launch(const std::string& launchFile, std::string* error)
{
    Bytes raw;
    std::string why;
    if (!m_host.readMod(launchFile, &raw, &why) || !parseLaunch(narrow(raw), &m_launch, &why))
    {
        *error = launchFile + ": " + why;
        return false;
    }
    if (m_launch.game != "Underground2")
    {
        *error = launchFile + ": game " + m_launch.game + " is not supported";
        return false;
    }
    m_root = folderOf(launchFile);
    std::string script;
    if (!relativePath(m_launch.endscript, &script))
    {
        *error = "Unsafe endscript path " + m_launch.endscript;
        return false;
    }
    m_dir = folderOf(join(m_root, script));
    std::vector<Command> commands;
    if (!parseScript(m_host, join(m_root, script), &commands, error))
        return false;
    for (Command& c : commands)
    {
        Node n;
        n.cmd = std::move(c);
        if (!prepare(n, &why))
        {
            *error = n.cmd.file + ":" + std::to_string(n.cmd.line) + " [" + n.cmd.text + "]: " + why;
            return false;
        }
        m_nodes.push_back(std::move(n));
    }
    std::vector<int> jump;
    for (size_t i = 0; i < m_nodes.size(); ++i)
    {
        Node& n = m_nodes[i];
        const bool select = n.kind == Kind::If || n.kind == Kind::Checkbox || n.kind == Kind::Combobox;
        if (select)
            n.starts.assign(n.options.size(), -1);
        if (select)
            jump.push_back(int(i));
        else if (n.kind == Kind::Optional || n.kind == Kind::End)
        {
            if (jump.empty())
            {
                *error = "Unable to correctly pass and chase the commands passed. Please check your script";
                return false;
            }
            Node& peek = m_nodes[size_t(jump.back())];
            if (n.kind == Kind::End)
            {
                peek.last = int(i);
                jump.pop_back();
            }
            else
                for (size_t o = 0; o < peek.options.size(); ++o)
                    if (peek.options[o] == n.cmd.words[0])
                    {
                        peek.starts[o] = int(i);
                        break;
                    }
        }
    }
    if (!jump.empty())
    {
        const Command& c = m_nodes[size_t(jump.back())].cmd;
        *error = c.file + ":" + std::to_string(c.line) + " [" + c.text + "]: Closing 'end' command was never found";
        return false;
    }

    for (const Link& link : m_launch.links)
    {
        if (link.loadType == "Attributes" || link.loadType == "FeAttrib" || link.loadType == "VltKeys")
            continue;
        std::string path;
        const bool relative = link.pathType == "Relative";
        if (!relativePath(link.file, &path))
        {
            *error = "Unsafe link path " + link.file;
            return false;
        }
        if (relative)
            path = join(m_root, path);
        Bytes data;
        if (!(relative ? m_host.modExists(path) : m_host.gameExists(path)))
            continue;
        if (!(relative ? m_host.readMod(path, &data, &why) : m_host.readGame(path, &data, &why)))
        {
            *error = "Link " + link.file + ": " + why;
            return false;
        }
        if (link.loadType == "Labels")
        {
            if (!loadLangLabels(data, m_keys, &why))
            {
                *error = "Link " + link.file + ": " + why;
                return false;
            }
        }
        else if (link.loadType == "BinKeys")
            m_keys.load(data);
        else
        {
            *error = "Invalid loading type named " + link.loadType;
            return false;
        }
    }
    std::vector<std::string> files;
    for (const std::string& f : m_launch.files)
    {
        bool skipped = false;
        for (const std::string& s : m_options.skip)
            skipped = skipped || upper(s) == upper(f);
        if (skipped)
        {
            m_host.log("endscript: " + f + " is neither loaded nor saved (port deviation)");
            continue;
        }
        std::string path;
        if (!gamePath(f, &path, error))
            return false;
        if (!m_host.gameExists(path))
        {
            *error = "File with path " + f + " could not be found";
            return false;
        }
        files.push_back(f);
    }
    for (size_t i = 0; i < files.size(); ++i)
    {
        progress(0.3f * float(i) / float(files.size()), "Loading " + files[i]);
        if (find(files[i]))
        {
            *error = "File " + files[i] + " is loaded twice";
            return false;
        }
        Sdb s;
        s.name = upper(files[i]);
        gamePath(files[i], &s.path, error);
        s.db = database();
        if (!loadFile(s, error))
            return false;
        m_profile.push_back(std::move(s));
    }
    return true;
}

Manager* Run::manager(const std::string& file, const std::string& name, std::string* error)
{
    Sdb* s = find(file);
    if (!s)
    {
        *error = "File " + file + " was never loaded";
        return nullptr;
    }
    Manager* m = nullptr;
    if (name == "SlotOverrides")
    {
        if (Manager* slots = s->db->manager("SlotTypes"))
            m = &static_cast<SlotTypes*>(slots)->overrides();
    }
    else
        m = s->db->manager(name);
    if (!m)
        *error = "Manager named " + name + " does not exist";
    return m;
}

Manager* Run::collection(const std::string& file, const std::string& name, const std::string& cname,
                         std::string* error)
{
    Manager* m = manager(file, name, error);
    if (m && !m->contains(cname))
    {
        *error = "Collection named " + cname + " does not exist";
        return nullptr;
    }
    return m;
}

int Run::evaluate(const Node& n, std::string* error)
{
    const std::vector<std::string>& w = n.cmd.words;
    std::string why, path;
    if (w[1] == "collection_exists")
        return collection(upper(w[2]), w[3], w[4], &why) != nullptr;
    if (w[1] != "file_exists")
    {
        *error = "Logical check " + w[1] + " is not supported by the port";
        return -1;
    }
    if (w[2] == "relative")
        return modPath(w[3], &path, &why) && m_host.modExists(path);
    return gamePath(w[3], &path, &why) && m_host.gameExists(path);
}

bool Run::execute(const Node& n, std::string* error)
{
    const std::vector<std::string>& w = n.cmd.words;
    const std::string& verb = w[0];
    std::string path, from, to;
    if (n.kind == Kind::Optional)
    {
        *error = "Command " + verb + " cannot be recognized";
        return false;
    }
    if (verb == "unlock_memory")
    {
        std::vector<std::pair<std::string, bool>> targets;
        if (upper(w[1]) == "ALL")
            targets = { { "GLOBAL/CARHEADERSMEMORYFILE.BIN", false }, { "GLOBAL/FRONTENDMEMORYFILE.BIN", false },
                        { "GLOBAL/INGAMEMEMORYFILE.BIN", false }, { "GLOBAL/PERMANENTMEMORYFILE.BIN", false },
                        { "GLOBAL/GLOBALMEMORYFILE.BIN", true } };
        else
        {
            if (!gamePath(w[1], &path, error))
                return false;
            targets = { { path, upper(path) == "GLOBAL/GLOBALMEMORYFILE.BIN" } };
        }
        for (auto& t : targets)
            if (m_host.gameExists(t.first) && !m_host.writeGame(t.first, t.second ? longUnlock() : fastUnlock(), error))
                return false;
        return true;
    }
    if (verb == "speedreflect")
    {
        // Binary 2.8.3 speedreflect: deviation: writes nothing (a Windows ASI; nothing of it reaches Bayview's data)
        m_host.log("endscript: speedreflect " + w[1] + " skipped: SpeedReflect.asi is a Windows ASI (port deviation)");
        return true;
    }
    if (verb == "import")
    {
        ImportType type;
        importType(w[1], &type);
        Manager* m = manager(upper(w[2]), w[3], error);
        if (!m || !modPath(w[4], &path, error))
            return false;
        Bytes data;
        if (!m_host.modExists(path) || !m_host.readMod(path, &data, error))
        {
            *error = "File with path " + w[4] + " does not exist";
            return false;
        }
        return m->import(type, data, error);
    }
    if (verb == "move_file")
    {
        ImportType type;
        importType(w[1], &type);
        if (w[2] != "relative" || w[3] != "absolute")
        {
            *error = "move_file " + w[2] + " " + w[3] + " is not supported by the port";
            return false;
        }
        if (!modPath(w[4], &from, error) || !gamePath(w[5], &to, error))
            return false;
        if (!m_host.modExists(from))
        {
            *error = "File with path " + w[4] + " does not exist";
            return false;
        }
        if (type == ImportType::Negate && m_host.gameExists(to))
            return true;
        return m_host.copyToGame(from, to, error);
    }
    if (verb == "update_collection")
    {
        Manager* m = collection(upper(w[1]), w[2], w[3], error);
        if (!m)
            return false;
        if (w.size() != 6 || w[2] != "TPKBlocks" || w[4] != "CollectionName")
        {
            *error = "update_collection of " + w[2] + (w.size() == 6 ? " " + w[4] : " subparts") +
                     " is not supported by the port";
            return false;
        }
        return static_cast<TPKBlocks*>(m)->rename(w[3], w[5], error);
    }
    if (verb == "add_or_replace_texture")
    {
        Manager* m = collection(upper(w[1]), w[2], w[3], error);
        if (!m)
            return false;
        if (w[2] != "TPKBlocks")
        {
            *error = "Object " + w[3] + " is not a TPKBlock";
            return false;
        }
        Bytes dds;
        if (!modPath(w[6], &path, error))
            return false;
        if (!m_host.modExists(path) || !m_host.readMod(path, &dds, error))
        {
            *error = "File with path " + w[6] + " does not exist";
            return false;
        }
        return static_cast<TPKBlocks*>(m)->addOrReplaceTexture(w[3], w[4], w[5], dds, error);
    }
    if (verb == "copy_incareer" || verb == "add_incareer" || verb == "update_incareer")
    {
        Manager* m = collection(upper(w[1]), w[2], w[3], error);
        if (!m)
            return false;
        if (w[2] != "GCareers")
        {
            *error = "Object " + w[3] + " is not a GCareer";
            return false;
        }
        GCareers* g = static_cast<GCareers*>(m);
        if (verb == "copy_incareer")
            return g->copy(w[3], w[4], w[5], w[6], error);
        if (verb == "add_incareer")
            return g->add(w[3], w[4], w[5], error);
        if (w.size() != 8)
        {
            *error = "update_incareer of subparts is not supported by the port";
            return false;
        }
        return g->update(w[3], w[4], w[5], w[6], w[7], error);
    }
    if (verb == "new")
    {
        ImportType type;
        importType(w[1], &type);
        const std::string name = upper(w[2]);
        if (find(name))
        {
            *error = "File " + name + " is already loaded";
            return false;
        }
        Sdb s;
        s.name = name;
        if (!gamePath(name, &s.path, error))
            return false;
        s.db = database();
        const bool exists = m_host.gameExists(s.path);
        if (type == ImportType::Negate && exists)
        {
            if (!loadFile(s, error))
                return false;
        }
        else if (!(type == ImportType::Synchronize && exists) && !m_host.writeGame(s.path, Bytes(), error))
            return false;
        m_profile.push_back(std::move(s));
        return true;
    }
    if (verb == "delete")
    {
        const std::string name = upper(w[1]);
        for (size_t i = 0; i < m_profile.size(); ++i)
            if (m_profile[i].name == name)
            {
                if (!saveFile(m_profile[i], error))
                    return false;
                m_profile.erase(m_profile.begin() + long(i));
                return true;
            }
        *error = "File named " + name + " was never loaded";
        return false;
    }
    if (verb == "add_or_update_string")
    {
        Manager* m = collection(upper(w[1]), w[2], w[3], error);
        if (!m)
            return false;
        if (w[2] != "STRBlocks")
        {
            *error = "Object " + w[3] + " is not a STRBlock";
            return false;
        }
        return static_cast<STRBlocks*>(m)->addOrUpdateString(w[3], w[4], w[5], w[6], error);
    }
    *error = "Command " + verb + " is not supported by the port";
    return false;
}

bool Run::script(std::string* error)
{
    std::vector<int> stack;
    size_t index = 0;
    const size_t total = m_nodes.size();
    while (index < total)
    {
        Node& n = m_nodes[index];
        std::string why;
        const std::string where = n.cmd.file + ":" + std::to_string(n.cmd.line) + " [" + n.cmd.text + "]: ";
        progress(0.3f + 0.55f * float(index) / float(total ? total : 1), n.cmd.text);
        if (n.kind == Kind::End)
        {
            if (stack.empty())
            {
                *error = where + "Unexpected 'end' command";
                return false;
            }
            stack.pop_back();
        }
        else if (n.kind == Kind::If || n.kind == Kind::Checkbox || n.kind == Kind::Combobox)
        {
            int choice = 0;
            if (n.kind == Kind::If)
            {
                if ((choice = evaluate(n, &why)) < 0)
                {
                    *error = where + why;
                    return false;
                }
            }
            else if (n.kind == Kind::Checkbox)
                choice = m_options.checkbox ? m_options.checkbox(n.description) : -1;
            else
                choice = m_options.combobox ? m_options.combobox(n.description, n.options) : -1;
            if (n.kind != Kind::If && (choice < 0 || size_t(choice) >= n.options.size()))
            {
                *error = where + "no answer for '" + n.description + "'";
                return false;
            }
            stack.push_back(int(index));
            const int start = n.starts[size_t(choice)];
            if (start == -1)
            {
                *error = where + "Missing optional command '" + n.options[size_t(choice)] + "'";
                return false;
            }
            index = size_t(start);
        }
        else if (!stack.empty() && n.kind == Kind::Optional &&
                 [&] {
                     const Node& peek = m_nodes[size_t(stack.back())];
                     for (const std::string& o : peek.options)
                         if (o == n.cmd.words[0])
                             return true;
                     return false;
                 }())
        {
            index = size_t(m_nodes[size_t(stack.back())].last);
            stack.pop_back();
        }
        else
        {
            if (m_options.check && !m_options.check(n.cmd.text, &why))
            {
                *error = where + why;
                return false;
            }
            // Binary 2.8.3 EndScriptManager: deviation: an error fails the run (Binary records it, saves anyway)
            if (!execute(n, &why))
            {
                *error = where + why;
                return false;
            }
        }
        ++index;
    }
    return true;
}

bool Run::save(std::string* error)
{
    for (size_t i = 0; i < m_profile.size(); ++i)
    {
        progress(0.85f + 0.15f * float(i) / float(m_profile.size()), "Saving " + m_profile[i].name);
        if (!saveFile(m_profile[i], error))
            return false;
    }
    progress(1.0f, std::string());
    return true;
}

}

bool relativePath(const std::string& path, std::string* out)
{
    std::string p = path;
    for (char& c : p)
        if (c == '\\')
            c = '/';
    if (p.empty() || p[0] == '/' || p.find(':') != std::string::npos)
        return false;
    size_t start = 0;
    while (start <= p.size())
    {
        size_t end = p.find('/', start);
        if (end == std::string::npos)
            end = p.size();
        const std::string part = p.substr(start, end - start);
        if (part.empty() || part == "." || part == "..")
            return false;
        start = end + 1;
    }
    *out = p;
    return true;
}

std::vector<std::string> smartSplit(const std::string& line)
{
    std::vector<std::string> out;
    size_t quotes = 0;
    for (char c : line)
        quotes += c == '"';
    if (trim(line).empty())
        return out;
    std::string piece;
    size_t before = 0;
    auto flush = [&] {
        if (piece.empty())
            return;
        if (piece.size() >= 2 && piece.front() == '"' && piece.back() == '"')
            out.push_back(piece.substr(1, piece.size() - 2));
        else if (piece.size() == 1 && piece[0] == '"')
            out.push_back(std::string());
        else
            out.push_back(piece);
        piece.clear();
    };
    for (char c : line)
    {
        if (c == ' ' && before % 2 == 0 && (quotes - before) % 2 == 0)
            flush();
        else
            piece.push_back(c);
        before += c == '"';
    }
    flush();
    return out;
}

bool parseLaunch(const std::string& text, Launch* out, std::string* error)
{
    if (!startsWith(text, "[VERSN1]"))
    {
        *error = "Launch file is not [VERSN1]";
        return false;
    }
    const std::string body = text.substr(8);
    Json j{ body, 0, std::string() };
    Launch l;
    l.usage = "User";
    l.game = "None";
    const bool ok = j.list('{', '}', [&] {
        std::string key;
        if (!j.text(&key) || !j.eat(':'))
            return j.fail("a key and ':'");
        auto strings = [&](std::vector<std::string>* v) {
            return j.list('[', ']', [&] { std::string s; return j.text(&s) && (v->push_back(s), true); });
        };
        if (key == "Usage")
            return j.text(&l.usage);
        if (key == "Game")
            return j.text(&l.game);
        if (key == "Directory")
            return j.text(&l.directory);
        if (key == "Endscript")
            return j.text(&l.endscript);
        if (key == "Files")
            return strings(&l.files);
        if (key == "Links")
            return j.list('[', ']', [&] {
                Link link;
                const bool good = j.list('{', '}', [&] {
                    std::string k, v;
                    if (!j.text(&k) || !j.eat(':') || !j.text(&v))
                        return j.fail("a link field");
                    if (k == "LoadType")
                        link.loadType = v;
                    else if (k == "PathType")
                        link.pathType = v;
                    else if (k == "File")
                        link.file = v;
                    return true;
                });
                l.links.push_back(link);
                return good;
            });
        return j.skipValue();
    });
    if (!ok)
    {
        *error = j.error;
        return false;
    }
    *out = l;
    return true;
}

namespace {

bool readScript(Host& host, const std::string& dir, const std::string& path, int depth, std::vector<Command>* out,
                std::string* error)
{
    if (depth > 16)
    {
        *error = path + ": appends nest too deep";
        return false;
    }
    Bytes raw;
    std::string why;
    if (!host.modExists(path) || !host.readMod(path, &raw, &why))
    {
        *error = "File with path " + path + " does not exist";
        return false;
    }
    const std::vector<std::string> all = lines(narrow(raw));
    if (all.empty() || all[0] != "[VERSN2]")
    {
        *error = path + (!all.empty() && all[0] == "[VERSN3]" ? ": [VERSN3] scripts are not supported by the port"
                                                              : ": the script is not [VERSN2]");
        return false;
    }
    std::string relative = path.substr(dir.empty() ? 0 : dir.size() + 1);
    for (char& c : relative)
        if (c == '/')
            c = '\\';
    for (size_t i = 1; i < all.size(); ++i)
    {
        const std::string line = trim(all[i]);
        if (line.empty() || startsWith(line, "//") || startsWith(line, "#") || startsWith(line, "{") ||
            startsWith(line, "}"))
            continue;
        Command c;
        c.file = relative;
        c.line = int(i + 1);
        c.text = line;
        c.words = smartSplit(line);
        if (c.words.empty())
            continue;
        if (c.words[0] == "append")
        {
            std::string next;
            if (c.words.size() != 2)
            {
                *error = relative + ":" + std::to_string(c.line) + ": Invalid number of arguments: " +
                         std::to_string(c.words.size());
                return false;
            }
            if (!relativePath(c.words[1], &next))
            {
                *error = relative + ":" + std::to_string(c.line) + ": Unsafe path " + c.words[1];
                return false;
            }
            if (!readScript(host, dir, join(dir, next), depth + 1, out, error))
                return false;
            continue;
        }
        out->push_back(std::move(c));
    }
    return true;
}

}

bool parseScript(Host& host, const std::string& script, std::vector<Command>* out, std::string* error)
{
    out->clear();
    return readScript(host, folderOf(script), script, 0, out, error);
}

bool run(Host& host, const std::string& launchFile, const Options& options, std::string* error)
{
    error->clear();
    Keys own;
    Run r(host, options, options.keys ? *options.keys : own);
    return r.launch(launchFile, error) && r.script(error) && r.save(error);
}

Bytes fastUnlock()
{
    Writer w;
    for (uint32_t v : { 0u, 0u, 0x53219999u, 0u })
        w.u32(v);
    return std::move(w.out());
}

Bytes longUnlock()
{
    static const uint32_t Words[] = {
        0x00000000, 0x00000000, 0x53219999, 0x00000001, 0x97E7DAA1, 0x00000024, 0x0000014A, 0x0000014A,
        0x0000016E, 0x0A0D2F2F, 0x42202F2F, 0x646C6975, 0x73726556, 0x2E6E6F69, 0x206F6F6D, 0x6547202D,
        0x6172656E, 0x20646574, 0x6D6F7266, 0x6B614D20, 0x6C696665, 0x70632E65, 0x2F0A0D70, 0x0D0A0D2F,
        0x63614D0A, 0x656E6968, 0x0909093A, 0x31442209, 0x35353130, 0x09223637, 0x202F2F09, 0x656D614E,
        0x20666F20, 0x706D6F63, 0x72657475, 0x61687420, 0x75622074, 0x20746C69, 0x73696874, 0x72657620,
        0x6E6F6973, 0x68430A0D, 0x65676E61, 0x7473696C, 0x656D614E, 0x0909093A, 0x6B6E5522, 0x6E776F6E,
        0x2F090922, 0x6550202F, 0x726F6672, 0x63206563, 0x676E6168, 0x73696C65, 0x65722074, 0x65697274,
        0x20646576, 0x68746977, 0x34702720, 0x61686320, 0x7365676E, 0x430A0D27, 0x676E6168, 0x73696C65,
        0x6D754E74, 0x3A726562, 0x09300909, 0x2F2F0909, 0x61684320, 0x6C65676E, 0x20747369, 0x78652023,
        0x63617274, 0x20646574, 0x6D6F7266, 0x6F626120, 0x73206576, 0x6E697274, 0x420A0D67, 0x646C6975,
        0x73726556, 0x4E6E6F69, 0x3A656D61, 0x22220909, 0x75420A0D, 0x56646C69, 0x69737265, 0x75466E6F,
        0x614E6C6C, 0x093A656D, 0x0A0D2222,
    };
    Writer w;
    for (uint32_t v : Words)
        w.u32(v);
    w.u16(0x0A0D);
    return std::move(w.out());
}

}}}
