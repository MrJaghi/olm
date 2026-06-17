#include "TriggerBot.h"
#include <chrono>
#include <random>
#include <thread>

void TriggerBot::Run(const CEntity& LocalEntity, const int& LocalPlayerControllerIndex)
{
    if (MenuConfig::ShowMenu)
        return;

    if (LocalEntity.Controller.AliveStatus == 0)
        return;

    DWORD uHandle = 0;
    if (!memoryManager.ReadMemory<DWORD>(LocalEntity.Pawn.Address + Offset.Pawn.iIDEntIndex, uHandle))
    {
        g_HasValidTarget = false;
        g_TargetFoundTime = std::chrono::system_clock::now();
        return;
    }

    if (uHandle == -1)
    {
        g_HasValidTarget = false;
        g_TargetFoundTime = std::chrono::system_clock::now();
        return;
    }

    DWORD64 PawnAddress = CEntity::ResolveEntityHandle(uHandle);
    if (PawnAddress == 0)
    {
        g_HasValidTarget = false;
        g_TargetFoundTime = std::chrono::system_clock::now();
        return;
    }

    CEntity targetEntity;
    if (!targetEntity.UpdatePawn(PawnAddress))
    {
        g_HasValidTarget = false;
        g_TargetFoundTime = std::chrono::system_clock::now();
        return;
    }

    if (!CanTrigger(LocalEntity, targetEntity, LocalPlayerControllerIndex))
    {
        g_HasValidTarget = false;
        g_TargetFoundTime = std::chrono::system_clock::now();
        return;
    }

    if (!g_HasValidTarget)
    {
        g_TargetFoundTime = std::chrono::system_clock::now();
		if (TriggerBot::RandomDelayExtraMs > 0)
		{
			std::random_device rd;
			std::mt19937 gen(rd());
			std::uniform_int_distribution<> distrib(0, TriggerBot::RandomDelayExtraMs);
			g_CurrentTriggerDelay = TriggerBot::TriggerDelay + distrib(gen);
		}
		else
		{
			g_CurrentTriggerDelay = TriggerBot::TriggerDelay;
		}
    }
    g_HasValidTarget = true;

    auto now = std::chrono::system_clock::now();

    long long timeSinceLastShot = std::chrono::duration_cast<std::chrono::milliseconds>(now - g_LastShotTime).count();
    long long timeSinceTargetFound = std::chrono::duration_cast<std::chrono::milliseconds>(now - g_TargetFoundTime).count();

    if ((GetAsyncKeyState(TriggerBot::HotKey) || LegitBotConfig::TriggerAlways) &&
        timeSinceLastShot >= ShotDuration &&
        timeSinceTargetFound >= g_CurrentTriggerDelay)
    { 
        ExecuteShot(); 
    }
}

