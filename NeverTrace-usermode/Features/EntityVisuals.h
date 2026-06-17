#pragma once
#include "../../Game/Entity.h"
#include "../../OS-ImGui/imgui/imgui.h"
#include "../../OS-ImGui/imgui/imgui_internal.h"
#include <unordered_map>
#include <algorithm>
#include <cmath>

namespace Visuals {

    struct EntityVisualState {
        Vec3 SmoothPos;
        Vec3 SmoothHeadPos;
        ImVec4 SmoothRect = { 0, 0, 0, 0 };
        float Alpha = 0.0f;
        float HealthBarWidth = 0.0f;
        float ArmorBarWidth = 0.0f;
        ImColor CurrentColor = ImColor(255, 255, 255, 0);
        float PulseFactor = 0.0f;
        bool IsVisible = false;
        float LastSeenTime = 0.0f;
    };

    class EntityVisuals {
    private:
        std::unordered_map<uintptr_t, EntityVisualState> visuals;

        static inline float Lerp(float a, float b, float t) {
            return a + (b - a) * t;
        }

        static inline Vec3 LerpVec3(Vec3 a, Vec3 b, float t) {
            return {
                Lerp(a.x, b.x, t),
                Lerp(a.y, b.y, t),
                Lerp(a.z, b.z, t)
            };
        }
        
        static inline ImVec4 LerpRect(const ImVec4& a, const ImVec4& b, float t) {
            return ImVec4(
                Lerp(a.x, b.x, t),
                Lerp(a.y, b.y, t),
                Lerp(a.z, b.z, t),
                Lerp(a.w, b.w, t)
            );
        }
        
        static inline ImColor LerpColor(ImColor a, ImColor b, float t) {
             ImVec4 cA = a.Value;
             ImVec4 cB = b.Value;
             return ImColor(
                 Lerp(cA.x, cB.x, t),
                 Lerp(cA.y, cB.y, t),
                 Lerp(cA.z, cB.z, t),
                 Lerp(cA.w, cB.w, t)
             );
        }

    public:
        static EntityVisuals& Get() {
            static EntityVisuals instance;
            return instance;
        }

        EntityVisualState* GetState(uintptr_t entityAddr) {
            return &visuals[entityAddr];
        }

        void UpdateEntity(uintptr_t entityAddr, const CEntity& entity, const ImVec4& targetRect, ImColor targetColor, float deltaTime, bool isVisible) {
            auto& visual = visuals[entityAddr];

            // Position Interpolation
            if (visual.Alpha < 0.01f) {
                // Snap if just appeared
                visual.SmoothPos = entity.Pawn.Pos;
                visual.SmoothHeadPos = entity.Pawn.BoneData.BonePosList[BONEINDEX::head].Pos;
                visual.SmoothRect = targetRect;
                visual.CurrentColor = targetColor;
            } else {
                float posLerpSpeed = 15.0f * deltaTime;
                visual.SmoothPos = LerpVec3(visual.SmoothPos, entity.Pawn.Pos, posLerpSpeed);
                visual.SmoothHeadPos = LerpVec3(visual.SmoothHeadPos, entity.Pawn.BoneData.BonePosList[BONEINDEX::head].Pos, posLerpSpeed);
                visual.SmoothRect = LerpRect(visual.SmoothRect, targetRect, 20.0f * deltaTime);
            }

            // Fade In/Out
            float targetAlpha = entity.IsAlive() ? 1.0f : 0.0f;
            float fadeSpeed = 5.0f * deltaTime;
            visual.Alpha = Lerp(visual.Alpha, targetAlpha, fadeSpeed);

            // Color Interpolation
            visual.CurrentColor = targetColor;

            // Health Bar Animation
            float targetHealth = (float)entity.Pawn.Health;
            visual.HealthBarWidth = Lerp(visual.HealthBarWidth, targetHealth, 5.0f * deltaTime);
            
             // Armor Bar Animation
            float targetArmor = (float)entity.Pawn.Armor;
            visual.ArmorBarWidth = Lerp(visual.ArmorBarWidth, targetArmor, 5.0f * deltaTime);

            // Pulse Effect for Visible/Threat
            if (isVisible) {
                visual.PulseFactor += 5.0f * deltaTime;
            } else {
                visual.PulseFactor = 0.0f;
            }

            visual.IsVisible = isVisible;
            if (isVisible) visual.LastSeenTime = ImGui::GetTime();
        }

        void Clear() {
            visuals.clear();
        }
    };
}
