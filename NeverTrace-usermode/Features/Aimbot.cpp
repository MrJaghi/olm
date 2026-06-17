#include "Aimbot.h"
#include "../Helpers/AntiDebug.h"
#undef max()
#undef min()

// ================== ANTI-DETECTION RANDOM SEEDS ==================
namespace AntiDetection {
    static std::random_device rd;
    static std::mt19937 rng(rd());
    
    // Random seeds که هر session تغییر می‌کنند
    static std::uniform_real_distribution<float> missChance(0.0f, 1.0f);
    static std::uniform_real_distribution<float> reactionTime(30.0f, 60.0f); // Relaxed from 180-380
    static std::uniform_real_distribution<float> humanError(0.0f, 1.0f);
    static std::uniform_int_distribution<int> aimDelay(8, 25);
    static std::uniform_real_distribution<float> smoothVariation(0.7f, 1.5f);
    
    // Session variables
    static bool badAimSession = false;
    static int sessionAimCount = 0;
    static DWORD lastAimStartTime = 0;
    static float sessionMissRate = 0.0f; // Relaxed from 0.15f
    static int consecutiveHits = 0;
    static DWORD sessionStartTime = GetTickCount();
}

void AimControl::switchToggle()
{
    LegitBotConfig::AimAlways = !LegitBotConfig::AimAlways;
}

std::pair<float, float> AimControl::CalculateTargetOffset(const Vec2& ScreenPos, int ScreenCenterX, int ScreenCenterY)
{
    float TargetX = 0.0f;
    float TargetY = 0.0f;

    /*x*/
    if (ScreenPos.x != ScreenCenterX) {
        TargetX = (ScreenPos.x > ScreenCenterX) ?
            -(ScreenCenterX - ScreenPos.x) :
            ScreenPos.x - ScreenCenterX;

        if (TargetX + ScreenCenterX > ScreenCenterX * 2 || TargetX + ScreenCenterX < 0) {
            TargetX = 0.0f;
        }
    }

    /*y*/
    if (ScreenPos.y != 0 && ScreenPos.y != ScreenCenterY) {
        TargetY = (ScreenPos.y > ScreenCenterY) ?
            -(ScreenCenterY - ScreenPos.y) :
            ScreenPos.y - ScreenCenterY;

        if (TargetY + ScreenCenterY > ScreenCenterY * 2 || TargetY + ScreenCenterY < 0) {
            TargetY = 0.0f;
        }
    }

    return { TargetX, TargetY };
}

std::pair<float, float> AimControl::Humanize(float TargetX, float TargetY)
{
    // Simplified, reliable Humanization (Random Jitter)
    // Removed complex Bezier curves that caused issues
    static std::random_device rd;
    static std::mt19937 rng(rd());
    
    // Scale jitter by strength (1-15)
    float jitterStrength = (float)HumanizationStrength * 0.15f; 
    
    if (jitterStrength <= 0.0f)
        return { TargetX, TargetY };

    std::uniform_real_distribution<float> jitterDist(-jitterStrength, jitterStrength);
    
    // Add random offset
    float HumanizedX = TargetX + jitterDist(rng);
    float HumanizedY = TargetY + jitterDist(rng);

    return { HumanizedX, HumanizedY };
}

