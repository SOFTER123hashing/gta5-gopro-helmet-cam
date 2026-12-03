#include "script.h"
#include "shv_bridge.h"
#include <cstdlib>

namespace
{
    constexpr int32_t SKEL_HEAD = 0x796E;
    constexpr int32_t INPUT_NEXT_CAMERA = 0;

    // Verified GTA V native hashes (ScriptHookV)
    constexpr UINT64 HASH_PLAYER_PED_ID = 0xD80958FC74E988A6;
    constexpr UINT64 HASH_DOES_ENTITY_EXIST = 0x7239B21A38F536BA;
    constexpr UINT64 HASH_IS_ENTITY_DEAD = 0x5F9532F3B5CC2551;
    constexpr UINT64 HASH_IS_CONTROL_JUST_PRESSED = 0x580417101DDB492F;
    constexpr UINT64 HASH_IS_PED_IN_ANY_VEHICLE = 0x997ABD671D25CA0B;
    constexpr UINT64 HASH_GET_PED_BONE_COORDS = 0x17C07FC640E86B4E;
    constexpr UINT64 HASH_GET_FOLLOW_PED_CAM_VIEW_MODE = 0x8D4D46230B2C353A;
    constexpr UINT64 HASH_GET_FOLLOW_VEHICLE_CAM_VIEW_MODE = 0xA4FF579AC0E3AAAE;
    constexpr UINT64 HASH_DOES_CAM_EXIST = 0xA7A932170592B50E;
    constexpr UINT64 HASH_GET_GAMEPLAY_CAM_COORD = 0x14D6F5678D8F1B37;
    constexpr UINT64 HASH_GET_GAMEPLAY_CAM_ROT = 0x837765A25378F0BB;
    constexpr UINT64 HASH_CREATE_CAM_WITH_PARAMS = 0xB51194800B257161;
    constexpr UINT64 HASH_SET_CAM_FOV = 0xB13C14F66A00D047;
    constexpr UINT64 HASH_SHAKE_CAM = 0x6A25241C340D3822;
    constexpr UINT64 HASH_SET_CAM_ACTIVE = 0x026FB97D0A425F84;
    constexpr UINT64 HASH_RENDER_SCRIPT_CAMS = 0x07E5B515DB0636FC;
    constexpr UINT64 HASH_STOP_CAM_SHAKING = 0xBDECF64367884AC3;
    constexpr UINT64 HASH_DESTROY_CAM = 0x865908C81A2C22E9;
    constexpr UINT64 HASH_SET_CAM_COORD = 0x4D41783FB745E42E;
    constexpr UINT64 HASH_SET_CAM_ROT = 0x85973643155D0B07;

    struct Config
    {
        float fov = 92.0f;
        float offsetX = 0.0f;
        float offsetY = 0.14f;
        float offsetZ = 0.11f;
        float pitchTilt = -6.0f;
        float shakeIntensity = 0.25f;
        int toggleKey = VK_F9;
    };

    Config g_cfg;
    Cam g_cam = 0;
    bool g_active = false;
    bool g_toggleRequested = false;

    float ReadIniFloat(const char* path, const char* key, float defaultVal)
    {
        char buf[64]{};
        GetPrivateProfileStringA("GoPro", key, "", buf, sizeof(buf), path);
        return (buf[0] != '\0') ? static_cast<float>(std::atof(buf)) : defaultVal;
    }

    void LoadConfig()
    {
        char iniPath[MAX_PATH]{};
        GetFullPathNameA("GoProHelmetCam.ini", MAX_PATH, iniPath, nullptr);
        g_cfg.fov = ReadIniFloat(iniPath, "FOV", 92.0f);
        g_cfg.offsetX = ReadIniFloat(iniPath, "OffsetX", 0.0f);
        g_cfg.offsetY = ReadIniFloat(iniPath, "OffsetY", 0.14f);
        g_cfg.offsetZ = ReadIniFloat(iniPath, "OffsetZ", 0.11f);
        g_cfg.pitchTilt = ReadIniFloat(iniPath, "PitchTilt", -6.0f);
        g_cfg.shakeIntensity = ReadIniFloat(iniPath, "ShakeIntensity", 0.25f);
        g_cfg.toggleKey = GetPrivateProfileIntA("GoPro", "ToggleKey", VK_F9, iniPath);
    }

    void SetGoProActive(bool enable)
    {
        g_active = enable;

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
            shv::Invoke<void>(HASH_SET_CAM_FOV, g_cam, g_cfg.fov);
            shv::Invoke<void>(HASH_SHAKE_CAM, g_cam, "HAND_SHAKE", g_cfg.shakeIntensity);
            shv::Invoke<void>(HASH_SET_CAM_ACTIVE, g_cam, TRUE);
            shv::Invoke<void>(HASH_RENDER_SCRIPT_CAMS, TRUE, FALSE, 0, TRUE, FALSE, 0);
        }
        else
        {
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

    void UpdateGoPro(Ped player)
    {
        if (!shv::Invoke<BOOL>(HASH_DOES_CAM_EXIST, g_cam))
        {
            SetGoProActive(false);
            return;
        }

        SHVVector3 headPos = shv::Invoke<SHVVector3>(
            HASH_GET_PED_BONE_COORDS,
            player, SKEL_HEAD,
            g_cfg.offsetX, g_cfg.offsetY, g_cfg.offsetZ
        );
        SHVVector3 lookRot = shv::Invoke<SHVVector3>(HASH_GET_GAMEPLAY_CAM_ROT, 2);

        shv::Invoke<void>(HASH_SET_CAM_COORD, g_cam, headPos.x, headPos.y, headPos.z);
        shv::Invoke<void>(HASH_SET_CAM_ROT, g_cam, lookRot.x + g_cfg.pitchTilt, lookRot.y, lookRot.z, 2);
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

    while (true)
    {
        Ped player = shv::Invoke<Ped>(HASH_PLAYER_PED_ID);
        if (!shv::Invoke<BOOL>(HASH_DOES_ENTITY_EXIST, player) || shv::Invoke<BOOL>(HASH_IS_ENTITY_DEAD, player, FALSE))
        {
            if (g_active) SetGoProActive(false);
            shv::scriptWait(0);
            continue;
        }

        if (g_toggleRequested)
        {
            g_toggleRequested = false;
            SetGoProActive(!g_active);
        }

        if (shv::Invoke<BOOL>(HASH_IS_CONTROL_JUST_PRESSED, 0, INPUT_NEXT_CAMERA))
        {
            int viewMode = shv::Invoke<BOOL>(HASH_IS_PED_IN_ANY_VEHICLE, player, FALSE)
                ? shv::Invoke<int>(HASH_GET_FOLLOW_VEHICLE_CAM_VIEW_MODE)
                : shv::Invoke<int>(HASH_GET_FOLLOW_PED_CAM_VIEW_MODE);

            if (g_active)
            {
                SetGoProActive(false);
            }
            else if (viewMode == 4)
            {
                SetGoProActive(true);
            }
        }

        if (g_active)
        {
            UpdateGoPro(player);
        }

        shv::scriptWait(0);
    }
}
