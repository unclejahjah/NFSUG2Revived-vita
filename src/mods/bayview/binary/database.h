// Nikki UG2 Datamap, DatabaseLoader and DatabaseSaver: one game file's managers, loaded from and saved to bytes.
#pragma once
#include "keys.h"
#include "manager.h"
#include <functional>
#include <memory>

namespace ug2 { namespace bin {

using Factory = std::function<std::unique_ptr<Manager>(Keys&)>;

// Manager factories by Nikki name ("STRBlocks").
class Registry
{
public:
    void add(const std::string& name, Factory make);
    const Factory* find(const std::string& name) const;

private:
    std::vector<std::pair<std::string, Factory>> m_list;
};

class Database
{
public:
    // The 13 UG2 managers in DatabaseSaver order.
    static const char* const Names[13];

    Database(Keys& keys, const Registry& registry);
    // Nikki Load: the file's bytes, JDLZ/RAWW/HUFF packed or not.
    bool load(const Bytes& file, std::string* error);
    // Nikki Save: the unpacked bytes Binary writes back.
    bool save(Bytes* out, std::string* error);
    Manager* manager(const std::string& name) const;
    Keys& keys() { return m_keys; }
    // The unpacked bytes load read.
    const Bytes& file() const { return m_file; }

    std::string watermark = "Binary by MaxHwoy | Automated";  // Options.Watermark of the reference run

private:
    Keys& m_keys;
    std::vector<std::pair<std::string, std::unique_ptr<Manager>>> m_managers;
    Bytes m_file;
};

// Offsets of the top-level blocks with this id.
std::vector<size_t> blockOffsets(const Bytes& file, uint32_t id);

// A test manager that writes fixed bytes in place of a real one.
class StandIn : public Manager
{
public:
    StandIn(const std::string& name, Bytes bytes) : m_name(name), m_bytes(std::move(bytes)) {}
    const char* name() const override { return m_name.c_str(); }
    bool disassemble(const Bytes&, const std::vector<size_t>&, std::string*) override { return true; }
    bool assemble(Writer& w, const std::string&, std::string*) override { w.bytes(m_bytes); return true; }
    bool contains(const std::string&) const override { return false; }

private:
    std::string m_name;
    Bytes m_bytes;
};

} }
