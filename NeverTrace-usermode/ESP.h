#pragma once
#include "..\Core\Render.h"
#include "..\Core\Config.h"
#include "..\Core\Cheats.h"
#include "..\Helpers\GetWeaponIcon.h"
#include "EntityVisuals.h"
#include <unordered_map>
#include <windows.h>

namespace ESP
{
	struct WeaponIconSize
	{
		float width;
		float height;
		float offsetX;
		float offsetY;
	};
	static std::unordered_map<std::string, WeaponIconSize> weaponIconSizes = 
	{
{"t_knife", {13.0f, 13.0f, -5.0f, 0.0f}},
{"ct_knife", {13.0f, 13.0f, -5.0f, 0.0f}},
{"deagle", {13.0f, 13.0f, -5.0f, 0.0f}},
{"elite", {13.0f, 13.0f, 0.0f, 0.0f}},
{"fiveseven", {13.0f, 13.0f, 0.0f, 0.0f}},
{"glock", {13.0f, 13.0f, 0.0f, 0.0f}},
{"revolver", {13.0f, 13.0f, -3.0f, 0.0f}},
{"p2000", {13.0f, 13.0f, 0.0f, 0.0f}},
{"p250", {13.0f, 13.0f, 0.0f, 0.0f}},
{"usp", {13.0f, 13.0f, 0.0f, 0.0f}},
{"tec9", {13.0f, 13.0f, 0.0f, 0.0f}},
{"cz75a", {13.0f, 13.0f, 0.0f, 0.0f}},
{"mac10", {13.0f, 13.0f, 0.0f, 0.0f}},
{"ump45", {13.0f, 13.0f, -7.0f, 0.0f}},
{"bizon", {13.0f, 13.0f, -7.0f, 0.0f}},
{"mp7", {13.0f, 13.0f, -3.0f, 0.0f}},
{"mp9", {13.0f, 13.0f, -7.0f, 0.0f}},
{"p90", {13.0f, 13.0f, -7.0f, 0.0f}},
{"galilar", {13.0f, 13.0f, -10.0f, 0.0f}},
{"famas", {13.0f, 13.0f, -10.0f, 0.0f}},
{"m4a4", {13.0f, 13.0f, -10.0f, 0.0f}},
{"m4a1", {13.0f, 13.0f, -10.0f, 0.0f}},
{"aug", {13.0f, 13.0f, -7.0f, 0.0f}},
{"sg556", {13.0f, 13.0f, -10.0f, 0.0f}},
{"ak47", {13.0f, 13.0f, -10.0f, 0.0f}},
{"g3sg1", {13.0f, 13.0f, -10.0f, 0.0f}},
{"scar20", {13.0f, 13.0f, -10.0f, 0.0f}},
{"awp", {13.0f, 13.0f, -10.0f, 0.0f}},
{"ssg08", {13.0f, 13.0f, -10.0f, 0.0f}},
{"xm1014", {13.0f, 13.0f, -10.0f, 0.0f}},
{"sawedoff", {13.0f, 13.0f, -10.0f, 0.0f}},
{"mag7", {13.0f, 13.0f, -10.0f, 0.0f}},
{"nova", {13.0f, 13.0f, -10.0f, 0.0f}},
{"negev", {13.0f, 13.0f, -10.0f, 0.0f}},
{"m249", {13.0f, 13.0f, -10.0f, 0.0f}},
{"zeus", {13.0f, 13.0f, 0.0f, 0.0f}},
{"mp5sd", {13.0f, 13.0f, -7.0f, 0.0f}},
{"flashbang", {13.0f, 13.0f, 3.0f, 0.0f}},
{"hegrenade", {13.0f, 13.0f, 3.0f, 0.0f}},
{"smokegrenade", {13.0f, 13.0f, 3.0f, 0.0f}},
{"molotov", {13.0f, 13.0f, 3.0f, 0.0f}},
{"decoy", {13.0f, 13.0f, 3.0f, 0.0f}},
{"incgrenade", {13.0f, 13.0f, 3.0f, 0.0f}},
{"c4", {13.0f, 13.0f, 0.0f, 0.0f}},
	};

    // Cache for heavy updates
    inline std::unordered_map<DWORD64, DWORD> s_lastHeavyUpdate;
    inline void ClearCache() {
        s_lastHeavyUpdate.clear();
    }

