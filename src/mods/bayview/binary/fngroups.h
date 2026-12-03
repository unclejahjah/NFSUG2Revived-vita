// Nikki UG2 FNGroup and FNGroupManager for the Binary port: FEng packages, unpacked and written as FEngFiles blocks.
#pragma once
#include "keys.h"
#include "manager.h"
#include <memory>

namespace ug2 { namespace bin {

class FNGroups : public Manager
{
public:
    struct Group
    {
        std::string name;
        Bytes data;  // unpacked package
    };

    FNGroups() {}
    const char* name() const override { return "FNGroups"; }
    bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) override;
    bool assemble(Writer& w, const std::string& mark, std::string* error) override;
    bool contains(const std::string& collection) const override;
    const std::vector<Group>& groups() const { return m_groups; }

private:
    std::vector<Group> m_groups;
};

std::unique_ptr<Manager> makeFNGroups(Keys& keys);

} }
