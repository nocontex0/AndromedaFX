#pragma once

// jz      short loc_*
// mov     edx, dword ptr [rip+*]
// lea     rcx, [rip+ms_info]
#define STREAMING_MANAGER_SIG          "74 1A 8B 15 ? ? ? ? 48 8D 0D ? ? ? ? 41"

// call    getRawStreamer
// mov     rdx, rbx
// mov     r8, [rax]
// mov     rcx, rax
// call    qword ptr [r8+1??h]
#define RAW_STREAMER_SIG               "48 8B D3 4C 8B 00 48 8B C8 41 FF 90 ? 01 00 00 8B D8 E8"

// movzx   eax, bx
// mov     rbx, [rsp+30h]
// mov     edx, eax
#define RAW_STREAMER_ENTRY_SIG         "0F B7 C3 48 8B 5C 24 30 8B D0 25 FF"

// mov     dl, 1
// mov     rcx, rbp
// mov     r12b, r8b
// cmovnz  r15, r9
// call    registerRawStreamingFile
#define REGISTER_RAW_STREAMING_FILE_SIG "B2 01 48 8B CD 45 8A E0 4D 0F 45 F9 E8"

// movzx   ebx, r14w
// lea     r9, [rip+comparator]
#define PED_DECORATION_MANAGER_SIG     "41 0F B7 DE 4C 8D 0D ? ? ? ? 41 B8"

// movsxd  r8, eax
// lea     rax, [rip+textureBudgetTable]
#define TEXTURE_BUDGET_TABLE_SIG       "4C 63 C0 48 8D 05 ? ? ? ? 48 8D 14"