    // Helper for Health Color
    ImColor GetHealthColor(int health) {
        if (health > 75) return ImColor(0, 255, 0, 255);
        if (health > 50) return ImColor(255, 255, 0, 255);
        if (health > 25) return ImColor(255, 165, 0, 255);
        return ImColor(255, 0, 0, 255);
    }

    // Helper for Box Rect
    inline ImVec4 GetBoxRect(const CEntity& entity, int boxType) {
        return Render::Get2DBox(entity);
    }

    void DrawCornerBox(ImDrawList* draw, const ImVec4& rect, ImU32 color, float thickness) {
        float width = rect.z;
        float height = rect.w;
        float len = (std::min)(width, height) * 0.25f; // 25% of min dimension
        
        ImVec2 tl = { rect.x, rect.y };
        ImVec2 tr = { rect.x + width, rect.y };
        ImVec2 bl = { rect.x, rect.y + height };
        ImVec2 br = { rect.x + width, rect.y + height };

        // Top Left
        draw->AddLine(tl, { tl.x + len, tl.y }, color, thickness);
        draw->AddLine(tl, { tl.x, tl.y + len }, color, thickness);

        // Top Right
        draw->AddLine(tr, { tr.x - len, tr.y }, color, thickness);
        draw->AddLine(tr, { tr.x, tr.y + len }, color, thickness);

        // Bottom Left
        draw->AddLine(bl, { bl.x + len, bl.y }, color, thickness);
        draw->AddLine(bl, { bl.x, bl.y - len }, color, thickness);

        // Bottom Right
        draw->AddLine(br, { br.x - len, br.y }, color, thickness);
        draw->AddLine(br, { br.x, br.y - len }, color, thickness);
    }

    // Helper for Text with Outline
    inline void DrawTextWithOutline(ImDrawList* dl, const ImFont* font, float size, ImVec2 pos, ImU32 color, const char* text) {
        ImU32 outlineColor = color & IM_COL32_A_MASK; // Black with same alpha
        for (int x = -1; x <= 1; x++) {
            for (int y = -1; y <= 1; y++) {
                if (x == 0 && y == 0) continue;
                dl->AddText(font, size, { pos.x + x, pos.y + y }, outlineColor, text);
            }
        }
        dl->AddText(font, size, pos, color, text);
    }

