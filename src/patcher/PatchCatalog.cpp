#include "patcher/PatchCatalog.hpp"

#include <cctype>
#include <sstream>
#include <stdexcept>

namespace patcher {

namespace {

std::vector<std::uint8_t> fromHex(const std::string& text) {
    std::vector<std::uint8_t> out;
    std::istringstream stream(text);
    std::string token;
    while (stream >> token) {
        if (token.size() != 2) {
            throw std::runtime_error("invalid byte token: " + token);
        }
        out.push_back(static_cast<std::uint8_t>(std::stoul(token, nullptr, 16)));
    }
    return out;
}

const char* kRetTrue = "B0 01 C3";
const char* kRetFalse = "31 C0 C3";
const char* kRetEax2 = "B8 02 00 00 00 C3";

const char* kFlagEnable = "0F B6 41 60 C3 CC CC CC";

const char* kAccountIsVip =
    "48 89 5C 24 08 55 56 57 48 8D 6C 24 F0 48 81 EC 10 01 00 00 "
    "48 8B F1 33 FF 89 7D 38 E8 ?? ?? ?? ?? 48 85 C0 74 ?? E8 ?? ?? ?? ?? "
    "48 8B 90 C8 00 00 00 48 89 54 24 30";

const char* kAccountVipLevel =
    "40 53 48 81 EC 90 01 00 00 48 8B 01 48 8D 54 24 20 FF 50 60 90 "
    "48 8D 4C 24 20 E8 ?? ?? ?? ?? 8B D8 48 8D 8C 24 60 01 00 00 E8 ?? ?? ?? ?? "
    "48 8D 8C 24 30 01 00 00 E8 ?? ?? ?? ?? 48 8D 8C 24 18 01 00 00 E8";

const char* kAccountHasSubscription =
    "40 53 48 81 EC 90 01 00 00 48 8B 01 48 8D 54 24 20 FF 50 70 "
    "48 83 7C 24 20 00 48 8D 4C 24 20 0F 95 C3 E8 ?? ?? ?? ?? 0F B6 C3 "
    "48 81 C4 90 01 00 00 5B C3";

const char* kSubIsVip =
    "48 89 5C 24 08 48 89 74 24 20 55 57 41 56 48 8D 6C 24 F0 48 81 EC 10 01 00 00 "
    "4C 8B F1 33 DB 89 5D 38 E8 ?? ?? ?? ?? 48 85 C0 74 ?? E8";

const char* kSubIsUltra =
    "48 89 5C 24 08 55 56 57 48 8D 6C 24 F0 48 81 EC 10 01 00 00 48 8B F1 33 DB 89 5D 38 "
    "E8 0F 25 D4 05 48 85 C0 74 ?? E8 ?? ?? ?? ?? 48 8B 90 C8 00 00 00";

const char* kSubHasBenefit =
    "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 48 8B F9 8B DA 48 83 C1 30 "
    "E8 ?? ?? ?? ?? 85 C0 75 ?? 48 8B 97 80 00 00 00 48 8B CA 48 8B 42 08";

const char* kSubIsStandard =
    "40 53 48 81 EC 90 01 00 00 48 8B 01 48 8D 54 24 20 FF 50 60 90 "
    "48 8D 15 ?? ?? ?? ?? 48 8D 8C 24 C8 00 00 00 FF 15 ?? ?? ?? ?? 0F B6 D8 "
    "48 8D 8C 24 60 01 00 00 E8";

const char* kSubIsTeamsPro =
    "48 89 5C 24 10 48 89 74 24 18 55 57 41 56 48 8D AC 24 A0 FD FF FF "
    "48 81 EC 60 03 00 00 4C 8B F1 33 FF 8B DF 89 9D 80 02 00 00 48 8B 49 20 "
    "48 85 C9 74";

const char* kQmlIsVip =
    "48 83 EC 28 E8 ?? ?? ?? ?? 48 85 C0 75 ?? 48 83 C4 28 C3 E8 ?? ?? ?? ?? "
    "48 8B C8 48 8B 10 48 83 C4 28 48 FF 62 68";

const char* kQmlIsGroupVip =
    "48 83 EC 28 E8 ?? ?? ?? ?? 48 85 C0 75 ?? 48 83 C4 28 C3 E8 ?? ?? ?? ?? "
    "48 8B C8 48 8B 10 48 83 C4 28 48 FF A2 88 00 00 00";

const char* kQmlIsVipOrGroupVip =
    "48 83 EC 28 E8 ?? ?? ?? ?? 48 85 C0 75 ?? 48 83 C4 28 C3 E8 ?? ?? ?? ?? "
    "48 8B C8 48 8B 10 48 83 C4 28 48 FF A2 90 00 00 00";

const char* kQmlIsUltraVip =
    "48 83 EC 28 E8 ?? ?? ?? ?? 48 85 C0 74 ?? E8 ?? ?? ?? ?? 48 8B C8 48 8B 10 "
    "FF 52 78 84 C0 74 ?? E8 ?? ?? ?? ?? 48 85 C0 74 ?? E8 ?? ?? ?? ?? 48 8B C8 "
    "48 8B 10 48 83 C4 28 48 FF 62 70 32 C0";

const char* kQmlIsStandardVip =
    "40 53 48 81 EC 90 01 00 00 E8 ?? ?? ?? ?? 48 85 C0 74 ?? E8 ?? ?? ?? ?? "
    "48 8B 10 48 8B C8 FF 52 78 84 C0 74 ?? E8 ?? ?? ?? ?? 48 85 C0 74 ?? "
    "E8 ?? ?? ?? ?? 48 8B 08 4C 8B 41 60 48 8D 54 24 20 48 8B C8 41 FF D0 90 "
    "48 8D 15 ?? ?? ?? ?? 48 8D 8C 24 C8 00 00 00 FF 15";

const char* kQmlIsTeamsPro =
    "48 83 EC 28 E8 ?? ?? ?? ?? 48 85 C0 74 ?? 48 8B 10 48 8B C8 FF 92 C0 00 00 00 "
    "84 C0 74 ?? B0 01 48 83 C4 28 C3 32 C0 48 83 C4 28 C3";

const char* kQmlVipLevel =
    "48 83 EC 28 E8 ?? ?? ?? ?? 48 85 C0 74 ?? E8 ?? ?? ?? ?? 48 8B C8 48 8B 10 "
    "FF 52 78 84 C0 74 ?? E8 ?? ?? ?? ?? 48 85 C0 74 ?? E8 ?? ?? ?? ?? 48 8B C8 "
    "48 8B 10 48 83 C4 28 48 FF 62 78 33 C0";

const char* kVipContextIsVip =
    "48 89 5C 24 10 57 48 83 EC 30 48 8B D1 48 8D 4C 24 20 E8 ?? ?? ?? ?? "
    "48 8B 44 24 20 48 85 C0 74 ?? 80 B8 01 01 00 00 00 74 ?? 40 B7 01 EB ?? "
    "40 32 FF 48 8B 5C 24 28 48 85 DB 74 ??";

const char* kVmpVipContextIsVip =
    "48 89 5C 24 08 57 48 81 EC 80 00 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 "
    "48 89 44 24 70 48 8B FA 48 89 54 24 20 33 DB 48 89 5C 24 28 48 89 5C 24 38 "
    "48 C7 44 24 40 0F 00 00 00 88 5C 24 28 8D 4B 20 E8 ?? ?? ?? ?? "
    "48 C7 44 24 38 19 00 00 00 48 C7 44 24 40 1F 00 00 00 0F 10 05";

const char* kVipManagerIsVipFeature =
    "48 89 5C 24 18 55 56 57 48 83 EC 60 48 8B 05 ?? ?? ?? ?? "
    "48 33 C4 48 89 44 24 50 48 8B EA 40 32 F6 8B 91 B8 00 00 00 "
    "48 8D 4C 24 20 E8 ?? ?? ?? ?? 90 48 8B 7C 24 20 48 85 FF 74";

const char* kHasVipRights =
    "48 83 EC 28 E8 ?? ?? ?? ?? 48 85 C0 74 ?? E8 ?? ?? ?? ?? BA 01 00 00 00 "
    "48 8B 08 4C 8B 41 60 48 8B C8 41 FF D0 84 C0 74 ?? B0 01 48 83 C4 28 C3 "
    "32 C0 48 83 C4 28 C3";

const char* kHasLimitFreeBenefit =
    "48 83 EC 28 E8 ?? ?? ?? ?? 48 85 C0 75 ?? 48 83 C4 28 C3 48 8B C8 "
    "E8 ?? ?? ?? ?? 83 F8 02 0F 94 C0 48 83 C4 28 C3 CC CC CC CC CC CC CC CC CC CC "
    "4C 8B C2 85 C9 74 0E 83 F9 01 75 1B 48 8B 4A 10";

const char* kVipOrLimitFreeGate =
    "48 83 EC 28 E8 ?? ?? ?? ?? 48 85 C0 74 ?? E8 ?? ?? ?? ?? BA 01 00 00 00 "
    "48 8B 08 4C 8B 41 60 48 8B C8 41 FF D0 84 C0 75 ?? E8 ?? ?? ?? ?? "
    "48 8D 88 D8 46 00 00 E8 ?? ?? ?? ?? 84 C0 75 ?? 48 83 C4 28 C3 "
    "B0 01 48 83 C4 28 C3";

}

std::vector<PatchTarget> PatchCatalog::targets() {
    return {
        {"VipPurchaseSettings::enable", {kFlagEnable}, fromHex(kRetFalse)},
        {"AccountService::isVip", {kAccountIsVip}, fromHex(kRetTrue)},
        {"AccountService::vipLevel", {kAccountVipLevel}, fromHex(kRetEax2)},
        {"Account::hasSubscription", {kAccountHasSubscription}, fromHex(kRetTrue)},
        {"AccountSubscribe::isVip", {kSubIsVip}, fromHex(kRetTrue)},
        {"AccountSubscribe::isUltraVip", {kSubIsUltra}, fromHex(kRetTrue)},
        {"AccountSubscribe::hasVipBenefit", {kSubHasBenefit}, fromHex(kRetTrue)},
        {"AccountSubscribe::isStandardVip", {kSubIsStandard}, fromHex(kRetTrue)},
        {"AccountSubscribe::isTeamsPro", {kSubIsTeamsPro}, fromHex(kRetTrue)},
        {"AccountQmlContext::isVip", {kQmlIsVip}, fromHex(kRetTrue)},
        {"AccountQmlContext::isGroupVip", {kQmlIsGroupVip}, fromHex(kRetTrue)},
        {"AccountQmlContext::isVipOrGroupVip", {kQmlIsVipOrGroupVip}, fromHex(kRetTrue)},
        {"AccountQmlContext::isUltraVip", {kQmlIsUltraVip}, fromHex(kRetTrue)},
        {"AccountQmlContext::isStandardVip", {kQmlIsStandardVip}, fromHex(kRetTrue)},
        {"AccountQmlContext::isTeamsPro", {kQmlIsTeamsPro}, fromHex(kRetTrue)},
        {"AccountQmlContext::vipLevel", {kQmlVipLevel}, fromHex(kRetEax2)},
        {"VipContextInstance::isVip", {kVipContextIsVip}, fromHex(kRetTrue)},
        {"vmp_vip::VipContextInstance::isVip", {kVmpVipContextIsVip}, fromHex(kRetTrue)},
        {"VipManager::isVipFeature", {kVipManagerIsVipFeature}, fromHex(kRetTrue)},
        {"AccountQmlContext::hasVipRights", {kHasVipRights}, fromHex(kRetTrue)},
        {"FeatureBenefitModel::hasLimitFreeBenefit", {kHasLimitFreeBenefit}, fromHex(kRetTrue)},
        {"VipOrLimitFree feature gate", {kVipOrLimitFreeGate}, fromHex(kRetTrue)},
    };
}

std::string PatchCatalog::markerNeedle() {
    return std::string("\0" "vip_entrance" "\0", 14);
}

std::string PatchCatalog::markerReplacement() {
    return std::string("\0" "pro_fortnite" "\0", 14);
}

}
