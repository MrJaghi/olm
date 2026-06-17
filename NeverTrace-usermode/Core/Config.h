#pragma once
#include "../Game/Bone.h"
#include "../Game/Game.h"
#include "../OS-ImGui/OS-ImGui_Struct.h"
#include <Windows.h>

namespace MenuConfig
{
	inline std::string name = "NeverTrace";
	inline std::string version = "1.0.0.0";
	inline std::string author = "MrLoser(Ali)";

	inline std::string path = "";
	inline std::string docPath = "";
	inline int RenderFPS = 1000;
	inline int AimDelay = 1;
	inline int BunnyHopDelay = 25;
	inline int RenderDistance = 1000;

	struct {
		// 0: Visual 1: Aimbot 2: Misc 3: Config
		int MenuPage = 0;
		ImVec2 MainWinSize = ImVec2(800.f, 520.f);
		ImVec2 LogoPos = ImVec2(10.f, 10.f);
		ImVec2 Button1Pos = ImVec2(100.f, 10.f);
		ImVec2 Button2Pos = ImVec2(180.f, 10.f);
		ImVec2 Button3Pos = ImVec2(260.f, 10.f);
		ImVec2 Button4Pos = ImVec2(340.f, 10.f);
		ImVec2 Button5Pos = ImVec2(420.f, 10.f);
		ImVec2 ChildPos = ImVec2(0.f, 80.f);
		ImVec2 ChildSize = ImVec2(800.f, 440.f);
	} WCS;	// Window Component Settings

	inline bool defaultConfig = false;

	// 0: Window 1: Collapse
	inline int WindowStyle = 0;
	inline bool ShowMenu = true;
	inline bool TeamCheck = true;
	inline bool BypassOBS = false;
	inline bool WorkInSpec = true;

	inline ImVec2 MarkWinPos = ImVec2(10.0f, 50.0f); // Fallback, will be set in GUI::LoadImages
	inline ImVec2 ToggleTipPos = ImVec2(10.0f, 95.0f); 
	inline ImVec2 RadarWinPos;
	inline ImVec2 SpecWinPos;
	inline ImVec2 BombWinPos;
	inline bool MarkWinChengePos = true;
	inline bool ToggleTipChanged = true;
	inline bool RadarWinChengePos = false;
	inline bool SpecWinChengePos = false;
	inline bool BombWinChengePos = false;
	inline int HotKey = VK_END;
}

namespace LegitBotConfig
{
	inline bool AimBot = true;
	inline bool AimAlways = false;
	inline bool AimToggleMode = false;
    inline bool RageMode = false;
    inline bool SilentAim = false;
    inline bool NoSpread = false;
    inline bool AutoStop = false;
    inline bool NoRecoil = false;
	// 0: head 1: neck 3: spine
	inline int  AimPosition = 0;
	inline DWORD  AimPositionIndex = 6;
	inline bool VisibleCheck = true;
	inline bool HitboxUpdated = false;
	inline bool ShowFovLine = false;
	inline ImColor FovCircleColor = ImColor(131, 137, 150, 180);
	inline ImColor FovLineColor = ImColor(0, 98, 98, 220);
	inline float FovLineSize = 60.f;

	inline bool TriggerBot = true;
	inline bool TriggerAlways = false;

	inline bool RCS = true;


}

namespace ESPConfig
{
    inline int HotKey = VK_F6;
    inline bool ESPenabled = true;
    inline bool EnablePerformanceMode = true;
    inline int  UpdateIntervalMs = 1;
    inline int  MaxEntitiesPerFrame = 0;
    inline int  MaxRenderDistanceESP = 0;
    inline bool AmmoBar = false;
    inline bool ShowBoneESP = true;
    inline bool ShowBoxESP = false;
    inline bool ShowHealthBar = true;
    inline bool ShowWeaponESP = true;
    inline bool ShowEyeRay = false;
    inline bool ShowPlayerName = true;
    inline bool DrawFov = false;
	inline bool ShowDistance = false;
	inline bool DeathMatchMode = false;
	inline bool ShowHealthNum = false;
	inline bool ArmorBar = false;
	inline bool ShowArmorNum = false;
	inline bool ShowHeadBox = true;
	inline bool ShowPreview = true;
	inline bool VisibleCheck = false;
	inline bool FilledBox = false;
	inline bool FilledVisBox = false;
	inline bool MultiColor = false;
	inline bool OutLine = true;
	inline bool ShowIsScoped = true;
	inline bool ShowIsDefusing = true;
	inline bool ShowIsBlind = false;
	inline bool FlashCheck = false;
	// 0: normal 1: Corner
	inline int BoxType = 0;
	inline float BoxRounding = 5;
	inline bool ShowLineToEnemy = false;
	inline ImColor LineToEnemyColor = ImColor(59, 71, 148, 180);
	// 0: Top 1: Center 2: Bottom
	inline int LinePos = 0;

