#include "script.h"
#include "shv_bridge.h"
#include <cmath>
#include <cstdlib>
#include <unordered_set>
#include <vector>

namespace
{
    constexpr int32_t SKEL_HEAD = 0x796E;
    constexpr int32_t SKEL_NECK = 0x9995;
    constexpr int32_t SKEL_SPINE3 = 0x60F2;
    constexpr int32_t INPUT_NEXT_CAMERA = 0;
    constexpr int32_t INPUT_ATTACK = 24;
    constexpr int32_t INPUT_MELEE_ATTACK_LIGHT = 140;
    constexpr int32_t INPUT_MELEE_ATTACK_HEAVY = 141;
    constexpr int32_t HUD_RETICLE = 14;
    constexpr uint32_t WEAPON_PUMPSHOTGUN = 0x1D073A89;
    constexpr uint32_t PROP_SPYCAM = 0xF3DF35F9;

    // Verified GTA V native hashes (ScriptHookV)
    constexpr UINT64 HASH_PLAYER_PED_ID = 0xD80958FC74E988A6;
    constexpr UINT64 HASH_DOES_ENTITY_EXIST = 0x7239B21A38F536BA;
    constexpr UINT64 HASH_IS_ENTITY_DEAD = 0x5F9532F3B5CC2551;
    constexpr UINT64 HASH_GET_ENTITY_COORDS = 0x3FEF770D40960D5A;
    constexpr UINT64 HASH_GET_ENTITY_FORWARD_VECTOR = 0x0A794A5A57F8DF91;
    constexpr UINT64 HASH_GET_ENTITY_HEADING = 0xE83D4F9BA2A38914;
    constexpr UINT64 HASH_SET_ENTITY_HEADING = 0x8E2530AA8ADA980E;
    constexpr UINT64 HASH_GET_ENTITY_HEALTH = 0xEEF059FAD016D209;
    constexpr UINT64 HASH_SET_ENTITY_HEALTH = 0x6B76DC1F3AE6E6A3;
    constexpr UINT64 HASH_HAS_ENTITY_COLLIDED_WITH_ANYTHING = 0x8BAD02F0368D9E14;
    constexpr UINT64 HASH_GET_ENTITY_SPEED = 0xD5037BA82E12416F;
    constexpr UINT64 HASH_IS_CONTROL_JUST_PRESSED = 0x580417101DDB492F;
    constexpr UINT64 HASH_IS_CONTROL_PRESSED = 0xF3A21BCD95725A4A;
    constexpr UINT64 HASH_IS_PED_IN_ANY_VEHICLE = 0x997ABD671D25CA0B;
    constexpr UINT64 HASH_GET_VEHICLE_PED_IS_IN = 0x9A9112A0FE9A4713;
    constexpr UINT64 HASH_GET_PED_BONE_INDEX = 0x3F428D08BE5AAE31;
    constexpr UINT64 HASH_GET_PED_BONE_COORDS = 0x17C07FC640E86B4E;
    constexpr UINT64 HASH_GET_PED_LAST_DAMAGE_BONE = 0xD75960F6BD9EA49C;
    constexpr UINT64 HASH_CLEAR_PED_LAST_DAMAGE_BONE = 0x8EF6B7AC68E2F01B;
    constexpr UINT64 HASH_EXPLODE_PED_HEAD = 0x2D05CED3A38D0F3A;
    constexpr UINT64 HASH_HAS_PED_BEEN_DAMAGED_BY_WEAPON = 0x2D343D2219CD027A;
    constexpr UINT64 HASH_APPLY_PED_DAMAGE_PACK = 0x46DF918788CB093F;
    constexpr UINT64 HASH_SET_PED_TO_RAGDOLL = 0xAE99FB955581844A;
    constexpr UINT64 HASH_IS_PED_ARMED = 0x475768A975D5AD17;
    constexpr UINT64 HASH_GET_FOLLOW_PED_CAM_VIEW_MODE = 0x8D4D46230B2C353A;
    constexpr UINT64 HASH_GET_FOLLOW_VEHICLE_CAM_VIEW_MODE = 0xA4FF579AC0E3AAAE;
    constexpr UINT64 HASH_DOES_CAM_EXIST = 0xA7A932170592B50E;
    constexpr UINT64 HASH_GET_GAMEPLAY_CAM_COORD = 0x14D6F5678D8F1B37;
    constexpr UINT64 HASH_GET_GAMEPLAY_CAM_ROT = 0x837765A25378F0BB;
    constexpr UINT64 HASH_CREATE_CAM_WITH_PARAMS = 0xB51194800B257161;
    constexpr UINT64 HASH_ATTACH_CAM_TO_PED_BONE = 0x61A3DBA14AB7F411;
    constexpr UINT64 HASH_SET_CAM_FOV = 0xB13C14F66A00D047;
    constexpr UINT64 HASH_SET_CAM_NEAR_CLIP = 0xC7848EFCCC545182;
    constexpr UINT64 HASH_SET_CAM_AFFECTS_AIMING = 0x8C1DC7770C51DC8D;
    constexpr UINT64 HASH_SHAKE_CAM = 0x6A25241C340D3822;
    constexpr UINT64 HASH_SET_CAM_ACTIVE = 0x026FB97D0A425F84;
    constexpr UINT64 HASH_RENDER_SCRIPT_CAMS = 0x07E5B515DB0636FC;
    constexpr UINT64 HASH_STOP_CAM_SHAKING = 0xBDECF64367884AC3;
    constexpr UINT64 HASH_DESTROY_CAM = 0x865908C81A2C22E9;
    constexpr UINT64 HASH_SET_CAM_ROT = 0x85973643155D0B07;
    constexpr UINT64 HASH_SHOW_HUD_COMPONENT_THIS_FRAME = 0x0B4DF1FA60C0E664;
    constexpr UINT64 HASH_START_PARTICLE_FX_NON_LOOPED_ON_PED_BONE = 0x0E7E72961BA18619;
    constexpr UINT64 HASH_ADD_DECAL = 0xB302244A1839BDAD;
    constexpr UINT64 HASH_GET_GROUND_Z_FOR_3D_COORD = 0xC906A7DAB05C8D2B;
    constexpr UINT64 HASH_ANIMPOSTFX_STOP = 0x068E835A1D0DC0E3;
    constexpr UINT64 HASH_REQUEST_MODEL = 0x963D27A58DF860AC;
    constexpr UINT64 HASH_HAS_MODEL_LOADED = 0x98A4EB5D89A0C952;
    constexpr UINT64 HASH_SET_MODEL_AS_NO_LONGER_NEEDED = 0xE532F5D78798DAAB;
    constexpr UINT64 HASH_CREATE_OBJECT = 0x509D5878EB39E842;
    constexpr UINT64 HASH_DELETE_OBJECT = 0x539E0AE3E6634B9F;
    constexpr UINT64 HASH_ATTACH_ENTITY_TO_ENTITY = 0x6B9BBD38AB0796DF;
    constexpr UINT64 HASH_SET_ENTITY_COLLISION = 0x1A9205C1B9EE827F;
    constexpr UINT64 HASH_GIVE_PED_HELMET = 0x54C7C4A94367717E;
    constexpr UINT64 HASH_REMOVE_PED_HELMET = 0xA7B2458D0AD6DED8;
    constexpr UINT64 HASH_REQUEST_ANIM_DICT = 0xD3BD40951412FEF6;
    constexpr UINT64 HASH_HAS_ANIM_DICT_LOADED = 0xD031A9162D01088C;
    constexpr UINT64 HASH_TASK_PLAY_ANIM = 0xEA47FE3719165B94;

