// NFSU2 Unlimiter 3.1.1.1337's car capacity caves, run by the call switches in src/ug2/native/unlimiter.cpp.

#include "unlimiter.h"
#include "overlay.h"
#define MINI_CASE_SENSITIVE
#include "mini/ini.h"
#include <platform/log.h>
#include <recomp.h>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <map>

namespace ug2 { namespace unlimiter {

bool on = true;
bool miscStatsExit = true;

namespace
{
int parseInteger(const std::string& text, int fallback);
}

struct ModIni::Data
{
    mINI::INIStructure ini;
    bool read = false;
};

ModIni::ModIni(const std::string& relativePath) : m_data(new Data)
{
    m_data->read = mINI::INIFile(overlay::path(gameFolder(), relativePath)).read(m_data->ini);
}

ModIni::~ModIni() {}

bool ModIni::has(const char* section, const char* key) const
{
    return m_data->read && m_data->ini.has(section) && m_data->ini.get(section).has(key);
}

int ModIni::readInteger(const char* section, const char* key, int fallback) const
{
    return has(section, key) ? parseInteger(m_data->ini.get(section).get(key), fallback) : fallback;
}

std::string ModIni::readString(const char* section, const char* key, const char* fallback) const
{
    if (!has(section, key))
        return fallback;
    std::string value = m_data->ini.get(section).get(key);
    if (value.empty())
        return fallback;
    if (value.front() == '"' || value.front() == '\'')
        value.erase(0, 1);
    if (!value.empty() && (value.back() == '"' || value.back() == '\''))
        value.pop_back();
    return value;
}

namespace
{

typedef x86::reg32 reg32;

std::string s_gameFolder;
reg32 s_tables = 0;
int s_carCount = StockCars;
int s_unlocked = StockUnlockedCount;

reg32 aiTable(int list) { return s_tables + reg32(list) * TableEntries; }
reg32 unlockedTable(int list) { return s_tables + 3 * TableEntries + reg32(list) * 4 * TableEntries; }
reg32 textPool() { return s_tables + 3 * TableEntries + 2 * 4 * TableEntries + 4 * UnlockableSlots; }
std::map<std::string, reg32> s_texts;
reg32 s_textUsed = 0;
int s_rimBrands = -1;
bool s_removeRimSize = false;

reg32 carInfo(int car)
{
    return rc::ld32(CarTypeInfoArray) + reg32(car) * CarTypeInfoSize;
}

// IsRacer and IsSUV take a BYTE car id.
bool isRacer(int car)
{
    const uint8_t id = uint8_t(car);
    return id < s_carCount && rc::ld8(carInfo(id) + 0x844) == 0;
}

bool isSuv(int car)
{
    const uint8_t id = uint8_t(car);
    return id < s_carCount && rc::ld8(carInfo(id) + 0x88a) != 0;
}

std::string carName(int car)
{
    std::string name;
    for (reg32 a = carInfo(car); name.size() < 64; ++a)
    {
        const char c = char(rc::ld8(a));
        if (!c)
            break;
        name += c;
    }
    return name;
}

// CIniReader::ReadInteger on a value: stoi, base 16 after 0x, else default.
int parseInteger(const std::string& text, int fallback)
{
    const char* p = text.c_str();
    while (*p == ' ' || (*p >= '\t' && *p <= '\r'))
        ++p;
    const bool hex = text.size() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X');
    char* end = nullptr;
    errno = 0;
    const long value = strtol(p, &end, hex ? 16 : 10);
    if (end == p || errno == ERANGE || value < INT_MIN || value > INT_MAX)
        return fallback;
    return int(value);
}

int readInteger(const std::string& carName, const char* key, int fallback)
{
    return ModIni(CarDataFolder + carName + ".ini").readInteger("Main", key, fallback);
}

// The [CarRenderInfo] values by car type, read once: the mod reads the file at every call.
std::map<std::pair<int, int>, int> s_renderInfo;

void append(reg32 table, int& count, int car)
{
    if (count < TableEntries)
        rc::st8(table + reg32(count), uint8_t(car));
    ++count;
}

void appendInt(reg32 table, int& count, int car)
{
    if (count < TableEntries)
        rc::st32(table + 4 * reg32(count), reg32(car));
    ++count;
}

}

// NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: MapCarSlotToUnlockable (UnlockablesMap.h)
const int32_t Unlockables[UnlockableSlots] = {
    22, 18, 17, 19, 19, 0, 22, 20, 22, 11, 11, 16, 12, 0, 15, 14,
    21, 0, 0, 0, 0, 0, 0, 18, 17, 0, 0, 0, 0, 13, 13, 33,
    19, 0, 30, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 0,
    0, 0, 0, 0, 76, 76, 76, 76, 76, 76, 76, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 40, 80, 79, 78, 82, 77, 81, 83, 84, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 85, 0, 0,
    86, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76,
    76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76,
    76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76, 76,
    76, 76, 76, 76, 76, 76, 76, 76, 76, 32, 25, 26, 27, 28, 27, 24,
    35, 36, 29, 23, 23, 23, 23, 0, 0, 0,
};

void configure(const std::string& gameFolder, reg32 tables, bool extraCustomization)
{
    s_gameFolder = gameFolder;
    s_tables = tables;
    s_carCount = StockCars;
    s_unlocked = StockUnlockedCount;
    s_renderInfo.clear();
    s_texts.clear();
    s_textUsed = 0;
    for (int slot = 0; slot < UnlockableSlots; ++slot)
        rc::st32(unlockablesTable() + 4 * reg32(slot), reg32(Unlockables[slot]));
    s_rimBrands = -1;
    s_removeRimSize = false;
    if (!extraCustomization)
        return;
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: 0x501F18 <- MapCarSlotToUnlockable
    rc::st32(UnlockablesDisplacement, unlockablesTable());
    // NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization: rim menu hooks only with NumberOfRimBrands
    const ModIni rims(RimBrandsFile);
    s_rimBrands = rims.readInteger("RimBrands", "NumberOfRimBrands", -1);
    if (s_rimBrands != -1)
        s_removeRimSize = rims.readInteger("RimBrands", "RemoveRimSizeRestrictions", 0) != 0;
    pf::logInfo("unlimiter: %s %s Extra Customization: %d rim brands%s", Name, Version, s_rimBrands + 1,
                s_rimBrands == -1 ? " (no rim menu hooks)" : s_removeRimSize ? ", no rim size restrictions" : "");
}

int rimBrandCount()
{
    return s_rimBrands;
}

bool removeRimSizeRestrictions()
{
    return s_removeRimSize;
}

reg32 unlockablesTable()
{
    return s_tables + 3 * TableEntries + 2 * 4 * TableEntries;
}

reg32 guestText(const std::string& text)
{
    const auto found = s_texts.find(text);
    if (found != s_texts.end())
        return found->second;
    if (s_textUsed + text.size() + 1 > TextBytes)
    {
        pf::logError("unlimiter: no guest room for the text %s", text.c_str());
        return 0;
    }
    const reg32 at = textPool() + s_textUsed;
    for (size_t i = 0; i <= text.size(); ++i)
        rc::st8(at + reg32(i), i < text.size() ? uint8_t(text[i]) : 0);
    s_textUsed += reg32(text.size() + 1);
    s_texts[text] = at;
    return at;
}

std::string carTypeName(int carType)
{
    return carName(carType);
}

const std::string& gameFolder()
{
    return s_gameFolder;
}

int carRenderInfo(int carType, RenderKey key, int gameValue)
{
    static const char* const Keys[] = { "LinkLicensePlateToTrunk", "ShowTrunkUnderInFE",
                                        "RemoveCentreBrakeWithCustomSpoiler", "HasSunroof" };
    const auto found = s_renderInfo.find(std::make_pair(carType, int(key)));
    if (found != s_renderInfo.end())
        return found->second;
    // NFSU2 Unlimiter 3.1.1.1337 [CarRenderInfo] every key: UnlimiterData\<car>.ini, the game's value by default;
    // deviation: read once per car type (the mod reads the file at every call, each frame)
    const int value = ModIni(CarDataFolder + carName(carType) + ".ini").readInteger("CarRenderInfo", Keys[key], gameValue);
    s_renderInfo[std::make_pair(carType, int(key))] = value;
    if (value != gameValue)
        pf::logInfo("unlimiter: %s %s [CarRenderInfo] %s: %s %d, the game's %d", Name, Version, Keys[key],
                    carName(carType).c_str(), value, gameValue);
    return value;
}

int carCount()
{
    return s_carCount;
}

// The AllNewCars keys are off, the mod's default.
bool canBeDrivenByAi(const std::string& name)
{
    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] CanCarBeDrivenByAI: UnlimiterData\<car>.ini [Main] CanBeDrivenByAI, 1
    return readInteger(name, "CanBeDrivenByAI", 1) == 1;
}

bool initiallyUnlocked(const std::string& name)
{
    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] IsInitiallyUnlocked: UnlimiterData\<car>.ini [Main] InitiallyUnlocked, 0
    return readInteger(name, "InitiallyUnlocked", 0) == 1;
}

