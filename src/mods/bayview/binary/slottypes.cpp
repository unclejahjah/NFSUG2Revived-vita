// Nikki UG2 SlotTypeManager.cs, SlotOverrideManager.cs, Class/SlotType.cs, Class/SlotOverride.cs and the loader's anim hookup.
#include "slottypes.h"
#include "padding.h"
#include "serialized.h"

namespace ug2 { namespace bin {

namespace {

const char* const SlotNames[] = {
    "BASE", "FRONT_BUMPER", "REAR_BUMPER", "LEFT_SIDE_MIRROR", "RIGHT_SIDE_MIRROR", "BODY", "WIDE_BODY", "ROOF",
    "TOP", "HOOD", "TRUNK", "SKIRT", "SPOILER", "ENGINE", "HEADLIGHT", "BRAKELIGHT", "EXHAUST", "DOOR_LEFT",
    "DOOR_RIGHT", "DOOR_PANEL_LEFT", "DOOR_PANEL_RIGHT", "DOOR_SILL_LEFT", "DOOR_SILL_RIGHT", "FENDER", "QUARTER",
    "HOOD_UNDER", "TRUNK_UNDER", "FRONT_BRAKE", "REAR_BRAKE", "FRONT_WHEEL", "REAR_WHEEL", "SPINNER", "WING_MIRROR",
    "LICENSE_PLATE", "TRUNK_AUDIO", "TRUNK_AUDIO_COMP_0", "TRUNK_AUDIO_COMP_1", "TRUNK_AUDIO_COMP_2",
    "TRUNK_AUDIO_COMP_3", "TRUNK_AUDIO_COMP_4", "TRUNK_AUDIO_COMP_5", "TRUNK_AUDIO_COMP_6", "TRUNK_AUDIO_COMP_7",
    "TRUNK_AUDIO_COMP_8", "TRUNK_AUDIO_COMP_9", "TRUNK_AUDIO_COMP_10", "TRUNK_AUDIO_COMP_11", "DAMAGE_FRONT",
    "DAMAGE_REAR", "DAMAGE_LEFT", "DAMAGE_RIGHT", "DAMAGE_TOP", "DECAL_HOOD", "DECAL_FRONT_WINDOW",
    "DECAL_REAR_WINDOW", "DECAL_LEFT_DOOR", "DECAL_RIGHT_DOOR", "DECAL_LEFT_QUARTER", "DECAL_RIGHT_QUARTER",
    "WIDEBODY_DECAL_LEFT_DOOR", "WIDEBODY_DECAL_RIGHT_DOOR", "WIDEBODY_DECAL_LEFT_QUARTER",
    "WIDEBODY_DECAL_RIGHT_QUARTER", "BASE_PAINT", "VINYL_LAYER0", "VINYL_LAYER1", "VINYL_LAYER2", "VINYL_LAYER3",
    "PAINT_ENGINE", "PAINT_SPOILER", "PAINT_BRAKE", "PAINT_EXHAUST", "PAINT_AUDIO", "PAINT_RIM", "PAINT_SPINNER",
    "PAINT_ROOF", "PAINT_MIRROR", "VINYL_COLOUR0_0", "VINYL_COLOUR0_1", "VINYL_COLOUR0_2", "VINYL_COLOUR0_3",
    "VINYL_COLOUR1_0", "VINYL_COLOUR1_1", "VINYL_COLOUR1_2", "VINYL_COLOUR1_3", "VINYL_COLOUR2_0", "VINYL_COLOUR2_1",
    "VINYL_COLOUR2_2", "VINYL_COLOUR2_3", "VINYL_COLOUR3_0", "VINYL_COLOUR3_1", "VINYL_COLOUR3_2", "VINYL_COLOUR3_3",
    "KIT_CARBON", "HOOD_CARBON", "DOOR_CARBON", "TRUNK_CARBON", "DECAL_HOOD_TEX0", "DECAL_HOOD_TEX1",
    "DECAL_HOOD_TEX2", "DECAL_HOOD_TEX3", "DECAL_HOOD_TEX4", "DECAL_HOOD_TEX5", "DECAL_HOOD_TEX6", "DECAL_HOOD_TEX7",
    "DECAL_FRONT_WINDOW_TEX0", "DECAL_FRONT_WINDOW_TEX1", "DECAL_FRONT_WINDOW_TEX2", "DECAL_FRONT_WINDOW_TEX3",
    "DECAL_FRONT_WINDOW_TEX4", "DECAL_FRONT_WINDOW_TEX5", "DECAL_FRONT_WINDOW_TEX6", "DECAL_FRONT_WINDOW_TEX7",
    "DECAL_REAR_WINDOW_TEX0", "DECAL_REAR_WINDOW_TEX1", "DECAL_REAR_WINDOW_TEX2", "DECAL_REAR_WINDOW_TEX3",
    "DECAL_REAR_WINDOW_TEX4", "DECAL_REAR_WINDOW_TEX5", "DECAL_REAR_WINDOW_TEX6", "DECAL_REAR_WINDOW_TEX7",
    "DECAL_LEFT_DOOR_TEX0", "DECAL_LEFT_DOOR_TEX1", "DECAL_LEFT_DOOR_TEX2", "DECAL_LEFT_DOOR_TEX3",
    "DECAL_LEFT_DOOR_TEX4", "DECAL_LEFT_DOOR_TEX5", "DECAL_LEFT_DOOR_TEX6", "DECAL_LEFT_DOOR_TEX7",
    "DECAL_RIGHT_DOOR_TEX0", "DECAL_RIGHT_DOOR_TEX1", "DECAL_RIGHT_DOOR_TEX2", "DECAL_RIGHT_DOOR_TEX3",
    "DECAL_RIGHT_DOOR_TEX4", "DECAL_RIGHT_DOOR_TEX5", "DECAL_RIGHT_DOOR_TEX6", "DECAL_RIGHT_DOOR_TEX7",
    "DECAL_LEFT_QUARTER_TEX0", "DECAL_LEFT_QUARTER_TEX1", "DECAL_LEFT_QUARTER_TEX2", "DECAL_LEFT_QUARTER_TEX3",
    "DECAL_LEFT_QUARTER_TEX4", "DECAL_LEFT_QUARTER_TEX5", "DECAL_LEFT_QUARTER_TEX6", "DECAL_LEFT_QUARTER_TEX7",
    "DECAL_RIGHT_QUARTER_TEX0", "DECAL_RIGHT_QUARTER_TEX1", "DECAL_RIGHT_QUARTER_TEX2", "DECAL_RIGHT_QUARTER_TEX3",
    "DECAL_RIGHT_QUARTER_TEX4", "DECAL_RIGHT_QUARTER_TEX5", "DECAL_RIGHT_QUARTER_TEX6", "DECAL_RIGHT_QUARTER_TEX7",
    "WINDOW_TINT", "NEON", "NEON_ENGINE", "NEON_CABIN", "NEON_TRUNK", "CABIN_NEON_FRAME", "HEADLIGHT_BULB",
    "DOOR_STYLE", "HYDRAULICS", "NOS_PURGE", "CUSTOM_HUD", "HUD_BACKING_COLOUR", "HUD_NEEDLE_COLOUR",
    "HUD_CHARACTER_COLOUR", "CV", "WHEEL_MANUFACTURER", "MISC",
};
const int SlotCount = 170, MaxSlotSize = 0x550;

// C# ToString of a SlotUnderground2 (byte) value.
std::string slotName(uint8_t id)
{
    if (id < SlotCount)
        return SlotNames[id];
    if (id == 0xFF)
        return "INVALID";
    return std::to_string(id);
}

// C# Enum.Parse of a SlotUnderground2 name or number.
bool parseSlot(const std::string& s, uint8_t* id)
{
    for (int i = 0; i < SlotCount; ++i)
        if (s == SlotNames[i])
        {
            *id = uint8_t(i);
            return true;
        }
    if (s == "INVALID")
    {
        *id = 0xFF;
        return true;
    }
    if (s.empty() || s.size() > 3)
        return false;
    int v = 0;
    for (char c : s)
    {
        if (c < '0' || c > '9')
            return false;
        v = v * 10 + (c - '0');
    }
    if (v > 255)
        return false;
    *id = uint8_t(v);
    return true;
}

struct Slot
{
    std::string name, stockOverride, mainOverride;
    int8_t primary = -1, secondary = -1;      // CarAnimLocation, CARANIM_NONE = -1
};

struct Override
{
    std::string name, infoMainOverride;
};

bool fail(std::string* error, const char* text)
{
    *error = text;
    return false;
}

class SlotOverrides : public Manager
{
public:
    const char* name() const override { return "SlotOverrides"; }
    bool contains(const std::string& collection) const override { return find(collection) >= 0; }
    bool disassemble(const Bytes&, const std::vector<size_t>&, std::string*) override { return true; }
    bool assemble(Writer&, const std::string&, std::string*) override { return true; }