    struct Config
    {
        float fov = 92.0f;
        float offsetX = 0.0f;
        float offsetY = 0.18f;
        float offsetZ = 0.24f;
        float pitchTilt = -6.0f;
        float nearClip = 0.02f;
        float shakeIntensity = 0.18f;
        int toggleKey = VK_F9;

        bool autoHelmet = true;
        bool attachGoProProp = true;
        float propOffsetX = 0.22f;
        float propOffsetY = -0.03f;
        float propOffsetZ = 0.0f;

        bool goreEnabled = true;
        bool explodeHeadshots = true;
        float bloodBurstScale = 2.8f;
        bool crashFx = false;
        float crashMinSpeed = 12.0f;

        bool execEnabled = true;
        int execHoldMs = 450;
        int knockoutDurationMs = 15000;
    };

    struct BleedState
    {
        Ped ped;
        int32_t boneId;
        DWORD bleedUntil;
        DWORD nextSpurtAt;
        DWORD nextPoolAt;
        float poolSize;
    };

    struct UnconsciousState
    {
        Ped ped;
        DWORD wakeAt;
    };

    Config g_cfg;
    Cam g_cam = 0;
    int32_t g_prop = 0;
    bool g_active = false;
    bool g_toggleRequested = false;
    bool g_wasInVehicle = false;
    DWORD g_crashCooldownUntil = 0;
    DWORD g_attackHoldStart = 0;
    bool g_execCooldown = false;
    std::unordered_set<Ped> g_goredPeds;
    std::vector<BleedState> g_bleeders;
    std::vector<UnconsciousState> g_unconscious;

