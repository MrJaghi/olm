#pragma once
#include "../OS-ImGui/imgui/imgui.h"
#include "../OS-ImGui/imgui/imgui_internal.h"
#include <map>
#include <string>
#include <cmath>
#include <algorithm>

namespace UI {

    // Easing Functions
    namespace Easing {
        inline float Linear(float t) { return t; }
        
        inline float EaseInOutQuad(float t) {
            return t < 0.5f ? 2.0f * t * t : -1.0f + (4.0f - 2.0f * t) * t;
        }

        inline float EaseInOutCubic(float t) {
            return t < 0.5f ? 4.0f * t * t * t : (t - 1.0f) * (2.0f * t - 2.0f) * (2.0f * t - 2.0f) + 1.0f;
        }

        inline float EaseOutBounce(float t) {
            const float n1 = 7.5625f;
            const float d1 = 2.75f;
            if (t < 1.0f / d1) {
                return n1 * t * t;
            } else if (t < 2.0f / d1) {
                t -= 1.5f / d1;
                return n1 * t * t + 0.75f;
            } else if (t < 2.5f / d1) {
                t -= 2.25f / d1;
                return n1 * t * t + 0.9375f;
            } else {
                t -= 2.625f / d1;
                return n1 * t * t + 0.984375f;
            }
        }
        
        inline float EaseOutBack(float t) {
            const float c1 = 1.70158f;
            const float c3 = c1 + 1.0f;
            return 1.0f + c3 * pow(t - 1.0f, 3.0f) + c1 * pow(t - 1.0f, 2.0f);
        }
    }

    // Lerp Helpers
    template<typename T>
    static T Lerp(T a, T b, float t) {
        return a + (b - a) * t;
    }

    static ImVec4 Lerp(ImVec4 a, ImVec4 b, float t) {
        return ImVec4(
            Lerp(a.x, b.x, t),
            Lerp(a.y, b.y, t),
            Lerp(a.z, b.z, t),
            Lerp(a.w, b.w, t)
        );
    }

    static ImColor Lerp(ImColor a, ImColor b, float t) {
        ImVec4 cA = a.Value;
        ImVec4 cB = b.Value;
        return ImColor(Lerp(cA, cB, t));
    }

    // Animation System
    struct AnimationState {
        float Current;
        float Target;
        float Speed;
        
        AnimationState() : Current(0.f), Target(0.f), Speed(10.f) {}
        
        void Update(float dt) {
            float diff = Target - Current;
            if (fabs(diff) < 0.001f) {
                Current = Target;
            } else {
                Current += diff * Speed * dt;
            }
        }
    };

    class Animator {
    private:
        std::map<ImGuiID, AnimationState> animations;
        
    public:
        static Animator& Get() {
            static Animator instance;
            return instance;
        }

        float GetAnim(ImGuiID id, float target, float speed) {
            auto& anim = animations[id];
            anim.Target = target;
            anim.Speed = speed;
            anim.Update(ImGui::GetIO().DeltaTime);
            return anim.Current;
        }

        // Helper to get animation 0.0f -> 1.0f based on condition
        float GetAnimBool(ImGuiID id, bool condition, float speed = 10.0f) {
            return GetAnim(id, condition ? 1.0f : 0.0f, speed);
        }
    };
}
