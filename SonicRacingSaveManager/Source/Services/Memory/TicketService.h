#pragma once
#include "Services/Memory/ProcessMemory.h"

// The Freeze / Multiply / x500 toggles of MemoryEditorViewModel.cs (ToggleTicketsFreeze,
// ToggleTicketsMultiply, ToggleTicketsMultiply500 and the restore on detach), on top of
// ProcessMemory. Two places spend tickets: the spend routine (TicketPatches) and, since the
// 2026-12-09 update, the shop's purchase code (the Duel Medals' function, its other branch). Multiply and
// x500 patch the same instruction of the routine (+07), so each one is blocked while the other is on.
// In the shop all three patch one instruction: it gets the bytes of what is on (Freeze first).
namespace SonicRacingSaveManager::Memory {

class TicketService {
public:
    enum class Result { Enabled, Disabled, EnableFailed, DisableFailed };

    explicit TicketService(ProcessMemory& memory) : memory(memory) {}

    bool IsFrozen() const { return frozen; }
    bool IsMultiplied() const { return multiplied; }
    bool IsMultiply500() const { return multiply500; }
    bool CanToggleMultiply() const { return !multiply500; }
    bool CanToggleMultiply500() const { return !multiplied; }

    // Each one flips its patch; WriteBytes throws Error when not attached
    Result ToggleFreeze();
    Result ToggleMultiply();
    Result ToggleMultiply500();

    // DetachFromProcess: writes the original bytes back for whatever is on, then forgets the states
    void RestoreAll();
    // The game closed: nothing to restore, just forget the states
    void Reset() {
        frozen = multiplied = multiply500 = false;
        site = cave = shopSite = shopCave = 0;
    }

private:
    // The spend routine (found by its bytes: it moves with game updates) and the x500 cave
    bool FindSite();
    // The shop's sub [rbx+644h],ecx (0 when not found) and its x500 cave
    bool FindShopSite();
    // The routine's x500: its cave (once per attach) and the jmp to it
    bool WriteRoutine500();
    // Writes the shop's instruction for the current states (false when it couldn't)
    bool WriteShop();

    ProcessMemory& memory;
    bool frozen = false, multiplied = false, multiply500 = false;
    int64_t site = 0, cave = 0;
    int64_t shopSite = 0, shopCave = 0;
};

} // namespace SonicRacingSaveManager::Memory
