// Nikki UG2 CarTypeInfoManager.cs, Class/CarTypeInfo.cs, Parts/InfoParts and Shared CarParts: read, import, write.
#include "cartypeinfos.h"
#include "binkeys.h"
#include "padding.h"
#include "serialized.h"

namespace ug2 { namespace bin {

namespace {

const size_t CarSize = 0x890;

struct Wheel
{
    uint32_t values[6] = {};                   // XValue, Springs, RideHeight, UnknownVal, Diameter, TireSkidWidth
    int32_t id = 0;
    uint32_t y = 0, wideBodyY = 0;
};

struct Camera
{
    int16_t type = 0;
    float angle = 0;
    uint32_t lag = 0, height = 0, latOffset = 0;
};

struct Skin
{
    std::string description;
    int32_t unknown = 0;
    std::string material;
    uint32_t skinClass = 0xC2FA99BC;
};

struct Car
{
    std::string name, manufacturer;
    uint32_t headlightFov = 0;
    uint8_t padHighPerformance = 0, numSkins = 0, whatGame = 0, convertible = 0, outerRadius = 0, innerMin = 0, innerMax = 0;
    uint32_t vectors[16] = {};                 // headlight, driver, steering wheel, aerodynamics
    Wheel wheels[4];                           // FRONT_LEFT, FRONT_RIGHT, REAR_RIGHT, REAR_LEFT
    uint32_t baseTires[10] = {};
    uint32_t massTensor[5] = {};
    uint32_t ecarUnknown1 = 0, ecarUnknown2 = 0, pvehicleUnknown1 = 0, initialHandlingRating = 0;
    uint32_t baseSuspension[16] = {}, baseTransmission[16] = {}, baseRpm[3] = {}, baseEngine[13] = {}, baseTurbo[9] = {};
    uint32_t topSpeedUnderflow = 0;
    uint32_t baseBrakes[7] = {};               // front, rear, bump jump, steering, brake, hand brake, bias
    uint32_t pvehicleUnknown2 = 0, pvehicleUnknown3 = 0, stockTopSpeedLimiter = 0;
    uint32_t drift[8] = {};
    uint32_t topWeight[3] = {};
    uint32_t streetTransmission[16] = {}, proTransmission[16] = {}, topTransmission[16] = {};
    uint32_t topEngine[13] = {};               // SpeedRefreshRate, EngineTorque1-9, EngineBraking1-3
    uint32_t streetRpm[3] = {}, streetEcu[12] = {}, proRpm[3] = {}, proEcu[12] = {}, topRpm[3] = {}, topEcu[12] = {};
    uint32_t topTurbo[9] = {};
    uint32_t topTires[10] = {};
    uint32_t nosCapacity = 0;
    int32_t nosUnknown = 0;
    uint32_t nosTorqueBoost = 0;
    uint32_t topBrakes[7] = {};                // front, rear, bump jump, brake, hand brake, bias, steering
    uint32_t topSuspension[16] = {};
    uint32_t handlingBuffer = 0, frontHeightReduce = 0, rearHeightReduce = 0;
    int32_t numPlayerCameras = 6, numAiCameras = 6;
    Camera cameras[12];                        // player then AI: FAR, CLOSE, BUMPER, DRIVER, HOOD, DRIFT
    uint8_t rigid[0x50] = {};
    int32_t index = 0;
    int32_t usage = 0;
    std::string basePaint, basePaint2;
    uint8_t maxInstances[5] = {}, keepLoaded[5] = {};
    uint32_t minTimeBetweenUses[5] = {};
    uint8_t defaultSkin = 0;
    int32_t cost = 0;
    uint8_t availableSkins[10] = {};
    bool suv = false, skinnable = false;
    Skin skins[10];
};

void words(Reader& r, uint32_t* v, size_t n)
{
    for (size_t i = 0; i < n; ++i)
        v[i] = r.u32();
}

void words(Writer& w, const uint32_t* v, size_t n)
{
    for (size_t i = 0; i < n; ++i)
        w.u32(v[i]);
}

float real(uint32_t v)
{
    float f;
    memcpy(&f, &v, 4);
    return f;
}

void readTires(Reader& r, uint32_t* t)
{
    words(r, t, 5);
    r.skip(0xC);
    words(r, t + 5, 5);
    r.skip(0xC);
}

void writeTires(Writer& w, const uint32_t* t)
{
    words(w, t, 5);
    w.zeros(0xC);
    words(w, t + 5, 5);
    w.zeros(0xC);
}

void readTurbo(Reader& r, uint32_t* t)
{
    words(r, t, 9);
    r.skip(0xC);
}

void writeTurbo(Writer& w, const uint32_t* t)
{
    words(w, t, 9);
    w.zeros(0xC);
}

void readRigid(Reader& r, uint8_t* v)
{
    Bytes b = r.bytes(0x50);
    if (b.size() == 0x50)
        memcpy(v, b.data(), 0x50);
}

void readSkin(Reader& r, const BinKeys* keys, Skin* s, int32_t* id, int32_t* index)
{
    *id = r.i32();
    *index = r.i32();
    s->description = r.text(0x20);
    s->unknown = r.i32();
    s->material = binString(r.u32(), keys);
    s->skinClass = r.u32();
    r.skip(0xC);
}

void writeSkin(Writer& w, BinKeys* keys, const Skin& s, int32_t id, int32_t index)
{
    w.i32(id);
    w.i32(index);
    w.text(s.description, 0x20);
    w.i32(s.unknown);
    w.u32(binHash(s.material, keys));
    w.u32(s.skinClass);
    w.i32(0);
    w.zeros(8);
}

bool separator(char c)
{
    return c == '\\' || c == '/';
}

bool rooted(const std::string& p)
{
    if (!p.empty() && separator(p[0]))
        return true;
    return p.size() >= 2 && ((p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z')) && p[1] == ':';
}

std::string combine2(const std::string& a, const std::string& b)
{
    if (a.empty())
        return b;
    if (b.empty())
        return a;
    if (rooted(b))
        return b;
    const bool has = separator(a.back()) || separator(b[0]);
    return a + (has ? "" : "\\") + b;
}

// .NET Path.Combine(a, b, c) on Windows.
std::string combine3(const std::string& a, const std::string& b, const std::string& c)
{
    if (a.empty())
        return combine2(b, c);
    if (b.empty())
        return combine2(a, c);
    if (c.empty())
        return combine2(a, b);
    if (rooted(c))
        return c;
    if (rooted(b))
        return combine2(b, c);
    const bool first = separator(a.back()) || separator(b[0]);
    const bool second = separator(b.back()) || separator(c[0]);
    return a + (first ? "" : "\\") + b + (second ? "" : "\\") + c;
}

void disassemble(Reader& r, const BinKeys* keys, Car* c)
{
    c->name = r.text(0x20);
    r.skip(0xA0);
    c->manufacturer = r.text(0x10);
    r.skip(4);
    c->headlightFov = r.u32();
    c->padHighPerformance = r.u8();
    c->numSkins = r.u8();
    c->whatGame = r.u8();
    c->convertible = r.u8();
    c->outerRadius = r.u8();
    c->innerMin = r.u8();
    c->innerMax = r.u8();
    r.skip(1);
    words(r, c->vectors, 16);
    for (int loop = 0; loop < 4; ++loop)
    {
        Wheel wheel;
        words(r, wheel.values, 6);
        wheel.id = r.i32();
        wheel.y = r.u32();
        wheel.wideBodyY = r.u32();
        r.skip(0xC);
        const int slot = wheel.id >= 1 && wheel.id <= 3 ? wheel.id : 0;
        c->wheels[slot] = wheel;
    }
    readTires(r, c->baseTires);
    words(r, c->massTensor, 5);
    r.skip(0x10);
    c->ecarUnknown1 = r.u32();
    r.skip(0x10);
    c->ecarUnknown2 = r.u32();
    r.skip(0x10);
    c->pvehicleUnknown1 = r.u32();
    c->initialHandlingRating = r.u32();
    r.skip(0xC);
    words(r, c->baseSuspension, 16);
    words(r, c->baseTransmission, 16);
    words(r, c->baseRpm, 3);
    words(r, c->baseEngine, 13);
    words(r, c->baseTurbo, 9);
    r.skip(0xC);
    c->topSpeedUnderflow = r.u32();
    words(r, c->baseBrakes, 7);
    r.skip(4);
    c->pvehicleUnknown2 = r.u32();
    c->pvehicleUnknown3 = r.u32();
    r.skip(4);
    c->stockTopSpeedLimiter = r.u32();
    r.skip(0x1C);
    words(r, c->drift, 8);
    r.skip(0x70);
    words(r, c->topWeight, 3);
    r.skip(4);
    words(r, c->streetTransmission, 16);
    words(r, c->proTransmission, 16);
    words(r, c->topTransmission, 16);
    r.skip(0xC);
    words(r, c->topEngine, 13);
    words(r, c->streetRpm, 3);
    r.skip(4);
    words(r, c->streetEcu, 12);
    words(r, c->proRpm, 3);
    r.skip(4);
    words(r, c->proEcu, 12);
    words(r, c->topRpm, 3);
    r.skip(4);
    words(r, c->topEcu, 12);
    readTurbo(r, c->topTurbo);
    readTires(r, c->topTires);
    c->nosCapacity = r.u32();
    c->nosUnknown = r.i32();
    r.skip(4);
    c->nosTorqueBoost = r.u32();
    r.skip(0x10);
    words(r, c->topBrakes, 3);
    r.skip(4);
    words(r, c->topBrakes + 3, 4);
    words(r, c->topSuspension, 16);
    c->handlingBuffer = r.u32();
    c->frontHeightReduce = r.u32();
    c->rearHeightReduce = r.u32();
    r.skip(4);
    c->numPlayerCameras = r.i32();
    c->numAiCameras = r.i32();
    r.skip(8);
    for (int set = 0; set < 2; ++set)
        for (int loop = 0; loop < 6; ++loop)
        {
            Camera camera;
            camera.type = r.i16();
            camera.angle = float(r.i16()) * 180 / 32768;
            camera.lag = r.u32();
            camera.height = r.u32();
            camera.latOffset = r.u32();
            const int slot = camera.type >= 1 && camera.type <= 5 ? camera.type : 0;
            c->cameras[set * 6 + slot] = camera;
        }
    readRigid(r, c->rigid);
    c->index = r.i32();
    c->usage = r.i32();
    r.skip(4);
    c->basePaint = binString(r.u32(), keys);
    c->basePaint2 = binString(r.u32(), keys);
    for (int i = 0; i < 5; ++i)
        c->maxInstances[i] = r.u8();
    for (int i = 0; i < 5; ++i)
        c->keepLoaded[i] = r.u8();
    r.skip(2);
    words(r, c->minTimeBetweenUses, 5);
    c->defaultSkin = uint8_t(r.i32());
    r.skip(4);
    c->cost = r.i32();
    for (int i = 0; i < 10; ++i)
        c->availableSkins[i] = r.u8();
    c->suv = r.i16() != 0;
    c->skinnable = r.i32() != 0;
}

void assemble(Writer& w, BinKeys* keys, Car& c)
{
    w.text(c.name, 0x20);
    w.text(c.name, 0x20);
    w.text(combine3("CARS", c.name, "GEOMETRY.BIN"), 0x20);
    w.text(combine3("CARS", c.name, "GEOMETRY.LZC"), 0x20);
    w.zeros(0x40);
    w.text(c.manufacturer, 0x10);
    w.u32(binHash(c.name, keys));
    w.u32(c.headlightFov);
    w.u8(c.padHighPerformance);
    w.u8(c.numSkins);
    w.u8(c.whatGame);
    w.u8(c.convertible);
    w.u8(c.outerRadius);
    w.u8(c.innerMin);
    w.u8(c.innerMax);
    w.u8(0);
    words(w, c.vectors, 16);
    for (int i = 0; i < 4; ++i)
    {
        Wheel& wheel = c.wheels[i];
        wheel.id = i;
        words(w, wheel.values, 6);
        w.i32(wheel.id);
        w.u32(wheel.y);
        w.u32(wheel.wideBodyY);
        w.zeros(0xC);
    }
    writeTires(w, c.baseTires);
    words(w, c.massTensor, 5);
    w.zeros(0x10);
    w.u32(c.ecarUnknown1);
    w.zeros(0x10);
    w.u32(c.ecarUnknown2);
    w.zeros(0x10);
    w.u32(c.pvehicleUnknown1);
    w.u32(c.initialHandlingRating);
    w.zeros(0xC);
    words(w, c.baseSuspension, 16);
    words(w, c.baseTransmission, 16);
    words(w, c.baseRpm, 3);
    words(w, c.baseEngine, 13);
    words(w, c.baseTurbo, 9);
    w.zeros(0xC);
    w.u32(c.topSpeedUnderflow);
    words(w, c.baseBrakes, 7);
    w.i32(0);
    w.u32(c.pvehicleUnknown2);
    w.u32(c.pvehicleUnknown3);
    w.i32(0);
    w.u32(c.stockTopSpeedLimiter);
    w.zeros(0x1C);
    words(w, c.drift, 8);
    for (int copy = 0; copy < 2; ++copy)
        for (int i = 1; i <= 9; ++i)
            w.f32(real(c.topEngine[i]) / 3);
    for (int i = 0; i < 9; ++i)
        w.f32(real(c.topTurbo[i]) / 10);
    w.i32(0);
    words(w, c.topWeight, 3);
    w.i32(0);
    words(w, c.streetTransmission, 16);
    words(w, c.proTransmission, 16);
    words(w, c.topTransmission, 16);
    w.zeros(0xC);
    words(w, c.topEngine, 13);
    words(w, c.streetRpm, 3);
    w.f32(real(c.topEngine[0]) / 3);
    words(w, c.streetEcu, 12);
    words(w, c.proRpm, 3);
    w.f32(real(c.topEngine[0]) * 2 / 3);
    words(w, c.proEcu, 12);
    words(w, c.topRpm, 3);
    w.u32(c.topEngine[0]);
    words(w, c.topEcu, 12);
    writeTurbo(w, c.topTurbo);
    writeTires(w, c.topTires);
    w.u32(c.nosCapacity);
    w.i32(c.nosUnknown);
    w.i32(0);
    w.u32(c.nosTorqueBoost);
    w.i32(0);
    w.u32(c.topBrakes[1]);
    w.u32(c.topBrakes[2]);
    w.i32(0);
    words(w, c.topBrakes, 3);
    w.i32(0);
    words(w, c.topBrakes + 3, 4);
    words(w, c.topSuspension, 16);
    w.u32(c.handlingBuffer);
    w.u32(c.frontHeightReduce);
    w.u32(c.rearHeightReduce);
    w.i32(0);
    w.i32(c.numPlayerCameras);
    w.i32(c.numAiCameras);
    w.zeros(8);
    for (int i = 0; i < 12; ++i)
    {
        Camera& camera = c.cameras[i];
        camera.type = int16_t(i % 6);
        w.u16(uint16_t(camera.type));
        w.u16(uint16_t(int16_t(int32_t(camera.angle / 180 * 32768))));
        w.u32(camera.lag);
        w.u32(camera.height);
        w.u32(camera.latOffset);
    }
    w.bytes(c.rigid, 0x50);
    w.i32(c.index);
    w.i32(c.usage);
    w.i32(0);
    w.u32(binHash(c.basePaint, keys));
    w.u32(binHash(c.basePaint2, keys));
    for (int i = 0; i < 5; ++i)
        w.u8(c.maxInstances[i]);
    for (int i = 0; i < 5; ++i)
        w.u8(c.keepLoaded[i]);
    w.u16(0);
    words(w, c.minTimeBetweenUses, 5);
    w.i32(c.defaultSkin);
    w.i32(0);
    w.i32(c.cost);
    for (int i = 0; i < 10; ++i)
        w.u8(c.availableSkins[i]);
    w.u16(c.suv ? 1 : 0);
    w.i32(c.skinnable ? 1 : 0);
}

void writeSkins(Writer& w, BinKeys* keys, const Car& c)
{
    for (int i = 0; i < 10; ++i)
        if (c.availableSkins[i] > 0)
            writeSkin(w, keys, c.skins[i], c.index, i + 1);
}

void setSkin(Reader& r, const BinKeys* keys, Car* c)
{
    Skin skin;
    int32_t id, index;
    readSkin(r, keys, &skin, &id, &index);
    if (index >= 1 && index <= 10)
        c->skins[index - 1] = skin;
}

class CarTypeInfos : public Manager
{
public:
    explicit CarTypeInfos(BinKeys* keys) : m_keys(keys) {}
    const char* name() const override { return "CarTypeInfos"; }

    bool contains(const std::string& collection) const override { return find(collection) >= 0; }

    bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) override
    {
        Reader r(file);
        for (size_t off : offsets)
        {
            r.seek(off);
            if (r.u32() != CarTypeInfosId)
                continue;
            int32_t size = r.i32();
            const size_t current = r.pos();
            r.seek((current + 0xF) & ~size_t(0xF));
            size -= int32_t(r.pos() - current);
            const int count = size / int32_t(CarSize);
            for (int i = 0; i < count; ++i)
            {
                Car car;
                bin::disassemble(r, m_keys, &car);
                if (!r.ok())
                    return fail(error, "CarTypeInfos block runs past the end of the file");
                binHash(car.name, m_keys);
                if (find(car.name) < 0)
                    m_cars.push_back(std::move(car));
            }
        }
        for (size_t off : offsets)
        {
            r.seek(off);
            if (r.u32() != CarSkinsId)
                continue;
            const int32_t size = r.i32();
            for (int i = 0; i < size >> 6; ++i)
            {
                const size_t at = r.pos();
                const int32_t id = r.i32();
                r.seek(at);
                if (id < 0 || size_t(id) >= m_cars.size())
                    return fail(error, "CarSkins entry names a car that does not exist");
                setSkin(r, m_keys, &m_cars[size_t(id)]);
                if (!r.ok())
                    return fail(error, "CarSkins block runs past the end of the file");
            }
        }
        return true;
    }

    bool assemble(Writer& w, const std::string& mark, std::string*) override
    {
        if (m_cars.empty())
            return true;
        generatePadding(w, mark, Alignment());
        w.u32(CarTypeInfosId);
        w.u32(uint32_t(m_cars.size() * CarSize + 8));
        w.u32(0x11111111);
        w.u32(0x11111111);
        int32_t count = 0;
        for (Car& car : m_cars)
        {
            car.index = count++;
            bin::assemble(w, m_keys, car);
        }
        w.u32(CarSkinsId);
        w.i32(-1);
        const size_t start = w.pos();
        for (const Car& car : m_cars)
            writeSkins(w, m_keys, car);
        w.patch32(start - 4, uint32_t(w.pos() - start));
        return true;
    }

    bool import(ImportType type, const Bytes& file, std::string* error) override
    {
        bool nikki;
        Bytes payload;
        if (!readSerialized(file, name(), &nikki, &payload, error))
            return false;
        Reader r(payload);
        Car car;
        bin::disassemble(r, m_keys, &car);
        while (nikki && r.ok() && r.pos() < r.size())
            setSkin(r, m_keys, &car);
        if (!r.ok())
            return fail(error, "CarTypeInfos collection file is cut short");
        const int index = find(car.name);
        if (index < 0)
            m_cars.push_back(std::move(car));
        else if (type != ImportType::Negate)
            m_cars[size_t(index)] = std::move(car);
        return true;
    }

private:
    static bool fail(std::string* error, const char* text)
    {
        *error = text;
        return false;
    }

    int find(const std::string& collection) const
    {
        for (size_t i = 0; i < m_cars.size(); ++i)
            if (m_cars[i].name == collection)
                return int(i);
        return -1;
    }

    BinKeys* m_keys;
    std::vector<Car> m_cars;
};

}

std::unique_ptr<Manager> makeCarTypeInfos(BinKeys* keys)
{
    return std::unique_ptr<Manager>(new CarTypeInfos(keys));
}

} }
