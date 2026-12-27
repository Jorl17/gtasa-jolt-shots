/* Runs the real CWorld::ProcessLineOfSightSectorList of gta_sa.exe and the real membership test of Jolt Physics, before
 * and after the change is installed.   test_jolt_shots.exe <gta_sa.exe> <JoltPhysics.SA.asi> */
#define JOLT_SHOTS_TEST
#include "jolt_shots.c"
#include <stdio.h>

#define SEARCH 0x566EE0u
#define ANIMATE_COLLISION 0x4C6F70u   /* CPedModelInfo::AnimatePedColModelSkinned */
#define MODEL_INFO ((void **)0xA9B0C8)
#define SCAN_CODE (*(uint16_t *)0xB7CD78)
#define INCLUDE_BODIES (*(uint8_t *)0xB7CD71)
#define JOLT_BASE ((uint8_t *)0x10000000)
#define JOLT_SIZE 0x3D0000
#define JOLT_PEOPLE (*(uint32_t **)(JOLT_BASE + 0x3B8820)) /* the first of the people whom Jolt moves */

static uint8_t g_space[0x900000]; /* the test is at the address of the game, and this is where its code and data go */
static int g_failed, g_tested, g_person = 0x1234;

static void check(int ok, const char *what) { printf("%s  %s\n", ok ? "ok    " : "FAILED", what); g_failed += !ok; }
static void *__fastcall animate_collision(void *model, void *unused, void *clump) {
    (void)model; (void)unused; (void)clump;
    g_tested++;
    return NULL; /* without a collision model the search goes to the next person */
}
static int __cdecl get_handle(void *ped) { (void)ped; return g_person; }
static void jump(uint32_t at, void *target) {
    int32_t offset = (int32_t)((uint8_t *)target - (uint8_t *)(at + 5));
    *(uint8_t *)at = 0xE9;
    memcpy((void *)(at + 1), &offset, 4);
}
static LONG CALLBACK on_fault(EXCEPTION_POINTERS *e) {
    printf("FAILED  fault %08lX at %08lX\n", e->ExceptionRecord->ExceptionCode, e->ContextRecord->Eip);
    ExitProcess(3);
}
static int load(const char *path, uint8_t *base, uint8_t *first, uint8_t *last) {
    static uint8_t header[0x1000];
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fread(header, 1, sizeof header, f);
    const IMAGE_NT_HEADERS32 *nt = (void *)(header + ((IMAGE_DOS_HEADER *)header)->e_lfanew);
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        uint8_t *from = base + s[i].VirtualAddress, *to = from + s[i].SizeOfRawData, *start = from < first ? first : from;
        if (to > last) to = last;
        if (from >= last || start >= to) continue;
        fseek(f, (long)(s[i].PointerToRawData + (uint32_t)(start - from)), SEEK_SET);
        fread(start, 1, (size_t)(to - start), f);
    }
    fclose(f);
    return nt->FileHeader.TimeDateStamp;
}
/* Return whether the search tests the shot against the person. */
static int is_tested(uint8_t *ped, int alive, int collision, int moved, int shot) {
    typedef uint8_t(__cdecl *Search)(void *list, void *line, void *point, float *distance, void **hit, int, int, int);
    static float line[8] = {0, 0, 0, 0, 10, 0, 0, 0}, point[12];
    static uint32_t moved_person[8];
    void *node[2] = {ped, NULL}, *list = node, *hit = NULL;
    float distance = 1;
    moved_person[4] = (uint32_t)g_person; /* node + 0x10 */
    JOLT_PEOPLE = moved ? moved_person : NULL;
    *(uint32_t *)(ped + 0x530) = alive ? 1 : 55;
    ped[0x1C] = (uint8_t)(collision ? 1 : 0);
    *(uint16_t *)(ped + 0x2C) = 0;
    INCLUDE_BODIES = (uint8_t)shot;
    SCAN_CODE = 1;
    g_tested = 0;
    ((Search)(void *)SEARCH)(&list, line, point, &distance, &hit, 0, 0, 0);
    return g_tested;
}

