#pragma once
#define _USE_MATH_DEFINES
#include "../Game/Game.h"
#include "../Game/Entity.h"
#include <math.h>
#include <map>
#include <string>

namespace MinimapConfig {
    // Map bounds برای نقشه‌های مختلف
    struct MapBounds {
        float minX, maxX;
        float minY, maxY;
        float scale;
    };
    
    // اطلاعات نقشه‌های CS2
    inline std::map<std::string, MapBounds> MapData = {
        {"de_dust2",    {-2476.0f, 3239.0f, -2476.0f, 2359.0f, 4.4f}},
        {"de_mirage",   {-3230.0f, 1713.0f, -3401.0f, 1169.0f, 5.0f}},
        {"de_inferno",  {-2087.0f, 3870.0f, -3870.0f, 1645.0f, 4.4f}},
        {"de_nuke",     {-3453.0f, 2887.0f, -3453.0f, 2887.0f, 7.0f}},
        {"de_overpass", {-4831.0f, 1781.0f, -3642.0f, 1586.0f, 5.2f}},
        {"de_vertigo",  {-3168.0f, 2672.0f, -3168.0f, 2672.0f, 4.0f}},
        {"de_ancient",  {-2953.0f, 2524.0f, -3392.0f, 2021.0f, 4.7f}},
        {"de_anubis",   {-2796.0f, 3328.0f, -3804.0f, 2297.0f, 4.6f}}
    };
    
    // تنظیمات minimap
    inline Vec2 MinimapCenter = {100.0f, 100.0f}; // موقعیت مرکز minimap
    inline float MinimapRadius = 80.0f;           // شعاع minimap
    inline bool MinimapRotates = true;            // آیا minimap چرخش دارد
    inline MapBounds CurrentMapBounds = MapData["de_dust2"];
    inline std::string CurrentMap = "de_dust2";
    
    // تنظیمات نمایش
    inline bool ShowEnemies = true;
    inline bool ShowTeammates = true;
    inline bool ShowBomb = true;
    inline ImColor EnemyColor = ImColor(255, 50, 50, 255);
    inline ImColor TeammateColor = ImColor(50, 150, 255, 255);
    inline ImColor BombColor = ImColor(255, 200, 0, 255);
    inline float DotSize = 3.0f;
    inline bool ShowDirectionArrow = true;
}

class InGameMinimapOverlay {
private:
    ImDrawList* drawList = nullptr;
    
    // تبدیل world coordinates به minimap screen coordinates (با rotation)
    Vec2 WorldToMinimapRotating(const Vec3& worldPos, const Vec3& localPos, float localYaw) {
        // 1. محاسبه offset نسبت به player
        float dx = worldPos.x - localPos.x;
        float dy = worldPos.y - localPos.y;
        
        // 2. چرخش بر اساس yaw
        float rad = -localYaw * (M_PI / 180.0f);
        float rotatedX = dx * cos(rad) - dy * sin(rad);
        float rotatedY = dx * sin(rad) + dy * cos(rad);
        
        // 3. Scale به pixel space
        float scale = MinimapConfig::CurrentMapBounds.scale * 100.0f;
        float mapX = rotatedX / scale * MinimapConfig::MinimapRadius;
        float mapY = rotatedY / scale * MinimapConfig::MinimapRadius;
        
        // 4. محدود کردن به minimap bounds
        float maxDist = MinimapConfig::MinimapRadius * 0.9f; // 90% radius
        float distance = sqrt(mapX * mapX + mapY * mapY);
        
        if (distance > maxDist) {
            mapX = (mapX / distance) * maxDist;
            mapY = (mapY / distance) * maxDist;
        }
        
        // 5. تبدیل به screen coordinates
        Vec2 screenPos;
        screenPos.x = MinimapConfig::MinimapCenter.x + mapX;
        screenPos.y = MinimapConfig::MinimapCenter.y + mapY;
        
        return screenPos;
    }
    
