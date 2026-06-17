#include "Movement.h"
#include <chrono>
#include <random>
#include <algorithm>
#include <thread>

namespace Movement
{
    // ============================================
    // INTERNAL STATE
    // ============================================
    
    static std::mt19937 rng{ std::random_device{}() };
    static std::chrono::steady_clock::time_point lastJumpTime;
    static std::chrono::steady_clock::time_point lastStrafeChangeTime;
    
    static bool wasOnGround = false;
    static bool isJumping = false;
    static bool isDucking = false;
    static float lastYaw = 0.0f;
    static Vec3 lastPosition;
    static Vec3 lastVelocity;
    static int consecutiveJumps = 0;
    
    // Strafe state
    static int currentStrafeKey = 0; // 0=none, 'A'=left, 'D'=right
    static bool userControlActive = false;
    
    // Jump states
    enum JumpState {
        JUMP_NONE,
        JUMP_RISING,
        JUMP_PEAK,
        JUMP_FALLING
    };
    static JumpState currentJumpState = JUMP_NONE;
    static std::chrono::steady_clock::time_point jumpPressTime;
    static std::chrono::steady_clock::time_point duckPressTime;

    // ============================================
    // HELPER FUNCTIONS
    // ============================================
    
    static bool IsKeyPressed(int vKey) {
        return (GetAsyncKeyState(vKey) & 0x8000) != 0;
    }
    
    static void PressKey(int vKey) {
        keybd_event(vKey, 0, 0, 0);
    }
    
    static void ReleaseKey(int vKey) {
        keybd_event(vKey, 0, KEYEVENTF_KEYUP, 0);
    }
    
    static float NormalizeAngle(float angle) {
        while (angle > 180.0f) angle -= 360.0f;
        while (angle < -180.0f) angle += 360.0f;
        return angle;
    }
    
    static int GetRandomDelay(int min, int max) {
        if (min > max) std::swap(min, max);
        std::uniform_int_distribution<int> dist(min, max);
        return dist(rng);
    }
    
    static bool ShouldRandomSkip(int chance) {
        if (!MovementCFG::BHopRandomDelay) return false;
        std::uniform_int_distribution<int> dist(0, 100);
        return dist(rng) > chance;
    }
    
    // ============================================
    // MOVEMENT STATE UPDATE
    // ============================================
    
    void UpdateMovementState(const CEntity& LocalEntity) noexcept {
        bool onGround = (LocalEntity.Pawn.HasFlag(PlayerPawn::Flags::ON_GROUND));
        
        // Detect jump state transitions
        if (onGround && !wasOnGround) {
            currentJumpState = JUMP_NONE;
            isJumping = false;
            consecutiveJumps++;
        } else if (!onGround && wasOnGround) {
            currentJumpState = JUMP_RISING;
            isJumping = true;
        } else if (!onGround) {
            Vec3 currentVel = LocalEntity.Pawn.Velocity;
            if (currentJumpState == JUMP_RISING && currentVel.z < 0) {
                currentJumpState = JUMP_FALLING;
            } else if (currentJumpState == JUMP_RISING && abs(currentVel.z) < 10.0f) {
                currentJumpState = JUMP_PEAK;
            }
        }
        
        wasOnGround = onGround;
        lastVelocity = LocalEntity.Pawn.Velocity;
        lastPosition = LocalEntity.Pawn.Pos;
    }
    
    // ============================================
    // BUNNY HOP - FIXED (NO CANCEL)
    // ============================================
    