    float ReadIniFloat(const char* path, const char* section, const char* key, float defaultVal)
    {
        char buf[64]{};
        GetPrivateProfileStringA(section, key, "", buf, sizeof(buf), path);
        return (buf[0] != '\0') ? static_cast<float>(std::atof(buf)) : defaultVal;
    }

    void LoadConfig()
    {
        char iniPath[MAX_PATH]{};
        GetFullPathNameA("GoProHelmetCam.ini", MAX_PATH, iniPath, nullptr);

        g_cfg.fov = ReadIniFloat(iniPath, "GoPro", "FOV", 92.0f);
        g_cfg.offsetX = ReadIniFloat(iniPath, "GoPro", "OffsetX", 0.0f);
        g_cfg.offsetY = ReadIniFloat(iniPath, "GoPro", "OffsetY", 0.18f);
        g_cfg.offsetZ = ReadIniFloat(iniPath, "GoPro", "OffsetZ", 0.24f);
        g_cfg.pitchTilt = ReadIniFloat(iniPath, "GoPro", "PitchTilt", -6.0f);
        g_cfg.nearClip = ReadIniFloat(iniPath, "GoPro", "NearClip", 0.02f);
        g_cfg.shakeIntensity = ReadIniFloat(iniPath, "GoPro", "ShakeIntensity", 0.18f);
        g_cfg.toggleKey = GetPrivateProfileIntA("GoPro", "ToggleKey", VK_F9, iniPath);

        g_cfg.autoHelmet = GetPrivateProfileIntA("HelmetAndMount", "AutoHelmet", 1, iniPath) != 0;
        g_cfg.attachGoProProp = GetPrivateProfileIntA("HelmetAndMount", "AttachGoProProp", 1, iniPath) != 0;
        g_cfg.propOffsetX = ReadIniFloat(iniPath, "HelmetAndMount", "PropOffsetX", 0.22f);
        g_cfg.propOffsetY = ReadIniFloat(iniPath, "HelmetAndMount", "PropOffsetY", -0.03f);
        g_cfg.propOffsetZ = ReadIniFloat(iniPath, "HelmetAndMount", "PropOffsetZ", 0.0f);

        g_cfg.goreEnabled = GetPrivateProfileIntA("Gore", "Enabled", 1, iniPath) != 0;
        g_cfg.explodeHeadshots = GetPrivateProfileIntA("Gore", "ExplodeHeadshots", 1, iniPath) != 0;
        g_cfg.bloodBurstScale = ReadIniFloat(iniPath, "Gore", "BloodBurstScale", 2.8f);
        g_cfg.crashFx = GetPrivateProfileIntA("Gore", "CrashFX", 0, iniPath) != 0;
        g_cfg.crashMinSpeed = ReadIniFloat(iniPath, "Gore", "CrashMinSpeed", 12.0f);

        g_cfg.execEnabled = GetPrivateProfileIntA("Execution", "Enabled", 1, iniPath) != 0;
        g_cfg.execHoldMs = GetPrivateProfileIntA("Execution", "HoldMs", 450, iniPath);
        g_cfg.knockoutDurationMs = GetPrivateProfileIntA("Execution", "KnockoutDurationMs", 15000, iniPath);
    }

    void DestroyGoProProp()
    {
        if (g_prop != 0 && shv::Invoke<BOOL>(HASH_DOES_ENTITY_EXIST, g_prop))
        {
            shv::Invoke<void>(HASH_DELETE_OBJECT, &g_prop);
        }
        g_prop = 0;
    }

