// A Nikki manager (Core/Manager.cs) for the Binary port: the chunks it owns, read from and written into whole files.
#pragma once
#include "bytes.h"
#include <string>
#include <vector>

namespace ug2 { namespace bin {

enum class ImportType { Negate, Override, Synchronize };

class Manager
{
public:
    virtual ~Manager() {}
    // Nikki manager name, as endscripts write it ("CarTypeInfos").
    virtual const char* name() const = 0;
    // Nikki Disassemble: the unpacked file and this manager's block offsets.
    virtual bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) = 0;
    // Nikki Assemble into the file writer (absolute positions).
    virtual bool assemble(Writer& w, const std::string& mark, std::string* error) = 0;
    // Nikki Import of a serialized collection file.
    virtual bool import(ImportType, const Bytes&, std::string* error) { *error = std::string(name()) + ": import not supported"; return false; }
    virtual bool contains(const std::string& collection) const = 0;
};

} }
