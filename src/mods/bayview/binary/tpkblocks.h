// Nikki UG2 TPKBlock, Texture and TPKBlockManager for the Binary port: uncompressed texture packs, add_or_replace_texture.
#pragma once
#include "keys.h"
#include "manager.h"
#include <memory>

namespace ug2 { namespace bin {

class TPKBlocks : public Manager
{
public:
    struct Page
    {
        uint32_t u0 = 0, u1 = 0, v0 = 0, v1 = 0;  // float bits
        uint32_t flags = 0;
        std::string texture;
    };
    struct Anim
    {
        std::string name;
        uint32_t key = 0;
        uint8_t fps = 0, timeBase = 0;
        std::vector<std::string> frames;
    };
    struct Texture
    {
        std::string name;
        uint32_t key = 0, classKey = 0x001A93CF;
        int32_t unknown0 = 0, offset = 0, paletteOffset = 0, size = 0, paletteSize = 0, area = 0;
        int16_t width = 0, height = 0;
        uint8_t compression = 32, palComp = 0;
        int16_t numPalettes = 0;
        uint8_t mipmaps = 0, tileable = 0, biasLevel = 0, renderingOrder = 5, scrollType = 0, usedFlag = 0,
                alphaSort = 0, alphaUsage = 2;
        int8_t alphaBlend = 1;
        uint8_t flags = 0, mipmapBias = 0, padding = 0;
        int16_t scrollTimestep = 0, scrollSpeedS = 0, scrollSpeedT = 0, offsetS = 0, offsetT = 0, scaleS = 0, scaleT = 0;
        int32_t unknown[5] = {};
        int32_t comp1 = 1, comp2 = 5, comp3 = 6;
        Bytes data;  // palette, then image
    };
    struct Pack
    {
        std::string name;
        std::vector<Page> pages;
        std::vector<Anim> anims;
        std::vector<Texture> textures;
    };

    explicit TPKBlocks(Keys& keys) : m_keys(keys) {}
    const char* name() const override { return "TPKBlocks"; }
    bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) override;
    bool assemble(Writer& w, const std::string& mark, std::string* error) override;
    bool contains(const std::string& collection) const override { return find(collection) != nullptr; }

    std::vector<Pack>& packs() { return m_packs; }
    const Pack* find(const std::string& collection) const;
    Pack* find(const std::string& collection);
    // update_collection <pack> CollectionName <name>.
    bool rename(const std::string& collection, const std::string& name, std::string* error);
    // Endscript AddOrReplaceTextureCommand with the DDS file's bytes.
    bool addOrReplaceTexture(const std::string& collection, const std::string& key, const std::string& cname,
                             const Bytes& dds, std::string* error);

private:
    bool readPack(const Bytes& f, size_t start, Pack* p, std::string* error);
    bool writePack(Writer& w, Pack& p, const std::string& mark);
    Keys& m_keys;
    std::vector<Pack> m_packs;
};

std::unique_ptr<Manager> makeTPKBlocks(Keys& keys);

} }