    void SpawnAndAttachGoProProp(Ped player)
    {
        DestroyGoProProp();
        if (!g_cfg.attachGoProProp) return;

        shv::Invoke<void>(HASH_REQUEST_MODEL, PROP_SPYCAM);
        for (int i = 0; i < 50 && !shv::Invoke<BOOL>(HASH_HAS_MODEL_LOADED, PROP_SPYCAM); ++i)
        {
            shv::scriptWait(0);
        }
        if (!shv::Invoke<BOOL>(HASH_HAS_MODEL_LOADED, PROP_SPYCAM)) return;

        SHVVector3 pos = shv::Invoke<SHVVector3>(HASH_GET_GAMEPLAY_CAM_COORD);
        g_prop = shv::Invoke<int32_t>(HASH_CREATE_OBJECT, PROP_SPYCAM, pos.x, pos.y, pos.z, TRUE, TRUE, FALSE);
        shv::Invoke<void>(HASH_SET_MODEL_AS_NO_LONGER_NEEDED, PROP_SPYCAM);

        if (g_prop != 0 && shv::Invoke<BOOL>(HASH_DOES_ENTITY_EXIST, g_prop))
        {
            shv::Invoke<void>(HASH_SET_ENTITY_COLLISION, g_prop, FALSE, FALSE);
            int boneIndex = shv::Invoke<int>(HASH_GET_PED_BONE_INDEX, player, SKEL_HEAD);
            shv::Invoke<void>(
                HASH_ATTACH_ENTITY_TO_ENTITY,
                g_prop, player, boneIndex,
                g_cfg.propOffsetX, g_cfg.propOffsetY, g_cfg.propOffsetZ,
                0.0f, 90.0f, 0.0f,
                FALSE, FALSE, FALSE, TRUE, 2, TRUE
            );
        }
    }

    void AttachCameraToHelmet(Ped player)
    {
        if (!shv::Invoke<BOOL>(HASH_DOES_CAM_EXIST, g_cam)) return;

        shv::Invoke<void>(
            HASH_ATTACH_CAM_TO_PED_BONE,
            g_cam, player, SKEL_HEAD,
            g_cfg.offsetX, g_cfg.offsetY, g_cfg.offsetZ,
            TRUE
        );
    }

    void SetGoProActive(bool enable, Ped player)
    {
        g_active = enable;
        shv::Invoke<void>(HASH_ANIMPOSTFX_STOP, "Rampage");

        if (enable)
        {
            if (!shv::Invoke<BOOL>(HASH_DOES_CAM_EXIST, g_cam))
            {
                SHVVector3 pos = shv::Invoke<SHVVector3>(HASH_GET_GAMEPLAY_CAM_COORD);
                SHVVector3 rot = shv::Invoke<SHVVector3>(HASH_GET_GAMEPLAY_CAM_ROT, 2);
                g_cam = shv::Invoke<Cam>(
                    HASH_CREATE_CAM_WITH_PARAMS,
                    "DEFAULT_SCRIPTED_CAMERA",
                    pos.x, pos.y, pos.z,
                    rot.x, rot.y, rot.z,
                    g_cfg.fov, TRUE, 2
                );
            }

            if (g_cfg.autoHelmet)
            {
                shv::Invoke<void>(HASH_GIVE_PED_HELMET, player, TRUE, 4096, -1);
            }
            SpawnAndAttachGoProProp(player);
            AttachCameraToHelmet(player);
            shv::Invoke<void>(HASH_SET_CAM_FOV, g_cam, g_cfg.fov);
            shv::Invoke<void>(HASH_SET_CAM_NEAR_CLIP, g_cam, g_cfg.nearClip);
            shv::Invoke<void>(HASH_SET_CAM_AFFECTS_AIMING, g_cam, TRUE);
            shv::Invoke<void>(HASH_SHAKE_CAM, g_cam, "HAND_SHAKE", g_cfg.shakeIntensity);
            shv::Invoke<void>(HASH_SET_CAM_ACTIVE, g_cam, TRUE);
            shv::Invoke<void>(HASH_RENDER_SCRIPT_CAMS, TRUE, FALSE, 0, TRUE, FALSE, 0);
        }
        else
        {
            DestroyGoProProp();
            if (g_cfg.autoHelmet && shv::Invoke<BOOL>(HASH_DOES_ENTITY_EXIST, player))
            {
                shv::Invoke<void>(HASH_REMOVE_PED_HELMET, player, TRUE);
            }
            shv::Invoke<void>(HASH_RENDER_SCRIPT_CAMS, FALSE, FALSE, 0, TRUE, FALSE, 0);
            if (shv::Invoke<BOOL>(HASH_DOES_CAM_EXIST, g_cam))
            {
                shv::Invoke<void>(HASH_STOP_CAM_SHAKING, g_cam, TRUE);
                shv::Invoke<void>(HASH_SET_CAM_ACTIVE, g_cam, FALSE);
                shv::Invoke<void>(HASH_DESTROY_CAM, g_cam, FALSE);
                g_cam = 0;
            }
        }
    }

