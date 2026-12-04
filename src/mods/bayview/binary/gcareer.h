// Nikki GCareerManager/GCareer (UG2): career chunks 0x80034A10 with their 13 sub-collections, plus Endscript's in-career commands.
#pragma once
#include "binkeys.h"
#include "manager.h"
#include <functional>
#include <memory>

namespace ug2 { namespace bin {

namespace gc {

struct Stage
{
    uint16_t trackId = 0;
    uint8_t reverse = 0, laps = 0;
};

struct Opponent
{
    std::string name, presetRide = "RANDOM";
    uint16_t stats = 0;
    uint8_t easy = 0, medium = 0, hard = 0, catchUp = 0;
};

struct Race
{
    std::string name, introMovie, outroMovie, eventTrigger, reqSpecRaceWon, playerCarType, gpsDestination;
    uint8_t unlockMethod = 0, isSuv = 0, unused = 0, behavior = 0;
    uint8_t reqSpon = 0, reqReg = 0, reqUrl = 0;
    int32_t respect = 0, cash = 0, pad2 = 0, pad3 = 0;
    Stage stages[4];
    uint8_t icon = 0, driveToGps = 0, traffic = 0, belongsToStage = 0, numMapItems = 0, pad1 = 0, u3a = 0, u3b = 0;
    Opponent opponents[5];
    uint8_t numOpponents = 0, dragValue = 0, numStages = 0, hidden = 0;
};

struct Shop
{
    std::string name, introMovie, trigger, filename, reqSpecRaceWon;
    uint8_t type = 0, hidden = 0, unlockMethod = 0, belongsToStage = 0;
    int32_t reqRacesWon = 0;
};

struct Brand
{
    std::string name, ingameName;
};

struct PartPerf
{
    std::string name, brands[8];
    int32_t type = 0, level = 0, partIndex = 0, index = 0, cost = 0, numBrands = 0, replacedBy1 = -1, replacedBy2 = -1;
    float amplifier = 0, rangeX = -1, rangeY = -1, rangeZ = -1;
};

struct Showcase
{
    std::string name, descLabel, destination, descAttrib;
    uint8_t photoType = 0, belongsToStage = 0, u34 = 0, required = 0;
    int16_t cash = 0;
    float visualRating = 0;
};

struct Message
{
    std::string name, specRaceWon, shopFound, freeroamTrigger, sender;
    uint8_t unlock = 0, storage = 0, autoOpen = 0, icon = 0;
    int16_t careerId = 0, racesWon = 0, belongsToStage = 0;
    int32_t timeElapsed = 0, dvdUnlocked = 0, cash = 0;
};

struct Sponsor
{
    std::string name;
    int16_t cashPerWin = 0, signBonus = 0, potentialBonus = 0;
    uint8_t race1 = 0, race2 = 0, race3 = 0;
};

struct CareerStage
{
    uint8_t index = 0, sponsorsToChoose = 0;
    int16_t outrunCash = 0, u04 = 0, careerId = 0, attrib[5] = {}, u26 = 0;
    std::string sponsors[5], lastEvent;
    uint8_t bytes1[24] = {};                   // 0x2C..0x43
    float u44 = 0, u48 = 0, u4c = 0;
};

struct SliderTuning
{
    uint8_t index = 0, level = 0, slide = 0, slamp = 0;
    float minRatio = 0, maxRatio = 0, spread1 = 0, spread2 = 0;
};

struct Challenge
{
    std::string name, trigger, sms, destination;
    uint16_t belongsToStage = 0;
    uint8_t unlockMethod = 0, racesWon = 0, type = 0;
    int32_t timeLimit = 0;
    int8_t part1 = 0, part2 = 0, part3 = 0;
};

struct PartUnlock
{
    std::string name;
    int16_t visual[3] = {}, price[3] = {};
    uint8_t method[3] = {}, racesWon[3] = {}, stage[3] = {};
    std::string shop[3];
};

struct BankTrigger
{
    std::string name;
    uint16_t cash = 0;
    bool unlocked = false;
    uint8_t bankIndex = 0;
    int32_t stagesCompleted = 0;
};

struct CarUnlock
{
    std::string name, event1, event2;
};

struct Career
{
    std::string name;
    std::vector<Race> races;
    std::vector<Shop> shops;
    std::vector<Brand> brands;
    std::vector<PartPerf> partPerfs;
    std::vector<Showcase> showcases;
    std::vector<Message> messages;
    std::vector<Sponsor> sponsors;
    std::vector<CareerStage> stages;
    std::vector<SliderTuning> sliders;
    std::vector<Challenge> challenges;
    std::vector<PartUnlock> partUnlocks;
    std::vector<BankTrigger> bankTriggers;
    std::vector<CarUnlock> carUnlocks;
};

}

class GCareers : public Manager
{
public:
    explicit GCareers(BinKeys* keys) : m_keys(keys) {}
    const char* name() const override { return "GCareers"; }
    bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) override;
    bool assemble(Writer& w, const std::string& mark, std::string* error) override;
    bool contains(const std::string& collection) const override { return find(collection) != nullptr; }

    // Datamap.Tracks lookup: true when the track's DriftType is DOWNHILL.
    void setDownhill(std::function<bool(uint16_t trackId)> f) { m_downhill = std::move(f); }

    // Endscript copy_incareer: GCareer.CloneCollection(to, from, root).
    bool copy(const std::string& career, const std::string& root, const std::string& from, const std::string& to,
              std::string* error);
    // Endscript add_incareer: GCareer.AddCollection(collection, root).
    bool add(const std::string& career, const std::string& root, const std::string& collection, std::string* error);
    // Endscript update_incareer (8 arguments): Collectable.SetValue.
    bool update(const std::string& career, const std::string& root, const std::string& collection,
                const std::string& property, const std::string& value, std::string* error);

    const gc::Career* find(const std::string& career) const;
    const std::vector<gc::Career>& careers() const { return m_careers; }

private:
    gc::Career* career(const std::string& name, std::string* error);
    BinKeys* m_keys;
    std::function<bool(uint16_t)> m_downhill;
    std::vector<gc::Career> m_careers;
};

std::unique_ptr<GCareers> makeGCareers(BinKeys* keys);

} }