/* Run the real FightStrike with one person near the hand. Return whether the punch reaches them. */
static int g_punched;
static int __fastcall no_ped(void) { return 0; }
static int __fastcall not_player(void *ped, void *unused) { (void)ped; (void)unused; return 0; }
static void __fastcall nothing(void *self, void *unused, int argument) { (void)self; (void)unused; (void)argument; }
static uint8_t g_weapon_info[0x80], g_col_model[0x40], g_col_data[0x30];
static float g_spheres[5] = {0.1f, 0, 0, 0.2f, 0};
static void *__cdecl weapon_info(int type, int skill) { (void)type; (void)skill; return g_weapon_info; }
static void *__fastcall bones_collision(void *model, void *unused, void *clump) { (void)model; (void)unused; (void)clump; return g_col_model; }
static int __fastcall hit_ped(void *task, void *unused, void *a, void *b, void *c, void *d, int e) {
    (void)task; (void)unused; (void)a; (void)b; (void)c; (void)d; (void)e;
    g_punched++;
    return 0;
}
static float *__fastcall centre(void *entity, void *unused, float *out) { (void)entity; (void)unused; out[0] = 0.1f; out[1] = out[2] = 0; return out; }
static int is_punched(uint8_t *ped, int alive, int collision, int moved) {
    typedef int(__fastcall *Strike)(void *task, void *unused, void *attacker, float *hand);
    static uint8_t task[0x40], attacker[0x7A0], intelligence[0x400], model[0x40];
    static float matrix[18] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0}, hand[3];
    static uint32_t moved_person[8];
    moved_person[4] = (uint32_t)g_person;
    JOLT_PEOPLE = moved ? moved_person : NULL;
    *(uint32_t *)(ped + 0x530) = alive ? 1 : 55;
    ped[0x1C] = (uint8_t)(collision ? 1 : 0);
    *(uint32_t *)(ped + 0x46C) = 0;
    *(void **)(model + 0x14) = g_col_model;
    *(float *)(g_col_model + 0x24) = 1;
    *(void **)(g_col_model + 0x2C) = g_col_data;
    *(int16_t *)g_col_data = 1;
    *(void **)(g_col_data + 8) = g_spheres;
    MODEL_INFO[*(int16_t *)(ped + 0x22)] = model;
    memset(intelligence, 0, sizeof intelligence);
    *(void **)(intelligence + 0x130) = ped;
    *(void **)(attacker + 0x47C) = intelligence;
    *(void **)(attacker + 0x14) = matrix;
    task[0x24] = 4;
    *(float *)(0xC170D0 + 0x30) = 0.5f;
    hand[0] = hand[1] = hand[2] = 0;
    g_punched = 0;
    ((Strike)(void *)0x6240B0)(task, NULL, attacker, hand);
    return g_punched;
}

int main(int argc, char **argv) {
    static uint8_t ped[0x7A0];
    DWORD old;
    setvbuf(stdout, NULL, _IONBF, 0);
    uint8_t *first = g_space, *last = first + sizeof g_space;
    if (argc < 3 || (uintptr_t)first > 0x40FB00 || (uintptr_t)last < 0xB7CE00) { printf("the space of the game is not free: %p\n", first); return 2; }
    VirtualProtect(g_space, sizeof g_space, PAGE_EXECUTE_READWRITE, &old);
    if (!load(argv[1], (uint8_t *)0x400000, first, last)) return 2;
    /* Part of the code of the game is in sections near the end of the file. */
    uint8_t *end = VirtualAlloc((void *)0x1400000, 0x500000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!end || !load(argv[1], (uint8_t *)0x400000, end, end + 0x500000)) return 2;
    if (VirtualAlloc(JOLT_BASE, JOLT_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE) != JOLT_BASE) return 2;
    check(load(argv[2], JOLT_BASE, JOLT_BASE, JOLT_BASE + JOLT_SIZE) == (int)JOLT_BUILD, "Jolt Physics is the build we know");
    AddVectoredExceptionHandler(1, on_fault);
    jump(ANIMATE_COLLISION, (void *)animate_collision);
    jump(GET_PED_HANDLE, (void *)get_handle);
    jump(0x56E210, (void *)no_ped); jump(0x5DF8F0, (void *)not_player); jump(0x61D5F0, (void *)nothing); jump(0x743C60, (void *)weapon_info);
    jump(0x4C7170, (void *)bones_collision); jump(0x61CBA0, (void *)hit_ped); jump(0x534250, (void *)centre);
    ped[0x36] = 3; /* the type of the entity: a ped */
    MODEL_INFO[0] = ped;
    strcpy(g_log, "jolt_shots_test.log");

    printf("Without the change:\n");
    check(is_tested(ped, 1, 1, 0, 1), "  a standing person is hit");
    check(is_tested(ped, 0, 0, 1, 1), "  a body is hit");
    check(!is_tested(ped, 1, 0, 1, 1), "  a living person moved by Jolt is not hit");
    check(!is_punched(ped, 1, 0, 1), "  a punch goes through a living person moved by Jolt, as in the game");
    check(install(), "the change is installed");
    find_jolt();
    g_is_moving = (IsMoving)(void *)(JOLT_BASE + JOLT_IS_MOVING);
    printf("With the change:\n");
    check(is_tested(ped, 1, 1, 0, 1), "  a standing person is hit");
    check(is_tested(ped, 0, 0, 1, 1), "  a body is hit");
    check(is_tested(ped, 1, 0, 1, 1), "  a living person moved by Jolt is hit");
    check(!is_tested(ped, 1, 0, 0, 1), "  a person without collision for another reason is left out as before");
    check(!is_tested(ped, 1, 0, 1, 0), "  a search that leaves out bodies is unchanged");
    check(is_punched(ped, 1, 1, 0), "  a punch hits a person as before");
    check(is_punched(ped, 1, 0, 1), "  a punch hits a living person moved by Jolt");
    check(is_punched(ped, 0, 0, 0), "  a punch hits a body as before");
    check(!is_punched(ped, 1, 0, 0), "  a punch leaves out a person without collision for another reason");
    check(!install(), "the change is not installed twice");
    printf("%d failed\n", g_failed);
    return g_failed;
}
