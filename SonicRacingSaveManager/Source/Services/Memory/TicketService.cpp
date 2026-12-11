#include "Services/Memory/TicketService.h"
#include "Services/Memory/TicketPatches.h"

namespace SonicRacingSaveManager::Memory {

using namespace TicketPatches;

namespace {
void Append(Bytes& b, int32_t v) {
    const auto* p = reinterpret_cast<const uint8_t*>(&v);
    b.insert(b.end(), p, p + 4);
}
} // namespace

bool TicketService::FindSite() {
    if (site) return true;
    site = memory.FindPattern(SPEND_PATTERN);
    return site != 0;
}

bool TicketService::FindShopSite() {
    if (shopSite) return true;
    const int64_t at = memory.FindPattern(SHOP_PATTERN);
    if (!at) return false;
    // Only when it is the instruction we know (or one of ours, left from an earlier attach)
    uint8_t now[6] = {};
    if (!memory.Read(at + SHOP_OFFSET, now, sizeof(now))) return false;
    const Bytes current(now, now + sizeof(now));
    if (current != SHOP_ORIGINAL && current != SHOP_FREEZE && current != SHOP_MULTIPLY && current[0] != 0xE9) return false;
    shopSite = at + SHOP_OFFSET;
    return true;
}

bool TicketService::WriteShop() {
    if (!shopSite) return false;
    if (frozen) return memory.WriteCode(shopSite, SHOP_FREEZE);
    if (multiply500) {
        if (!shopCave) {
            const int64_t at = memory.AllocateNearModule(0x40);
            if (!at) return false;
            Bytes code = SHOP_CAVE_HEAD;
            const int64_t back = shopSite + static_cast<int64_t>(SHOP_ORIGINAL.size());
            Append(code, static_cast<int32_t>(back - (at + static_cast<int64_t>(code.size()) + 4)));
            if (!memory.WriteCode(at, code)) return false;
            shopCave = at;
        }
        Bytes jump = { 0xE9 };
        Append(jump, static_cast<int32_t>(shopCave - (shopSite + 5)));
        jump.push_back(0x90);
        return memory.WriteCode(shopSite, jump);
    }
    if (multiplied) return memory.WriteCode(shopSite, SHOP_MULTIPLY);
    return memory.WriteCode(shopSite, SHOP_ORIGINAL);
}

// Each toggle patches the spend routine and the shop; it works when at least one of them took it
TicketService::Result TicketService::ToggleFreeze() {
    const bool routine = FindSite();
    const bool shop = FindShopSite();
    if (!frozen) {
        const bool a = routine && memory.WriteCode(site + FREEZE_OFFSET, FREEZE_BYTES);
        frozen = true;
        const bool b = shop && WriteShop();
        if (!a && !b) {
            frozen = false;
            return Result::EnableFailed;
        }
        return Result::Enabled;
    }
    const bool a = !routine || memory.WriteCode(site + FREEZE_OFFSET, ORIGINAL_BYTES);
    frozen = false;
    const bool b = !shop || WriteShop();
    return a && b ? Result::Disabled : Result::DisableFailed;
}

TicketService::Result TicketService::ToggleMultiply() {
    const bool routine = FindSite();
    const bool shop = FindShopSite();
    if (!multiplied) {
        const bool a = routine && memory.WriteCode(site + MULTIPLY_OFFSET, MULTIPLY_BYTES);
        multiplied = true;
        const bool b = shop && WriteShop();
        if (!a && !b) {
            multiplied = false;
            return Result::EnableFailed;
        }
        return Result::Enabled;
    }
    const bool a = !routine || memory.WriteCode(site + MULTIPLY_OFFSET, MULTIPLY_ORIGINAL_BYTES);
    multiplied = false;
    const bool b = !shop || WriteShop();
    return a && b ? Result::Disabled : Result::DisableFailed;
}

bool TicketService::WriteRoutine500() {
    // The cave first (once per attach), then the jmp to it
    if (!cave) {
        const int64_t at = memory.AllocateNearModule(0x40);
        if (!at) return false;
        Bytes code = MULTIPLY500_CAVE_HEAD;
        const int64_t back = site + MULTIPLY500_BACK_OFFSET;
        Append(code, static_cast<int32_t>(back - (at + static_cast<int64_t>(code.size()) + 4)));
        if (!memory.WriteCode(at, code)) return false;
        cave = at;
    }
    const int64_t patchAt = site + MULTIPLY500_OFFSET;
    Bytes jump = { 0xE9 };
    Append(jump, static_cast<int32_t>(cave - (patchAt + 5)));
    return memory.WriteCode(patchAt, jump);
}

TicketService::Result TicketService::ToggleMultiply500() {
    const bool routine = FindSite();
    const bool shop = FindShopSite();
    if (!multiply500) {
        const bool a = routine && WriteRoutine500();
        multiply500 = true;
        const bool b = shop && WriteShop();
        if (!a && !b) {
            multiply500 = false;
            return Result::EnableFailed;
        }
        return Result::Enabled;
    }
    const bool a = !routine || memory.WriteCode(site + MULTIPLY500_OFFSET, MULTIPLY500_PATCH_ORIGINAL);
    multiply500 = false;
    const bool b = !shop || WriteShop();
    return a && b ? Result::Disabled : Result::DisableFailed;
}

void TicketService::RestoreAll() {
    if (site) {
        if (frozen) memory.WriteCode(site + FREEZE_OFFSET, ORIGINAL_BYTES);
        if (multiplied) memory.WriteCode(site + MULTIPLY_OFFSET, MULTIPLY_ORIGINAL_BYTES);
        if (multiply500) memory.WriteCode(site + MULTIPLY500_OFFSET, MULTIPLY500_PATCH_ORIGINAL);
    }
    if (shopSite) memory.WriteCode(shopSite, SHOP_ORIGINAL);
    Reset();
}

} // namespace SonicRacingSaveManager::Memory
