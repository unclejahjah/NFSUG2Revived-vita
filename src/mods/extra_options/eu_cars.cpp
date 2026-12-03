// Extra Options' download: the EU cars, unpacked straight to CARS. Only EU Car Content needs them.

#include "eu_cars.h"
#include "../mod.h"

namespace ug2 { namespace mods {

namespace
{

struct Pinned
{
    uint64_t bytes;
    const char* sha256;
};

// By eucars::Cars and eucars::CarFiles.
const Pinned CarBytes[2][4] =
{
    {
        { 7730192, "0720c31e17ab027d054114d6c4f5cbc14ce41c25b1b8b956ffa171191b20456c" },
        { 752384, "f7d8e61a42cc96365b66e68fd1214e3e372fc133e68812cb8d75c2fe21ccbcb7" },
        { 14542016, "a4770f7b26e238284d408c5b3688d48648a01108cdab51892a24ba9afba46099" },
        { 32608, "8bf54df5d8a8aa0726b1acc7db98dd264a828761162c332ac67bce0b68188ee0" },
    },
    {
        { 7456896, "be05a03516f6e4c3a06cabcf2e150dc0f6a5cd40e91940847e257867c178ae33" },
        { 848128, "cd2f633cd7a32614f7fb81bf785a4dcf067dcfca22bb84c26af9dff94e7a1bd3" },
        { 14280896, "2d8eb13f4d4acd5ce3a63907acf2dee5f5459583505459b6332365c1c8f25bd3" },
        { 32704, "7d36c0dec41a5e0275417fc527f5ccb70b58dfad88e8e94c7bf9736c9bff156c" },
    },
};

std::vector<FileLocation> carFiles()
{
    std::vector<FileLocation> files;
    for (int car = 0; car < 2; ++car)
        for (int file = 0; file < 4; ++file)
        {
            const std::string path = std::string("CARS/") + eucars::Cars[car] + "/" + eucars::CarFiles[file];
            files.push_back({ path, path, CarBytes[car][file].bytes, CarBytes[car][file].sha256 });
        }
    return files;
}

}

Download euCarsDownload()
{
    // ExtraOptions 5.1.0.1340 [Gameplay] UnlockRegionalCars: the EU cars of "Regional US and EU Cars REUP"
    return {
        "EU Car Content",
        "",
        "MediaFire, via nfsmods.xyz",
        {
            {
                "https://www.mediafire.com/file/ayagoftrnkmuzrn/Regional_US_and_EU_Cars.zip/file",
                "https://download#.mediafire.com/*/ayagoftrnkmuzrn/*",
                "Regional US and EU Cars.zip",
                73056710, "3af185903b45cff153eb4ee7f333d50e9b122128082d54ae0597ee6ca28cb6e4",
                carFiles(),
                "Regional_US_and_EU_Cars.zip",
            },
        },
        "",
        0,
    };
}

}}