    bool import(ImportType type, const Bytes& file, std::string* error) override
    {
        bool nikki;
        Bytes payload;
        if (!readSerialized(file, name(), &nikki, &payload, error))
            return false;
        if (!nikki)
            return fail(error, "Missing serialized header in the imported collection");
        Reader r(payload);
        Override o;
        o.name = r.text();
        o.infoMainOverride = r.text();
        const int index = find(o.name);
        if (index < 0)
            list.push_back(std::move(o));
        else if (type != ImportType::Negate)
            list[size_t(index)] = std::move(o);
        return true;
    }

    int find(const std::string& collection) const
    {
        for (size_t i = 0; i < list.size(); ++i)
            if (list[i].name == collection)
                return int(i);
        return -1;
    }

    std::vector<Override> list;
};

class SlotTypeManager : public SlotTypes
{
public:
    explicit SlotTypeManager(BinKeys* keys) : m_keys(keys) {}
    const char* name() const override { return "SlotTypes"; }
    Manager& overrides() override { return m_overrides; }

    bool contains(const std::string& collection) const override
    {
        for (const Slot& s : m_slots)
            if (s.name == collection)
                return true;
        return false;
    }

    bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) override
    {
        Reader r(file);
        for (size_t off : offsets)
        {
            r.seek(off);
            if (r.u32() != SlotTypesId)
                continue;
            const int32_t size = r.i32();
            if (size < MaxSlotSize)
                return fail(error, "SlotTypes block is corrupted or has invalid data");
            int index = 0;
            for (int i = 0; i < MaxSlotSize / 8; ++i)
            {
                Slot s;
                s.name = SlotNames[index];
                index = index + 1 >= SlotCount ? 0 : index + 1;
                const uint32_t key = r.u32();
                s.stockOverride = key == 0xFFFFFFFF ? std::string() : binString(key, m_keys);
                s.mainOverride = binString(r.u32(), m_keys);
                if (!contains(s.name))
                    m_slots.push_back(std::move(s));
            }
            if (!r.ok())
                return fail(error, "SlotTypes block runs past the end of the file");
        }
        for (size_t off : offsets)
        {
            r.seek(off);
            if (r.u32() != SlotTypesId)
                continue;
            const int32_t size = r.i32();
            if (size <= MaxSlotSize)
                continue;
            r.skip(MaxSlotSize);
            const int count = (size - MaxSlotSize) / 0x10;
            for (int i = 0; i < count; ++i)
            {
                Override o;
                const std::string key = binString(r.u32(), m_keys);
                const uint8_t id = uint8_t(r.i32());
                r.skip(4);
                o.name = key + "_PART_" + slotName(id);
                o.infoMainOverride = binString(r.u32(), m_keys);
                if (m_overrides.find(o.name) < 0)
                    m_overrides.list.push_back(std::move(o));
            }
            if (!r.ok())
                return fail(error, "SlotTypes block runs past the end of the file");
        }
        for (size_t off : offsets)
        {
            r.seek(off);
            if (r.u32() != CarInfoAnimHookupId)
                continue;
            const int32_t size = r.i32();
            if (size < int32_t(m_slots.size()))
                return fail(error, "CarAnimHookup block has invalid or corrupted data");
            for (Slot& s : m_slots)
            {
                s.primary = int8_t(r.u8());
                s.secondary = int8_t(r.u8());
            }
            if (!r.ok())
                return fail(error, "CarAnimHookup block runs past the end of the file");
        }
        return true;
    }

