#pragma once
#include "UI_Animations.h"

namespace UI {

    struct Palette {
        static inline ImColor Background = ImColor(12, 12, 16, 255);
        static inline ImColor Panel = ImColor(18, 18, 22, 255);
        static inline ImColor Border = ImColor(45, 45, 55, 180);
        static inline ImColor Accent = ImColor(55, 110, 230, 255); 
        static inline ImColor AccentHover = ImColor(75, 130, 255, 255);
        static inline ImColor Text = ImColor(240, 240, 245, 255);
        static inline ImColor TextDim = ImColor(140, 140, 150, 255);
    };

    inline void SetupStyle() {
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 12.0f;
        style.ChildRounding = 8.0f;
        style.FrameRounding = 6.0f;
        style.PopupRounding = 8.0f;
        style.ScrollbarRounding = 6.0f;
        style.GrabRounding = 6.0f;
        style.TabRounding = 6.0f;
        
        style.WindowPadding = ImVec2(15, 15);
        style.FramePadding = ImVec2(8, 4);
        style.ItemSpacing = ImVec2(10, 10);
        
        // Dark Theme Colors
        style.Colors[ImGuiCol_WindowBg] = Palette::Background;
        style.Colors[ImGuiCol_ChildBg] = Palette::Panel;
        style.Colors[ImGuiCol_Border] = Palette::Border;
        style.Colors[ImGuiCol_Text] = Palette::Text;
        style.Colors[ImGuiCol_TextDisabled] = Palette::TextDim;
        style.Colors[ImGuiCol_Button] = Palette::Accent;
        style.Colors[ImGuiCol_ButtonHovered] = Palette::AccentHover;
        style.Colors[ImGuiCol_ButtonActive] = ImColor(55, 105, 215, 255);
        style.Colors[ImGuiCol_CheckMark] = Palette::Text;
    }

    // Helper to draw a shadow/glow
    inline void AddGlow(ImDrawList* draw, ImVec2 min, ImVec2 max, ImColor color, float rounding, float thickness = 6.0f) {
        for (int i = 1; i <= (int)thickness; i++) {
            ImColor c = color;
            c.Value.w *= (1.0f - (float)i / thickness) * 0.2f; 
            draw->AddRect(
                ImVec2(min.x - i * 0.5f, min.y - i * 0.5f),
                ImVec2(max.x + i * 0.5f, max.y + i * 0.5f),
                c, rounding + i * 0.5f, ImDrawFlags_RoundCornersAll, 1.0f
            );
        }
    }