    void UpdateGoPro(Ped player, bool inVehicle)
    {
        if (!shv::Invoke<BOOL>(HASH_DOES_CAM_EXIST, g_cam))
        {
            SetGoProActive(false, player);
            return;
        }

        if (inVehicle != g_wasInVehicle)
        {
            AttachCameraToHelmet(player);
        }

        SHVVector3 lookRot = shv::Invoke<SHVVector3>(HASH_GET_GAMEPLAY_CAM_ROT, 2);
        shv::Invoke<void>(HASH_SET_CAM_ROT, g_cam, lookRot.x + g_cfg.pitchTilt, lookRot.y, lookRot.z, 2);
        shv::Invoke<void>(HASH_SHOW_HUD_COMPONENT_THIS_FRAME, HUD_RETICLE);
    }

    void PlayAnimSafe(Ped ped, const char* dict, const char* anim, int durationMs)
    {
        shv::Invoke<void>(HASH_REQUEST_ANIM_DICT, dict);
        for (int i = 0; i < 40 && !shv::Invoke<BOOL>(HASH_HAS_ANIM_DICT_LOADED, dict); ++i)
        {
            shv::scriptWait(0);
        }
        if (shv::Invoke<BOOL>(HASH_HAS_ANIM_DICT_LOADED, dict))
        {
            shv::Invoke<void>(HASH_TASK_PLAY_ANIM, ped, dict, anim, 8.0f, -8.0f, durationMs, 0, 0.0f, FALSE, FALSE, FALSE);
        }
    }

    void KnockOutPed(Ped target, DWORD durationMs)
    {
        DWORD wakeAt = GetTickCount() + durationMs;
        for (auto& u : g_unconscious)
        {
            if (u.ped == target)
            {
                u.wakeAt = wakeAt;
                return;
            }
        }
        g_unconscious.push_back({ target, wakeAt });
        shv::Invoke<BOOL>(HASH_SET_PED_TO_RAGDOLL, target, static_cast<int32_t>(durationMs), static_cast<int32_t>(durationMs), 0, FALSE, FALSE, FALSE);
    }

    void UpdateUnconscious()
    {
        DWORD now = GetTickCount();
        for (size_t i = 0; i < g_unconscious.size(); )
        {
            auto& u = g_unconscious[i];
            if (now >= u.wakeAt || !shv::Invoke<BOOL>(HASH_DOES_ENTITY_EXIST, u.ped) || shv::Invoke<BOOL>(HASH_IS_ENTITY_DEAD, u.ped, FALSE))
            {
                g_unconscious.erase(g_unconscious.begin() + i);
                continue;
            }
            shv::Invoke<BOOL>(HASH_SET_PED_TO_RAGDOLL, u.ped, 1000, 1000, 0, FALSE, FALSE, FALSE);
            ++i;
        }
    }

