#pragma once
#include "Services/Memory/ProcessMemory.h"

// Ticket patches. The ticket spend routine is found by its bytes (it moves with every game update:
// module+4FC534D on 2.0, module+4FC91FD on the 2026-12-09 update), ecx = amount -> r14d, rbx = currency:
//   +00  8B 43 58        mov eax,[rbx+58]       ; current tickets
//   +03  41 0F44 CC      cmove ecx,r12d         ; ecx = cap (999 / 9999999)
//   +07  41 2B C6        sub eax,r14d           ; tickets -= amount
//   +0A  3B C1           cmp eax,ecx
//   +0C  0F 4C C8        cmovl ecx,eax          ; ecx = min(tickets, cap)
//   +0F  8B C5           mov eax,ebp            ; ebp = 0
//   +11  85 C9           test ecx,ecx
//   +13  0F 4F C1        cmovg eax,ecx          ; eax = max(ecx, 0)
//   +16  89 43 58        mov [rbx+58],eax       ; store tickets
//   +19  41 80 FF 13     cmp r15b,13
namespace SonicRacingSaveManager::Memory::TicketPatches {

// (the bytes the patches change are wildcards, so it is found even when a patch was left on)
inline constexpr const char* SPEND_PATTERN =
    "8B 43 58 41 0F 44 CC ?? ?? ?? ?? ?? 0F 4C C8 8B C5 85 C9 0F 4F C1 ?? ?? ?? 41 80 FF 13";

// Freeze: skip the store
inline constexpr int64_t FREEZE_OFFSET = 0x16;
inline const Bytes FREEZE_BYTES = { 0x90, 0x90, 0x90 };     // NOP instructions
inline const Bytes ORIGINAL_BYTES = { 0x89, 0x43, 0x58 };   // mov [rbx+58],eax

// Multiply: flips sub→add so spending gains tickets
inline constexpr int64_t MULTIPLY_OFFSET = 0x07;
inline const Bytes MULTIPLY_BYTES = { 0x41, 0x03, 0xC6 };           // add eax,r14d
inline const Bytes MULTIPLY_ORIGINAL_BYTES = { 0x41, 0x2B, 0xC6 };  // sub eax,r14d

// x500: the 5 bytes at +07 (sub eax,r14d; cmp eax,ecx) become a jmp to a cave allocated near the
// module, which adds r14d*500 instead, redoes the cmp and jumps back to the cmovl (+0C), so the
// game's own cap / >= 0 clamps still run. edx is free there (the next call clobbers it); r14d is left
// intact because the code after the store uses it for another counter.
inline constexpr int64_t MULTIPLY500_OFFSET = 0x07;
inline constexpr int64_t MULTIPLY500_BACK_OFFSET = 0x0C;
inline const Bytes MULTIPLY500_PATCH_ORIGINAL = { 0x41, 0x2B, 0xC6, 0x3B, 0xC1 };   // sub eax,r14d; cmp eax,ecx
inline const Bytes MULTIPLY500_CAVE_HEAD = {
    0x41, 0x69, 0xD6, 0xF4, 0x01, 0x00, 0x00,   // imul edx,r14d,500
    0x01, 0xD0,                                 // add eax,edx
    0x3B, 0xC1,                                 // cmp eax,ecx  (restored)
    0xE9,                                       // jmp rel32 back (+0C)
};

// The shop (Season 2's Donpa Tickets tabs) spends in the Duel Medals' purchase function (MedalService's
// pattern, at module+4CFA80C on the 2026-12-09 update): dl == 2 is Duel Medals, anything else tickets:
//   +00  80 FA 02              cmp dl,2
//   +03  75 2B                 jne +30
//   +05  29 8B 4C 06 00 00     sub [rbx+64Ch],ecx     ; Duel Medals (MedalService)
//   ...
//   +30  29 8B 44 06 00 00     sub [rbx+644h],ecx     ; tickets
//   +36  48 85 C0              test rax,rax           ; ecx is free from here on
inline constexpr const char* SHOP_PATTERN = "80 FA 02 75 2B ?? ?? ?? ?? ?? ?? 48 85 C0 74 50 8B 40 08 C1 E8 1E F6 D0 A8 01 74 44";
inline constexpr int64_t SHOP_OFFSET = 0x30;
inline const Bytes SHOP_ORIGINAL = { 0x29, 0x8B, 0x44, 0x06, 0x00, 0x00 };   // sub [rbx+644h],ecx
inline const Bytes SHOP_FREEZE = Bytes(6, 0x90);
inline const Bytes SHOP_MULTIPLY = { 0x01, 0x8B, 0x44, 0x06, 0x00, 0x00 };   // add [rbx+644h],ecx
// x500 cave: imul ecx,ecx,500 / add [rbx+644h],ecx / cmp dword [rbx+644h],9999999 / jle +0A /
// mov dword [rbx+644h],9999999 / jmp back (+36)
inline const Bytes SHOP_CAVE_HEAD = { 0x69, 0xC9, 0xF4, 0x01, 0x00, 0x00, 0x01, 0x8B, 0x44, 0x06, 0x00, 0x00,
                                      0x81, 0xBB, 0x44, 0x06, 0x00, 0x00, 0x7F, 0x96, 0x98, 0x00, 0x7E, 0x0A,
                                      0xC7, 0x83, 0x44, 0x06, 0x00, 0x00, 0x7F, 0x96, 0x98, 0x00, 0xE9 };

} // namespace SonicRacingSaveManager::Memory::TicketPatches
