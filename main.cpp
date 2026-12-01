// GpsTest: writes the player position and the map waypoint to GpsTest.log once a second.
// Learning mod for GTA SA Android 2.00, armeabi-v7a.
#include <dlfcn.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define EXPORT extern "C" __attribute__((visibility("default")))

struct CVector { float x, y, z; };

static const int BLIP_COUNT      = 175;    // standard limit
static const int BLIP_SIZE       = 0x28;   // bytes per radar blip
static const int BLIP_POS        = 0x08;   // CVector position
static const int BLIP_SPRITE     = 0x24;   // icon number
static const int SPRITE_WAYPOINT = 41;     // red waypoint set by the player

static void* (*FindPlayerPed)(int);
static CVector (*FindPlayerCoors)(int);
static uint8_t* g_blips;
static char g_logPath[1024];
static char g_modInfo[2048] __attribute__((aligned(16)));

static void WriteLine(const char* text, const char* mode = "a")
{
    FILE* f = fopen(g_logPath, mode);
    if (!f) return;
    fprintf(f, "%s\n", text);
    fclose(f);
}

static void* Worker(void*)
{
    char line[256];
    for (;;)
    {
        sleep(1);
        if (!FindPlayerPed(0)) continue;          // menu or loading: no player yet

        CVector p = FindPlayerCoors(0);
        snprintf(line, sizeof(line), "player: x=%.1f y=%.1f z=%.1f", p.x, p.y, p.z);
        WriteLine(line);

        for (int i = 0; i < BLIP_COUNT; i++)
        {
            uint8_t* blip = g_blips + i * BLIP_SIZE;
            if (blip[BLIP_SPRITE] != SPRITE_WAYPOINT) continue;
            CVector t;
            memcpy(&t, blip + BLIP_POS, sizeof(t));
            snprintf(line, sizeof(line), "waypoint #%d: x=%.1f y=%.1f", i, t.x, t.y);
            WriteLine(line);
        }
    }
    return nullptr;
}

__attribute__((constructor)) static void InitModInfo()
{
    void* h = dlopen("libAML.so", RTLD_NOW);
    typedef void (*Ctor)(void*, const char*, const char*, const char*, const char*);
    Ctor ctor = h ? (Ctor)dlsym(h, "_ZN7ModInfoC2EPKcS1_S1_S1_") : nullptr;
    if (ctor) ctor(g_modInfo, "com.example.gpstest", "GPS Test", "1.0", "me");
}

EXPORT void* __GetModInfo() { return g_modInfo; }

EXPORT void OnModLoad()
{
    // The log is created next to this library (the mods folder).
    Dl_info info;
    if (!dladdr((void*)&WriteLine, &info) || !info.dli_fname) return;
    const char* slash = strrchr(info.dli_fname, '/');
    if (!slash) return;
    snprintf(g_logPath, sizeof(g_logPath), "%.*s/GpsTest.log", (int)(slash - info.dli_fname), info.dli_fname);
    WriteLine("GpsTest loaded", "w");

    void* game = dlopen("libGTASA.so", RTLD_NOW);
    if (!game) { WriteLine("libGTASA.so not found"); return; }
    FindPlayerPed   = (void* (*)(int))dlsym(game, "_Z13FindPlayerPedi");
    FindPlayerCoors = (CVector (*)(int))dlsym(game, "_Z15FindPlayerCoorsi");
    g_blips         = (uint8_t*)dlsym(game, "_ZN6CRadar13ms_RadarTraceE");

    char line[128];
    snprintf(line, sizeof(line), "symbols: ped=%d coors=%d blips=%d",
             FindPlayerPed != nullptr, FindPlayerCoors != nullptr, g_blips != nullptr);
    WriteLine(line);
    if (!FindPlayerPed || !FindPlayerCoors || !g_blips) return;

    pthread_t th;
    if (pthread_create(&th, nullptr, Worker, nullptr) == 0) pthread_detach(th);
}