    void ProcessStealthExecution(Ped player, bool inVehicle)
    {
        if (!g_cfg.execEnabled || inVehicle)
        {
            g_attackHoldStart = 0;
            g_execCooldown = false;
            return;
        }

        bool holdingAttack =
            shv::Invoke<BOOL>(HASH_IS_CONTROL_PRESSED, 0, INPUT_ATTACK) != FALSE ||
            shv::Invoke<BOOL>(HASH_IS_CONTROL_PRESSED, 0, INPUT_MELEE_ATTACK_LIGHT) != FALSE ||
            shv::Invoke<BOOL>(HASH_IS_CONTROL_PRESSED, 0, INPUT_MELEE_ATTACK_HEAVY) != FALSE;

        if (!holdingAttack)
        {
            g_attackHoldStart = 0;
            g_execCooldown = false;
            return;
        }

        if (g_execCooldown) return;

        DWORD now = GetTickCount();
        if (g_attackHoldStart == 0)
        {
            g_attackHoldStart = now;
            return;
        }

        if (static_cast<int>(now - g_attackHoldStart) < g_cfg.execHoldMs) return;

        SHVVector3 pPos = shv::Invoke<SHVVector3>(HASH_GET_ENTITY_COORDS, player, TRUE);
        int peds[128]{};
        int count = shv::worldGetAllPeds(peds, 128);

        Ped bestTarget = 0;
        float bestDistSq = 4.84f; // 2.2m radius

        for (int i = 0; i < count; ++i)
        {
            Ped t = peds[i];
            if (t == player || !shv::Invoke<BOOL>(HASH_DOES_ENTITY_EXIST, t) || shv::Invoke<BOOL>(HASH_IS_ENTITY_DEAD, t, FALSE))
                continue;

            SHVVector3 tPos = shv::Invoke<SHVVector3>(HASH_GET_ENTITY_COORDS, t, TRUE);
            float dx = pPos.x - tPos.x;
            float dy = pPos.y - tPos.y;
            float dz = pPos.z - tPos.z;
            float distSq = dx * dx + dy * dy + dz * dz;
            if (distSq >= bestDistSq) continue;

            // Check that player is behind the target's back
            SHVVector3 tFwd = shv::Invoke<SHVVector3>(HASH_GET_ENTITY_FORWARD_VECTOR, t);
            float len = std::sqrt(dx * dx + dy * dy);
            if (len > 0.001f)
            {
                float dot = (tFwd.x * (dx / len)) + (tFwd.y * (dy / len));
                if (dot < -0.2f)
                {
                    bestDistSq = distSq;
                    bestTarget = t;
                }
            }
        }

        if (bestTarget == 0) return;

        g_execCooldown = true;

        // Face target's direction
        float targetHeading = shv::Invoke<float>(HASH_GET_ENTITY_HEADING, bestTarget);
        shv::Invoke<void>(HASH_SET_ENTITY_HEADING, player, targetHeading);

        // 1. Kick from behind
        PlayAnimSafe(player, "melee@unarmed@streamed_core", "kick_close_a", 550);
        shv::scriptWait(320);
        if (!shv::Invoke<BOOL>(HASH_DOES_ENTITY_EXIST, bestTarget)) return;

        shv::Invoke<void>(HASH_APPLY_PED_DAMAGE_PACK, bestTarget, "BigHitByVehicle", 40.0f, 1.0f);

        // 2. If holding a melee/hand weapon only (flag 1 = melee), strike a couple times
        bool hasMeleeWeapon = shv::Invoke<BOOL>(HASH_IS_PED_ARMED, player, 1) != FALSE;
        if (hasMeleeWeapon)
        {
            for (int strike = 0; strike < 2; ++strike)
            {
                PlayAnimSafe(player, "melee@unarmed@streamed_core", "heavy_punch_a", 420);
                shv::scriptWait(240);
                if (!shv::Invoke<BOOL>(HASH_DOES_ENTITY_EXIST, bestTarget)) return;

                shv::Invoke<void>(HASH_APPLY_PED_DAMAGE_PACK, bestTarget, "SCR_Torture", 80.0f, 1.0f);
                shv::Invoke<BOOL>(
                    HASH_START_PARTICLE_FX_NON_LOOPED_ON_PED_BONE,
                    "blood_stab", bestTarget,
                    0.0f, 0.0f, 0.0f,
                    -90.0f, 0.0f, 0.0f,
                    SKEL_HEAD,
                    g_cfg.bloodBurstScale,
                    FALSE, FALSE, FALSE
                );
            }
        }

        // 3. Either knock out (unconscious) or kill
        bool lethal = hasMeleeWeapon && ((GetTickCount() % 2) == 0);
        if (lethal)
        {
            shv::Invoke<void>(HASH_SET_ENTITY_HEALTH, bestTarget, 0, 0);
        }
        else
        {
            int hp = shv::Invoke<int>(HASH_GET_ENTITY_HEALTH, bestTarget);
            if (hp > 115) shv::Invoke<void>(HASH_SET_ENTITY_HEALTH, bestTarget, 110, 0);
            KnockOutPed(bestTarget, static_cast<DWORD>(g_cfg.knockoutDurationMs));
        }
    }

