// Nikki UG2 TrackManager.cs and Class/Track.cs: read and write (no import: Bayview has none).
#include "tracks.h"
#include "padding.h"

namespace ug2 { namespace bin {

namespace {

const size_t TrackSize = 0x128;

struct Track
{
    std::string name;
    uint16_t number = 0;                       // UInt16.Parse(name)
    std::string raceDescription, trackDirectory, regionName, regionDirectory, locationDirectory;
    int32_t locationIndex = 0, locationType = 0, driftType = 0;
    uint8_t isValid = 0, reverseVersionExists = 0, isPerformanceTuning = 0;
    bool looping = false;
    std::string sunInfoName;
    int32_t gameplayMode = 0;
    uint32_t raceLength = 0, timeForward = 0, timeReverse = 0;
    int32_t scoreForward = 0, scoreReverse = 0;
    uint32_t mapOffsetX = 0, mapOffsetY = 0, mapWidth = 0;
    float mapRotation = 0, startgridAngle = 0, finishlineAngle = 0;
    uint32_t mapZoomIn = 0;
    uint8_t difficultyForward = 0, difficultyReverse = 0;
    int16_t shortcutSeconds = 0, driftSecondsMin = 0, driftSecondsMax = 0;
    uint8_t traffic[10] = {};                  // MaxTrafficCars_0_0 to 3_1, near startgrid, near finishline
    int16_t carRaceStartConfig = 0;
    uint32_t trafficFloats[8] = {};            // TrafMinInitDist (4), TrafOncomingFraction (4)
    uint32_t menuMap[3] = {};
    int32_t menuMapStartZoomed = 0;
};

float angle(uint16_t v)
{
    return float(v) * 180 / 32768;
}

uint16_t unangle(float a)
{
    return uint16_t(int32_t(a / 180 * 32768));
}

void read(Reader& r, const BinKeys* keys, Track* t)
{
    t->raceDescription = r.text(0x20);
    t->trackDirectory = r.text(0x20);
    t->regionName = r.text(0x8);
    t->regionDirectory = r.text(0x20);
    t->locationIndex = r.i32();
    t->locationDirectory = r.text(0x10);
    t->locationType = r.i32();
    t->driftType = r.i32();
    t->isValid = r.u8();
    t->looping = r.u8() == 0;
    t->reverseVersionExists = r.u8();
    r.skip(1);
    t->isPerformanceTuning = r.u8();
    r.skip(1);
    t->number = r.u16();
    t->name = std::to_string(t->number);
    r.skip(4);
    t->sunInfoName = binString(r.u32(), keys);
    t->gameplayMode = r.i32();
    t->raceLength = r.u32();
    t->timeForward = r.u32();
    t->timeReverse = r.u32();
    t->scoreForward = r.i32();
    t->scoreReverse = r.i32();
    t->mapOffsetX = r.u32();
    t->mapOffsetY = r.u32();
    t->mapWidth = r.u32();
    t->mapRotation = angle(r.u16());
    t->startgridAngle = angle(r.u16());
    t->finishlineAngle = angle(r.u16());
    r.skip(2);
    t->mapZoomIn = r.u32();
    t->difficultyForward = uint8_t(r.i32());
    t->difficultyReverse = uint8_t(r.i32());
    r.skip(0x18);
    t->shortcutSeconds = r.i16();
    t->driftSecondsMin = r.i16();
    t->driftSecondsMax = r.i16();
    r.skip(2);
    for (uint8_t& v : t->traffic)
        v = r.u8();
    t->carRaceStartConfig = r.i16();
    for (uint32_t& v : t->trafficFloats)
        v = r.u32();
    for (uint32_t& v : t->menuMap)
        v = r.u32();
    t->menuMapStartZoomed = r.i32();
}

void write(Writer& w, BinKeys* keys, const Track& t)
{
    w.text(t.raceDescription, 0x20);
    w.text(t.trackDirectory, 0x20);
    w.text(t.regionName, 0x8);
    w.text(t.regionDirectory, 0x20);
    w.i32(t.locationIndex);
    w.text(t.locationDirectory, 0x10);
    w.i32(t.locationType);
    w.i32(t.driftType);
    w.u8(t.isValid);
    w.u8(t.looping ? 0 : 1);
    w.u8(t.reverseVersionExists);
    w.u8(0);
    w.u8(t.isPerformanceTuning);
    w.u8(0);
    w.u16(t.number);
    w.u16(t.number);
    w.u16(0);
    w.u32(binHash(t.sunInfoName, keys));
    w.i32(t.gameplayMode);
    w.u32(t.raceLength);
    w.u32(t.timeForward);
    w.u32(t.timeReverse);
    w.i32(t.scoreForward);
    w.i32(t.scoreReverse);
    w.u32(t.mapOffsetX);
    w.u32(t.mapOffsetY);
    w.u32(t.mapWidth);
    w.u16(unangle(t.mapRotation));
    w.u16(unangle(t.startgridAngle));
    w.u16(unangle(t.finishlineAngle));
    w.u16(0);
    w.u32(t.mapZoomIn);
    w.i32(t.difficultyForward);
    w.i32(t.difficultyReverse);
    for (int i = 0; i < 6; ++i)
        w.i32(-1);
    w.u16(uint16_t(t.shortcutSeconds));
    w.u16(uint16_t(t.driftSecondsMin));
    w.u16(uint16_t(t.driftSecondsMax));
    w.u16(0);
    for (uint8_t v : t.traffic)
        w.u8(v);
    w.u16(uint16_t(t.carRaceStartConfig));
    for (uint32_t v : t.trafficFloats)
        w.u32(v);
    for (uint32_t v : t.menuMap)
        w.u32(v);
    w.i32(t.menuMapStartZoomed);
}

class Tracks : public Manager
{
public:
    explicit Tracks(BinKeys* keys) : m_keys(keys) {}
    const char* name() const override { return "Tracks"; }
    bool contains(const std::string& collection) const override { return find(collection) >= 0; }

    bool disassemble(const Bytes& file, const std::vector<size_t>& offsets, std::string* error) override
    {
        Reader r(file);
        for (size_t off : offsets)
        {
            r.seek(off + 4);
            const int32_t count = r.i32() / int32_t(TrackSize);
            for (int32_t i = 0; i < count; ++i)
            {
                Track t;
                read(r, m_keys, &t);
                if (!r.ok())
                {
                    *error = "Tracks block runs past the end of the file";
                    return false;
                }
                if (find(t.name) < 0)
                    m_list.push_back(std::move(t));
            }
        }
        return true;
    }

    bool assemble(Writer& w, const std::string& mark, std::string*) override
    {
        if (m_list.empty())
            return true;
        generatePadding(w, mark, Alignment());
        w.u32(TracksId);
        w.u32(uint32_t(m_list.size() * TrackSize));
        for (const Track& t : m_list)
            write(w, m_keys, t);
        return true;
    }

private:
    int find(const std::string& collection) const
    {
        for (size_t i = 0; i < m_list.size(); ++i)
            if (m_list[i].name == collection)
                return int(i);
        return -1;
    }

    BinKeys* m_keys;
    std::vector<Track> m_list;
};

}

std::unique_ptr<Manager> makeTracks(BinKeys* keys)
{
    return std::unique_ptr<Manager>(new Tracks(keys));
}

} }