    // تبدیل world coordinates به minimap screen coordinates (بدون rotation)
    Vec2 WorldToMinimapStatic(const Vec3& worldPos) {
        auto& bounds = MinimapConfig::CurrentMapBounds;
        
        // Normalize world position به [0, 1]
        float normalizedX = (worldPos.x - bounds.minX) / (bounds.maxX - bounds.minX);
        float normalizedY = (worldPos.y - bounds.minY) / (bounds.maxY - bounds.minY);
        
        // Clamp به [0, 1]
        normalizedX = std::clamp(normalizedX, 0.0f, 1.0f);
        normalizedY = std::clamp(normalizedY, 0.0f, 1.0f);
        
        // تبدیل به minimap pixels
        float minimapSize = MinimapConfig::MinimapRadius * 2.0f;
        
        Vec2 screenPos;
        screenPos.x = MinimapConfig::MinimapCenter.x - MinimapConfig::MinimapRadius + (normalizedX * minimapSize);
        screenPos.y = MinimapConfig::MinimapCenter.y - MinimapConfig::MinimapRadius + ((1.0f - normalizedY) * minimapSize);
        
        return screenPos;
    }
    
    // بررسی اینکه point داخل minimap bounds هست
    bool IsInMinimapBounds(const Vec2& screenPos) {
        float dx = screenPos.x - MinimapConfig::MinimapCenter.x;
        float dy = screenPos.y - MinimapConfig::MinimapCenter.y;
        float distance = sqrt(dx * dx + dy * dy);
        
        return distance <= MinimapConfig::MinimapRadius;
    }
    
    // رسم نقطه با جهت
    void DrawDirectionalDot(const Vec2& pos, const ImColor& color, float yaw, float size) {
        if (!drawList) return;
        
        // رسم دایره اصلی
        drawList->AddCircleFilled(pos.ToImVec2(), size, color);
        drawList->AddCircle(pos.ToImVec2(), size, ImColor(0, 0, 0, 200), 12, 0.8f);
        
        if (MinimapConfig::ShowDirectionArrow) {
            // رسم فلش جهت
            float rad = -yaw * (M_PI / 180.0f);
            float arrowLength = size * 2.0f;
            
            Vec2 arrowEnd;
            arrowEnd.x = pos.x + arrowLength * sin(rad);
            arrowEnd.y = pos.y - arrowLength * cos(rad);
            
            drawList->AddLine(pos.ToImVec2(), arrowEnd.ToImVec2(), color, 1.5f);
            
            // سر فلش
            float arrowHeadSize = size * 0.8f;
            float angle1 = rad + (M_PI * 0.75f);
            float angle2 = rad - (M_PI * 0.75f);
            
            Vec2 arrowHead1;
            arrowHead1.x = arrowEnd.x + arrowHeadSize * cos(angle1);
            arrowHead1.y = arrowEnd.y + arrowHeadSize * sin(angle1);
            
            Vec2 arrowHead2;
            arrowHead2.x = arrowEnd.x + arrowHeadSize * cos(angle2);
            arrowHead2.y = arrowEnd.y + arrowHeadSize * sin(angle2);
            
            drawList->AddLine(arrowEnd.ToImVec2(), arrowHead1.ToImVec2(), color, 1.5f);
            drawList->AddLine(arrowEnd.ToImVec2(), arrowHead2.ToImVec2(), color, 1.5f);
        }
    }
    
    // رسم نقطه ساده
    void DrawSimpleDot(const Vec2& pos, const ImColor& color, float size) {
        if (!drawList) return;
        
        drawList->AddCircleFilled(pos.ToImVec2(), size, color);
        drawList->AddCircle(pos.ToImVec2(), size, ImColor(0, 0, 0, 200), 12, 0.8f);
    }
    
public:
    void SetDrawList(ImDrawList* list) {
        drawList = list;
    }
    
    // Update map bounds بر اساس نام map
    void UpdateMapBounds(const std::string& mapName) {
        if (mapName.empty() || mapName == MinimapConfig::CurrentMap)
            return;
        
        auto it = MinimapConfig::MapData.find(mapName);
        if (it != MinimapConfig::MapData.end()) {
            MinimapConfig::CurrentMapBounds = it->second;
            MinimapConfig::CurrentMap = mapName;
        }
    }
    