    void ProcessGore(Ped player, bool inVehicle)
    {
        if (!g_cfg.goreEnabled) return;

        if (g_goredPeds.size() > 256)
        {
            g_goredPeds.clear();
        }

        int peds[128]{};
        int count = shv::worldGetAllPeds(peds, 128);
        for (int i = 0; i < count; ++i)
        {
            Ped p = peds[i];
            if (p == player || !shv::Invoke<BOOL>(HASH_DOES_ENTITY_EXIST, p)) continue;

            int32_t hitBone = 0;
            bool hasHitBone = shv::Invoke<BOOL>(HASH_GET_PED_LAST_DAMAGE_BONE, p, &hitBone) != FALSE;
            bool isDead = shv::Invoke<BOOL>(HASH_IS_ENTITY_DEAD, p, FALSE) != FALSE;
            bool weaponHit = shv::Invoke<BOOL>(HASH_HAS_PED_BEEN_DAMAGED_BY_WEAPON, p, 0, 2) != FALSE;

            // Non-fatal heavy hit knocks ped unconscious
            if (!isDead && weaponHit)
            {
                int hp = shv::Invoke<int>(HASH_GET_ENTITY_HEALTH, p);
                if (hp > 100 && hp <= 125)
                {
                    KnockOutPed(p, static_cast<DWORD>(g_cfg.knockoutDurationMs));
                }
            }

            if (hasHitBone || ((isDead || weaponHit) && g_goredPeds.find(p) == g_goredPeds.end()))
            {
                int32_t targetBone = hasHitBone ? hitBone : SKEL_HEAD;
                if (hasHitBone)
                {
                    shv::Invoke<void>(HASH_CLEAR_PED_LAST_DAMAGE_BONE, p);
                }
                g_goredPeds.insert(p);

                shv::Invoke<void>(HASH_APPLY_PED_DAMAGE_PACK, p, "Explosion_Large", 100.0f, 1.0f);
                shv::Invoke<void>(HASH_APPLY_PED_DAMAGE_PACK, p, "BigHitByVehicle", 100.0f, 1.0f);
                shv::Invoke<void>(HASH_APPLY_PED_DAMAGE_PACK, p, "SCR_Torture", 100.0f, 1.0f);
                shv::Invoke<BOOL>(
                    HASH_START_PARTICLE_FX_NON_LOOPED_ON_PED_BONE,
                    "blood_stab", p,
                    0.0f, 0.0f, 0.0f,
                    0.0f, 0.0f, 0.0f,
                    targetBone,
                    g_cfg.bloodBurstScale,
                    FALSE, FALSE, FALSE
                );
                shv::Invoke<BOOL>(
                    HASH_START_PARTICLE_FX_NON_LOOPED_ON_PED_BONE,
                    "ent_sht_blood", p,
                    0.0f, 0.0f, 0.0f,
                    0.0f, 0.0f, 0.0f,
                    SKEL_SPINE3,
                    g_cfg.bloodBurstScale * 0.85f,
                    FALSE, FALSE, FALSE
                );

                if (g_cfg.explodeHeadshots && (isDead || weaponHit) && (targetBone == SKEL_HEAD || targetBone == SKEL_NECK))
                {
                    shv::Invoke<void>(HASH_EXPLODE_PED_HEAD, p, WEAPON_PUMPSHOTGUN);
                }

                DWORD now = GetTickCount();
                bool found = false;
                for (auto& b : g_bleeders)
                {
                    if (b.ped == p)
                    {
                        b.boneId = targetBone;
                        b.bleedUntil = now + 6500;
                        found = true;
                        break;
                    }
                }
                if (!found && g_bleeders.size() < 32)
                {
                    g_bleeders.push_back({ p, targetBone, now + 6500, now, now, 0.7f });
                }
            }
        }

        // Active arterial bleeding: upward spray + expanding floor blood pools
        DWORD now = GetTickCount();
        for (size_t i = 0; i < g_bleeders.size(); )
        {
            auto& b = g_bleeders[i];
            if (now >= b.bleedUntil || !shv::Invoke<BOOL>(HASH_DOES_ENTITY_EXIST, b.ped))
            {
                g_bleeders.erase(g_bleeders.begin() + i);
                continue;
            }

            if (now >= b.nextSpurtAt)
            {
                b.nextSpurtAt = now + 220;
                shv::Invoke<BOOL>(
                    HASH_START_PARTICLE_FX_NON_LOOPED_ON_PED_BONE,
                    "blood_stab", b.ped,
                    0.0f, 0.0f, 0.0f,
                    -90.0f, 0.0f, 0.0f,
                    b.boneId,
                    g_cfg.bloodBurstScale * 0.75f,
                    FALSE, FALSE, FALSE
                );
                shv::Invoke<BOOL>(
                    HASH_START_PARTICLE_FX_NON_LOOPED_ON_PED_BONE,
                    "ent_sht_blood", b.ped,
                    0.0f, 0.0f, 0.0f,
                    -90.0f, 0.0f, 0.0f,
                    b.boneId,
                    g_cfg.bloodBurstScale * 0.65f,
                    FALSE, FALSE, FALSE
                );
            }

            if (now >= b.nextPoolAt)
            {
                b.nextPoolAt = now + 650;
                SHVVector3 bp = shv::Invoke<SHVVector3>(HASH_GET_PED_BONE_COORDS, b.ped, b.boneId, 0.0f, 0.0f, 0.0f);
                float groundZ = bp.z;
                if (shv::Invoke<BOOL>(HASH_GET_GROUND_Z_FOR_3D_COORD, bp.x, bp.y, bp.z + 1.0f, &groundZ, FALSE, FALSE))
                {
                    shv::Invoke<int32_t>(
                        HASH_ADD_DECAL,
                        1010,
                        bp.x, bp.y, groundZ + 0.01f,
                        0.0f, 0.0f, -1.0f,
                        0.0f, 1.0f, 0.0f,
                        b.poolSize, b.poolSize,
                        0.85f, 0.02f, 0.02f, 0.95f,
                        35.0f, FALSE, FALSE, FALSE
                    );
                    if (b.poolSize < 2.2f) b.poolSize += 0.25f;
                }
            }

            ++i;
        }

        // Vehicle crash shake only (no red screen post-FX)
        if (g_cfg.crashFx && inVehicle)
        {
            int32_t veh = shv::Invoke<int32_t>(HASH_GET_VEHICLE_PED_IS_IN, player, FALSE);
            if (veh != 0 && shv::Invoke<BOOL>(HASH_DOES_ENTITY_EXIST, veh))
            {
                if (now >= g_crashCooldownUntil &&
                    shv::Invoke<BOOL>(HASH_HAS_ENTITY_COLLIDED_WITH_ANYTHING, veh) &&
                    shv::Invoke<float>(HASH_GET_ENTITY_SPEED, veh) >= g_cfg.crashMinSpeed)
                {
                    g_crashCooldownUntil = now + 1500;
                    if (g_active && shv::Invoke<BOOL>(HASH_DOES_CAM_EXIST, g_cam))
                    {
                        shv::Invoke<void>(HASH_SHAKE_CAM, g_cam, "SMALL_EXPLOSION_SHAKE", 0.35f);
                    }
                }
            }
        }
    }
}