CarLoad carInfoLoaded()
{
    CarLoad load;
    const reg32 cars = rc::ld32(CarTypeInfoArray);
    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] DoUnlimiterStuffCodeCave: array size from its chunk header, less 8
    load.arraySize = int32_t(rc::ld32(cars - 0xc)) - 8;
    load.cars = load.arraySize / int(CarTypeInfoSize);
    s_carCount = load.cars;
    s_renderInfo.clear();
    for (uint32_t a : CarArraySizeInts)
        rc::st32(a, reg32(load.arraySize));     // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] Car Type Unlimiter: size ints
    for (uint32_t a : CarCountBytes)
        rc::st8(a, uint8_t(load.cars));         // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] Car Type Unlimiter: count bytes
    rc::st8(QuantCarType, uint8_t(load.cars));                // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] QuantCarType
    rc::st8(QuantCarTypeEnd, uint8_t(load.cars + 1));         // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] QuantCarType

    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] opponents: the lists as long as the code says, then the added racers
    load.aiCars = int32_t(rc::ld32(AiCarCount));
    load.aiSuvs = int32_t(rc::ld32(AiSuvCount));
    for (int i = 0; i < load.aiCars && i < TableEntries; ++i)
    {
        rc::st8(aiTable(0) + reg32(i), rc::ld8(StockAiCarsNorthAmerica + reg32(i)));
        rc::st8(aiTable(1) + reg32(i), rc::ld8(StockAiCarsRestOfWorld + reg32(i)));
    }
    for (int i = 0; i < load.aiSuvs && i < TableEntries; ++i)
        rc::st8(aiTable(2) + reg32(i), rc::ld8(StockAiSuvs + reg32(i)));
    for (int car = StockCars; car < load.cars; ++car)
    {
        if (!canBeDrivenByAi(carName(car)) || !isRacer(car))
            continue;
        if (isSuv(car))
            append(aiTable(2), load.aiSuvs, car);
        else
        {
            int restOfWorld = load.aiCars;
            append(aiTable(0), load.aiCars, car);
            append(aiTable(1), restOfWorld, car);
        }
    }
    rc::st32(AiCarsNorthAmerica, aiTable(0));   // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] opponents: car list
    rc::st32(AiCarsRestOfWorld, aiTable(1));    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] opponents: car list
    rc::st32(AiCarCount, reg32(load.aiCars));   // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] opponents: car count
    rc::st32(AiSuvs, aiTable(2));               // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] opponents: SUV list
    rc::st32(AiSuvCount, reg32(load.aiSuvs));   // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] opponents: SUV count

    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] unlocked at boot: the count persists, as the mod's global
    for (int i = 0; i < s_unlocked && i < TableEntries; ++i)
        for (int list = 0; list < 2; ++list)
            rc::st32(unlockedTable(list) + 4 * reg32(i), rc::ld32(StockUnlocked[list] + 4 * reg32(i)));
    for (int car = StockCars; car < load.cars; ++car)
    {
        if (!initiallyUnlocked(carName(car)) || !isRacer(car))
            continue;
        int restOfWorld = s_unlocked;
        appendInt(unlockedTable(0), s_unlocked, car);
        appendInt(unlockedTable(1), restOfWorld, car);
    }
    load.unlocked = s_unlocked;
    const int end = s_unlocked < TableEntries ? s_unlocked : TableEntries;
    for (int list = 0; list < 2; ++list)
    {
        rc::st32(UnlockedStart[list], unlockedTable(list));
        // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] unlocked at boot: deviation: end = start + 4 * count, not 16 * count
        rc::st32(UnlockedEnd[list], unlockedTable(list) + 4 * reg32(end));
    }
    pf::logInfo("unlimiter: %s %s [Car capacity]: %d cars (%d added), %d AI cars, %d AI SUVs, %d unlocked "
                "at boot",
                Name, Version, load.cars, load.cars - int(StockCars), load.aiCars, load.aiSuvs, load.unlocked);
    return load;
}