    inline ImColor BoneColor = ImColor(120, 200, 255, 180);
    inline ImColor BoxColor = ImColor(80, 170, 255, 180);
    inline ImColor EyeRayColor = ImColor(255, 180, 50, 220);
    inline ImColor HeadBoxColor = ImColor(255, 120, 180, 180);
    inline ImColor VisibleColor = ImColor(120, 255, 160, 200);
    inline ImColor FilledColor = ImColor(50, 120, 220, 96);
    inline ImColor BoxFilledVisColor = ImColor(90, 200, 120, 96);
    inline ImColor FilledColor2 = ImColor(50, 120, 220, 96);
    inline bool ShowGlow = false;
    inline bool GlowOnlyVisible = true;
    inline float GlowIntensity = 0.8f;
    inline ImColor GlowColor = ImColor(255, 180, 50, 120);

    inline bool ShowOutOfFOVArrow = false;
    inline float OutOfFOVRadiusFactor = 0.45f;
    inline ImColor OutOfFOVArrowColor = ImColor(255, 180, 50, 230);

	inline bool EnemySound = false;
	inline ImColor EnemySoundColor = ImColor(255, 255, 255, 255);
	inline float PredictionFactor = 0.0f;
}

//namespace CrosshairsCFG
//{
//	inline bool ShowCrossHair = false;
//
//	inline float CrossHairSize = 75;
//	inline bool drawDot = true;
//	inline bool drawCrossline = true;
//	inline bool tStyle = false;
//	inline bool drawCircle = false;
//	inline bool drawOutLine = true;
//	inline bool DynamicGap = false;
//	inline bool TeamCheck = true;
//
//	inline int crosshairPreset = 0;
//	inline int Gap = 8;
//	inline int HorizontalLength = 6;
//	inline int VerticalLength = 6;
//	inline int Thickness = 1.0f;
//	inline float DotSize = 1.0f;
//	inline float CircleRadius = 3.f;
//
//	inline bool isAim = false;
//	inline bool isJump = false;
//
//	inline ImColor CrossHairColor = ImColor(0, 255, 0, 255);
//	inline ImColor TargetedColor = ImColor(255, 0, 0, 255);
// 
// inline bool TargetingCrosshairs = false;
//}

namespace RadarCFG
{
    inline bool ShowRadar = false;
    inline float RadarRange = 125;
    inline float RadarPointSizeProportion = 1.f;
    inline bool ShowRadarCrossLine = false;
    inline ImColor RadarCrossLineColor = ImColor(131, 137, 150, 180);
    // 0: circle 1: arrow 2: circle with arrow
    inline int RadarType = 2;
    inline float Proportion = 2700.f;
    inline bool customRadar = false;
    inline float RadarBgAlpha = 0.1f;
    inline bool ShowBorder = true;
    inline ImColor RadarBorderColor = ImColor(131, 137, 150, 220);
    inline bool ShowLocal = true;
    inline ImColor LocalMarkerColor = ImColor(255, 255, 255, 255);
}

namespace MiscCFG
{
    inline bool WaterMark = true;
    inline bool SniperCrosshair = true;
    inline ImColor SniperCrosshairColor = ImColor(32, 178, 170, 255);
	inline int	HitSound = 0;
	inline bool HitMarker = false;
	inline bool bmbTimer = true;
	inline bool SpecList = false;
    inline bool AutoKnife = false;
    inline float AutoKnifeDistance = 70.0f;
    inline bool AutoZeus = false;
    inline float AutoZeusDistance = 130.0f;
    inline ImColor HeadShootLineColor = ImColor(255, 255, 255, 255);
    inline ImColor BombTimerCol = ImColor(131, 137, 150, 255);
    inline bool ShowHeadShootLine = false;
    inline bool AutoAccept = false;
    inline bool AntiAFKKick = false;
}

namespace MovementCFG
{
    inline bool BunnyHop = false;
    inline bool BHopAutoStrafe = false;
    inline bool BHopPerfectJump = true;
    inline bool BHopRandomDelay = true;
    inline int BHopMinDelay = 1;
    inline int BHopMaxDelay = 8;
    inline int BHopHitChance = 95;

    inline bool AutoStrafe = false;
    inline bool StrafeSmooth = true;
    inline float StrafeSmoothFactor = 0.85f;
    inline bool StrafeRecoilCompensation = true;
    inline bool StrafeOnlyInAir = true;
    inline bool StrafeSilent = false;
    inline float StrafeMaxAngle = 15.0f;

    inline bool EdgeJumpEnabled = false;
    inline float EdgeJumpDistance = 10.0f;
    inline bool EdgeJumpDuckInAir = true;

    inline bool LongJumpEnabled = false;
    inline bool LongJumpAutoDuck = true;
    inline int LongJumpDuckDelay = 100;

    inline bool MiniJumpEnabled = false;
    inline int MiniJumpHoldTime = 50;

    inline bool JumpBugEnabled = false;
    inline float JumpBugTriggerHeight = 100.0f;
    inline bool JumpBugAutoDetect = true;

    inline bool FastStop = false;
    inline float FastStopThreshold = 50.0f;
    inline int FastStopDelay = 120; // Kept from old config
    inline int FastStopOffset = 0; // Kept from old config

    inline bool SlideWalkEnabled = false;
    inline bool SlideWalkAutomatic = true;

    inline bool PreSpeedEnabled = false;
    inline float PreSpeedMultiplier = 1.15f;

    inline bool RadarJumpEnabled = false;
    inline float RadarJumpDistance = 500.0f;

    inline bool SnapTap = false;
}