void OnKeyboardMessage(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow)
{
    if (!isUpNow && !wasDownBefore && static_cast<int>(key) == g_cfg.toggleKey)
    {
        g_toggleRequested = true;
    }
}

void ScriptMain()
{
    LoadConfig();
    shv::Invoke<void>(HASH_ANIMPOSTFX_STOP, "Rampage");

    while (true)
    {
        Ped player = shv::Invoke<Ped>(HASH_PLAYER_PED_ID);
        if (!shv::Invoke<BOOL>(HASH_DOES_ENTITY_EXIST, player) || shv::Invoke<BOOL>(HASH_IS_ENTITY_DEAD, player, FALSE))
        {
            if (g_active) SetGoProActive(false, player);
            shv::scriptWait(0);
            continue;
        }

        bool inVehicle = shv::Invoke<BOOL>(HASH_IS_PED_IN_ANY_VEHICLE, player, FALSE) != FALSE;

        if (g_toggleRequested)
        {
            g_toggleRequested = false;
            SetGoProActive(!g_active, player);
        }

        if (shv::Invoke<BOOL>(HASH_IS_CONTROL_JUST_PRESSED, 0, INPUT_NEXT_CAMERA))
        {
            int viewMode = inVehicle
                ? shv::Invoke<int>(HASH_GET_FOLLOW_VEHICLE_CAM_VIEW_MODE)
                : shv::Invoke<int>(HASH_GET_FOLLOW_PED_CAM_VIEW_MODE);

            if (g_active)
            {
                SetGoProActive(false, player);
            }
            else if (viewMode == 4)
            {
                SetGoProActive(true, player);
            }
        }

        if (g_active)
        {
            UpdateGoPro(player, inVehicle);
        }

        ProcessStealthExecution(player, inVehicle);
        UpdateUnconscious();
        ProcessGore(player, inVehicle);
        g_wasInVehicle = inVehicle;
        shv::scriptWait(0);
    }
}