    inline bool Button(const char* label, const ImVec2& size_arg = ImVec2(0, 0)) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiContext& g = *GImGui;
        const ImGuiStyle& style = g.Style;
        const ImGuiID id = window->GetID(label);
        const ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);

        ImVec2 pos = window->DC.CursorPos;
        ImVec2 size = ImGui::CalcItemSize(size_arg, label_size.x + style.FramePadding.x * 2.0f, label_size.y + style.FramePadding.y * 2.0f);

        const ImRect bb(pos, ImVec2(pos.x + size.x, pos.y + size.y));
        ImGui::ItemSize(size, style.FramePadding.y);
        if (!ImGui::ItemAdd(bb, id)) return false;

        bool hovered, held;
        bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);

        // Animation State (use offset to prevent collision)
        float hoverAnim = Animator::Get().GetAnimBool(id + 0x1000, hovered, 15.0f);
        float clickAnim = Animator::Get().GetAnimBool(id + 0x2000, held, 20.0f);

        // Visuals
        ImDrawList* draw = window->DrawList;
        
        // Bounce effect
        float scale = 1.0f - (clickAnim * 0.05f); // Shrink slightly on click
        ImVec2 center = bb.GetCenter();
        ImVec2 scaledMin = ImVec2(center.x - (bb.GetWidth() * 0.5f * scale), center.y - (bb.GetHeight() * 0.5f * scale));
        ImVec2 scaledMax = ImVec2(center.x + (bb.GetWidth() * 0.5f * scale), center.y + (bb.GetHeight() * 0.5f * scale));

        // Colors
        ImColor bg = Lerp(Palette::Panel, ImColor(25, 25, 30, 255), hoverAnim);
        if (held) bg = Palette::Panel; 

        // Glow on hover
        if (hoverAnim > 0.01f) {
            AddGlow(draw, scaledMin, scaledMax, Palette::Accent, style.FrameRounding, 4.0f * hoverAnim);
        }

        draw->AddRectFilled(scaledMin, scaledMax, bg, style.FrameRounding);
        
        // Premium Border
        ImColor borderColor = Lerp(Palette::Border, Palette::Accent, hoverAnim);
        draw->AddRect(scaledMin, scaledMax, borderColor, style.FrameRounding, 0, 1.0f + hoverAnim * 0.5f);

        // Text
        ImColor textColor = Lerp(Palette::TextDim, Palette::Text, hoverAnim);
        if (held) textColor = Palette::Text; 
        draw->AddText(ImVec2(center.x - label_size.x / 2, center.y - label_size.y / 2), textColor, label);

        return pressed;
    }

    inline bool Toggle(const char* label, bool* v) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiContext& g = *GImGui;
        const ImGuiStyle& style = g.Style;
        const ImGuiID id = window->GetID(label);
        
        // Sizing
        const float height = ImGui::GetFrameHeight();
        const float width = height * 1.55f;
        const float radius = height * 0.5f;

        // Label handling
        const ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);
        
        // Total Size logic: Widget + Inner Spacing + Label
        ImVec2 pos = window->DC.CursorPos;
        const float total_width = width + (label_size.x > 0.0f ? style.ItemSpacing.x + label_size.x : 0.0f);
        
        // Bounding box for interaction (Widget only, or Widget+Label? Standard is usually everything)
        // Let's interact with both for better UX
        ImRect total_bb(pos, ImVec2(pos.x + total_width, pos.y + height));
        
        ImGui::ItemSize(total_bb, style.FramePadding.y);
        if (!ImGui::ItemAdd(total_bb, id)) return false;

        bool hovered, held;
        bool pressed = ImGui::ButtonBehavior(total_bb, id, &hovered, &held);
        if (pressed) {
            *v = !(*v);
            ImGui::MarkItemEdited(id);
        }

        // --- Animation Logic (State Storage) ---
        // Robust way to store animation data per-window/ID
        ImGuiStorage* storage = window->DC.StateStorage;
        const ImGuiID anim_id = id; 
        float t = storage->GetFloat(anim_id, *v ? 1.0f : 0.0f);
        
        float target_t = *v ? 1.0f : 0.0f;
        if (t != target_t) {
            float speed = 10.0f * ImGui::GetIO().DeltaTime;
            if (t < target_t) {
                t += speed;
                if (t > target_t) t = target_t;
            } else {
                t -= speed;
                if (t < target_t) t = target_t;
            }
            storage->SetFloat(anim_id, t);
        }

        // --- Visuals ---
        ImDrawList* draw = window->DrawList;
        
        // Colors
        // Off: Dark Grey (Almost Black)
        // On: Accent
        ImColor bg_off = ImColor(40, 40, 45, 255);
        ImColor bg_on = Palette::Accent;
        
        ImColor bg = Lerp(bg_off, bg_on, t);
        
        // Draw Pill
        ImRect pill_bb(pos, ImVec2(pos.x + width, pos.y + height));
        draw->AddRectFilled(pill_bb.Min, pill_bb.Max, bg, radius);
        
        // Border when off
        if (t < 0.5f) {
            draw->AddRect(pill_bb.Min, pill_bb.Max, ImColor(255, 255, 255, 30), radius, 0, 1.0f);
        }

        // Knob
        float pad = 3.0f;
        float knob_r = (height - pad * 2.0f) * 0.5f;
        
        float knob_min_x = pill_bb.Min.x + pad + knob_r;
        float knob_max_x = pill_bb.Max.x - pad - knob_r;
        float knob_x = Lerp(knob_min_x, knob_max_x, Easing::EaseOutBack(t > 1.0f ? 1.0f : t)); 
        
        ImVec2 knob_center(knob_x, pill_bb.GetCenter().y);
        
        // Knob Shadow
        draw->AddShadowCircle(knob_center, knob_r, ImColor(0,0,0,80), 4.0f, ImVec2(0,1));
        
        // Knob
        draw->AddCircleFilled(knob_center, knob_r, ImColor(255, 255, 255, 255));

        // Glow (when on)
        if (t > 0.1f) {
             AddGlow(draw, pill_bb.Min, pill_bb.Max, Palette::Accent, radius, 8.0f * t);
        }

        // Render Label
        if (label_size.x > 0.0f) {
            ImVec2 text_pos = ImVec2(
                pos.x + width + style.ItemSpacing.x, 
                pos.y + (height - label_size.y) * 0.5f
            );
            
            // Highlight text if hovered
            ImColor text_col = (hovered || *v) ? Palette::Text : Palette::TextDim;
            draw->AddText(text_pos, text_col, label);
        }

        return pressed;
    }

    inline void TabButton(const char* label, int* current_tab, int tab_index, const ImVec2& size) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return;

        ImGuiID id = window->GetID(label);
        bool selected = (*current_tab == tab_index);
        
        ImVec2 pos = window->DC.CursorPos;
        ImRect bb(pos, ImVec2(pos.x + size.x, pos.y + size.y));
        
        ImGui::ItemSize(size);
        if (!ImGui::ItemAdd(bb, id)) return;

        bool hovered, held;
        if (ImGui::ButtonBehavior(bb, id, &hovered, &held)) {
            *current_tab = tab_index;
        }

        // Animation
        float anim = Animator::Get().GetAnimBool(id + 0x5000, selected, 10.0f);
        float hover = Animator::Get().GetAnimBool(id + 0x6000, hovered, 15.0f);

        ImDrawList* draw = window->DrawList;

        // Background
        ImColor bg = Lerp(ImColor(0,0,0,0), ImColor(255, 255, 255, 5), hover);
        if (selected) bg = ImColor(255, 255, 255, 12);
        
        draw->AddRectFilled(bb.Min, bb.Max, bg, 10.0f);

        // Text
        ImColor txt = Lerp(Palette::TextDim, Palette::Text, anim);
        if (hovered && !selected) txt = Palette::Text;
        
        ImVec2 txtSz = ImGui::CalcTextSize(label);
        ImVec2 txtPos = ImVec2(
            bb.Min.x + (size.x - txtSz.x) * 0.5f,
            bb.Min.y + (size.y - txtSz.y) * 0.5f
        );
        draw->AddText(txtPos, txt, label);

        // Underline / Indicator (Premium Gradient)
        if (anim > 0.01f) {
            float width = size.x * 0.5f * anim;
            ImVec2 center = bb.GetCenter();
            ImVec2 lineMin = ImVec2(center.x - width * 0.5f, bb.Max.y - 3.0f);
            ImVec2 lineMax = ImVec2(center.x + width * 0.5f, bb.Max.y - 1.0f);
            
            draw->AddRectFilledMultiColor(
                lineMin, lineMax,
                Palette::Accent, Palette::Accent,
                Palette::Accent, Palette::Accent
            );
            
            // Glow for indicator
            draw->AddRectFilled(
                ImVec2(lineMin.x, lineMin.y - 1.0f),
                ImVec2(lineMax.x, lineMax.y + 1.0f),
                ImColor(Palette::Accent.Value.x, Palette::Accent.Value.y, Palette::Accent.Value.z, 0.3f * anim),
                2.0f
            );
        }
    }

    inline bool ImageButton(const char* id_str, ImTextureID texture, const ImVec2& size, bool selected) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiID id = window->GetID(id_str);
        ImVec2 pos = window->DC.CursorPos;
        ImRect bb(pos, ImVec2(pos.x + size.x, pos.y + size.y));
        
        ImGui::ItemSize(size);
        if (!ImGui::ItemAdd(bb, id)) return false;

        bool hovered, held;
        bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);

        // Animation
        float hoverAnim = Animator::Get().GetAnimBool(id, hovered, 15.0f);
        float pressAnim = Animator::Get().GetAnimBool(id + 1, held, 20.0f);
        float selectAnim = Animator::Get().GetAnimBool(id + 2, selected, 10.0f);

        // Bounce (Scale)
        float scale = 1.0f + (hoverAnim * 0.05f) - (pressAnim * 0.05f);
        ImVec2 center = bb.GetCenter();
        ImVec2 scaledSize = ImVec2(size.x * scale, size.y * scale);
        ImVec2 scaledMin = ImVec2(center.x - scaledSize.x * 0.5f, center.y - scaledSize.y * 0.5f);
        ImVec2 scaledMax = ImVec2(center.x + scaledSize.x * 0.5f, center.y + scaledSize.y * 0.5f);

        ImDrawList* draw = window->DrawList;

        // Glow behind if selected or hovered
        if (selectAnim > 0.01f || hoverAnim > 0.01f) {
             float opacity = (selectAnim * 0.6f) + (hoverAnim * 0.4f);
             if (opacity > 1.0f) opacity = 1.0f;
             AddGlow(draw, scaledMin, scaledMax, Palette::Accent, 12.0f, 15.0f * opacity);
        }

        // Draw Image
        draw->AddImage(texture, scaledMin, scaledMax);

        // Selection Indicator (e.g., border or dot)
        if (selectAnim > 0.01f) {
            draw->AddRect(scaledMin, scaledMax, Palette::Accent, 12.0f, 0, 2.0f);
        }

        return pressed;
    }

    inline void ProgressBar(float fraction, const ImVec2& size_arg) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return;

        ImGuiContext& g = *GImGui;
        const ImGuiStyle& style = g.Style;
        
        ImVec2 pos = window->DC.CursorPos;
        ImVec2 size = ImGui::CalcItemSize(size_arg, ImGui::CalcItemWidth(), g.FontSize + style.FramePadding.y * 2.0f);
        
        ImRect bb(pos, ImVec2(pos.x + size.x, pos.y + size.y));
        ImGui::ItemSize(size, style.FramePadding.y);
        if (!ImGui::ItemAdd(bb, 0)) return;

        // Render
        float t = fraction;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        
        ImDrawList* draw = window->DrawList;
        
        // Background
        draw->AddRectFilled(bb.Min, bb.Max, Palette::Panel, style.FrameRounding);
        
        // Bar
        if (t > 0.0f) {
            ImVec2 barMax = ImVec2(bb.Min.x + size.x * t, bb.Max.y);
            
            // Gradient
            draw->AddRectFilledMultiColor(
                bb.Min, barMax, 
                Palette::Accent, ImColor(Palette::Accent.Value.x + 0.1f, Palette::Accent.Value.y + 0.1f, Palette::Accent.Value.z + 0.1f), 
                ImColor(Palette::Accent.Value.x + 0.1f, Palette::Accent.Value.y + 0.1f, Palette::Accent.Value.z + 0.1f), Palette::Accent
            );
            
            // Glow
            AddGlow(draw, bb.Min, barMax, Palette::Accent, style.FrameRounding, 4.0f);
        }
    }

    inline void SectionHeader(const char* label) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return;

        ImVec2 pos = window->DC.CursorPos;
        ImVec2 size = ImVec2(ImGui::GetContentRegionAvail().x, 32);
        ImRect bb(pos, ImVec2(pos.x + size.x, pos.y + size.y));
        
        ImGui::ItemSize(size);
        if (!ImGui::ItemAdd(bb, 0)) return;

        ImDrawList* draw = window->DrawList;
        
        // Premium Background for Header
        ImU32 col1 = ImColor(30, 35, 45, 180);
        ImU32 col2 = ImColor(20, 25, 30, 100);
        draw->AddRectFilledMultiColor(bb.Min, bb.Max, col1, col1, col2, col2);
        
        // Subtle outline for depth
        draw->AddRect(bb.Min, bb.Max, ImColor(255, 255, 255, 15), 0.0f);
        
        // Accent bar on the left
        draw->AddRectFilled(ImVec2(bb.Min.x, bb.Min.y + 4), ImVec2(bb.Min.x + 2, bb.Max.y - 4), Palette::Accent, 1.0f);
        
        // Text
        ImGui::RenderTextClipped(ImVec2(bb.Min.x + 12, bb.Min.y), bb.Max, label, NULL, NULL, ImVec2(0.0f, 0.5f));
    }
}
