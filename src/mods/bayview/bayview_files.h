#ifndef LAUNCHER_BAYVIEW_FILES_H_
#define LAUNCHER_BAYVIEW_FILES_H_

// Pinned files of the Bayview's Best 2.0.1 install: paths, sizes and SHA-256 only, no data. Shared by the installer
// and the Mods tab's download entry.

#include <cstdint>
#include <vector>

namespace ug2 { namespace bayview {

const char* const Name = "bayview";         // mods/bayview
const char* const Version = "2.0.1";

enum Car { Gs300, CivicEg, Fx45, CorvetteC5, CarCount };

struct PinnedFile
{
    const char* path;           // mod: relative to the unpacked archive's root; base: to the game folder
    uint64_t size;
    const char* sha256;
    int car;                    // mod files: the Car whose install reads it, -1 for every install
};

// The v2.0.1 archive's files the endscripts can read.
inline const std::vector<PinnedFile>& modFiles()
{
    static const std::vector<PinnedFile> files = {
        { "MODCARS/CIVICEG/CarSoundData/CarTypeMapping/CIVICEG.ini", 37, "98b7d5bc4e902c76fb923cbcdaabc63cbbb4f6c9288fbf87ca68e36e9f3e33e8", CivicEg },
        { "MODCARS/CIVICEG/CarTypeInfos/CIVICEG.bin", 2292, "a4b6d4d4f156a19827a47f3830522c2cca65eca74aa8c08e12ca87d3bd043453", CivicEg },
        { "MODCARS/CIVICEG/CIVICEG/GEOMETRY.BIN", 6286908, "7b9d6a3dd9ac26cbc73359a84a434bed5223f041451e0bef73ece6c010977b4f", CivicEg },
        { "MODCARS/CIVICEG/CIVICEG/PARTS_ANIMATIONS.bin", 32624, "74ecef66f8363951b04acb55c36a7e102f93eb886532a7ed421b0478f6801ff6", CivicEg },
        { "MODCARS/CIVICEG/CIVICEG/TEXTURES.BIN", 643456, "00d81fa9994e8449e09ed0d798b6704b368e6351f725ae01b3a9aa2958951073", CivicEg },
        { "MODCARS/CIVICEG/CIVICEG/VINYLS.BIN", 14964032, "eeeb5cf7f861036dc91c2d84db25c4ed7ca10243781fcd81177169bd535049cf", CivicEg },
        { "MODCARS/CIVICEG/DBModelParts/CIVICEG.bin", 31870, "83892c4a7b27af35a8effafd5d39430b59de446d0ea8692d24c40b4d24dd9aea", CivicEg },
        { "MODCARS/CIVICEG/Language/Language.end", 2396, "882c6dbb6250e16f4d6bf7b3f008f8d304a5e6bc21198da7a593707988c70f56", -1 },
        { "MODCARS/CIVICEG/SECONDARY_LOGO_CIVICEG.dds", 16512, "4b15320b8ea69bbf446abf3c0746750f249c842922d124ec88e679301ae79e9c", CivicEg },
        { "MODCARS/CIVICEG/Setup.end", 1718, "66a53eb4799702dfd2a43c9d8e77491b53786a1c4322c0d92ad2bd6bb8639323", -1 },
        { "MODCARS/CIVICEG/SlotOverrides/CIVICEG_PART_SPOILER.bin", 71, "57289ca5d759635e36e18ed35f9fddedb262334628d4386be698dcd6d59b882f", CivicEg },
        { "MODCARS/CIVICEG/Uninstall/Language/Language.end", 2186, "9d6573eb4b376282a15c09cd177502768658d0c52aaf0e31a3f582c57c4e78b2", -1 },
        { "MODCARS/CIVICEG/Uninstall/Uninstall.end", 1167, "f25b6c073d00ce5de5aed4baf977901dfc476748f21e89d7cc77f246f21e2a07", -1 },
        { "MODCARS/CIVICEG/UnlimiterData/CIVICEG.ini", 4051, "3c35c289f4c3b8534b6389a163ce18d26479d24db8fb8ecedb3c3e390bf4fb09", CivicEg },
        { "MODCARS/CORVETTEC5/CARSELECT_MANUFACTURER_CORVETTE.dds", 32896, "52b54ab64e0f776841601d79be81ed4bb8691cf3193a9a4431bef5872333515d", CorvetteC5 },
        { "MODCARS/CORVETTEC5/CarTypeInfos/CORVETTEC5.bin", 2292, "70e9dba2c4702045f8d7c92958a7fec7b7fae2a4685b952414fb77cfc3a7c081", CorvetteC5 },
        { "MODCARS/CORVETTEC5/CORVETTEC5/GEOMETRY.BIN", 8857840, "0931f92ce4812e40a0140e8dcaf6260045a7a0c4437395188160100cef3dd43c", CorvetteC5 },
        { "MODCARS/CORVETTEC5/CORVETTEC5/PARTS_ANIMATIONS.bin", 32608, "17880b0a0ebd57c8d7a76d736b88ecb9f0bc7ec845cb4ad724b5ec6f64fd29ea", CorvetteC5 },
        { "MODCARS/CORVETTEC5/CORVETTEC5/TEXTURES.BIN", 700672, "52dc355978c6ae37a77d6bef206affa0568eb83079dba7b9b7ffe14e24d97d6d", CorvetteC5 },
        { "MODCARS/CORVETTEC5/CORVETTEC5/VINYLS.BIN", 15962752, "8e2c9b0d87e4adbb32b42b01f4c8d08d6ba964e2c8e33ca1558723d54d2827dc", CorvetteC5 },
        { "MODCARS/CORVETTEC5/DBModelParts/CORVETTEC5.bin", 42452, "e91f38365f2a44dd6d8683aa0f852bf9cacf5e5fee6c9dbb8310bbd4394d84a7", CorvetteC5 },
        { "MODCARS/CORVETTEC5/Language/Language.end", 2456, "d9d02e74aff11e21f981a69cb70c69eb9ccaf78c50268a585b9923089056146b", -1 },
        { "MODCARS/CORVETTEC5/Materials/GAUGE.bin", 154, "a5be24616e9da385a5ebe285d7237918917eb314837a7d260a53cda60f94d6fb", CorvetteC5 },
        { "MODCARS/CORVETTEC5/scripts/CarSoundData/CarDataMapping/55.ini", 243, "45289b2f0389fee6ab19cc794e0afcf2db7088dc12ae32f46a6b0b1a1b51efd9", CorvetteC5 },
        { "MODCARS/CORVETTEC5/scripts/CarSoundData/CarTypeMapping/CORVETTEC5.ini", 38, "0ef9ef544d27a25ded15c35f57d8fe07c0ff52b7120f2a0a8bd4b4d80779b9c4", CorvetteC5 },
        { "MODCARS/CORVETTEC5/scripts/CarSoundData/DualGinsu/55.ini", 324, "2ec94c9e78b1989993b3c6949936002067c53ec7abb5a3f9c7b8c473eceee89a", CorvetteC5 },
        { "MODCARS/CORVETTEC5/scripts/CarSoundData/DualGinsu/56.ini", 324, "d963c8e468b0b17f86fb7d139f0f69ed23c41d1d54100b2ca48845760960adf0", CorvetteC5 },
        { "MODCARS/CORVETTEC5/scripts/CarSoundData/DualGinsu/57.ini", 324, "611985a05ab7648e2a359f5390c18e9ac3a59d10649368e2a4fee5ba7a529371", CorvetteC5 },
        { "MODCARS/CORVETTEC5/scripts/CarSoundData/EngineData/55.ini", 446, "eb65c05f6cc722d0169d91d7ed4760cedb9dbb8d4e8d2545aa14dfbc772d01a6", CorvetteC5 },
        { "MODCARS/CORVETTEC5/scripts/CarSoundData/EngineData/56.ini", 446, "7b94656dd6dc131e9af86a13a97c2f3fcb55bc6718df5f1640533643be143482", CorvetteC5 },
        { "MODCARS/CORVETTEC5/scripts/CarSoundData/EngineData/57.ini", 446, "664972c2e6c2c60b451f7016a676b6895f47a5fab6b4ce91c57e91c9bc355a26", CorvetteC5 },
        { "MODCARS/CORVETTEC5/scripts/CarSoundData/TurboDataSet/15.ini", 117, "fd3a42964156c5a6e972b9e47050a0c1f5a4022e0a5f54d865c2cf77e286f640", CorvetteC5 },
        { "MODCARS/CORVETTEC5/SECONDARY_LOGO_CORVETTEC5.dds", 16512, "fcd6f5317dc82a8d3cd93a1789535aae619f40c164b4d7809998405ad6721a73", CorvetteC5 },
        { "MODCARS/CORVETTEC5/Setup.end", 4075, "c169cc8da03c83415384656bbb5151404816c2fedfe8758af44b79ad07ed5efd", -1 },
        { "MODCARS/CORVETTEC5/SlotOverrides/CORVETTEC5_PART_WING_MIRROR.bin", 77, "f7e76834301b3976c23b296335f3e07acf34d52414fae16a06ee4b5c4d62e413", CorvetteC5 },
        { "MODCARS/CORVETTEC5/SOUND/ENGINE/car_073-exhaust_acc.gin", 172172, "bd94972392d2a36ab58ef7de1591d1002f4f2bfa5f3c794799022829da3faa9c", CorvetteC5 },
        { "MODCARS/CORVETTEC5/SOUND/ENGINE/car_073-exhaust_dec.gin", 278032, "072eaf343aa2748e71578bd084f1558adab30231942ab734135fbb68c0627073", CorvetteC5 },
        { "MODCARS/CORVETTEC5/SOUND/ENGINE/car_082-exhaust_acc.gin", 282568, "0fdf096124df3375617b2be746f78d2d114baf3d6703a96c0cbaaf091a081acd", CorvetteC5 },
        { "MODCARS/CORVETTEC5/SOUND/ENGINE/car_082-exhaust_dec.gin", 173196, "ba917e4e6588085c00f8bad40b71a1ead42cb818a4a970aa2eae5c0c1acd5738", CorvetteC5 },
        { "MODCARS/CORVETTEC5/SOUND/ENGINE/car_101-exhaust_acc.gin", 229688, "6bb9d7b74895c52cab6b45c8a4c43840c5a5510e08ef98126c8b1fc59521dad3", CorvetteC5 },
        { "MODCARS/CORVETTEC5/SOUND/ENGINE/car_101-exhaust_dec.gin", 253104, "3b0e06b68de4d43e1d91eb8f6eaceac31ecc8c822b79d2c6b6cd671ae606a9b4", CorvetteC5 },
        { "MODCARS/CORVETTEC5/SOUND/TURBO/TURBO_SC_COBRA.abk", 38276, "f9c4de5851044b53214090d0c60e035c094e7a5f609c246f27a97671f0e2414e", CorvetteC5 },
        { "MODCARS/CORVETTEC5/Uninstall/Language/Language.end", 2221, "d91d3dac59538b5dcf2c3f06891b622260fcae41cfe0bb8cf0155c5be8cc8fa5", -1 },
        { "MODCARS/CORVETTEC5/Uninstall/Uninstall.end", 1861, "7674da3b4e2b7366479557a10311bea1fa81a9c5e9f847538e3876914b5194d6", -1 },
        { "MODCARS/CORVETTEC5/UnlimiterData/CORVETTEC5.ini", 4278, "bf727f280adf005640eca56aa94e88971443b38513177eae31ac32b30a0f596a", CorvetteC5 },
        { "MODCARS/FX45/CarSoundData/CarTypeMapping/INFIFX45.ini", 38, "2a50876df218a578722a7d5d376b3aea17d2f03a2a169c830f950ad556ee530e", Fx45 },
        { "MODCARS/FX45/CarTypeInfos/INFIFX45.bin", 2292, "be9fff53d26bd826e0c6f3755d53fadc78005d92a64fa2ef83ff74a9f4e2b678", Fx45 },
        { "MODCARS/FX45/DBModelParts/INFIFX45.bin", 24943, "62a0195ddae2b87793dd8c49dbe09ad86ff8107f40edbada38a6c2047c8b56de", Fx45 },
        { "MODCARS/FX45/INFIFX45/GEOMETRY.BIN", 2834384, "1b792f5411f319d0d2c67d2ce1a9af56fcb73418b96aefba7804e9b680409073", Fx45 },
        { "MODCARS/FX45/INFIFX45/PARTS_ANIMATIONS.bin", 19488, "fe1652a228baf953001c00def6e01c27f1710a0a4c15655becd6444879c72a50", Fx45 },
        { "MODCARS/FX45/INFIFX45/TEXTURES.BIN", 442240, "338d8b23f338c9b1b7dffbf37f2d736eaf5d209e5b55629544bb2ece5cd0ecf0", Fx45 },
        { "MODCARS/FX45/INFIFX45/VINYLS.BIN", 14445632, "c9ebce5dd7854f90bdf9ecf56093b546b539dc897be2eecf610334f2fd3d2714", Fx45 },
        { "MODCARS/FX45/Language/Language.end", 2396, "3309752b76ab261587e180b77bf5ce01524e25fc6b87cf5d866f86c6fe56d373", -1 },
        { "MODCARS/FX45/SECONDARY_LOGO_INFIFX45.dds", 22032, "a190495af38660bf8ae169c3aa167f923fe49076ba51e5daaac57506bffd8c3e", Fx45 },
        { "MODCARS/FX45/Setup.end", 1804, "c9710a447c17473b8b1577a628633b8bc147b41c8b124f396e6523ae903a630b", -1 },
        { "MODCARS/FX45/SlotOverrides/INFIFX45_PART_SPOILER.bin", 70, "b39f04387de3c1553267ea151b4ee7458b084ab77c240d8830034286c0e512c2", Fx45 },
        { "MODCARS/FX45/SlotOverrides/INFIFX45_PART_WING_MIRROR.bin", 74, "2b2ffb3bcda007b001892f104a54ee6e0ad27e223d0da4ab86d0370761cdabc0", Fx45 },
        { "MODCARS/FX45/Uninstall/Language/Language.end", 2201, "8c88a9275ba357a09d98062a62129c3acc2c7f81ca1df9ea5c57119438f7270a", -1 },
        { "MODCARS/FX45/Uninstall/Uninstall.end", 1177, "955e862e59fc0ad74a0cbc22d4d6cd05e57d9aeadca844534e10e2af91cf34f7", -1 },
        { "MODCARS/FX45/UnlimiterData/INFIFX45.ini", 4051, "029e826196185fce6f4e971c1ffb05a9954d947ae323f91607de7a049bb63f73", Fx45 },
        { "MODCARS/GS300/CarSoundData/CarTypeMapping/GS300.ini", 38, "3cba5528a66dd7329c9d2aac01c2d46083d4c08fefc5132fbfb84f4eedfd308e", Gs300 },
        { "MODCARS/GS300/CarTypeInfos/GS300.bin", 2292, "c24facf1c02f530b5b5cb21f615692829a91db2ad4da9a3a5182c4ecfea7dfe5", Gs300 },
        { "MODCARS/GS300/DBModelParts/GS300.bin", 31814, "4c7d3e21db8188eeaae60f2635cbdc0613154c48cc7ced81581c9715be802dc8", Gs300 },
        { "MODCARS/GS300/GS300/GEOMETRY.BIN", 8030252, "264bdcc24b5537451ae7c173cef2ee8f800651e9d33c7deb4c734e326ec316cf", Gs300 },
        { "MODCARS/GS300/GS300/PARTS_ANIMATIONS.bin", 38352, "bd60896d4097974a92a16bc4c95148e089c003e04bf2b4fd9b2c78295114936f", Gs300 },
        { "MODCARS/GS300/GS300/TEXTURES.BIN", 374336, "6859152b806dd15b9d4c610a573421e42e6002eaba23af98d0e7942268c3fa89", Gs300 },
        { "MODCARS/GS300/GS300/VINYLS.BIN", 16193664, "775835ee22de5c7af42a1d9a73716aa236340379e44ca99a58ae072c821e9299", Gs300 },
        { "MODCARS/GS300/Language/Language.end", 2386, "6bc1ef40e03cae33e20557b48e53c869a6aab172f5c03125e68239e58961cddf", -1 },
        { "MODCARS/GS300/SECONDARY_LOGO_GS300.dds", 16512, "53a5bff3bf792e3d037f435e7330872a79447a2f5a7675bbaebda33690c3c375", Gs300 },
        { "MODCARS/GS300/Setup.end", 1535, "7ff002f1e021ba19a6842d5ab75523985c015ae8bf0e2d825ace5c317e1db5a5", -1 },
        { "MODCARS/GS300/Uninstall/Language/Language.end", 2171, "d8070e17eab8839b7763baa14a0edf8f9803f0b677733581cd8243214d5ba8a6", -1 },
        { "MODCARS/GS300/Uninstall/Uninstall.end", 1147, "950a06d6527734d587745d442e2412c957f3247b2b8ecb085a1267c02ee969d8", -1 },
        { "MODCARS/GS300/UnlimiterData/GS300.ini", 4051, "34e528cc318ae1c7e25122f4696c15515feaf615543d3ec14042ee1665decd0a", Gs300 },
        { "MODCARS/Menu.end", 1592, "cb8ecfd4956f49a2004f4a1787fef5fe5af60af98b0f6bc5eb6256eac702ee6f", -1 },
        { "ModInstaller.end", 732, "73722e84026617558afe842b4f42131b582073616825c8f94f8ffc984923a73f", -1 },
    };
    return files;
}

// Non-car install bytes, at most: host installs of all 15 car sets.
const uint64_t SharedInstallBytes = 22079839;

// What an install of the cars writes, at most.
inline uint64_t installBytes(const bool cars[CarCount])
{
    uint64_t total = SharedInstallBytes;
    for (const PinnedFile& f : modFiles())
        total += f.car >= 0 && cars[f.car] ? f.size : 0;
    return total;
}

// The stock US 1.2 files the install reads.
inline const std::vector<PinnedFile>& baseFiles()
{
    static const std::vector<PinnedFile> files = {
        { "GLOBAL/GLOBALA.BUN", 145408, "4f4caf5ad736ff724eef86c05fe8d245555c660f4816de470cdf01afd41b1949", -1 },
        { "GLOBAL/GlobalB.lzc", 5145778, "ad015fdb24e3bfce3aff8bcdfbbef3cb981b524115884a8eed4bf3ce4a2d6e90", -1 },
        { "FRONTEND/FrontB.lzc", 1750771, "813e8f966ca9af9a5374454199b3a1e57460ff9374a8c3cc7822bfbcd017418e", -1 },
        { "LANGUAGES/Labels.bin", 141432, "f215305ca795bfac08b4f21631ad0082ed08a4257c1484ed371c11973c79f18c", -1 },
        { "LANGUAGES/English.bin", 270456, "86cc5bdb5ca051b2fcb01e953fb6216520df5978c521fbeeec0ba3158e9a4448", -1 },
        { "LANGUAGES/Spanish.bin", 280312, "fbd150a3f6df6e9eacd177f0fdc77489ce7997d1744cce018b8f178d2a0638e7", -1 },
        { "LANGUAGES/Chinese.bin", 101752, "7815ed19bbe198fe0186d78e0c013b7db211e46565f6204babcc887167a70d40", -1 },
        { "LANGUAGES/Danish.bin", 268408, "6bdb2dd00125a0bb759b86682e35e1bf960ce2309917fe8e91b7c81702872cd5", -1 },
        { "LANGUAGES/Dutch.bin", 277240, "872f0c369d68cb1ee537d47bb867c6b3e03187e1fe6c67ebc3dd5fd719c7af85", -1 },
        { "LANGUAGES/French.bin", 287352, "6734bbd0b3892f1daa39d9adb7d0c6ea489ff26bb33191941e5e40226e6c0c48", -1 },
        { "LANGUAGES/German.bin", 284024, "df6205476103994b1e9e6e3b3d9fe13ec4bf66d72a42cc0b5d4fed9356cd2b99", -1 },
        { "LANGUAGES/Italian.bin", 265848, "bd934d3bc35d8bfb374ac51f14cb67b3678c74a366efc1aba8c49d2e3c01db8b", -1 },
        { "LANGUAGES/Korean.bin", 218616, "88f8cbc56bd5383f2416d2159534988ea32a2b1d034374a6b1e2e3671d60d4ba", -1 },
        { "LANGUAGES/Swedish.bin", 267512, "2bf947e5988dd21d21758dd18ff4fb2a3e3fac0955d60862e1d7958c55faf597", -1 },
    };
    return files;
}

}}

#endif