    bool assemble(Writer& w, const std::string& mark, std::string* error) override
    {
        if (m_slots.empty())
            return true;
        Alignment a;
        a.align = 0x8;
        a.type = Alignment::Actual;
        generatePadding(w, mark, a);
        const uint32_t count = uint32_t(m_slots.size());
        uint32_t dif = 4 - (count << 1) % 4;
        if (dif == 4)
            dif = 0;
        w.u32(CarInfoAnimHookupId);
        w.u32((count << 1) + dif);
        for (const Slot& s : m_slots)
        {
            w.u8(uint8_t(s.primary));
            w.u8(uint8_t(s.secondary));
        }
        w.zeros(dif);
        w.u32(CarInfoAnimHideupId);
        w.u32(0x100);
        for (int i = 0; i < 0x40; ++i)
            w.u32(0xFFFFFFFF);
        w.u32(SlotTypesId);
        w.u32(uint32_t(count * 8 + m_overrides.list.size() * 0x10));
        for (const Slot& s : m_slots)
        {
            w.u32(s.stockOverride.empty() ? 0xFFFFFFFF : binHash(s.stockOverride, m_keys));
            w.u32(binHash(s.mainOverride, m_keys));
        }
        for (const Override& o : m_overrides.list)
        {
            const size_t split = o.name.find("_PART_");
            uint8_t id;
            if (split == std::string::npos || !parseSlot(o.name.substr(split + 6), &id))
            {
                *error = "SlotOverrides: CollectionName " + o.name + " is not CARNAME_PART_SLOTTYPE";
                return false;
            }
            const std::string car = o.name.substr(0, split);
            w.u32(binHash(car, m_keys));
            w.i32(id);
            w.u32(binHash(car, m_keys));
            w.u32(binHash(o.infoMainOverride, m_keys));
        }
        return true;
    }

private:
    BinKeys* m_keys;
    std::vector<Slot> m_slots;
    SlotOverrides m_overrides;
};

}

std::unique_ptr<SlotTypes> makeSlotTypes(BinKeys* keys)
{
    return std::unique_ptr<SlotTypes>(new SlotTypeManager(keys));
}

} }