    void BunnyHop(const CEntity& LocalEntity) noexcept {
        if (!MovementCFG::BunnyHop) return;
        if (!IsKeyPressed(VK_SPACE)) return;
        
        bool onGround = (LocalEntity.Pawn.HasFlag(PlayerPawn::Flags::ON_GROUND));
        
        if (onGround) {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                now - lastJumpTime).count();
            
            int delay = MovementCFG::BHopRandomDelay ? 
                GetRandomDelay(MovementCFG::BHopMinDelay, MovementCFG::BHopMaxDelay) : 0;
            
            if (elapsed < delay) return;
            
            // Hit chance
            if (MovementCFG::BHopHitChance < 100 && ShouldRandomSkip(MovementCFG::BHopHitChance)) {
                return;
            }
            
            // Perfect timing
            if (MovementCFG::BHopPerfectJump) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            
            // Execute jump WITHOUT releasing other keys
            PressKey(VK_SPACE);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            ReleaseKey(VK_SPACE);
            
            lastJumpTime = now;
            
            // Anti-detection cooldown
            if (consecutiveJumps > 50) {
                consecutiveJumps = 0;
                std::this_thread::sleep_for(std::chrono::milliseconds(GetRandomDelay(50, 150)));
            }
        }
    }
    
    // ============================================
    // AUTO STRAFE - FIXED (NO CANCEL)
    // ============================================
    
    void AutoStrafe(const CEntity& LocalEntity) noexcept {
        if (!MovementCFG::AutoStrafe) return;
        if (!MovementCFG::BHopAutoStrafe && !MovementCFG::AutoStrafe) return;
        
        bool onGround = (LocalEntity.Pawn.HasFlag(PlayerPawn::Flags::ON_GROUND));
        
        // Only strafe in air if configured
        if (MovementCFG::StrafeOnlyInAir && onGround) {
            lastYaw = LocalEntity.Pawn.ViewAngle.y;
            // Release auto-strafe keys when on ground
            if (currentStrafeKey != 0) {
                ReleaseKey(currentStrafeKey);
                currentStrafeKey = 0;
            }
            return;
        }
        
        // ================== USER INPUT PRIORITY ==================
        // Check if user is manually controlling movement
        bool userPressedA = IsKeyPressed('A');
        bool userPressedD = IsKeyPressed('D');
        
        if (userPressedA || userPressedD) {
            userControlActive = true;
            lastYaw = LocalEntity.Pawn.ViewAngle.y;
            
            // Release our auto-strafe if user takes control
            if (currentStrafeKey != 0 && !userPressedA && !userPressedD) {
                ReleaseKey(currentStrafeKey);
                currentStrafeKey = 0;
            }
            return;
        } else {
            userControlActive = false;
        }
        
        // ================== AUTO STRAFE LOGIC ==================
        float currentYaw = LocalEntity.Pawn.ViewAngle.y;
        float deltaYaw = NormalizeAngle(currentYaw - lastYaw);
        
        const float STRAFE_THRESHOLD = 0.3f; // Lower threshold for better response
        
        auto now = std::chrono::steady_clock::now();
        auto timeSinceLastChange = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - lastStrafeChangeTime).count();
        
        // Prevent too rapid changes (causes jitter)
        if (timeSinceLastChange < 10) {
            lastYaw = currentYaw;
            return;
        }
        
        if (deltaYaw > STRAFE_THRESHOLD) {
            // Turning Left -> Press A
            if (currentStrafeKey != 'A') {
                if (currentStrafeKey != 0) ReleaseKey(currentStrafeKey);
                PressKey('A');
                currentStrafeKey = 'A';
                lastStrafeChangeTime = now;
            }
        } 
        else if (deltaYaw < -STRAFE_THRESHOLD) {
            // Turning Right -> Press D
            if (currentStrafeKey != 'D') {
                if (currentStrafeKey != 0) ReleaseKey(currentStrafeKey);
                PressKey('D');
                currentStrafeKey = 'D';
                lastStrafeChangeTime = now;
            }
        }
        else {
            // No significant turn - maintain current strafe
            // DON'T release keys here to prevent cancel
        }
        
        lastYaw = currentYaw;
    }
    
    // ============================================
    // SNAP TAP - FIXED (NO INTERFERENCE)
    // ============================================
    
    void SnapTap(const CEntity& LocalEntity) noexcept {
        if (!MovementCFG::SnapTap) return;
        
        // Don't interfere with auto-strafe
        if (MovementCFG::AutoStrafe && !userControlActive) return;
        
        static int lastManualKey = 0;
        
        bool pressedA = IsKeyPressed('A');
        bool pressedD = IsKeyPressed('D');
        
        if (pressedA && !pressedD) {
            if (lastManualKey == 'D') {
                ReleaseKey('D');
            }
            lastManualKey = 'A';
        }
        else if (pressedD && !pressedA) {
            if (lastManualKey == 'A') {
                ReleaseKey('A');
            }
            lastManualKey = 'D';
        }
        else if (!pressedA && !pressedD) {
            lastManualKey = 0;
        }
    }
    
    // ============================================
    // FAST STOP
    // ============================================
    
    void FastStop(const CEntity& LocalEntity) noexcept {
        if (!MovementCFG::FastStop) return;
        
        bool onGround = (LocalEntity.Pawn.HasFlag(PlayerPawn::Flags::ON_GROUND));
        if (!onGround) return;
        
        float speed = sqrt(LocalEntity.Pawn.Velocity.x * LocalEntity.Pawn.Velocity.x + 
                          LocalEntity.Pawn.Velocity.y * LocalEntity.Pawn.Velocity.y);
        
        bool noInput = !IsKeyPressed('W') && !IsKeyPressed('A') && 
                       !IsKeyPressed('S') && !IsKeyPressed('D');
        
        if (noInput && speed > MovementCFG::FastStopThreshold) {
            Vec3 vel = LocalEntity.Pawn.Velocity;
            float velYaw = atan2(vel.y, vel.x) * 180.0f / 3.14159265f;
            float viewYaw = LocalEntity.Pawn.ViewAngle.y;
            float delta = NormalizeAngle(velYaw - viewYaw);
            
            // Press opposite direction briefly
            if (abs(delta) < 45.0f) {
                PressKey('S');
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                ReleaseKey('S');
            } else if (abs(delta) > 135.0f) {
                PressKey('W');
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                ReleaseKey('W');
            } else if (delta > 0) {
                PressKey('A');
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                ReleaseKey('A');
            } else {
                PressKey('D');
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                ReleaseKey('D');
            }
        }
    }
    
    // ============================================
    // EDGE JUMP
    // ============================================
    
    void EdgeJump(const CEntity& LocalEntity) noexcept {
        if (!MovementCFG::EdgeJumpEnabled) return;
        
        bool onGround = (LocalEntity.Pawn.HasFlag(PlayerPawn::Flags::ON_GROUND));
        if (!onGround) return;
        
        Vec3 pos = LocalEntity.Pawn.Pos;
        Vec3 forward = Vec3(
            cos(LocalEntity.Pawn.ViewAngle.y * 3.14159265f / 180.0f),
            sin(LocalEntity.Pawn.ViewAngle.y * 3.14159265f / 180.0f),
            0
        );
        
        Vec3 checkPos = pos + forward * MovementCFG::EdgeJumpDistance;
        float groundHeight = pos.z - 72.0f;
        
        if (checkPos.z < groundHeight - 100.0f) {
            PressKey(VK_SPACE);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            ReleaseKey(VK_SPACE);
            
            if (MovementCFG::EdgeJumpDuckInAir) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                PressKey(VK_CONTROL);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                ReleaseKey(VK_CONTROL);
            }
        }
    }
    
    // ============================================
    // MINI JUMP
    // ============================================
    
    void MiniJump(const CEntity& LocalEntity) noexcept {
        if (!MovementCFG::MiniJumpEnabled) return;
        
        bool onGround = (LocalEntity.Pawn.HasFlag(PlayerPawn::Flags::ON_GROUND));
        
        if (IsKeyPressed(VK_SPACE) && IsKeyPressed(VK_CONTROL) && onGround) {
            PressKey(VK_SPACE);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            ReleaseKey(VK_SPACE);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            PressKey(VK_CONTROL);
            std::this_thread::sleep_for(std::chrono::milliseconds(MovementCFG::MiniJumpHoldTime));
            ReleaseKey(VK_CONTROL);
        }
    }
    
    // ============================================
    // LONG JUMP
    // ============================================
    
    void LongJump(const CEntity& LocalEntity) noexcept {
        if (!MovementCFG::LongJumpEnabled) return;
        
        bool onGround = (LocalEntity.Pawn.HasFlag(PlayerPawn::Flags::ON_GROUND));
        
        if (currentJumpState == JUMP_RISING && MovementCFG::LongJumpAutoDuck) {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                now - jumpPressTime).count();
            
            if (elapsed >= MovementCFG::LongJumpDuckDelay && !isDucking) {
                PressKey(VK_CONTROL);
                isDucking = true;
                duckPressTime = now;
            }
        }
        
        if (onGround && isDucking) {
            ReleaseKey(VK_CONTROL);
            isDucking = false;
        }
        
        if (IsKeyPressed(VK_SPACE) && onGround) {
            jumpPressTime = std::chrono::steady_clock::now();
        }
    }
    
    // ============================================
    // JUMP BUG
    // ============================================
    
    void JumpBug(const CEntity& LocalEntity) noexcept {
        if (!MovementCFG::JumpBugEnabled) return;
        
        Vec3 velocity = LocalEntity.Pawn.Velocity;
        
        if (currentJumpState == JUMP_FALLING) {
            float fallSpeed = -velocity.z;
            
            if (fallSpeed > 300.0f && MovementCFG::JumpBugAutoDetect) {
                PressKey(VK_CONTROL);
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                ReleaseKey(VK_CONTROL);
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                PressKey(VK_CONTROL);
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                ReleaseKey(VK_CONTROL);
            }
        }
    }
    
    // ============================================
    // MAIN UPDATE
    // ============================================
    
    void Update(const CEntity& LocalEntity) noexcept {
        if (LocalEntity.Pawn.Address == 0) return;
        if (LocalEntity.Controller.AliveStatus == 0) return;
        
        UpdateMovementState(LocalEntity);
        
        // Execute in proper order
        BunnyHop(LocalEntity);      // First: Handle jumping
        AutoStrafe(LocalEntity);    // Second: Auto strafe in air
        SnapTap(LocalEntity);       // Third: Manual control override
        FastStop(LocalEntity);      // Fourth: Stop assistance
        EdgeJump(LocalEntity);
        LongJump(LocalEntity);
        JumpBug(LocalEntity);
        MiniJump(LocalEntity);
    }
}