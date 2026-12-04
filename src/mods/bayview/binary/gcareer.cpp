// Nikki GCareer.cs, Gameplay/*.cs, GameParts and Endscript *InCareerCommand: UG2 career read, write and in-career edits.
#include "gcareer.h"
#include "padding.h"

namespace ug2 { namespace bin {

namespace {

const uint32_t CareerId = 0x80034A10;
const uint32_t SubIds[14] = { 0x34A1D, 0x34A11, 0x34A12, 0x34A14, 0x34A15, 0x34A16, 0x34A17,
                              0x34A19, 0x34A18, 0x34A1A, 0x34A1B, 0x34A1C, 0x34A1E, 0x34A1F };
const size_t Max = 0x7FFFFFFF;

const char* const PartNames[0x56] = {
    "Engine", "ECU", "Suspension", "NOS", "Transmission", "WeightReduction", "Tires", "Brakes", "Turbo",
    "Aerodynamics", "Hoods", "Spoilers", "Wheels", "Brakelights", "Headlights", "AutosculptSkirt",
    "AutosculptRearBumper", "AutosculptFrontBumper", "WingMirrors", "RoofScoops", "Exhausts", "AftermarketBodykit",
    "Gauges", "HeadlightBulb", "NeonBody", "NeonEngine", "NeonCabin", "NeonTrunk", "NOSPurge", "TrunkAudio",
    "AudioComponents", "WindshieldTint", "Spinners", "SplitHoods", "DoorOpenings", "Hydraulics", "BodyPaintGloss",
    "BodyPaintMetallic", "BodyPaintPearl", "EnginePaint", "VinylsTear", "VinylsTearSet", "VinylsStripe",
    "VinylsStripeSet", "VinylsSplash", "VinylsSplashSet", "VinylsModern", "VinylsModernSet", "VinylsFlames",
    "VinylsFlamesSet", "VinylsLightning", "VinylsLightningSet", "VinylsRacing", "VinylsRacingSet", "VinylsTopLayer",
    "VinylsFlag", "VinylsFlagSet", "VinylsTribal", "VinylsTribalSet", "VinylsAftermarket", "VinylsSponsor",
    "VinylsUnique", "VinylsArtFactory", "VinylsBody", "VinylsWild", "VinylsWildSet", "VinylsHoods", "VinylsContest",
    "WingMirrorsCarbon", "RoofScoopsCarbon", "UnknownPart47", "UnknownPart48", "UnknownPart49", "SpoilersCarbon",
    "HoodsCarbon", "Decals", "RimPaint", "ExhaustPaint", "BrakePaint", "SpoilerPaint", "SpinnerPaint", "AudioPaint",
    "RoofScoopPaint", "WingMirrorPaint", "KitCarbon", "TrunkCarbon",
};

const char* const Roots[13] = { "BankTriggers", "GCareerBrands", "GCareerRaces", "GCareerStages", "GCarUnlocks",
                                "GShowcases", "PartPerformances", "PartUnlockables", "PerfSliderTunings",
                                "SMSMessages", "Sponsors", "WorldChallenges", "WorldShops" };

bool isRoot(const std::string& r)
{
    for (const char* n : Roots)
        if (r == n)
            return true;
    return false;
}

bool blank(const std::string& s)
{
    for (unsigned char c : s)
        if (!((c >= 0x09 && c <= 0x0D) || c == 0x20 || c == 0x85 || c == 0xA0))
            return false;
    return true;
}

// The string table and the file reader of one career.
struct In
{
    Reader& br;
    const Bytes* strr;
    const BinKeys* keys;
    BinKeys* addKeys;
    const std::function<bool(uint16_t)>* downhill;
    std::string error;