	void RenderPlayerESP(const CEntity& LocalEntity, const CEntity& Entity, ImVec4 rawRect, int LocalPlayerControllerIndex, int Index)
	{
		if (Entity.Pawn.Pos == Vec3(0, 0, 0))
			return;

        auto now = GetTickCount();
        bool allowHeavy = true;
        if (ESPConfig::UpdateIntervalMs > 0) {
            DWORD& last = s_lastHeavyUpdate[Entity.Controller.Address];
            allowHeavy = (now - last) >= static_cast<DWORD>(ESPConfig::UpdateIntervalMs);
            if (allowHeavy) last = now;
        }

		// Cache frequently used values
		std::string weaponIcon = GunIcon(Entity.Pawn.WeaponName);

        // Use stable font indices like the old version to avoid random glyphs when font order changes
        auto& io = ImGui::GetIO();
        const ImFont* weaponFont = (io.Fonts->Fonts.size() > 1) ? io.Fonts->Fonts[1] : io.Fonts->Fonts[0];
        const ImFont* textFont   = io.Fonts->Fonts[0];
        DWORD64 playerMask = (DWORD64(1) << LocalPlayerControllerIndex);
        bool bIsVisible = (Entity.Pawn.bSpottedByMask & playerMask) != 0;
        
        // Determine Target Color
        ImColor targetColor = ESPConfig::BoxColor;
        if (ESPConfig::VisibleCheck && bIsVisible) targetColor = ESPConfig::VisibleColor;
        
        // Calculate Target Rect
        ImVec4 targetRect = Render::Get2DBox(Entity);
        if (targetRect.z == 0) targetRect = rawRect; // Fallback if bone calc failed

        // Update Visual State (keep up-to-date but avoid extra alpha-based fading to reduce "delayed" ESP feeling)
        auto& visuals = Visuals::EntityVisuals::Get();
        visuals.UpdateEntity(Entity.Controller.Address, Entity, targetRect, targetColor, ImGui::GetIO().DeltaTime, bIsVisible);
        auto* visual = visuals.GetState(Entity.Controller.Address);

        float distance = Entity.Pawn.Pos.DistanceTo(LocalEntity.Pawn.Pos);
        float distanceMeters = distance / 100.0f;
        // Keep ESP fully visible; if you want distance-based fading back, reintroduce lodAlpha here.
        float finalAlpha = 1.0f;

        // Skip if fully faded out
        if (finalAlpha < 0.01f) return;

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        // Use instantaneous rect/color instead of heavy smoothing to avoid visual lag
        ImVec4 Rect = targetRect;
        ImColor col = targetColor;
        col.Value.w = finalAlpha;
        ImU32 uCol = col;
        
        // Shadow Color (User style: alpha / 2)
        ImColor shadowCol = ImColor(0, 0, 0, (int)(finalAlpha * 128));

		// Render bones, LOS, and head circle
        if (ESPConfig::ShowBoneESP)
            Render::DrawBone(Entity, ESPConfig::BoneColor, 1.2f); // Could also smooth this if desired
        
        if ((!ESPConfig::EnablePerformanceMode || allowHeavy)) {
            if (ESPConfig::ShowEyeRay)
                Render::ShowLosLine(Entity, 50.0f, ESPConfig::EyeRayColor, 1.0f);
        }
        if (ESPConfig::ShowHeadBox)
            Render::DrawHeadCircle(Entity, ESPConfig::HeadBoxColor);

		// Draw filled box if enabled
		if (ESPConfig::FilledBox) {
			float rounding = ESPConfig::BoxRounding;
			ImColor flatBoxCol = ESPConfig::FilledColor;
            flatBoxCol.Value.w *= finalAlpha;
			
            if (ESPConfig::MultiColor) {
                 dl->AddRectFilledMultiColor(
                     { Rect.x, Rect.y }, { Rect.x + Rect.z, Rect.y + Rect.w },
                     flatBoxCol, flatBoxCol, flatBoxCol, flatBoxCol
                 );
            } else {
                 dl->AddRectFilled({ Rect.x, Rect.y }, { Rect.x + Rect.z, Rect.y + Rect.w }, flatBoxCol, rounding);
            }
		}

		if (ESPConfig::ShowBoxESP) {
            float rounding = ESPConfig::BoxRounding;
            
            // Shadow with Offset (User Style)
            if (ESPConfig::OutLine) {
                 // Offset shadow
                if (ESPConfig::BoxType == 0)
                    dl->AddRect({ Rect.x + 2, Rect.y + 2 }, { Rect.x + Rect.z + 2, Rect.y + Rect.w + 2 }, shadowCol, rounding, 0, 1.5f);
                else
                    DrawCornerBox(dl, { Rect.x + 2, Rect.y + 2, Rect.z, Rect.w }, shadowCol, 1.5f);
            }

            // Main Box
			if (ESPConfig::BoxType == 0) {
				dl->AddRect({ Rect.x, Rect.y }, { Rect.x + Rect.z, Rect.y + Rect.w }, uCol, rounding, 0, 1.5f);
			}
			else if (ESPConfig::BoxType == 1) {
                DrawCornerBox(dl, Rect, uCol, 1.5f);
            }
        }

		Render::LineToEnemy(Rect, ESPConfig::LineToEnemyColor, 1.2f);

        // Gradient Health Bar
        if (ESPConfig::ShowHealthBar) {
             float healthPct = visual->HealthBarWidth / 100.0f;
             
             // Health Color Calculation
             ImColor healthColor = GetHealthColor((int)visual->HealthBarWidth);
             healthColor.Value.w = finalAlpha;
             ImColor whiteColor = ImColor(255, 255, 255, (int)(finalAlpha * 255));

             // Background
             dl->AddRectFilled({ Rect.x - 6, Rect.y }, { Rect.x - 4, Rect.y + Rect.w }, ImColor(0, 0, 0, (int)(finalAlpha * 100)));
             
             // Gradient Bar
             ImVec2 barStart = { Rect.x - 6, Rect.y + Rect.w - (Rect.w * healthPct) };
             ImVec2 barEnd = { Rect.x - 4, Rect.y + Rect.w };
             
             // Simple Vertical Gradient (Color to White-ish mix)
             dl->AddRectFilledMultiColor(
                 barStart, barEnd,
                 healthColor, healthColor,
                 healthColor, healthColor
             );
        }

		if (ESPConfig::ShowWeaponESP) {
            // Use default size if specific size not found, but only if we have an icon
            WeaponIconSize iconSize = { 13.0f, 13.0f, 0.0f, 0.0f };
			auto it = weaponIconSizes.find(Entity.Pawn.WeaponName);
			if (it != weaponIconSizes.end()) {
				iconSize = it->second;
            }

            if (!weaponIcon.empty()) {
				ImVec2 textPosition = { Rect.x + (Rect.z - iconSize.width) / 2 + iconSize.offsetX,
										  Rect.y + Rect.w + 1 + iconSize.offsetY };
				if (ESPConfig::AmmoBar)
					textPosition.y += 6;

				DrawTextWithOutline(dl, weaponFont, 10.0f, textPosition, ImColor(255, 255, 255, (int)(finalAlpha * 255)), weaponIcon.c_str());
			}
		}

		// check and display C4 icon
		if (ESPConfig::ShowWeaponESP) {
			auto weaponInventory = Entity.Pawn.GetWeaponInventory(gGame.GetEntityListAddress());
			bool hasC4 = false;
			for (short weaponID : weaponInventory) {
				if (weaponID == 49) { // 49 is the weapon ID for C4
					hasC4 = true;
					break;
				}
			}

			if (hasC4 && Entity.Pawn.WeaponName != "c4") {
				auto itC4 = weaponIconSizes.find("c4");
				if (itC4 != weaponIconSizes.end()) {
					WeaponIconSize iconSize = itC4->second;
					ImVec2 c4TextPosition = { Rect.x + (Rect.z - iconSize.width) / 2 + iconSize.offsetX,
											  Rect.y + Rect.w + 1 + iconSize.offsetY + (ESPConfig::AmmoBar ? 6.f : 0.f) + (ESPConfig::ShowWeaponESP && Entity.Pawn.WeaponName != "Weapon_None" ? 13.f : 0.f) };

					DrawTextWithOutline(dl, weaponFont, 10.0f, c4TextPosition, ImColor(255, 255, 255, (int)(finalAlpha * 255)), GunIcon("c4"));
				}
			}
		}

        if (ESPConfig::ShowIsScoped) {
            bool isScoped;
            memoryManager.ReadMemory<bool>(Entity.Pawn.Address + Offset.Pawn.isScoped, isScoped);
            if (isScoped) {
                ImVec2 iconPos = { Rect.x, Rect.y };
                DrawTextWithOutline(dl, weaponFont, 12.0f, iconPos, ImColor(131, 137, 150, (int)(finalAlpha * 255)), "s");
            }
        }

        if (ESPConfig::ShowIsDefusing) {
            bool isDefusing;
            memoryManager.ReadMemory<bool>(Entity.Pawn.Address + Offset.Pawn.isDefusing, isDefusing);
            if (isDefusing) {
                ImVec2 iconPos = { Rect.x + Rect.z - 10, Rect.y };
                DrawTextWithOutline(dl, weaponFont, 12.0f, iconPos, ImColor(32, 178, 170, (int)(finalAlpha * 255)), "d");
            }
        }

        if (ESPConfig::ShowIsBlind) {
            if (Entity.Pawn.FlashDuration > 0.f)
            {
                ImVec2 iconPos = { Rect.x+3, Rect.y + 12 };
                DrawTextWithOutline(dl, weaponFont, 18.0f, iconPos, ImColor(131, 137, 150, (int)(finalAlpha * 255)), "i");
            }
        }

		if (ESPConfig::ShowPlayerName) {
            std::string name = Entity.Controller.PlayerName;
            ImVec2 textSize = textFont->CalcTextSizeA(10.0f, FLT_MAX, 0.0f, name.c_str());
			DrawTextWithOutline(dl, textFont, 10.0f, { Rect.x + Rect.z / 2 - textSize.x / 2, Rect.y - 12 }, ImColor(255, 255, 255, (int)(finalAlpha * 255)), name.c_str());
		}
	}