int partsLoaded()
{
    const reg32 table = rc::ld32(CarPartPartsTable);
    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] DoUnlimiterStuffCodeCave2: part count from its chunk header
    const int parts = int32_t(rc::ld32(table - 4)) / int(CarPartSize);
    if (parts > StockPartLimit)
    {
        rc::st32(QuantPartIndex, reg32(parts));         // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] QuantPartIndex
        rc::st32(QuantPartIndexEnd, reg32(parts + 1));  // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] QuantPartIndex
        rc::st32(PartCountPush, reg32(parts));          // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] 0x5F0320 push
    }
    pf::logInfo("unlimiter: %s %s [Car capacity]: %d car parts%s", Name, Version, parts,
                parts > StockPartLimit ? ", part quantizer raised" : "");
    return parts;
}

void fillPerformanceConfig()
{
    int loaded = 0, zeros = 0;
    while (loaded < PerformanceConfigInts / 2 && rc::ld32(PerformanceConfig + 8 * reg32(loaded) + 4))
        zeros += rc::ld32(PerformanceConfig + 8 * reg32(loaded++)) == 0;
    // NFSU2 Unlimiter 3.1.1.1337 [Car capacity] FillUpPerformanceConfig: a zero int copies the int filled places back
    int filled = 0;
    for (int i = 0; i < PerformanceConfigInts; ++i)
    {
        const reg32 a = PerformanceConfig + 4 * reg32(i);
        if (rc::ld32(a))
            ++filled;
        else
            rc::st32(a, rc::ld32(PerformanceConfig + 4 * reg32(i - filled)));
    }
    pf::logInfo("unlimiter: %s %s [Car capacity]: performance config of %d cars, %d zero values among them", Name,
                Version, loaded, zeros);
}

}}