void AimControl::AimBot(const CEntity& Local, Vec3 LocalPos, std::vector<Vec3>& AimPosList)
{
    using namespace AntiDetection;
    
    if (MenuConfig::ShowMenu)
        return;

    std::string curWeapon = TriggerBot::GetWeapon(Local);
    if (!TriggerBot::CheckWeapon(curWeapon))
        return;

    if (onlyAuto && !CheckAutoMode(curWeapon))
        return;

    // [NEW] Automatic Pistol Detection & Logic
    bool isPistol = (curWeapon == "glock" || curWeapon == "p2000" || curWeapon == "usp" || 
                     curWeapon == "elite" || curWeapon == "p250" || curWeapon == "fiveseven" || 
                     curWeapon == "cz75a" || curWeapon == "deagle" || curWeapon == "revolver" || curWeapon == "tec9");

    // Pistol Optimization: Force StartBullet to 0 and disable RCS usually
    // Pistols are semi-auto, so "ShotsFired" might reset or behave differently.
    // We treat pistols as always ready to aim.
    
    // ================== فقط بعد از تیر اول قفل کن ==================
    // ================== فقط بعد از تیر اول قفل کن ==================
    // DISABLED for responsiveness
    // if (Local.Pawn.ShotsFired < 1)
    // {
    //     HasTarget = false;
    //     return;
    // }
    
    // ================== Session Management ==================
    DWORD currentTime = GetTickCount();
    
    // هر 2 دقیقه session رو reset کن
    if (currentTime - sessionStartTime > 120000) {
        sessionStartTime = currentTime;
        sessionAimCount = 0;
        consecutiveHits = 0;
        
        // Miss rate رندوم بین 12-22%
        std::uniform_real_distribution<float> missRateDist(0.12f, 0.22f);
        sessionMissRate = missRateDist(rng);
    }
    
    // ================== Bad Aim Session (هر 20 aim یکبار) ==================
    if (sessionAimCount > 0 && sessionAimCount % 20 == 0) {
        badAimSession = (humanError(rng) < 0.25f); // 25% احتمال bad session
    }

    if (AimControl::ScopeOnly)
    {
        bool isScoped;
        memoryManager.ReadMemory<bool>(Local.Pawn.Address + Offset.Pawn.isScoped, isScoped);
        if (!isScoped && TriggerBot::CheckScopeWeapon(curWeapon))
        {
            HasTarget = false;
            return;
        }
    }

    if (IgnoreFlash && Local.Pawn.FlashDuration > 0.f)
        return;

    const int ListSize = static_cast<int>(AimPosList.size());
    if (ListSize == 0) {
        HasTarget = false;
        return;
    }

    // ================== Anti-Detection: Random Miss ==================
    // احتمال miss بر اساس consecutive hits
    float currentMissChance = sessionMissRate;
    
    // اگر پشت سر هم hit کردی، احتمال miss رو زیاد کن
    if (consecutiveHits >= 3) {
        currentMissChance += 0.1f; // +10% per 3 consecutive hits
    }
    if (consecutiveHits >= 5) {
        currentMissChance += 0.15f; // +15% after 5 hits
    }
    if (consecutiveHits >= 8) {
        currentMissChance = 0.6f; // 60% miss after 8 consecutive
    }
    
    // Random miss
    if (missChance(rng) < currentMissChance) {
        HasTarget = false;
        consecutiveHits = 0; // Reset
        return;
    }
    
    // ================== Human Reaction Time (Random) ==================
    static DWORD targetFirstSeenTime = 0;
    static bool isNewTarget = true;
    
    if (isNewTarget) {
        targetFirstSeenTime = currentTime;
        isNewTarget = false;
    }
    
    // Random reaction time بین 180-380ms
    float randomReaction = reactionTime(rng);
    
    // اگر خیلی نزدیکه، reaction کمتر
    if (ListSize > 0) {
        Vec3 firstEnemy = AimPosList[0] - LocalPos;
        float dist = sqrt(firstEnemy.x * firstEnemy.x + firstEnemy.y * firstEnemy.y);
        if (dist < 800.0f) {
            randomReaction *= 0.7f; // 30% سریع‌تر در close range
        }
    }
    
    if (currentTime - targetFirstSeenTime < (DWORD)randomReaction) {
        return; // هنوز react نکرده
    }

    float BestNorm = MAXV;
    float BestDistance = MAXV;
    int BestTargetIndex = -1;
    Vec2 Angles{ 0, 0 };

    const int ScreenCenterX = Gui.Window.Size.x / 2;
    const int ScreenCenterY = Gui.Window.Size.y / 2;

    for (int i = 0; i < ListSize; i++)
    {
        Vec3 OppPos = AimPosList[i] - LocalPos;
        const float Distance = sqrt(OppPos.x * OppPos.x + OppPos.y * OppPos.y);
        
        // [NEW] Disable RCS for pistols or if recoil is low
        bool useRCS = LegitBotConfig::RCS;
        if (isPistol) useRCS = false; // Pistols usually don't need RCS or it interferes with tapping

        if (useRCS)
        {
            RCS::UpdateAngles(Local, Angles);

            const float radX = Angles.x * RCS::RCSScale.x / 360.f * M_PI;
            const float sinX = sinf(radX);
            const float cosX = cosf(radX);

            const float z = OppPos.z * cosX + Distance * sinX;
            const float d = (Distance * cosX - OppPos.z * sinX) / Distance;

            const float radY = -Angles.y * RCS::RCSScale.y / 360.f * M_PI;
            const float sinY = sinf(radY);
            const float cosY = cosf(radY);

            const float x = (OppPos.x * cosY - OppPos.y * sinY) * d;
            const float y = (OppPos.x * sinY + OppPos.y * cosY) * d;

            OppPos = Vec3{ x, y, z };
            AimPosList[i] = LocalPos + OppPos;
        }

        const float Yaw = atan2f(OppPos.y, OppPos.x) * 57.295779513f - Local.Pawn.ViewAngle.y;
        const float Pitch = -atan(OppPos.z / Distance) * 57.295779513f - Local.Pawn.ViewAngle.x;
        const float Norm = sqrt(Yaw * Yaw + Pitch * Pitch);

        if (Norm >= AimFov || Norm <= AimFovMin)
            continue;

        if (Norm < BestNorm || (fabsf(Norm - BestNorm) < 0.1f && Distance < BestDistance))
        {
            BestNorm = Norm;
            BestDistance = Distance;
            BestTargetIndex = i;
        }
    }

    if (BestTargetIndex == -1) {
        HasTarget = false;
        isNewTarget = true;
        return;
    }

    Vec2 ScreenPos;
    if (!gGame.View.WorldToScreen(AimPosList[BestTargetIndex], ScreenPos)) {
        HasTarget = false;
        isNewTarget = true;
        return;
    }

    HasTarget = true;
    sessionAimCount++;
    consecutiveHits++;

    auto [TargetX, TargetY] = CalculateTargetOffset(ScreenPos, ScreenCenterX, ScreenCenterY);

    // ================== Standard Sensitivity ==================
    // Removed random variables
    TargetX /= (Local.Client.Sensitivity / 2.0f); // Adjusted scaling
    TargetY /= (Local.Client.Sensitivity / 2.0f);
    
    // ================== Fixed Smoothing (No Overshoot) ==================
    if (Smooth > 0.0f)
    {
        // Simple and robust smoothing
        // Adjust these factors if still too slow or fast
        float smoothVal = Smooth * 2.0f; 

        // [NEW] Dynamic Smoothing based on Distance
        // Far targets = Slower aim (higher smooth) for precision
        // Close targets = Faster aim (lower smooth) for tracking
        if (BestDistance > 1000.0f) {
            smoothVal *= 1.5f;
        } else if (BestDistance < 300.0f) {
            smoothVal *= 0.7f;
        }

        // [NEW] Pistol Smoothing Adjustment
        // Pistols need snappier aim usually
        if (isPistol) {
            smoothVal *= 0.8f;
        }
        
        TargetX /= smoothVal;
        TargetY /= smoothVal;

        // Clamp to prevent huge jumps (overshoot)
        float maxStep = 20.0f; // Max pixels per frame
        if (std::abs(TargetX) > maxStep) TargetX = (TargetX > 0 ? maxStep : -maxStep);
        if (std::abs(TargetY) > maxStep) TargetY = (TargetY > 0 ? maxStep : -maxStep);
    }
    
    // ================== Humanization ==================
    if (HumanizeVar)
    {
        auto [HumanizedX, HumanizedY] = Humanize(TargetX, TargetY);
        TargetX = HumanizedX;
        TargetY = HumanizedY;
    }
    
    // ================== Random Aim Delay ==================
    static DWORD lastAimTime = GetTickCount();
    
    DWORD randomDelay = aimDelay(rng); // بین 8-25ms
    
    // Long range = delay بیشتر
    if (BestDistance > 1500.0f) {
        randomDelay += (DWORD)(reactionTime(rng) * 0.1f);
    }
    
    // Close range = delay کمتر
    if (BestNorm < 5.0f) {
        randomDelay /= 2;
    }
    
    if (currentTime - lastAimTime >= randomDelay)
    {
        // ================== Random Micro-Correction Error ==================
        if (humanError(rng) < 0.08f) { // 8% احتمال error
            std::uniform_real_distribution<float> errorDist(-5.0f, 5.0f);
            TargetX += errorDist(rng);
            TargetY += errorDist(rng);
        }
        
        mouse_event(MOUSEEVENTF_MOVE, (DWORD)TargetX, (DWORD)TargetY, NULL, NULL);
        lastAimTime = currentTime;
    }
}

bool AimControl::CheckAutoMode(const std::string& WeaponName)
{
    if (WeaponName == "deagle" || WeaponName == "elite" || WeaponName == "fiveseven" || 
        WeaponName == "glock" || WeaponName == "awp" || WeaponName == "xm1014" || 
        WeaponName == "mag7" || WeaponName == "sawedoff" || WeaponName == "tec9" || 
        WeaponName == "zeus" || WeaponName == "p2000" || WeaponName == "nova" || 
        WeaponName == "p250" || WeaponName == "ssg08" || WeaponName == "usp" || 
        WeaponName == "revolver")
        return false;
    else
        return true;
}