bool TriggerBot::CanTrigger(const CEntity& LocalEntity, const CEntity& TargetEntity, const int& LocalPlayerControllerIndex)
{
    if (TargetEntity.Pawn.Address == 0)
        return false;

    if (MenuConfig::TeamCheck && LocalEntity.Pawn.TeamID == TargetEntity.Pawn.TeamID)
        return false;

    bool waitForNoAttack = false;
    if (!memoryManager.ReadMemory<bool>(LocalEntity.Pawn.Address + Offset.Pawn.m_bWaitForNoAttack, waitForNoAttack))
        return false;
    if (waitForNoAttack)
        return false;

    std::string currentWeapon = GetWeapon(LocalEntity);
    if (!CheckWeapon(currentWeapon))
        return false;

	// Head Only Check - Improved Logic
	if (HeadOnly)
	{
		// Get local camera position and view angles
		Vec3 localCameraPos = LocalEntity.Pawn.CameraPos;
		Vec2 localViewAngles = LocalEntity.Pawn.ViewAngle;

		// Get target head bone position (bone index 6 is head)
		CBone targetBones = TargetEntity.GetBone();
		if (targetBones.BonePosList.empty())
			return false;

		// Head bone is typically index 6 in CS2
		const int HEAD_BONE_INDEX = 6;
		if (targetBones.BonePosList.size() <= HEAD_BONE_INDEX)
			return false;

		Vec3 targetHeadPos = targetBones.BonePosList[HEAD_BONE_INDEX].Pos;

		// Calculate vector from camera to target head
		Vec3 toTarget = {
			targetHeadPos.x - localCameraPos.x,
			targetHeadPos.y - localCameraPos.y,
			targetHeadPos.z - localCameraPos.z
		};

		// Calculate distance
		float distance = sqrt(toTarget.x * toTarget.x + toTarget.y * toTarget.y + toTarget.z * toTarget.z);
		if (distance < 0.1f)
			return false;

		// Normalize direction vector
		toTarget.x /= distance;
		toTarget.y /= distance;
		toTarget.z /= distance;

		// Convert view angles to direction vector
		float pitchRad = localViewAngles.x * 3.14159265f / 180.0f;
		float yawRad = localViewAngles.y * 3.14159265f / 180.0f;

		Vec3 viewDirection = {
			cos(pitchRad) * cos(yawRad),
			cos(pitchRad) * sin(yawRad),
			-sin(pitchRad)
		};

		// Calculate dot product (cosine of angle between vectors)
		float dotProduct = viewDirection.x * toTarget.x + 
		                   viewDirection.y * toTarget.y + 
		                   viewDirection.z * toTarget.z;

		// Calculate angle threshold based on distance
        // Relaxed thresholds for better usability
		float angleThreshold;
		if (distance < 200.0f)
			angleThreshold = 0.95f; // ~18 degrees (Point blank)
		else if (distance < 500.0f)
			angleThreshold = 0.99f; // ~8 degrees
        else if (distance < 1000.0f)
            angleThreshold = 0.998f; // ~3.6 degrees
		else
			angleThreshold = 0.999f; // ~2.5 degrees (Long range)

		// If not aiming at head within threshold, reject
		if (dotProduct < angleThreshold)
			return false;
            
        // Removed vertical height check as it causes issues on slopes/stairs
	}

	DWORD64 playerMask = (DWORD64(1) << LocalPlayerControllerIndex);
    bool bIsVisible = (TargetEntity.Pawn.bSpottedByMask & playerMask);

	// Smoke check
	if (CheckSmoke && !bIsVisible)
	{
		return false;
	}

    if(StopedOnly && LocalEntity.Pawn.Speed != 0)
        return false;

    if (CheckFlash && LocalEntity.Pawn.FlashDuration > 0.0f)
        return false;

    if (TTDtimeout && !bIsVisible)
        return false;

    if (ScopeOnly && CheckScopeWeapon(currentWeapon))
    {
        bool isScoped = false;
        memoryManager.ReadMemory<bool>(LocalEntity.Pawn.Address + Offset.Pawn.isScoped, isScoped);
        if (!isScoped)
            return false;
    }

    return true;
}

void TriggerBot::ExecuteShot()
{
    if (GetAsyncKeyState(VK_LBUTTON) < 0)
        return;

    g_LastShotTime = std::chrono::system_clock::now();

    std::random_device RandomDevice;
    std::mt19937 RandomNumber(RandomDevice());
    std::uniform_int_distribution<> Range(1, 5);

    mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
    std::this_thread::sleep_for(std::chrono::microseconds(Range(RandomNumber)));
    mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
}

std::string TriggerBot::GetWeapon(const CEntity& LocalEntity)
{
    DWORD64 CurrentWeapon;
    if (!memoryManager.ReadMemory(LocalEntity.Pawn.Address + Offset.Pawn.pClippingWeapon, CurrentWeapon) || CurrentWeapon == 0)
        return "";

    DWORD64 weaponIndexAddress = CurrentWeapon + Offset.EconEntity.AttributeManager +
        Offset.WeaponBaseData.Item + Offset.WeaponBaseData.ItemDefinitionIndex;

    short weaponIndex;
    if (!memoryManager.ReadMemory(weaponIndexAddress, weaponIndex) || weaponIndex == -1)
        return "";

    static const std::string defaultWeapon = "";
    auto it = CEntity::weaponNames.find(weaponIndex);
    return (it != CEntity::weaponNames.end()) ? it->second : defaultWeapon;
}

bool TriggerBot::CheckScopeWeapon(const std::string& WeaponName)
{
    return (WeaponName == "awp" || WeaponName == "g3Sg1" || WeaponName == "ssg08" || WeaponName == "scar20");
}

bool TriggerBot::CheckWeapon(const std::string& WeaponName)
{
    return !(WeaponName == "smokegrenade" || WeaponName == "flashbang" || WeaponName == "hegrenade" ||
        WeaponName == "molotov" || WeaponName == "decoy" || WeaponName == "incgrenade" ||
        WeaponName == "t_knife" || WeaponName == "ct_knife" || WeaponName == "c4");
}