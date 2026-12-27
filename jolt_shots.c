/* AppRecipes.JoltShots.asi 1.1.0: lets the normal shots and the punches of GTA San Andreas 1.0 US hit people whom Jolt Physics is
 * moving.
 *
 * Jolt Physics turns off the collision of a person while they fall, lie on the ground and get up. In the search along the
 * path of a shot, the game leaves out everyone whose collision is off, except the dead. A shot at a living person in one of
 * those phases therefore goes through them, unless the bullets of Jolt are on.
 *
 * The game asks CPed::IsAlive at one place in that search. For a person whom Jolt is moving, we answer no there, and the
 * game then tests the shot against the current position of the bones, as it does for a body.
 *
 * The search for people near a punch, a kick or a swing with a weapon has the same question, and we give the same answer.
 *
 * AppRecipes.JoltShots.log, next to the .asi, contains the first people for whom we did this. */

#include <windows.h>
#include "plugin_log.h"
#include <stdint.h>
#include <string.h>

#define JOLT "JoltPhysics.SA.asi"
#define JOLT_BUILD 0x6ADF12BEu
#define JOLT_IS_MOVING 0x1C3C90u     /* bool __cdecl (int ped_handle), true for each person with bodies in Jolt */
#ifndef IS_ALIVE_CALL
#define IS_ALIVE_CALL 0x567072u      /* in CWorld::ProcessLineOfSightSectorList */
#define IS_ALIVE_CALL_OF_FIGHT 0x6242CBu /* in CTaskSimpleFight::FightStrike */
#define IS_ALIVE 0x5E0170u           /* bool __thiscall CPed::IsAlive() */
#define GET_PED_HANDLE 0x54FF60u     /* int __cdecl CPools::GetPedRef(CPed *) */
#endif
#define PEOPLE_TO_LOG 20

typedef int(__fastcall *IsAlive)(void *ped, void *unused);
typedef int(__cdecl *GetPedHandle)(void *ped);
typedef uint8_t(__cdecl *IsMoving)(int ped_handle);

static IsMoving g_is_moving;
static char g_log[MAX_PATH];

static void log_line(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log, format, args);
    va_end(args);
}

/* Jolt Physics can be loaded after us, so we look for it at the first shot. */
static void find_jolt(void) {
    static int searched;
    if (searched) return;
    searched = 1;
    uint8_t *jolt = (uint8_t *)GetModuleHandleA(JOLT);
    if (!jolt) {
        log_line("Jolt Physics is not loaded: nothing to do.");
        return;
    }
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(jolt + ((const IMAGE_DOS_HEADER *)jolt)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp == JOLT_BUILD) g_is_moving = (IsMoving)(void *)(jolt + JOLT_IS_MOVING);
    else log_line("Jolt Physics is another build: off.");
}

typedef enum { SHOT, PUNCH } Attack;

static void log_person(int handle, Attack attack) {
    static int logged[2], last[2];
    if (logged[attack] >= PEOPLE_TO_LOG || handle == last[attack]) return;
    logged[attack]++;
    last[attack] = handle;
    log_line("Person %08X is moved by Jolt, so we test the %s against them.", handle, attack == SHOT ? "shot" : "punch");
}

/* The game calls this only for a person whose collision is off. */
static int is_left_out(void *ped, Attack attack) {
    if (!((IsAlive)IS_ALIVE)(ped, NULL)) return 0;
    find_jolt();
    if (!g_is_moving) return 1;
    int handle = ((GetPedHandle)GET_PED_HANDLE)(ped);
    if (!g_is_moving(handle)) return 1;
    log_person(handle, attack);
    return 0;
}
static int __fastcall is_left_out_of_shot(void *ped, void *unused) { (void)unused; return is_left_out(ped, SHOT); }
static int __fastcall is_left_out_of_punch(void *ped, void *unused) { (void)unused; return is_left_out(ped, PUNCH); }

static int replace_call(uint32_t at, IsAlive function) {
    uint8_t *code = (uint8_t *)at;
    int32_t offset;
    DWORD protection;
    memcpy(&offset, code + 1, sizeof offset);
    if (code[0] != 0xE8 || (uintptr_t)(code + 5 + offset) != (uintptr_t)IS_ALIVE) return 0;
    if (!VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &protection)) return 0;
    offset = (int32_t)((uint8_t *)(void *)function - (code + 5));
    memcpy(code + 1, &offset, sizeof offset);
    VirtualProtect(code, 5, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), code, 5);
    return 1;
}

static int install(void) {
    int shots = replace_call(IS_ALIVE_CALL, is_left_out_of_shot), punches = replace_call(IS_ALIVE_CALL_OF_FIGHT, is_left_out_of_punch);
    log_line("1.1.0: shots %s, punches %s.", shots ? "on" : "off, the game code is not what we expect",
             punches ? "on" : "off, the game code is not what we expect");
    return shots && punches;
}

#ifndef JOLT_SHOTS_TEST
BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        DWORD n = GetModuleFileNameA(self, g_log, MAX_PATH);
        char *dot = strrchr(g_log, '.');
        if (!n || n >= MAX_PATH || !dot) return TRUE;
        strcpy(dot, ".log");
        install();
    }
    return TRUE;
}
#endif