    // رسم overlay روی minimap
    void Render(const CEntity& LocalEntity, const std::vector<CEntity>& EntityList) {
        if (!drawList) return;
        
        Vec3 localPos = LocalEntity.Pawn.Pos;
        float localYaw = LocalEntity.Pawn.ViewAngle.y;
        
        // رسم تمام entities
        for (const auto& entity : EntityList) {
            if (entity.Pawn.Address == 0)
                continue;
            
            if (entity.Pawn.Health <= 0)
                continue;
            
            // Skip خودمان
            if (entity.Pawn.Address == LocalEntity.Pawn.Address)
                continue;
            
            bool isTeammate = (entity.Pawn.TeamID == LocalEntity.Pawn.TeamID);
            
            // Check settings
            if (isTeammate && !MinimapConfig::ShowTeammates)
                continue;
            if (!isTeammate && !MinimapConfig::ShowEnemies)
                continue;
            
            // تبدیل به minimap coordinates
            Vec2 minimapPos;
            if (MinimapConfig::MinimapRotates) {
                minimapPos = WorldToMinimapRotating(entity.Pawn.Pos, localPos, localYaw);
            } else {
                minimapPos = WorldToMinimapStatic(entity.Pawn.Pos);
            }
            
            // Check bounds
            if (!IsInMinimapBounds(minimapPos))
                continue;
            
            // رسم
            ImColor color = isTeammate ? MinimapConfig::TeammateColor : MinimapConfig::EnemyColor;
            
            if (MinimapConfig::ShowDirectionArrow) {
                DrawDirectionalDot(minimapPos, color, entity.Pawn.ViewAngle.y, MinimapConfig::DotSize);
            } else {
                DrawSimpleDot(minimapPos, color, MinimapConfig::DotSize);
            }
        }
    }
    
    // رسم bomb (اگر موقعیتش رو داری)
    void RenderBomb(const Vec3& bombPos, const Vec3& localPos, float localYaw) {
        if (!MinimapConfig::ShowBomb || !drawList)
            return;
        
        Vec2 minimapPos;
        if (MinimapConfig::MinimapRotates) {
            minimapPos = WorldToMinimapRotating(bombPos, localPos, localYaw);
        } else {
            minimapPos = WorldToMinimapStatic(bombPos);
        }
        
        if (!IsInMinimapBounds(minimapPos))
            return;
        
        // رسم bomb با استایل خاص
        drawList->AddCircleFilled(minimapPos.ToImVec2(), MinimapConfig::DotSize * 1.5f, MinimapConfig::BombColor);
        drawList->AddCircle(minimapPos.ToImVec2(), MinimapConfig::DotSize * 1.5f, ImColor(0, 0, 0, 255), 12, 1.5f);
        
        // رسم X روی bomb
        float size = MinimapConfig::DotSize;
        drawList->AddLine(
            ImVec2(minimapPos.x - size, minimapPos.y - size),
            ImVec2(minimapPos.x + size, minimapPos.y + size),
            ImColor(0, 0, 0, 255), 2.0f
        );
        drawList->AddLine(
            ImVec2(minimapPos.x + size, minimapPos.y - size),
            ImVec2(minimapPos.x - size, minimapPos.y + size),
            ImColor(0, 0, 0, 255), 2.0f
        );
    }
    
    // رسم circle برای debug/calibration
    void RenderDebugCircle() {
        if (!drawList) return;
        
        // رسم دایره minimap برای calibration
        drawList->AddCircle(
            MinimapConfig::MinimapCenter.ToImVec2(),
            MinimapConfig::MinimapRadius,
            ImColor(255, 0, 0, 150),
            64,
            2.0f
        );
        
        // رسم crosshair مرکز
        float crossSize = 10.0f;
        drawList->AddLine(
            ImVec2(MinimapConfig::MinimapCenter.x - crossSize, MinimapConfig::MinimapCenter.y),
            ImVec2(MinimapConfig::MinimapCenter.x + crossSize, MinimapConfig::MinimapCenter.y),
            ImColor(255, 0, 0, 255), 2.0f
        );
        drawList->AddLine(
            ImVec2(MinimapConfig::MinimapCenter.x, MinimapConfig::MinimapCenter.y - crossSize),
            ImVec2(MinimapConfig::MinimapCenter.x, MinimapConfig::MinimapCenter.y + crossSize),
            ImColor(255, 0, 0, 255), 2.0f
        );
    }
};

// Global instance
inline InGameMinimapOverlay gInGameMinimap;