	void DrawPreviewBox(const ImVec2& startPos, const ImVec2& endPos, ImColor boxColor, float rounding, float thickness, bool filled) {
		if (filled)
			ImGui::GetWindowDrawList()->AddRectFilled(startPos, endPos, boxColor, rounding, ImDrawCornerFlags_All);
		else
			ImGui::GetWindowDrawList()->AddRect(startPos, endPos, boxColor, rounding, ImDrawCornerFlags_All, thickness);
	}

    void RenderPreview(ImVec2 windowSize)
    {
        if (!ESPConfig::ShowPreview)
            return;

        auto drawList = ImGui::GetWindowDrawList();
        auto& io = ImGui::GetIO();
        auto font0 = io.Fonts->Fonts[0];
        auto font1 = io.Fonts->Fonts[1];

        const ImVec2 rectSize(100, 150);
        const ImVec2 rectPos((windowSize.x - rectSize.x) * 0.45f, (windowSize.y - rectSize.y) * 0.3f);
        ImVec2 centerPos = ImGui::GetCursorScreenPos();
        centerPos.x += rectPos.x;
        centerPos.y += rectPos.y * -1.20f;

        if (ESPConfig::ShowEyeRay) {
            const ImU32 eyeColor = ESPConfig::EyeRayColor;
            const ImVec2 lineStart(centerPos.x + 44, centerPos.y + 15);
            const ImVec2 lineEnd(centerPos.x - 10, centerPos.y + 20);
            drawList->AddLine(lineStart, lineEnd, eyeColor, 2.0f);
        }

        if (ESPConfig::ShowBoneESP) {
            const ImU32 boneColor = ESPConfig::BoneColor;
            struct BoneSegment { ImVec2 startOffset, endOffset; };
            const BoneSegment segments[] = {
                { {50, 25}, {60, 55} },   // Neck to Spine
                { {60, 55}, {62, 65} },   // Spine to Pelvis
                { {62, 65}, {65, 70} },   // Left Leg Up
                { {65, 70}, {60, 100} },  // Left Leg Mid
                { {60, 100}, {68, 145} }, // Left Leg Down
                { {62, 65}, {35, 100} },  // Right Leg Up
                { {35, 100}, {47, 130} }, // Right Leg Down
                { {50, 25}, {60, 30} },   // Left Scapula
                { {60, 30}, {45, 55} },   // Left Arm Up
                { {45, 55}, {25, 45} },   // Left Arm Down
                { {50, 25}, {40, 30} },   // Right Scapula
                { {40, 30}, {27, 53} },   // Right Arm Up
                { {27, 53}, {20, 45} }    // Right Arm Down
            };
            for (const auto& seg : segments) {
                ImVec2 start(centerPos.x + seg.startOffset.x, centerPos.y + seg.startOffset.y);
                ImVec2 end(centerPos.x + seg.endOffset.x, centerPos.y + seg.endOffset.y);
                drawList->AddLine(start, end, boneColor, 1.8f);
            }
        }

        if (ESPConfig::ShowHeadBox) {
            drawList->AddCircle({ centerPos.x + 44, centerPos.y + 17 }, 12.0f, ESPConfig::HeadBoxColor, 0, 1.8f);
        }

        if (ESPConfig::FilledBox) {
            const ImColor filledColor(ESPConfig::FilledColor.Value.x, ESPConfig::FilledColor.Value.y,
                ESPConfig::FilledColor.Value.z, ESPConfig::FilledColor.Value.w);
            const ImColor filledColor2(ESPConfig::FilledColor2.Value.x, ESPConfig::FilledColor2.Value.y,
                ESPConfig::FilledColor2.Value.z, ESPConfig::FilledColor2.Value.w);
            const ImVec2 rectStart = centerPos;
            const ImVec2 rectEnd = { rectStart.x + rectSize.x, rectStart.y + rectSize.y };

            if (ESPConfig::MultiColor)
            {
                drawList->AddRectFilledMultiColorRounded(rectStart, rectEnd,
                    ImGui::GetColorU32(ImGuiCol_ChildBg),
                    filledColor, filledColor,
                    filledColor2, filledColor2,
                    ESPConfig::BoxRounding, ImDrawCornerFlags_All);
            }
        }

        if (ESPConfig::ShowBoxESP) {
            const ImColor boxColor = ESPConfig::BoxColor;
            const ImVec2 rectStart = centerPos;
            const ImVec2 rectEnd = { rectStart.x + rectSize.x, rectStart.y + rectSize.y };

            switch (ESPConfig::BoxType)
            {
            case 0:
                DrawPreviewBox(rectStart, rectEnd, boxColor, ESPConfig::BoxRounding, 1.3f, false);
                break;
            case 1: {
                const float quarterX = rectSize.x * 0.25f;
                const float quarterY = rectSize.y * 0.25f;
                struct LineSeg { ImVec2 p1, p2; };
                const LineSeg segs[] = {
                    { rectStart, { rectStart.x + quarterX, rectStart.y } },
                    { rectStart, { rectStart.x, rectStart.y + quarterY } },
                    { { rectStart.x + rectSize.x, rectStart.y + rectSize.y },
                      { rectStart.x + rectSize.x * 0.75f, rectStart.y + rectSize.y } },
                    { { rectStart.x + rectSize.x, rectStart.y + rectSize.y },
                      { rectStart.x + rectSize.x, rectStart.y + rectSize.y * 0.75f } },
                    { { rectStart.x, rectStart.y + rectSize.y },
                      { rectStart.x + quarterX, rectStart.y + rectSize.y } },
                    { { rectStart.x, rectStart.y + rectSize.y },
                      { rectStart.x, rectStart.y + rectSize.y * 0.75f } },
                    { { rectStart.x + rectSize.x, rectStart.y },
                      { rectStart.x + rectSize.x * 0.75f, rectStart.y } },
                    { { rectStart.x + rectSize.x, rectStart.y },
                      { rectStart.x + rectSize.x, rectStart.y + quarterY } }
                };
                for (const auto& seg : segs)
                    drawList->AddLine(seg.p1, seg.p2, boxColor, 1.3f);
                break;
            }
            }
        }

        if (ESPConfig::ShowHealthBar) {
            const ImU32 greenColor = IM_COL32(0, 255, 0, 255);
            const ImVec2 HBPos = centerPos;
            const ImVec2 HBSize = rectSize;
            const ImVec2 HBS(HBPos.x - 6, HBPos.y);
            const ImVec2 HBE(HBPos.x - 3, HBPos.y + HBSize.y);
            drawList->AddRectFilled(HBS, HBE, greenColor, 0.0f, ImDrawCornerFlags_All);
        }
        if (ESPConfig::ArmorBar) {
            const ImU32 blueColor = IM_COL32(0, 128, 255, 255);
            const ImVec2 ABPos = centerPos;
            const ImVec2 ABSize = rectSize;
            const ImVec2 ABS(ABPos.x - 9, ABPos.y);
            const ImVec2 ABE(ABPos.x - 6, ABPos.y + ABSize.y);
            drawList->AddRectFilled(ABS, ABE, blueColor, 0.0f, ImDrawCornerFlags_All);
        }
        if (ESPConfig::AmmoBar) {
            const ImU32 yellowColor = IM_COL32(255, 255, 0, 255);
            const ImVec2 ABS(centerPos.x, centerPos.y + rectSize.y + 2);
            const ImVec2 ABE(centerPos.x + rectSize.x, centerPos.y + rectSize.y + 5);
            drawList->AddRectFilled(ABS, ABE, yellowColor, 0.0f, ImDrawCornerFlags_All);
        }

        if (ESPConfig::ShowLineToEnemy) {
            ImVec2 lineStart = { centerPos.x + rectSize.x / 2, centerPos.y };
            ImVec2 lineEnd;
            switch (ESPConfig::LinePos)
            {
            case 0:
                lineEnd = { lineStart.x, lineStart.y - 50 };
                break;
            case 1:
                lineEnd = { Gui.Window.Size.x / 2, Gui.Window.Size.y / 2 };
                break;
            case 2:
                lineStart = { centerPos.x + rectSize.x / 2, centerPos.y + rectSize.y };
                lineEnd = { lineStart.x, lineStart.y + 20.f };
                break;
            }
            drawList->AddLine(lineStart, lineEnd, ESPConfig::LineToEnemyColor, 1.8f);
        }

        if (ESPConfig::ShowPlayerName) {
            const ImVec2 textPos(centerPos.x + 36, centerPos.y - 12);
            drawList->AddText(font0, 12.0f, textPos, IM_COL32(255, 255, 255, 255), "Player");
        }
        if (ESPConfig::ShowDistance) {
            const ImVec2 textPos(centerPos.x + 105, centerPos.y);
            drawList->AddText(textPos, IM_COL32(0, 98, 98, 255), "108m");
        }
        if (ESPConfig::ShowWeaponESP) {
            if (ESPConfig::AmmoBar)
                centerPos.y += 5;
            const ImVec2 textPos(centerPos.x + 35, centerPos.y + 150);
            drawList->AddText(font1, 12.0f, textPos, IM_COL32(255, 255, 255, 255), "W");
        }
        if (ESPConfig::ShowIsScoped) {
            drawList->AddText(font1, 15.0f, centerPos, IM_COL32(131, 137, 150, 255), "s");
        }
        if (ESPConfig::ShowIsDefusing) {
            const ImVec2 defusingPos(centerPos.x + rectSize.x - 10, centerPos.y);
            drawList->AddText(font1, 15.0f, defusingPos, IM_COL32(32, 178, 170, 255), "d");
        }
        if (ESPConfig::ShowIsBlind) {
            const ImVec2 flashed(centerPos.x+3, centerPos.y + 12);
            drawList->AddText(font1, 20.0f, flashed, IM_COL32(131, 137, 150, 255), "i");
        }
    }

