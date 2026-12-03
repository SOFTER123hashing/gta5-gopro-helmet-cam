using System;
using System.Windows.Forms;
using GTA;
using GTA.Math;
using GTA.Native;

namespace GoProHelmetCam
{
    public class GoProHelmetCam : Script
    {
        private Camera _goproCam;
        private bool _isActive = false;

        // GoPro-style wide FOV and helmet mount offsets (relative to head bone)
        private const float GoProFov = 92.0f;
        private readonly Vector3 _helmetOffset = new Vector3(0.0f, 0.14f, 0.11f);
        private const float PitchTiltDegrees = -6.0f; // Slight downward angle like a helmet mount

        public GoProHelmetCam()
        {
            Tick += OnTick;
            KeyDown += OnKeyDown;
            Aborted += OnAborted;
        }

        private void OnKeyDown(object sender, KeyEventArgs e)
        {
            // Optional manual toggle with F9
            if (e.KeyCode == Keys.F9)
            {
                ToggleGoPro(!_isActive);
            }
        }

        private void OnTick(object sender, EventArgs e)
        {
            Ped player = Game.Player.Character;
            if (player == null || !player.Exists() || player.IsDead)
            {
                if (_isActive) ToggleGoPro(false);
                return;
            }

            // Detect camera switch button (V on keyboard, Select/Back/Touchpad on controller)
            if (Game.IsControlJustPressed(GTA.Control.NextCamera))
            {
                int viewMode = player.IsInVehicle()
                    ? Function.Call<int>(Hash.GET_FOLLOW_VEHICLE_CAM_VIEW_MODE)
                    : Function.Call<int>(Hash.GET_FOLLOW_PED_CAM_VIEW_MODE);

                // View mode 4 is First Person. Switching past First Person enables GoPro cam,
                // pressing NextCamera again disables it and returns to normal cycle.
                if (_isActive)
                {
                    ToggleGoPro(false);
                }
                else if (viewMode == 4)
                {
                    ToggleGoPro(true);
                }
            }

            if (_isActive)
            {
                UpdateGoProCamera(player);
            }
        }

        private void ToggleGoPro(bool enable)
        {
            _isActive = enable;

            if (enable)
            {
                if (_goproCam == null || !_goproCam.Exists())
                {
                    _goproCam = World.CreateCamera(GameplayCamera.Position, GameplayCamera.Rotation, GoProFov);
                }

                _goproCam.FieldOfView = GoProFov;
                _goproCam.Shake(CameraShake.Hand, 0.25f);
                World.RenderingCamera = _goproCam;
                Function.Call(Hash.DISPLAY_RADAR, true);
            }
            else
            {
                World.RenderingCamera = null;
                if (_goproCam != null && _goproCam.Exists())
                {
                    _goproCam.StopShaking();
                    _goproCam.Delete();
                    _goproCam = null;
                }
            }
        }

        private void UpdateGoProCamera(Ped player)
        {
            if (_goproCam == null || !_goproCam.Exists())
            {
                ToggleGoPro(false);
                return;
            }

            // Get head bone world coordinates with slight forward/up offset for helmet mount
            Vector3 headPos = Function.Call<Vector3>(
                Hash.GET_PED_BONE_COORDS,
                player.Handle,
                (int)Bone.SkelHead,
                _helmetOffset.X,
                _helmetOffset.Y,
                _helmetOffset.Z
            );

            Vector3 lookRot = GameplayCamera.Rotation;
            _goproCam.Position = headPos;
            _goproCam.Rotation = new Vector3(
                lookRot.X + PitchTiltDegrees,
                lookRot.Y,
                lookRot.Z
            );
        }

        private void OnAborted(object sender, EventArgs e)
        {
            ToggleGoPro(false);
        }
    }
}