    std::string bs() { return binString(br.u32(), keys); }
    std::string str(uint16_t at)
    {
        if (!strr)
        {
            error = "GCareer has no string block";
            return std::string();
        }
        std::string s;
        size_t p = at;
        while (p < strr->size() && (*strr)[p])
            s.push_back(char((*strr)[p++]));
        if (p >= strr->size())
            error = "GCareer string past the string block";
        return s;
    }
};

struct Out
{
    Writer& strw;
    BinKeys* keys;
    uint32_t h(const std::string& s) { return binHash(s, keys); }
    uint16_t put(const std::string& s)
    {
        const uint16_t at = uint16_t(strw.pos());
        strw.text(s);
        return at;
    }
};

bool downhillRace(const gc::Race& r, const std::function<bool(uint16_t)>* f)
{
    if (r.behavior != 5 || !f || !*f)
        return false;
    for (const gc::Stage& s : r.stages)
        if ((*f)(s.trackId))
            return true;
    return false;
}

void readOpponent(In& in, gc::Opponent& o)
{
    o.name = in.str(in.br.u16());
    o.stats = in.br.u16();
    o.presetRide = in.bs();
    o.easy = in.br.u8();
    o.medium = in.br.u8();
    o.hard = in.br.u8();
    o.catchUp = in.br.u8();
}

void writeOpponent(Writer& bw, Out& out, const gc::Opponent& o)
{
    bw.u16(o.name.empty() ? 0 : out.put(o.name));
    bw.u16(o.stats);
    bw.u32(out.h(o.presetRide));
    bw.u8(o.easy);
    bw.u8(o.medium);
    bw.u8(o.hard);
    bw.u8(o.catchUp);
}

void readRace(In& in, gc::Race& r)
{
    Reader& br = in.br;
    r.name = in.str(br.u16());
    r.introMovie = in.str(br.u16());
    r.outroMovie = in.str(br.u16());
    r.eventTrigger = in.str(br.u16());
    br.skip(4);
    r.unlockMethod = br.u8();
    r.isSuv = br.u8();
    r.unused = br.u8();
    r.behavior = br.u8();
    switch (r.unlockMethod)
    {
    case 0: r.reqSpecRaceWon = in.bs(); break;
    case 3: br.skip(2); r.reqReg = br.u8(); br.skip(1); break;
    case 4: br.skip(1); r.reqReg = br.u8(); r.reqSpon = br.u8(); r.reqUrl = br.u8(); break;
    default: br.skip(4); break;
    }
    r.respect = br.i32();
    for (gc::Stage& s : r.stages)
    {
        s.trackId = br.u16();
        s.reverse = br.u8() % 2;
        s.laps = br.u8();
    }
    br.skip(4);
    r.playerCarType = in.bs();
    r.cash = br.i32();
    r.icon = br.u8();
    r.driveToGps = br.u8();
    r.traffic = br.u8();
    r.belongsToStage = br.u8();
    r.numMapItems = br.u8();
    r.pad1 = br.u8();
    r.u3a = br.u8();
    r.u3b = br.u8();
    r.gpsDestination = in.bs();
    br.skip(0x3C);
    r.numOpponents = br.u8();
    r.dragValue = br.u8();
    r.numStages = br.u8();
    r.hidden = br.u8();
    r.pad2 = br.i32();
    r.pad3 = br.i32();
    const size_t final = br.pos();
    br.seek(final - 0x48);
    const int first = downhillRace(r, in.downhill) ? 3 : 0;
    for (int i = 0; i < 5; ++i)
        if (i < first || r.numOpponents > i)
            readOpponent(in, r.opponents[i]);
    br.seek(final);
}

void writeRace(Writer& bw, Out& out, const gc::Race& r, const std::function<bool(uint16_t)>* downhill)
{
    const size_t start = bw.pos();
    bw.u16(out.put(r.name));
    bw.u16(r.introMovie.empty() ? 0 : out.put(r.introMovie));
    bw.u16(r.outroMovie.empty() ? 0 : out.put(r.outroMovie));
    bw.u16(r.eventTrigger.empty() ? 0 : out.put(r.eventTrigger));
    bw.u32(out.h(r.name));
    bw.u8(r.unlockMethod);
    bw.u8(r.isSuv);
    bw.u8(r.unused);
    bw.u8(r.behavior);
    switch (r.unlockMethod)
    {
    case 0: bw.u32(out.h(r.reqSpecRaceWon)); break;
    case 3: bw.u16(0); bw.u8(r.reqReg); bw.u8(0); break;
    case 4: bw.u8(0); bw.u8(r.reqReg); bw.u8(r.reqSpon); bw.u8(r.reqUrl); break;
    default: bw.u32(0); break;
    }
    bw.i32(r.respect);
    for (const gc::Stage& s : r.stages)
    {
        bw.u16(s.trackId);
        bw.u8(s.reverse);
        bw.u8(s.laps);
    }
    bw.u32(out.h(r.eventTrigger));
    bw.u32(out.h(r.playerCarType));
    bw.i32(r.cash);
    bw.u8(r.icon);
    bw.u8(r.driveToGps);
    bw.u8(r.traffic);
    bw.u8(r.belongsToStage);
    bw.u8(r.numMapItems);
    bw.u8(r.pad1);
    bw.u8(r.u3a);
    bw.u8(r.u3b);
    bw.u32(out.h(r.gpsDestination));
    const int first = downhillRace(r, downhill) ? 3 : 0;
    for (int i = 0; i < 5; ++i)
        if (i < first || r.numOpponents > i)
            writeOpponent(bw, out, r.opponents[i]);
    bw.zeros(start + 0x7C - bw.pos());
    bw.u8(r.numOpponents);
    bw.u8(r.dragValue);
    bw.u8(r.numStages);
    bw.u8(r.hidden);
    bw.i32(r.pad2);
    bw.i32(r.pad3);
}

void readShop(In& in, gc::Shop& s)
{
    Reader& br = in.br;
    s.name = br.text(0x20);
    s.introMovie = br.text(0x18);
    br.skip(4);
    const uint32_t key = br.u32();
    const std::string guess = "TRIGGER_" + s.name;
    s.trigger = key == binHash(guess, in.addKeys) ? guess : binString(key, in.keys);
    s.filename = br.text(0x10);
    s.type = br.u8();
    s.hidden = br.u8();
    br.skip(0x22);
    const uint32_t temp = br.u32();
    br.skip(0x24);
    s.unlockMethod = br.u8();
    s.belongsToStage = br.u8();
    br.skip(2);
    if (s.unlockMethod == 1)
        s.reqSpecRaceWon = binString(temp, in.keys);
    else if (s.unlockMethod >= 2 && s.unlockMethod <= 4)
        s.reqRacesWon = int32_t(temp);
}

void writeShop(Writer& bw, Out& out, const gc::Shop& s)
{
    out.strw.text(s.name);
    out.strw.text(s.filename);
    out.strw.text(s.trigger);
    bw.text(s.name, 0x20);
    bw.text(s.introMovie, 0x18);
    bw.u32(out.h(s.name));
    bw.u32(out.h(s.trigger));
    bw.text(s.filename, 0x10);
    bw.u8(s.type);
    bw.u8(s.hidden);
    bw.zeros(0x22);
    if (s.unlockMethod == 1)
        bw.u32(out.h(s.reqSpecRaceWon));
    else if (s.unlockMethod >= 2 && s.unlockMethod <= 4)
        bw.i32(s.reqRacesWon);
    else
        bw.u32(0);
    bw.zeros(0x24);
    bw.u8(s.unlockMethod);
    bw.u8(s.belongsToStage);
    bw.u16(0);
}

void readPartPerf(In& in, gc::PartPerf& p)
{
    Reader& br = in.br;
    p.partIndex = br.i32();
    p.name = in.bs();
    p.cost = br.i32();
    p.numBrands = br.i32();
    for (std::string& b : p.brands)
        b = in.bs();
    p.amplifier = br.f32();
    p.rangeX = br.f32();
    p.rangeY = br.f32();
    p.rangeZ = br.f32();
    p.replacedBy1 = br.i32();
    p.replacedBy2 = br.i32();
    br.skip(20);
}

void writePartPerf(Writer& bw, Out& out, const gc::PartPerf& p)
{
    bw.i32(p.partIndex);
    bw.u32(out.h(p.name));
    bw.i32(p.cost);
    bw.i32(p.numBrands);
    uint32_t keys[8];
    for (int i = 0; i < 8; ++i)
        keys[i] = out.h(p.brands[i]);
    for (uint32_t k : keys)
        bw.u32(k == 0 ? 0xFFFFFFFFu : k);
    bw.f32(p.amplifier);
    bw.f32(p.rangeX);
    bw.f32(p.rangeY);
    bw.f32(p.rangeZ);
    bw.i32(p.replacedBy1);
    bw.i32(p.replacedBy2);
    for (int i = 0; i < 5; ++i)
        bw.i32(-1);
}

void readShowcase(In& in, gc::Showcase& s)
{
    Reader& br = in.br;
    s.name = br.text(0x20);
    br.skip(4);
    s.photoType = br.u8();
    s.belongsToStage = br.u8();
    s.cash = br.i16();
    s.descLabel = in.bs();
    s.destination = in.bs();
    br.skip(4);
    s.u34 = br.u8();
    s.required = br.u8();
    br.skip(2);
    s.descAttrib = in.bs();
    s.visualRating = br.f32();
}

void writeShowcase(Writer& bw, Out& out, const gc::Showcase& s)
{
    out.strw.text(s.name);
    bw.text(s.name, 0x20);
    bw.u32(out.h(s.name));
    bw.u8(s.photoType);
    bw.u8(s.belongsToStage);
    bw.u16(uint16_t(s.cash));
    bw.u32(out.h(s.descLabel));
    bw.u32(out.h(s.destination));
    bw.u32(0);
    bw.u8(s.u34);
    bw.u8(s.required);
    bw.u16(0);
    bw.u32(out.h(s.descAttrib));
    bw.f32(s.visualRating);
}

void readMessage(In& in, gc::Message& m)
{
    Reader& br = in.br;
    m.name = in.str(br.u16());
    m.unlock = br.u8();
    m.storage = br.u8();
    m.autoOpen = br.u8();
    m.icon = br.u8();
    m.careerId = br.i16();
    switch (m.unlock)
    {
    case 0x1: m.specRaceWon = in.bs(); break;
    case 0x2: m.shopFound = in.bs(); break;
    case 0x3: m.timeElapsed = br.i32(); break;
    case 0x9: case 0xA: case 0xC: m.racesWon = br.i16(); m.belongsToStage = br.i16(); break;
    case 0xE: m.dvdUnlocked = br.i32(); break;
    case 0xF: m.freeroamTrigger = in.bs(); break;
    default: br.skip(4); break;
    }
    m.cash = br.i32();
    m.sender = in.bs();
}

void writeMessage(Writer& bw, Out& out, const gc::Message& m)
{
    bw.u16(out.put(m.name));
    bw.u8(m.unlock);
    bw.u8(m.storage);
    bw.u8(m.autoOpen);
    bw.u8(m.icon);
    bw.u16(uint16_t(m.careerId));
    switch (m.unlock)
    {
    case 0x1: bw.u32(out.h(m.specRaceWon)); break;
    case 0x2: bw.u32(out.h(m.shopFound)); break;
    case 0x3: bw.i32(m.timeElapsed); break;
    case 0x9: case 0xA: case 0xC: bw.u16(uint16_t(m.racesWon)); bw.u16(uint16_t(m.belongsToStage)); break;
    case 0xE: bw.i32(m.dvdUnlocked); break;
    case 0xF: bw.u32(out.h(m.freeroamTrigger)); break;
    default: bw.u32(0); break;
    }
    bw.i32(m.cash);
    bw.u32(out.h(m.sender));
}

void readSponsor(In& in, gc::Sponsor& s)
{
    Reader& br = in.br;
    s.name = in.str(br.u16());
    s.cashPerWin = br.i16();
    s.race1 = br.u8();
    s.race2 = br.u8();
    s.race3 = br.u8();
    br.skip(5);
    s.signBonus = br.i16();
    s.potentialBonus = br.i16();
}

void writeSponsor(Writer& bw, Out& out, const gc::Sponsor& s)
{
    bw.u16(out.put(s.name));
    bw.u16(uint16_t(s.cashPerWin));
    bw.u8(s.race1);
    bw.u8(s.race2);
    bw.u8(s.race3);
    bw.u8(0);
    bw.u32(out.h(s.name));
    bw.u16(uint16_t(s.signBonus));
    bw.u16(uint16_t(s.potentialBonus));
}

void readStage(In& in, gc::CareerStage& s)
{
    Reader& br = in.br;
    s.index = br.u8();
    s.sponsorsToChoose = br.u8();
    s.outrunCash = br.i16();
    s.u04 = br.i16();
    s.careerId = br.i16();
    for (std::string& sp : s.sponsors)
        sp = in.bs();
    for (int16_t& a : s.attrib)
        a = br.i16();
    s.u26 = br.i16();
    s.lastEvent = in.bs();
    for (uint8_t& b : s.bytes1)
        b = br.u8();
    s.u44 = br.f32();
    s.u48 = br.f32();
    s.u4c = br.f32();
}

void writeStage(Writer& bw, Out& out, const gc::CareerStage& s)
{
    bw.u8(s.index);
    bw.u8(s.sponsorsToChoose);
    bw.u16(uint16_t(s.outrunCash));
    bw.u16(uint16_t(s.u04));
    bw.u16(uint16_t(s.careerId));
    for (const std::string& sp : s.sponsors)
        bw.u32(out.h(sp));
    for (int16_t a : s.attrib)
        bw.u16(uint16_t(a));
    bw.u16(uint16_t(s.u26));
    bw.u32(out.h(s.lastEvent));
    for (uint8_t b : s.bytes1)
        bw.u8(b);
    bw.f32(s.u44);
    bw.f32(s.u48);
    bw.f32(s.u4c);
}

void readSlider(In& in, gc::SliderTuning& s)
{
    Reader& br = in.br;
    s.index = uint8_t(br.i32());
    s.level = br.u8();
    s.slide = br.u8();
    s.slamp = br.u8();
    br.skip(1);
    s.minRatio = br.f32();
    s.maxRatio = br.f32();
    s.spread1 = br.f32();
    s.spread2 = br.f32();
}

void writeSlider(Writer& bw, const gc::SliderTuning& s)
{
    bw.i32(s.index);
    bw.u8(s.level);
    bw.u8(s.slide);
    bw.u8(s.slamp);
    bw.u8(0);
    bw.f32(s.minRatio);
    bw.f32(s.maxRatio);
    bw.f32(s.spread1);
    bw.f32(s.spread2);
}

void readChallenge(In& in, gc::Challenge& c)
{
    Reader& br = in.br;
    c.name = in.str(br.u16());
    c.trigger = in.str(br.u16());
    c.belongsToStage = br.u16();
    c.unlockMethod = br.u8();
    c.racesWon = br.u8();
    c.sms = in.bs();
    c.destination = in.bs();
    c.timeLimit = br.i32();
    c.type = br.u8();
    c.part1 = int8_t(br.u8());
    c.part2 = int8_t(br.u8());
    c.part3 = int8_t(br.u8());
}

void writeChallenge(Writer& bw, Out& out, const gc::Challenge& c)
{
    bw.u16(out.put(c.name));
    bw.u16(out.put(c.trigger));
    bw.u16(c.belongsToStage);
    bw.u8(c.unlockMethod);
    bw.u8(c.racesWon);
    bw.u32(out.h(c.sms));
    bw.u32(out.h(c.destination));
    bw.i32(c.timeLimit);
    bw.u8(c.type);
    bw.u8(uint8_t(c.part1));
    bw.u8(uint8_t(c.part2));
    bw.u8(uint8_t(c.part3));
}

void readPartUnlock(In& in, gc::PartUnlock& p)
{
    Reader& br = in.br;
    const int32_t index = br.i32();
    if (index > 0x56)
        p.name = "UnknownPart" + std::to_string(index);
    else if (index >= 1)
        p.name = PartNames[index - 1];
    else
        in.error = "PartUnlockable index " + std::to_string(index) + " out of range";
    for (int l = 0; l < 3; ++l)
    {
        p.visual[l] = br.i16();
        p.price[l] = br.i16();
        p.method[l] = br.u8();
        br.skip(3);
        if (p.method[l] == 1)
            p.shop[l] = in.bs();
        else
        {
            p.racesWon[l] = br.u8();
            br.skip(1);
            p.stage[l] = br.u8();
            br.skip(1);
        }
    }
}

void writePartUnlock(Writer& bw, Out& out, const gc::PartUnlock& p)
{
    int32_t index = -1;
    for (int i = 0; i < 0x56; ++i)
        if (p.name == PartNames[i])
        {
            index = i + 1;
            break;
        }
    bw.i32(index);
    for (int l = 0; l < 3; ++l)
    {
        bw.u16(uint16_t(p.visual[l]));
        bw.u16(uint16_t(p.price[l]));
        bw.u8(p.method[l]);
        bw.u8(uint8_t(l + 1));
        bw.u16(0);
        if (p.method[l] == 1)
            bw.u32(out.h(p.shop[l]));
        else
        {
            bw.u16(p.racesWon[l]);
            bw.u16(p.stage[l]);
        }
    }
}

void readBankTrigger(In& in, gc::BankTrigger& b)
{
    Reader& br = in.br;
    b.cash = br.u16();
    b.unlocked = br.u8() == 0;
    b.bankIndex = br.u8();
    b.stagesCompleted = br.i32();
    b.name = in.bs();
}

void writeBankTrigger(Writer& bw, Out& out, const gc::BankTrigger& b)
{
    bw.u16(b.cash);
    bw.u8(b.unlocked ? 0 : 1);
    bw.u8(b.bankIndex);
    bw.i32(b.stagesCompleted);
    bw.u32(out.h(b.name));
}

void readCarUnlock(In& in, gc::CarUnlock& c)
{
    c.name = in.bs();
    c.event1 = in.bs();
    c.event2 = in.bs();
}

void writeCarUnlock(Writer& bw, Out& out, const gc::CarUnlock& c)
{
    bw.u32(out.h(c.name));
    bw.u32(out.h(c.event1));
    bw.u32(out.h(c.event2));
}

// Reads `count = size / unit` records of a sub-block at `at`.
template <typename T, typename F>
void readBlock(In& in, size_t at, int unit, std::vector<T>& list, F read)
{
    if (at == Max || !in.error.empty())
        return;
    in.br.seek(at);
    const int32_t count = in.br.i32() / unit;
    for (int32_t i = 0; i < count && in.br.ok() && in.error.empty(); ++i)
    {
        list.emplace_back();
        read(in, list.back());
    }
}

// Nikki GCareer.ReadStrings: name, then every string hashed.
void readStrings(In& in, size_t at, size_t existing, gc::Career& c)
{
    if (at == Max)
        return;
    Reader& br = in.br;
    br.seek(at);
    const int32_t size = br.i32();
    const size_t offset = br.pos();
    const size_t end = offset + size_t(int64_t(size));
    bool named = false;
    for (int i = 0; i < 4 && br.pos() < end && br.ok(); ++i)
    {
        if (i == 0)
            binHash(br.text(), in.addKeys);
        else if (i == 1)
            named = br.u32() == NikkiBlock;
        else if (i == 2 && named)
            c.name = br.text();
        else if (i == 3 && named)
            br.text();
    }
    if (!named)
    {
        br.seek(offset);
        c.name = existing == 0 ? "Main" : existing == 1 ? "Demo" : "Career" + std::to_string(existing);
    }
    while (br.pos() < end && br.ok())
    {
        if (br.pos() >= br.size())
        {
            in.error = "GCareer strings past the end of the file";
            return;
        }
        binHash(br.text(), in.addKeys);
    }
}

bool readCareer(const Bytes& file, size_t offset, size_t existing, BinKeys* keys,
                const std::function<bool(uint16_t)>* downhill, gc::Career& c, std::string* error)
{
    Reader br(file);
    br.seek(offset + 4);
    const int32_t size = br.i32();
    const size_t start = br.pos();
    if (!br.ok() || size < 0)
    {
        *error = "GCareer block header past the end";
        return false;
    }
    size_t at[14];
    for (size_t& a : at)
        a = Max;
    while (br.pos() < start + size_t(size))
    {
        const uint32_t id = br.u32();
        for (int i = 0; i < 14; ++i)
            if (id == SubIds[i])
                at[i] = br.pos();
        const int32_t skip = br.i32();
        if (!br.ok() || skip < 0)
        {
            *error = "GCareer sub-block past the end";
            return false;
        }
        br.skip(size_t(skip));
    }
    Bytes strings;
    bool haveStrings = false;
    if (at[0] != Max)
    {
        br.seek(at[0]);
        const int32_t total = br.i32();
        strings = br.bytes(total > 0 ? size_t(total) : 0);
        haveStrings = br.ok();
    }
    In in{ br, haveStrings ? &strings : nullptr, keys, keys, downhill, std::string() };
    readStrings(in, at[0], existing, c);
    readBlock(in, at[1], 0x88, c.races, readRace);
    readBlock(in, at[2], 0xA0, c.shops, readShop);
    readBlock(in, at[3], 0x44, c.brands, [](In& i, gc::Brand& b) {
        b.name = i.br.text(0x20);
        b.ingameName = i.br.text(0x20);
        i.br.skip(4);
    });
    if (at[4] != Max && in.error.empty())
    {
        br.seek(at[4]);
        const int32_t count = br.i32() / 0x17C;
        for (int32_t loop = 0; loop < count && br.ok() && in.error.empty(); ++loop)
        {
            const int32_t index = br.i32(), level = br.i32(), total = br.i32();
            for (int32_t i = 0; i < total && br.ok(); ++i)
            {
                c.partPerfs.emplace_back();
                gc::PartPerf& p = c.partPerfs.back();
                readPartPerf(in, p);
                p.type = index;
                p.level = level;
                p.index = i;
            }
            for (int32_t i = total; i < 4; ++i)
                br.skip(0x5C);
        }
    }
    readBlock(in, at[5], 0x40, c.showcases, readShowcase);
    readBlock(in, at[6], 0x14, c.messages, readMessage);
    readBlock(in, at[7], 0x10, c.sponsors, readSponsor);
    readBlock(in, at[8], 0x50, c.stages, readStage);
    readBlock(in, at[9], 0x18, c.sliders, readSlider);
    readBlock(in, at[10], 0x18, c.challenges, readChallenge);
    readBlock(in, at[11], 0x28, c.partUnlocks, readPartUnlock);
    readBlock(in, at[12], 0xC, c.bankTriggers, readBankTrigger);
    readBlock(in, at[13], 0xC, c.carUnlocks, readCarUnlock);
    if (!in.error.empty())
    {
        *error = in.error;
        return false;
    }
    if (!br.ok())
    {
        *error = "GCareer data past the end";
        return false;
    }
    return true;
}

// A sub-block: id, size, then the records.
template <typename T, typename F>
Bytes block(uint32_t id, const std::vector<T>& list, size_t unit, F write)
{
    Writer bw;
    bw.u32(id);
    bw.u32(uint32_t(list.size() * unit));
    for (const T& x : list)
        write(bw, x);
    return bw.out();
}

Bytes writeCareer(const gc::Career& c, const std::string& mark, BinKeys* keys,
                  const std::function<bool(uint16_t)>* downhill)
{
    Writer strw;
    Out out{ strw, keys };
    strw.u8(0);
    strw.u32(NikkiBlock);
    strw.text(c.name);
    strw.text(mark);
    Bytes blocks[13];
    blocks[0] = block(0x34A11, c.races, 0x88, [&](Writer& w, const gc::Race& r) { writeRace(w, out, r, downhill); });
    blocks[1] = block(0x34A12, c.shops, 0xA0, [&](Writer& w, const gc::Shop& s) { writeShop(w, out, s); });
    blocks[2] = block(0x34A14, c.brands, 0x44, [&](Writer& w, const gc::Brand& b) {
        strw.text(b.name);
        w.text(b.name, 0x20);
        w.text(b.ingameName, 0x20);
        w.u32(out.h(b.name));
    });
    {
        Writer bw;
        bw.u32(0x34A15);
        bw.u32(0x2C88);
        for (int32_t loop = 0; loop < 10; ++loop)
            for (int32_t i = 1; i < 4; ++i)
            {
                bw.i32(loop);
                bw.i32(i);
                const size_t at = bw.pos();
                bw.i32(-1);
                uint32_t count = 0;
                for (int32_t k = 0; k < 4; ++k)
                {
                    const gc::PartPerf* part = nullptr;
                    for (const gc::PartPerf& p : c.partPerfs)
                        if (p.type == loop && p.level == i && p.index == k)
                        {
                            part = &p;
                            break;
                        }
                    if (!part)
                        bw.zeros(0x5C);
                    else
                    {
                        writePartPerf(bw, out, *part);
                        ++count;
                    }
                }
                bw.patch32(at, count);
            }
        blocks[3] = bw.out();
    }
    blocks[4] = block(0x34A16, c.showcases, 0x40, [&](Writer& w, const gc::Showcase& s) { writeShowcase(w, out, s); });
    blocks[5] = block(0x34A17, c.messages, 0x14, [&](Writer& w, const gc::Message& m) { writeMessage(w, out, m); });
    blocks[6] = block(0x34A19, c.sponsors, 0x10, [&](Writer& w, const gc::Sponsor& s) { writeSponsor(w, out, s); });
    blocks[7] = block(0x34A18, c.stages, 0x50, [&](Writer& w, const gc::CareerStage& s) { writeStage(w, out, s); });
    blocks[8] = block(0x34A1A, c.sliders, 0x18, [&](Writer& w, const gc::SliderTuning& s) { writeSlider(w, s); });
    blocks[9] = block(0x34A1B, c.challenges, 0x18, [&](Writer& w, const gc::Challenge& x) { writeChallenge(w, out, x); });
    blocks[10] = block(0x34A1C, c.partUnlocks, 0x28, [&](Writer& w, const gc::PartUnlock& p) { writePartUnlock(w, out, p); });
    blocks[11] = block(0x34A1E, c.bankTriggers, 0xC, [&](Writer& w, const gc::BankTrigger& b) { writeBankTrigger(w, out, b); });
    blocks[12] = block(0x34A1F, c.carUnlocks, 0xC, [&](Writer& w, const gc::CarUnlock& x) { writeCarUnlock(w, out, x); });
    strw.align(4);
    size_t size = 8 + strw.pos();
    for (const Bytes& b : blocks)
        size += b.size();
    Writer w;
    w.u32(CareerId);
    w.u32(uint32_t(size));
    w.u32(0x34A1D);
    w.u32(uint32_t(strw.pos()));
    w.bytes(strw.out());
    for (const Bytes& b : blocks)
        w.bytes(b);
    return w.out();
}

// Nikki GCarUnlock.CollectionName setter checks.
bool checkName(const std::vector<gc::CarUnlock>& list, const std::string& name, std::string* error)
{
    if (blank(name))
    {
        *error = "This value cannot be left empty.";
        return false;
    }
    if (name.find(' ') != std::string::npos)
    {
        *error = "CollectionName cannot contain whitespace.";
        return false;
    }
    for (const gc::CarUnlock& c : list)
        if (c.name == name)
        {
            *error = "Collection with name provided already exists";
            return false;
        }
    return true;
}

gc::CarUnlock* findUnlock(std::vector<gc::CarUnlock>& list, const std::string& name)
{
    for (gc::CarUnlock& c : list)
        if (c.name == name)
            return &c;
    return nullptr;
}

std::string unsupported(const std::string& root)
{
    return "Root " + root + " is not supported by this port (only GCarUnlocks)";
}

}

bool GCareers::disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error)
{
    m_careers.clear();
    for (size_t off : offsets)
    {
        gc::Career c;
        if (!readCareer(file, off, m_careers.size(), m_keys, &m_downhill, c, error))
            return false;
        if (!find(c.name))
            m_careers.push_back(std::move(c));
    }
    return true;
}

bool GCareers::assemble(Writer& w, const std::string& mark, std::string*)
{
    Alignment a;
    a.align = 0x80;
    for (const gc::Career& c : m_careers)
    {
        generatePadding(w, mark, a);
        w.bytes(writeCareer(c, mark, m_keys, &m_downhill));
    }
    return true;
}

const gc::Career* GCareers::find(const std::string& name) const
{
    for (const gc::Career& c : m_careers)
        if (c.name == name)
            return &c;
    return nullptr;
}

gc::Career* GCareers::career(const std::string& name, std::string* error)
{
    for (gc::Career& c : m_careers)
        if (c.name == name)
            return &c;
    *error = "Collection named " + name + " does not exist";
    return nullptr;
}

bool GCareers::copy(const std::string& name, const std::string& root, const std::string& from, const std::string& to,
                    std::string* error)
{
    gc::Career* c = career(name, error);
    if (!c)
        return false;
    if (root == "PartUnlockables")
    {
        *error = "PartUnlockables cannot be copied";
        return false;
    }
    if (!isRoot(root))
    {
        *error = "Root named " + root + " does not exist";
        return false;
    }
    if (root != "GCarUnlocks")
    {
        *error = unsupported(root);
        return false;
    }
    const gc::CarUnlock* source = findUnlock(c->carUnlocks, from);
    if (!source)
    {
        *error = "Collection " + from + " does not exist";
        return false;
    }
    if (!checkName(c->carUnlocks, to, error))
        return false;
    binHash(to, m_keys);
    gc::CarUnlock copy = *source;
    copy.name = to;
    c->carUnlocks.push_back(copy);
    return true;
}

bool GCareers::add(const std::string& name, const std::string& root, const std::string& collection, std::string* error)
{
    gc::Career* c = career(name, error);
    if (!c)
        return false;
    if (root == "PartUnlockables")
    {
        *error = "PartUnlockables cannot be added";
        return false;
    }
    if (!isRoot(root))
    {
        *error = "Root named " + collection + " does not exist";
        return false;
    }
    if (root != "GCarUnlocks")
    {
        *error = unsupported(root);
        return false;
    }
    if (!checkName(c->carUnlocks, collection, error))
        return false;
    binHash(collection, m_keys);
    gc::CarUnlock u;
    u.name = collection;
    c->carUnlocks.push_back(u);
    return true;
}

bool GCareers::update(const std::string& name, const std::string& root, const std::string& collection,
                      const std::string& property, const std::string& value, std::string* error)
{
    gc::Career* c = career(name, error);
    if (!c)
        return false;
    gc::CarUnlock* u = root == "GCarUnlocks" ? findUnlock(c->carUnlocks, collection) : nullptr;
    if (!u && root == "GCarUnlocks")
    {
        *error = "Collection named " + collection + " does not exist";
        return false;
    }
    if (!u)
    {
        *error = isRoot(root) ? unsupported(root) : "Collection named " + collection + " does not exist";
        return false;
    }
    if (property == "ReqEventCompleted1")
        u->event1 = value;
    else if (property == "ReqEventCompleted2")
        u->event2 = value;
    else if (property == "CollectionName")
    {
        if (!checkName(c->carUnlocks, value, error))
            return false;
        u->name = value;
    }
    else if (property == "BinKey" || property == "VltKey" || property == "GameINT" || property == "GameSTR" ||
             property == "Career")
    {
        *error = "Field or property named " + property + " is not accessible";
        return false;
    }
    else
    {
        *error = "Field named " + property + " does not exist";
        return false;
    }
    return true;
}

std::unique_ptr<GCareers> makeGCareers(BinKeys* keys)
{
    return std::unique_ptr<GCareers>(new GCareers(keys));
}

} }
