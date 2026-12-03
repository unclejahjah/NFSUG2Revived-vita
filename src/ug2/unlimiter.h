#ifndef UG2_UNLIMITER_H_
#define UG2_UNLIMITER_H_

// NFSU2 Unlimiter's car capacity fixes, always on: with the stock 46 cars they rewrite the game's own values.

#include "../mods/unlimiter/unlimiter.h"
#include <x86.h>
#include <cstdint>
#include <memory>
#include <string>

namespace ug2 { namespace unlimiter {

const uint32_t CarTypeInfoArray = 0x8a1ccc, CarPartPartsTable = 0x8a1cc0;
const uint32_t CarTypeInfoSize = 0x890, CarPartSize = 0xe, StockCars = 0x2e;
const uint32_t CarArraySizeInts[6] = { 0x41ab83, 0x5165bc, 0x5207b3, 0x609348, 0x6099b1, 0x636c24 };
const uint32_t CarCountBytes[6] = { 0x5596cb, 0x5efc5a, 0x610150, 0x61c671, 0x6372b4, 0x513d1d };
const uint32_t QuantCarType = 0x89d2dc, QuantCarTypeEnd = 0x89d2e0;
const uint32_t AiCarCount = 0x4feb9d, AiSuvCount = 0x4febdb;
const uint32_t AiCarsNorthAmerica = 0x4feba2, AiCarsRestOfWorld = 0x4feba9, AiSuvs = 0x4febe0;
const uint32_t StockAiCarsNorthAmerica = 0x7f6da4, StockAiCarsRestOfWorld = 0x7f6dc0, StockAiSuvs = 0x7f6ddc;
const uint32_t UnlockedStart[2] = { 0x529d22, 0x529d3b }, UnlockedEnd[2] = { 0x529d2e, 0x529d48 };
const uint32_t StockUnlocked[2] = { 0x7f7c08, 0x7f7c28 };
const int StockUnlockedCount = 8;
const uint32_t QuantPartIndex = 0x89d420, QuantPartIndexEnd = 0x89d424, PartCountPush = 0x5f04a4;
const int StockPartLimit = 16000;
const uint32_t CarLotBound = 0x513d1d;

// The performance config moved to .rdata padding (PATCHES in games/ug2.py).
const uint32_t PerformanceConfig = 0x7e7400;
const int PerformanceConfigInts = 512;

// Guest tables: three 256-byte AI lists, two 256-int unlocked-at-boot lists, the unlockables map, guest texts.
const int TableEntries = 256;
const int UnlockableSlots = 170;
const uint32_t TextBytes = 4096;
const uint32_t TableBytes = 3 * TableEntries + 2 * 4 * TableEntries + 4 * UnlockableSlots + TextBytes;
// MapCarPartToUnlockable's table displacement (mov eax, [esi*4 + 0x837D30]).
const uint32_t UnlockablesDisplacement = 0x501f18;

// The generated code's switch flag (MOD_SWITCHES); always true.
extern bool on;
// ComputeMiscStats' early loop exit (MOD_SWITCHES 0x5B0981); always true, tests clear it.
extern bool miscStatsExit;

// [Misc] ExpandMemoryPools: the int pools the mod writes, stock then mod values. 0x8F5790 lies in the relocation
// section of this executable (InitFEngMemoryPool 0x50BA20 reads its size at 0x7F917C), so nothing reads it.
struct PoolSize
{
    uint32_t address;
    int32_t stock, mod;
};
const PoolSize Pools[10] = {
    { 0x8f5790, 0, 800000 },                                        // FEngMemoryPoolSize, as the mod names it
    { 0x7fa9c8, 11000, 22000 }, { 0x7fa9cc, 9000, 18000 }, { 0x7fa9d0, 16000, 32000 },     // CarLoaderPoolSizesD, KB
    { 0x7fa9d4, 11000, 22000 }, { 0x7fa9d8, 9000, 18000 }, { 0x7fa9dc, 16000, 32000 },     // CarLoaderPoolSizesR, KB
    { 0x79dc54, 60000, 120000 }, { 0x79dc58, 43000, 86000 }, { 0x79dc5c, 36000, 72000 },  // TrackStreamingPoolSizes, KB
};
// ePolySlotPool's size immediates in 0x48CD60 (MOD_SWITCHES), two blocks of it.
const uint32_t PolySlotBytes[4] = { 0x48cd62, 0x48cd6c, 0x48cd91, 0x48cda2 };
const int32_t StockPolySlots = 0x64000, ModPolySlots = 0xfa000;

// Game folder, guest block of TableBytes; Extra Customization's data.
void configure(const std::string& gameFolder, x86::reg32 tables, bool extraCustomization = false);
// [Main] EnableExtraCustomization: MapCarSlotToUnlockable, by car slot.
extern const int32_t Unlockables[UnlockableSlots];
x86::reg32 unlockablesTable();
// _RimBrands.ini's NumberOfRimBrands at configure; -1: no rim hooks.
int rimBrandCount();
bool removeRimSizeRestrictions();
// A guest copy of text, one per distinct text.
x86::reg32 guestText(const std::string& text);

// The cars as loaded and the values written for them.
struct CarLoad
{
    int cars = 0, arraySize = 0;
    int aiCars = 0, aiSuvs = 0, unlocked = 0;           // list lengths after the added cars
};
// LoaderCarInfo's cave 0x636BF7, after the car array store.
CarLoad carInfoLoaded();
// LoaderCarInfo's cave 0x636D6C; returns the part count.
int partsLoaded();
// LoaderPerformanceConfigChunk's cave at 0x5994BB.
void fillPerformanceConfig();
// Car count of the last carInfoLoaded, StockCars before it.
int carCount();

// The per-car keys, as the mod reads them.
bool canBeDrivenByAi(const std::string& carName);
bool initiallyUnlocked(const std::string& carName);

// One of the mod's ini files as its CIniReader reads it (case-sensitive), relative to the game folder.
class ModIni
{
public:
    explicit ModIni(const std::string& relativePath);
    ~ModIni();
    bool has(const char* section, const char* key) const;
    int readInteger(const char* section, const char* key, int fallback) const;
    // One quote stripped from each end, as ReadString does.
    std::string readString(const char* section, const char* key, const char* fallback) const;

private:
    struct Data;
    std::unique_ptr<Data> m_data;
};
const std::string& gameFolder();
// GetCarTypeName 0x610110: the name at the start of the car's CarTypeInfo.
std::string carTypeName(int carType);

// [CarRenderInfo] keys of the per-car file; HasSunroof etc. are the game's functions 0x60C850, 0x60C8F0, 0x60C8A0.
enum RenderKey { LinkLicensePlateToTrunk, ShowTrunkUnderInFE, RemoveCentreBrakeWithCustomSpoiler, HasSunroof };
// The car's value of key, gameValue when its file lacks it.
int carRenderInfo(int carType, RenderKey key, int gameValue);

}}

#endif