    // Utility: clamp a point to a padded screen rectangle
    ImVec2 ClampToBounds(const ImVec2& p, float minX, float minY, float maxX, float maxY)
    {
        return ImVec2(min(max(p.x, minX), maxX), min(max(p.y, minY), maxY));
    }

    // Draw an equilateral triangle oriented by angle
    void DrawArrowAt(ImDrawList* dl, const ImVec2& pos, float angleRad, float size, ImU32 col)
    {
        // Equilateral triangle vertices around pos
        const float a = angleRad;
        const float a1 = a;                  // tip
        const float a2 = a + 2.0f * IM_PI / 3.0f; // +120°
        const float a3 = a - 2.0f * IM_PI / 3.0f; // -120°
        ImVec2 v1 = ImVec2(pos.x + cosf(a1) * size, pos.y + sinf(a1) * size);
        ImVec2 v2 = ImVec2(pos.x + cosf(a2) * size, pos.y + sinf(a2) * size);
        ImVec2 v3 = ImVec2(pos.x + cosf(a3) * size, pos.y + sinf(a3) * size);
        dl->AddTriangleFilled(v1, v2, v3, col);
        dl->AddTriangle(v1, v2, v3, IM_COL32(0,0,0,200), 1.0f);
    }

    void RenderOutOfFOVArrow(const CEntity& local, const CEntity& entity)
    {
        if (!ESPConfig::ShowOutOfFOVArrow)
            return;

        // If already on screen (within viewport), skip
        Vec2 sp;
        bool w2s = gGame.View.WorldToScreen(entity.Pawn.Pos, sp);
        const ImVec2 screen = ImVec2(Gui.Window.Size.x, Gui.Window.Size.y);
        // If in front and inside viewport, skip indicator
        if (w2s && sp.x >= 0.0f && sp.x <= screen.x && sp.y >= 0.0f && sp.y <= screen.y)
            return;

        if (screen.x <= 1.f || screen.y <= 1.f)
            return;

        // Match original polar mapping and aspect ratio correction
        const ImVec2 center = ImVec2(screen.x * 0.5f, screen.y * 0.5f);

        // Interpret OutOfFOVRadiusFactor as percent (0..100) if > 1, else scale
        float radius = ESPConfig::OutOfFOVRadiusFactor;
        if (radius <= 1.0f) radius *= 100.0f;
        radius = min(max(radius, 0.0f), 100.0f);
        const float ring = screen.y / ((120.0f - radius)/3);

        // Radar-like rotation: angleRad = localYawRad - atan2(target.y - local.y, target.x - local.x)
        const float localYawRad = local.Pawn.ViewAngle.y * (IM_PI / 180.0f);
        float angRad = localYawRad - atan2f(entity.Pawn.Pos.y - local.Pawn.Pos.y, entity.Pawn.Pos.x - local.Pawn.Pos.x);

        // Small deterministic jitter to reduce overlap between multiple targets at same bearing
        const uint64_t seed = (uint64_t)entity.Pawn.Address ^ ((uint64_t)entity.Controller.Address << 13);
        const float jitterStep = 2.0f * (IM_PI / 180.0f); // 2 degrees
        const int jitterIdx = (int)(seed & 0x7) - 3;      // [-3..4]
        angRad += jitterIdx * jitterStep;

        // Screen mapping (match radar’s sin/cos usage) with aspect correction on X
        const float px = sinf(angRad);
        const float py = -cosf(angRad);
        // Keep indicators strictly on a true circle in screen pixels (no aspect scaling)
        ImVec2 pos(center.x + ring * px, center.y + ring * py);
        pos = ClampToBounds(pos, 6.0f, 6.0f, screen.x - 6.0f, screen.y - 6.0f);

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        // Orient triangle along on-screen direction center->pos
        float orient = atan2f(py, px);
        DrawArrowAt(dl, pos, orient, 12.0f, ESPConfig::OutOfFOVArrowColor);
    }
}
