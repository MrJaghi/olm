#pragma once
#include "..\Core\Config.h"
#include "..\Core\Render.h"
#include "..\Features\Aimbot.h"
#include "..\Features\Radar.h"
#include "..\Features\Misc.h"
#include "..\Features\TriggerBot.h"
#include "..\Config\ConfigMenu.h"
#include "..\Config\ConfigSaver.h"

#include "..\Resources\Language.h"
#include "..\Resources\Images.h"
#include "../Helpers/KeyManager.h"

#include "../Features/ESP.h"
#include "UI_Widgets.h"
#include <cstring>
#include <string>

ID3D11ShaderResourceView* Logo = NULL;
ID3D11ShaderResourceView* MenuButton1 = NULL;
ID3D11ShaderResourceView* MenuButton2 = NULL;
ID3D11ShaderResourceView* MenuButton3 = NULL;
ID3D11ShaderResourceView* MenuButton4 = NULL;
ID3D11ShaderResourceView* MenuButton1Pressed = NULL;
ID3D11ShaderResourceView* MenuButton2Pressed = NULL;
ID3D11ShaderResourceView* MenuButton3Pressed = NULL;
ID3D11ShaderResourceView* MenuButton4Pressed = NULL;
ID3D11ShaderResourceView* MenuButton5 = NULL;
ID3D11ShaderResourceView* MenuButton5Pressed = NULL;
ID3D11ShaderResourceView* UserCustomImageTexture = NULL;
ID3D11ShaderResourceView* HitboxImage = NULL;

int LogoW = 0, LogoH = 0;
int buttonW = 0, buttonH = 0;
int hitboxW = 0, hitboxH = 0;
int userCustomImageW = 0, userCustomImageH = 0;

bool checkbox1 = false, checkbox2 = false, checkbox3 = false, checkbox4 = false, checkbox5 = false;

namespace GUI
{
	void InitHitboxList()
	{
		checkbox1 = false; checkbox2 = false; checkbox3 = false; checkbox4 = false; checkbox5 = false;
		for (int bone : AimControl::HitboxList)
		{
			if (bone == BONEINDEX::head) checkbox1 = true;
			if (bone == BONEINDEX::neck_0) checkbox2 = true;
			if (bone == BONEINDEX::spine_1) checkbox3 = true;
			if (bone == BONEINDEX::spine_2) checkbox4 = true;
			if (bone == BONEINDEX::pelvis) checkbox5 = true;
		}
	}

	void LoadDefaultConfig()
	{
		if (!MenuConfig::defaultConfig) return;
		MyConfigSaver::LoadConfig("default.cfg");
		MenuConfig::defaultConfig = false;
	}

	static bool bImagesLoaded = false;

	void LoadImages()
	{
		if (bImagesLoaded)
			return;

		bImagesLoaded = true;

		if (Logo == NULL)
		{
			Gui.LoadTextureFromMemory(Images::Logo, sizeof Images::Logo, &Logo, &LogoW, &LogoH);
			Gui.LoadTextureFromMemory(Images::AimbotButton, sizeof Images::AimbotButton, &MenuButton1, &buttonW, &buttonH);
			Gui.LoadTextureFromMemory(Images::VisualButton, sizeof Images::VisualButton, &MenuButton2, &buttonW, &buttonH);
			Gui.LoadTextureFromMemory(Images::MiscButton, sizeof Images::MiscButton, &MenuButton3, &buttonW, &buttonH);
			Gui.LoadTextureFromMemory(Images::ConfigButton, sizeof Images::ConfigButton, &MenuButton4, &buttonW, &buttonH);
			Gui.LoadTextureFromMemory(Images::PreviewImg, sizeof Images::PreviewImg, &HitboxImage, &hitboxW, &hitboxH);

			Gui.LoadTextureFromMemory(Images::AimbotButtonPressed, sizeof Images::AimbotButtonPressed, &MenuButton1Pressed, &buttonW, &buttonH);
			Gui.LoadTextureFromMemory(Images::VisualButtonPressed, sizeof Images::VisualButtonPressed, &MenuButton2Pressed, &buttonW, &buttonH);
			Gui.LoadTextureFromMemory(Images::MiscButtonPressed, sizeof Images::MiscButtonPressed, &MenuButton3Pressed, &buttonW, &buttonH);
			Gui.LoadTextureFromMemory(Images::ConfigButtonPressed, sizeof Images::ConfigButtonPressed, &MenuButton4Pressed, &buttonW, &buttonH);
			Gui.LoadTextureFromMemory(Images::MovementButton, sizeof Images::MovementButton, &MenuButton5, &buttonW, &buttonH);
			Gui.LoadTextureFromMemory(Images::MovementButtonPressed, sizeof Images::MovementButtonPressed, &MenuButton5Pressed, &buttonW, &buttonH);
			Gui.LoadTextureFromMemory(Images::UserCustomImage, sizeof Images::UserCustomImage, &UserCustomImageTexture, &userCustomImageW, &userCustomImageH);

			MenuConfig::RadarWinPos = ImVec2(25.f, 25.f);
			MenuConfig::SpecWinPos  = ImVec2(10.0f, ImGui::GetIO().DisplaySize.y / 2 - 200);
			MenuConfig::BombWinPos  = ImVec2((ImGui::GetIO().DisplaySize.x - 200.0f) / 2.0f, 80.0f);
		}
	}

	void DrawEndTip()
	{
		const char* msg = "[ END ] Toggle Menu";

		ImGuiWindowFlags windowFlags =
			ImGuiWindowFlags_NoCollapse |
			ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoScrollbar |
			ImGuiWindowFlags_AlwaysAutoResize |
			ImGuiWindowFlags_NoBackground;

		// فقط وقتی منو بسته است حرکت غیر فعال شود
		if (!MenuConfig::ShowMenu)
			windowFlags |= ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoInputs;

		// محاسبه موقعیت سمت راست در هر فریم
		ImVec2 sz = ImGui::CalcTextSize(msg);
		float px = 15.f, py = 8.f;
		float screenW = ImGui::GetIO().DisplaySize.x;
		float rightMargin = 20.0f;
		float topPosition = 95.0f;
		
		ImVec2 rightPos = ImVec2(screenW - sz.x - px * 2 - rightMargin, topPosition);
		
		ImGui::SetNextWindowPos(rightPos, ImGuiCond_Once);
		ImGui::Begin("ToggleTipOverlay", nullptr, windowFlags);
		{
			auto dl = ImGui::GetWindowDrawList();
			ImVec2 pos = ImGui::GetCursorScreenPos();

			dl->AddRectFilled(pos, { pos.x + sz.x + px * 2, pos.y + sz.y + py * 2 }, ImColor(20, 20, 30, 180), 8.f);
			dl->AddRect(pos, { pos.x + sz.x + px * 2, pos.y + sz.y + py * 2 }, UI::Palette::Accent, 8.f, 0, 1.0f);
			dl->AddText({ pos.x + px, pos.y + py }, ImColor(255, 255, 255, 255), msg);

			ImGui::Dummy({ sz.x + px * 2, sz.y + py * 2 });
		}
		ImGui::End();
	}

	// ########################################

	void AlignRight(float ContentWidth)
	{
		float ColumnContentWidth = ImGui::GetColumnWidth() - ImGui::GetStyle().ItemSpacing.x;
		// Fix: Calculation was slightly off or causing overlap
		float checkboxPosX = ImGui::GetColumnOffset() + ColumnContentWidth - ContentWidth;
		if (checkboxPosX > ImGui::GetCursorPosX()) // Only set if it's actually to the right
			ImGui::SetCursorPosX(checkboxPosX);
	}
	void PutSwitch(const char* string, float CursorX, float ContentWidth, bool* v, bool ColorEditor = false, const char* label = NULL, float col[4] = NULL, const char* Tip = NULL)
	{
		ImGui::PushID(string);
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + CursorX);

		if (ColorEditor) {
			ImGui::Text(string);
			ImGui::SameLine();
			// Fix: Increase padding space for color picker (Reduced to 5 to avoid shifting too far left)
			AlignRight(ContentWidth + ImGui::GetFrameHeight() + 5.0f);
			ImGui::ColorEdit4(label, col, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_AlphaPreview);
			ImGui::SameLine();
			UI::Toggle("##Toggle", v);
		}
		else {
			ImGui::Text(string);
			ImGui::SameLine();
			AlignRight(ContentWidth);
			UI::Toggle("##Toggle", v);
		}

		if (Tip && ImGui::IsItemHovered())
			ImGui::SetTooltip(Tip);

		ImGui::PopID();
	}

	void addHitbox(int bone) {
		for (int b : AimControl::HitboxList) {
			if (b == bone) return;
		}
		AimControl::HitboxList.push_back(bone);
	}

	void removeHitbox(int bone) {
		for (auto it = AimControl::HitboxList.begin(); it != AimControl::HitboxList.end(); ++it) {
			if (*it == bone) {
				AimControl::HitboxList.erase(it);
				return;
			}
		}
	}
	void PutSliderFloat(const char* string, float CursorX, float* v, const void* p_min, const void* p_max, const char* format, const char* Tip = NULL)
	{
		ImGui::PushID(string);
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + CursorX);
		ImGui::Text(string);
		ImGui::SameLine();
		ImGui::TextDisabled(format, *v);

		float SliderWidth = ImGui::GetColumnWidth() - ImGui::GetStyle().ItemSpacing.x - CursorX - 15;
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + CursorX);
		ImGui::SetNextItemWidth(SliderWidth);
		Gui.SliderScalarEx2("##Slider", ImGuiDataType_Float, v, p_min, p_max, "", ImGuiSliderFlags_None);
		ImGui::PopID();
	}
	void PutSliderInt(const char* string, float CursorX, int* v, const void* p_min, const void* p_max, const char* format, const char* Tip = NULL)
	{
		ImGui::PushID(string);
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + CursorX);
		ImGui::Text(string);
		ImGui::SameLine();
		ImGui::TextDisabled(format, *v);

		float SliderWidth = ImGui::GetColumnWidth() - ImGui::GetStyle().ItemSpacing.x - CursorX - 15;
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + CursorX);
		ImGui::SetNextItemWidth(SliderWidth);
		Gui.SliderScalarEx2("##Slider", ImGuiDataType_S32, v, p_min, p_max, "", ImGuiSliderFlags_None);
		ImGui::PopID();
	}
	// ########################################

	void DrawGui()
	{
		LoadImages();
		
		ImGui::NeverTraceDefaultStyle();

		static const float MinRounding = 0.f, MaxRouding = 30.f;
		static const float MinFovFactor = 0.f, MaxFovFactor = 1.f;

		ImGui::SetNextWindowPos({ (ImGui::GetIO().DisplaySize.x - MenuConfig::WCS.MainWinSize.x) / 2.0f, (ImGui::GetIO().DisplaySize.y - MenuConfig::WCS.MainWinSize.y) / 2.0f }, ImGuiCond_Once);
		ImGui::SetNextWindowSize(MenuConfig::WCS.MainWinSize);

		if (ImGui::Begin("NeverTrace", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar))
		{
			// Tabs
			ImGui::SetCursorPos(MenuConfig::WCS.LogoPos);
			ImGui::Image((void*)Logo, ImVec2(LogoW, LogoH));

			// Tabs
			auto& childPos = MenuConfig::WCS.ChildPos;
			auto& childSize = MenuConfig::WCS.ChildSize;

			static int activePage = 0;
			
			ImGui::SetCursorPos(MenuConfig::WCS.Button1Pos);
			UI::TabButton("Visuals", &activePage, 0, ImVec2(90, 35)); MenuConfig::WCS.MenuPage = activePage;
			ImGui::SameLine();
			UI::TabButton("Aimbot", &activePage, 1, ImVec2(90, 35)); MenuConfig::WCS.MenuPage = activePage;
			ImGui::SameLine();
			UI::TabButton("Misc", &activePage, 2, ImVec2(90, 35)); MenuConfig::WCS.MenuPage = activePage;
			ImGui::SameLine();
			UI::TabButton("Movement", &activePage, 3, ImVec2(90, 35)); MenuConfig::WCS.MenuPage = activePage;
			ImGui::SameLine();
			UI::TabButton("Settings", &activePage, 4, ImVec2(90, 35)); MenuConfig::WCS.MenuPage = activePage;

			ImGui::SetCursorPos(childPos);
			ImGui::BeginChild("Content", childSize, true);
			{
				if (MenuConfig::WCS.MenuPage == 1) // Aimbot
				{
					// Add Aimbot UI here if needed, or keep existing logic
				}
				if (MenuConfig::WCS.MenuPage == 0) // Visuals
				{
					ImGui::Columns(2, nullptr, false);
					ImGui::SetCursorPos(ImVec2(15.f, 24.f));
					UI::SectionHeader("ESP Visuals");
					ImGui::Dummy(ImVec2(0, 5));
					PutSwitch(Text::ESP::Enable.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ESPenabled);
					ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10.f);
					ImGui::TextDisabled(Text::ESP::HotKeyList.c_str());
					ImGui::SameLine();
					AlignRight(70.f);
					ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(12/255.f, 12/255.f, 16/255.f, 1.f));
					ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(18/255.f, 18/255.f, 22/255.f, 1.f));
					ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(22/255.f, 22/255.f, 28/255.f, 1.f));
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 1.f, 1.f, 1.f));
					// Centered ESP Hotkey
					ImGui::AlignTextToFramePadding();
					bool espBindClicked = ImGui::Button(Text::ESP::HotKey.c_str(), { 70.f, ImGui::GetFrameHeight() });
					ImVec2 espBtnMin = ImGui::GetItemRectMin();
					ImVec2 espBtnMax = ImGui::GetItemRectMax();
					ImGui::GetWindowDrawList()->AddRect(espBtnMin, espBtnMax, ImColor(50, 90, 180, 220), 6.f);
					ImGui::PopStyleColor(4);
					if (espBindClicked)
					{
						std::thread([&]() {
							KeyMgr::GetPressedKey(ESPConfig::HotKey, &Text::ESP::HotKey);
							}).detach();
					}

					if (ESPConfig::ESPenabled)
					{
						PutSwitch(Text::ESP::DeathMatchMode.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::DeathMatchMode);

						PutSwitch(Text::ESP::Box.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowBoxESP, true, "###BoxCol", reinterpret_cast<float*>(&ESPConfig::BoxColor));
						if (ESPConfig::ShowBoxESP)
						{
							PutSwitch(Text::ESP::Outline.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::OutLine);
                            ImGui::TextDisabled(Text::ESP::BoxType.c_str());
                            ImGui::SameLine();
                            AlignRight(160.f);
                            ImGui::SetNextItemWidth(160.f);
                            ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(1.f, 1.f, 1.f, 1.f));
                            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(1.f, 1.f, 1.f, 1.f));
                            ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(1.f, 1.f, 1.f, 1.f));
                            ImGui::Combo("###BoxType", &ESPConfig::BoxType, "Normal\0Corner\0");
                            ImGui::PopStyleColor(3);
                            static const float MinRounding = 0.f, MaxRouding = 30.f;
                            PutSliderFloat(Text::ESP::BoxRounding.c_str(), 10.f, &ESPConfig::BoxRounding, &MinRounding, &MaxRouding, "%.1f");
                        }
                        
                        PutSwitch(Text::ESP::FilledBox.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::FilledBox, true, "###FilledBoxCol", reinterpret_cast<float*>(&ESPConfig::FilledColor));
                        if (ESPConfig::FilledBox)
                            PutSwitch(Text::ESP::MultiColor.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::MultiColor, true, "###MultiCol", reinterpret_cast<float*>(&ESPConfig::FilledColor2));
						PutSwitch(Text::ESP::HeadBox.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowHeadBox, true, "###HeadBoxCol", reinterpret_cast<float*>(&ESPConfig::HeadBoxColor));
						PutSwitch(Text::ESP::Skeleton.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowBoneESP, true, "###BoneCol", reinterpret_cast<float*>(&ESPConfig::BoneColor));
						PutSwitch(Text::ESP::SnapLine.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowLineToEnemy, true, "###LineCol", reinterpret_cast<float*>(&ESPConfig::LineToEnemyColor));
						if (ESPConfig::ShowLineToEnemy) 
						{
							ImGui::TextDisabled(Text::ESP::LinePosList.c_str());
							ImGui::SameLine();
							AlignRight(160.f);
							ImGui::SetNextItemWidth(160.f);
							ImGui::Combo("###LinePos", &ESPConfig::LinePos, "Top\0Center\0Bottom\0");
						}
						PutSwitch(Text::ESP::EyeRay.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowEyeRay, true, "###LineCol", reinterpret_cast<float*>(&ESPConfig::EyeRayColor));
						PutSwitch(Text::ESP::OutOfFOVArrow.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowOutOfFOVArrow, true, "###OutFOVCol", reinterpret_cast<float*>(&ESPConfig::OutOfFOVArrowColor));
						if(ESPConfig::ShowOutOfFOVArrow)
							PutSliderFloat(Text::ESP::OutOfFOVRadius.c_str(), .5f, &ESPConfig::OutOfFOVRadiusFactor, &MinFovFactor, &MaxFovFactor, "%.1f");

						PutSwitch(Text::ESP::SoundEsp.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::EnemySound, true, "###EnemySoundCol", reinterpret_cast<float*>(&ESPConfig::EnemySoundColor));
						PutSwitch(Text::ESP::HealthBar.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowHealthBar);
						PutSwitch(Text::ESP::HealthNum.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowHealthNum);
						PutSwitch(Text::ESP::ShowArmorBar.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ArmorBar);
						PutSwitch(Text::ESP::ArmorNum.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowArmorNum);
						PutSwitch(Text::ESP::Weapon.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowWeaponESP);
						PutSwitch(Text::ESP::Ammo.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::AmmoBar);
                        PutSwitch(Text::ESP::Distance.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowDistance);
                        PutSwitch(Text::ESP::PlayerName.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowPlayerName);
                        PutSwitch(Text::ESP::ScopedESP.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowIsScoped);
                        PutSwitch(Text::ESP::IsDefusing.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowIsDefusing);
                        PutSwitch(Text::ESP::FlashedESP.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::ShowIsBlind);
                        PutSwitch(Text::ESP::FlashCheck.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::FlashCheck);
                        PutSwitch(Text::ESP::VisCheck.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::VisibleCheck, true, "###VisibleCol", reinterpret_cast<float*>(&ESPConfig::VisibleColor));
                        
                        ImGui::Separator();
                        UI::SectionHeader("ESP Performance");
						ImGui::Dummy(ImVec2(0, 5));
                        PutSwitch("Performance Mode", 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::EnablePerformanceMode);
                        static const int MinUpdate = 0, MaxUpdate = 200;
                        PutSliderInt("Update Interval (ms)", 10.f, &ESPConfig::UpdateIntervalMs, &MinUpdate, &MaxUpdate, "%d");
                        static const int MinMaxEnt = 0, MaxMaxEnt = 64;
                        PutSliderInt("Max Entities Per Frame", 10.f, &ESPConfig::MaxEntitiesPerFrame, &MinMaxEnt, &MaxMaxEnt, "%d");
                        static const int MinDist = 0, MaxDist = 500;
                        PutSliderInt("Max ESP Distance (m)", 10.f, &ESPConfig::MaxRenderDistanceESP, &MinDist, &MaxDist, "%d");
					}
					ImGui::NewLine();
					
					ImGui::NextColumn();
					ImGui::SetCursorPosY(24.f);
					UI::SectionHeader("Visual Preview");
					ImGui::Dummy(ImVec2(0, 5));
					// ESP::RenderPreview({ ImGui::GetColumnWidth(), ImGui::GetCursorPosY() }, { ImGui::GetCursorPosX() - ImGui::GetColumnWidth() * 0.65f, ImGui::GetCursorPosY() - ImGui::GetFrameHeight() });
					ESP::RenderPreview({ ImGui::GetColumnWidth(), ImGui::GetCursorPosY() });
					ImGui::Dummy({ 0.f, ImGui::GetFrameHeight() * 9 });

					UI::SectionHeader("External Radar");
					ImGui::Dummy(ImVec2(0, 5));
					static const float RadarPointSizeProportionMin = 0.2f, RadarPointSizeProportionMax = 2.f;
					static const float ProportionMin = 500.f, ProportionMax = 15000.f;
					static const float RadarRangeMin = 100.f, RadarRangeMax = 300.f;
					static const float AlphaMin = 0.f, AlphaMax = 1.f;
					PutSwitch(Text::Radar::Toggle.c_str(), 5.f, ImGui::GetFrameHeight() * 1.7, &RadarCFG::ShowRadar);
					if (RadarCFG::ShowRadar)
					{
						// PutSwitch(Text::Radar::CustomCheck.c_str(), 5.f, ImGui::GetFrameHeight() * 1.7, &RadarCFG::customRadar); // Removed as requested
						RadarCFG::customRadar = true; // Force custom radar (or false if user wanted native?)
                        // User said "remove Custom button", and "make radar unmovable".
                        // Logic in Cheats.cpp handles logic. Here we just hide the button.
						
						if (RadarCFG::customRadar)
						{
							PutSwitch(Text::Radar::CrossLine.c_str(), 5.f, ImGui::GetFrameHeight() * 1.7, &RadarCFG::ShowRadarCrossLine);
							PutSliderFloat(Text::Radar::AlphaSlider.c_str(), 5.f, &RadarCFG::RadarBgAlpha, &AlphaMin, &AlphaMax, "%.1f");
                            // Removed Size/Proportion/Range sliders as requested by user to lock them.
                            // Default values are used in Radar logic.
						}

						PutSwitch(Text::Radar::Border.c_str(), 5.f, ImGui::GetFrameHeight() * 1.7, &RadarCFG::ShowBorder, true, "###RadarBorderCol", reinterpret_cast<float*>(&RadarCFG::RadarBorderColor));
						PutSwitch(Text::Radar::LocalMarker.c_str(), 5.f, ImGui::GetFrameHeight() * 1.7, &RadarCFG::ShowLocal, true, "###RadarLocalCol", reinterpret_cast<float*>(&RadarCFG::LocalMarkerColor));
					}
					
					//ImGui::NewLine();
					//ImGui::GradientText("Crosshairs");
					//float DotMin = 1.f, DotMax = 50.f;
					//int LengthMin = 1, LengthMax = 100;
					//int GapMin = 1, GapMax = 50;
					//int ThickMin = 1, ThickMax = 20;
					//float CircleRmin = 1.f, CircleRmax = 50.f;
					//PutSwitch(Lang::CrosshairsText.Toggle, 5.f, ImGui::GetFrameHeight() * 1.7, &CrosshairsCFG::ShowCrossHair, true, "###CrosshairsCol", reinterpret_cast<float*>(&CrosshairsCFG::CrossHairColor));
					//if (CrosshairsCFG::ShowCrossHair)
					//{
					//	PutSwitch(Lang::CrosshairsText.Dot, 5.f, ImGui::GetFrameHeight() * 1.7, &CrosshairsCFG::drawDot);
					//	if (CrosshairsCFG::drawDot)
					//		PutSliderFloat(Lang::CrosshairsText.DotSizeSlider, 5.f, &CrosshairsCFG::DotSize, &DotMin, &DotMax, "%.f px");
					//	PutSwitch(Lang::CrosshairsText.Outline, 5.f, ImGui::GetFrameHeight() * 1.7, &CrosshairsCFG::drawOutLine);
					//	PutSwitch(Lang::CrosshairsText.Crossline, 5.f, ImGui::GetFrameHeight() * 1.7, &CrosshairsCFG::drawCrossline);
					//	if (CrosshairsCFG::drawCrossline)
					//	{
					//		PutSliderInt(Lang::CrosshairsText.hLengthSlider, 5.f, &CrosshairsCFG::HorizontalLength, &LengthMin, &LengthMax, "%d px");
					//		PutSliderInt(Lang::CrosshairsText.vLengthSilder, 5.f, &CrosshairsCFG::VerticalLength, &LengthMin, &LengthMax, "%d px");
					//		PutSliderInt(Lang::CrosshairsText.GapSlider, 5.f, &CrosshairsCFG::Gap, &GapMin, &GapMax, "%d px");
					//		PutSliderInt(Lang::CrosshairsText.ThicknessSlider, 5.f, &CrosshairsCFG::Thickness, &ThickMin, &ThickMax, "%d px");
					//	}
					//	PutSwitch(Lang::CrosshairsText.tStyle, 5.f, ImGui::GetFrameHeight() * 1.7, &CrosshairsCFG::tStyle);
					//	PutSwitch(Lang::CrosshairsText.Circle, 5.f, ImGui::GetFrameHeight() * 1.7, &CrosshairsCFG::drawCircle);
					//	if (CrosshairsCFG::drawCircle)
					//		PutSliderFloat(Lang::CrosshairsText.RadiusSlider, 5.f, &CrosshairsCFG::CircleRadius, &CircleRmin, &CircleRmax, "%.f px");
					//	PutSwitch(Lang::CrosshairsText.TargetCheck, 5.f, ImGui::GetFrameHeight() * 1.7, &MenuConfig::TargetingCrosshairs, true, "###CircleCol", reinterpret_cast<float*>(&CrosshairsCFG::TargetedColor));
					//	PutSwitch(Lang::CrosshairsText.TeamCheck, 5.f, ImGui::GetFrameHeight() * 1.7, &CrosshairsCFG::TeamCheck);
					//}
					
					//ImGui::Columns(1);
				}
				
				if (MenuConfig::WCS.MenuPage == 1)
				{
					ImGui::Columns(2, nullptr, false);
					ImGui::SetCursorPos(ImVec2(15.f, 24.f));
					UI::SectionHeader("Aimbot Settings");
					ImGui::Dummy(ImVec2(0, 5));

					static const float FovMin = 0.f, FovMax = 30.f, MinFovMax = 1.f;
					static const int BulletMin = 0, BulletMax = 5;
					static const float SmoothMin = 1.2f, SmoothMax = 10.f;
					static const int MinHumanize = 0;
					static const int MaxHumanize = 15;
					PutSwitch(Text::Aimbot::Enable.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &LegitBotConfig::AimBot);
					if (LegitBotConfig::AimBot)
					{

						ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10.f);
						ImGui::TextDisabled(Text::Aimbot::HotKeyList.c_str());
						ImGui::SameLine();
						AlignRight(70.f);
						ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(12/255.f, 12/255.f, 16/255.f, 1.f));
						ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(18/255.f, 18/255.f, 22/255.f, 1.f));
						ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(22/255.f, 22/255.f, 28/255.f, 1.f));
						ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 1.f, 1.f, 1.f));
						// Centered Aimbot Hotkey
						ImGui::AlignTextToFramePadding();
						bool aimBindClicked = ImGui::Button(Text::Aimbot::HotKey.c_str(), { 70.f, ImGui::GetFrameHeight() });
						ImVec2 aimBtnMin = ImGui::GetItemRectMin();
						ImVec2 aimBtnMax = ImGui::GetItemRectMax();
						ImGui::GetWindowDrawList()->AddRect(aimBtnMin, aimBtnMax, ImColor(50, 90, 180, 220), 6.f);
						ImGui::PopStyleColor(4);
						if (aimBindClicked)
						{
							std::thread([&]() {
								KeyMgr::GetPressedKey(AimControl::HotKey, &Text::Aimbot::HotKey);
								}).detach();
						}
						PutSliderInt(Text::Aimbot::BulletSlider.c_str(), 10.f, &AimControl::AimBullet, &BulletMin, &BulletMax, "%d", Text::Aimbot::StartBulletTip.c_str());
						PutSwitch(Text::Aimbot::Toggle.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &LegitBotConfig::AimToggleMode, false, NULL, NULL, "Vac Live Flags");
						PutSwitch(Text::Aimbot::DrawFov.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &ESPConfig::DrawFov, true, "###FOVcol", reinterpret_cast<float*>(&LegitBotConfig::FovCircleColor));
					PutSwitch(Text::Aimbot::VisCheck.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &LegitBotConfig::VisibleCheck, false, NULL, NULL, LegitBotConfig::VisibleCheck ? "Safe" : "Vac Live Flags");
                        PutSwitch(Text::Aimbot::IgnoreFlash.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &AimControl::IgnoreFlash, false, NULL, NULL, "Vac Live Flags");
                        PutSwitch(Text::Aimbot::ScopeOnly.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &AimControl::ScopeOnly);
                        

						PutSwitch(Text::Aimbot::HumanizeVar.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &AimControl::HumanizeVar, false, NULL, NULL, AimControl::HumanizeVar ? "Safe" : "Vac Live Flags");
						if(AimControl::HumanizeVar)
							PutSliderInt(Text::Aimbot::HumanizationStrength.c_str(), 10.f, &AimControl::HumanizationStrength, &MinHumanize, &MaxHumanize, "%d");

						PutSliderFloat(Text::Aimbot::FovSlider.c_str(), 10.f, &AimControl::AimFov, &AimControl::AimFovMin, &FovMax, "%.1f");
						PutSliderFloat(Text::Aimbot::FovMinSlider.c_str(), 10.f, &AimControl::AimFovMin, &FovMin, &MinFovMax, "%.2f");
						PutSliderFloat(Text::Aimbot::SmoothSlider.c_str(), 10.f, &AimControl::Smooth, &SmoothMin, &SmoothMax, "%.1f", Text::Aimbot::OnlyAutoTip.c_str());
						ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10.f);
						ImGui::TextDisabled(Text::Aimbot::BoneList.c_str());

						ImVec2 StartPos = ImGui::GetCursorScreenPos();
						ImGui::Image((void*)HitboxImage, ImVec2(hitboxW, hitboxH));
						if (ImGui::IsItemHovered()) {
							ImVec2 mousePos = ImGui::GetMousePos();
							ImVec2 relPos = { mousePos.x - StartPos.x, mousePos.y - StartPos.y };
							ImGui::SetTooltip("X: %.1f, Y: %.1f", relPos.x, relPos.y);
						}

						ImGui::GetWindowDrawList()->AddLine(ImVec2(StartPos.x + 85, StartPos.y + 20), ImVec2(StartPos.x + 130, StartPos.y + 20), ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)), 1.8f); // Head
						ImGui::SetCursorScreenPos(ImVec2(StartPos.x + 135, StartPos.y + 10)); 
						if (ImGui::Checkbox("###Head", &checkbox1))
						{
							if (checkbox1) {
								addHitbox(BONEINDEX::head);
							}
							else {
								removeHitbox(BONEINDEX::head);
							}
						}
						ImGui::GetWindowDrawList()->AddLine(ImVec2(StartPos.x + 85, StartPos.y + 40), ImVec2(StartPos.x + 40, StartPos.y + 40), ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)), 1.8f); // Neck
						ImGui::SetCursorScreenPos(ImVec2(StartPos.x + 15, StartPos.y + 30));
						if (ImGui::Checkbox("###Neck", &checkbox2))
						{
							if (checkbox2) {
								addHitbox(BONEINDEX::neck_0);
							}
							else {
								removeHitbox(BONEINDEX::neck_0);
							}
						}
						ImGui::GetWindowDrawList()->AddLine(ImVec2(StartPos.x + 85, StartPos.y + 70), ImVec2(StartPos.x + 130, StartPos.y + 70), ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)), 1.8f); // Chest
						ImGui::SetCursorScreenPos(ImVec2(StartPos.x + 135, StartPos.y + 60));
						if (ImGui::Checkbox("###Chest", &checkbox3))
						{
							if (checkbox3) {
								addHitbox(BONEINDEX::spine_1);
							}
							else {
								removeHitbox(BONEINDEX::spine_1);
							}
						}
						ImGui::GetWindowDrawList()->AddLine(ImVec2(StartPos.x + 85, StartPos.y + 105), ImVec2(StartPos.x + 40, StartPos.y + 105), ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)), 1.8f); // Stomach
						ImGui::SetCursorScreenPos(ImVec2(StartPos.x + 15, StartPos.y + 94));
						if (ImGui::Checkbox("###Stomache", &checkbox4))
						{
							if (checkbox4) {
								addHitbox(BONEINDEX::spine_2);
							}
							else {
								removeHitbox(BONEINDEX::spine_2);
							}
						}
						ImGui::GetWindowDrawList()->AddLine(ImVec2(StartPos.x + 85, StartPos.y + 140), ImVec2(StartPos.x + 130, StartPos.y + 140), ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)), 1.8f); // Pelvis
						ImGui::SetCursorScreenPos(ImVec2(StartPos.x + 135, StartPos.y + 129));
						if (ImGui::Checkbox("###Pelvis", &checkbox5))
						{
							if (checkbox5) {
								addHitbox(BONEINDEX::pelvis);
							}
							else {
								removeHitbox(BONEINDEX::pelvis);
							}
						}
						//ImGui::SetCursorScreenPos(ImVec2(StartPos.x, StartPos.y + hitboxH));
					}
					ImGui::NextColumn();
					ImGui::SetCursorPosY(24.f);
					UI::SectionHeader("Recoil Control System");
					ImGui::Dummy(ImVec2(0, 5));
					static const float recoilMin = 0.f, recoilMax = 2.f;
					static const int RCSBulletMin = 0, RCSBulletMax = 5;
					PutSwitch(Text::RCS::Toggle.c_str(), 5.f, ImGui::GetFrameHeight() * 1.7, &LegitBotConfig::RCS);
					if (LegitBotConfig::RCS)
					{
						PutSliderInt(Text::RCS::BulletSlider.c_str(), 5.f, &RCS::RCSBullet, &RCSBulletMin, &RCSBulletMax, "%d");
						PutSliderFloat(Text::RCS::Yaw.c_str(), 5.f, &RCS::RCSScale.x, &recoilMin, &recoilMax, "%.2f");
						PutSliderFloat(Text::RCS::Pitch.c_str(), 5.f, &RCS::RCSScale.y, &recoilMin, &recoilMax, "%.2f");
						float scalex = (2.22 - RCS::RCSScale.x) *.5f;
						float scaley = (2.12 - RCS::RCSScale.y) *.5f;//Simulate reasonable error values
						ImVec2 BulletPos = ImGui::GetCursorScreenPos();

						// Example Preview
						ImVec2 BulletPos0, BulletPos1, BulletPos2, BulletPos3, BulletPos4, BulletPos5, BulletPos6, BulletPos7, BulletPos8, BulletPos9, BulletPos10, BulletPos11, BulletPos12, BulletPos13, BulletPos14, BulletPos15;
						BulletPos.y += 123 * scaley;
						BulletPos0.x = BulletPos.x + 125; BulletPos0.y = BulletPos.y + 5;
						BulletPos1.x = BulletPos0.x - 3 * scalex; BulletPos1.y = BulletPos0.y - 5 * scaley;
						BulletPos2.x = BulletPos1.x + 2 * scalex; BulletPos2.y = BulletPos1.y - 10 * scaley;
						BulletPos3.x = BulletPos2.x + 4 * scalex; BulletPos3.y = BulletPos2.y - 11 * scaley;
						BulletPos4.x = BulletPos3.x - 3 * scalex; BulletPos4.y = BulletPos3.y - 31 * scaley;
						BulletPos5.x = BulletPos4.x - 1 * scalex; BulletPos5.y = BulletPos4.y - 20 * scaley;
						BulletPos6.x = BulletPos5.x - 2 * scalex; BulletPos6.y = BulletPos5.y - 17 * scaley;
						BulletPos7.x = BulletPos6.x - 15 * scalex; BulletPos7.y = BulletPos6.y - 9 * scaley;
						BulletPos8.x = BulletPos7.x + 7 * scalex; BulletPos8.y = BulletPos7.y - 8 * scaley;
						BulletPos9.x = BulletPos8.x + 33 * scalex; BulletPos9.y = BulletPos8.y + 2 * scaley;
						BulletPos10.x = BulletPos9.x + 1 * scalex; BulletPos10.y = BulletPos9.y - 16 * scaley;
						BulletPos11.x = BulletPos10.x - 9 * scalex; BulletPos11.y = BulletPos10.y + 20 * scaley;
						BulletPos12.x = BulletPos11.x - 3 * scalex; BulletPos12.y = BulletPos11.y - 9 * scaley;
						BulletPos13.x = BulletPos12.x + 15 * scalex; BulletPos13.y = BulletPos12.y - 5 * scaley;
						BulletPos14.x = BulletPos13.x + 10 * scalex; BulletPos14.y = BulletPos13.y - 4 * scaley;
						
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos0, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos1, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos2, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos3, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos4, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos5, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos6, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos7, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos8, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos9, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos10, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos11, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos12, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos13, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));
						ImGui::GetWindowDrawList()->AddCircleFilled(BulletPos14, 4.f, ImColor(ImGui::GetStyleColorVec4(ImGuiCol_Border)));

						ImGui::SetCursorScreenPos(ImVec2(BulletPos.x, BulletPos.y + 10));
					}

					ImGui::NewLine();
					UI::SectionHeader("Auto-Trigger");
					ImGui::Dummy(ImVec2(0, 5));
					static const int DelayMin = 20, DelayMax = 300;
					static const int DurationMin = 0, DurationMax = 1000;
                    static const int RandExtraMin = 0, RandExtraMax = 150;

					PutSwitch(Text::Trigger::Enable.c_str(), 5.f, ImGui::GetFrameHeight() * 1.7, &LegitBotConfig::TriggerBot);
					if (LegitBotConfig::TriggerBot)
					{
						if (!LegitBotConfig::TriggerAlways)
						{
							ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 5.f);
							ImGui::TextDisabled(Text::Trigger::HotKeyList.c_str());
							ImGui::SameLine();
							AlignRight(70.f);
							ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(12/255.f, 12/255.f, 16/255.f, 1.f));
							ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(18/255.f, 18/255.f, 22/255.f, 1.f));
							ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(22/255.f, 22/255.f, 28/255.f, 1.f));
							ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 1.f, 1.f, 1.f));
							// Centered Hotkey Button
							ImGui::AlignTextToFramePadding();
							bool trigBindClicked = ImGui::Button(Text::Trigger::HotKey.c_str(), {70.f, ImGui::GetFrameHeight()});
							ImVec2 trigBtnMin = ImGui::GetItemRectMin();
							ImVec2 trigBtnMax = ImGui::GetItemRectMax();
							ImGui::GetWindowDrawList()->AddRect(trigBtnMin, trigBtnMax, ImColor(50, 90, 180, 220), 6.f);
							ImGui::PopStyleColor(4);
							if (trigBindClicked)
							{
								std::thread([&]() {
									KeyMgr::GetPressedKey(TriggerBot::HotKey, &Text::Trigger::HotKey);
									}).detach();
							}
						}
						PutSwitch(Text::Trigger::Toggle.c_str(), 5.f, ImGui::GetFrameHeight() * 1.7, &LegitBotConfig::TriggerAlways, false, NULL, NULL, "Vac Live Flags");
						PutSwitch(Text::Trigger::ScopeOnly.c_str(), 5.f, ImGui::GetFrameHeight() * 1.7, &TriggerBot::ScopeOnly);
						PutSwitch("Head Only", 5.f, ImGui::GetFrameHeight() * 1.7, &TriggerBot::HeadOnly);
						PutSwitch("Disable When Flashed", 5.f, ImGui::GetFrameHeight() * 1.7, &TriggerBot::CheckFlash, false, NULL, NULL, TriggerBot::CheckFlash ? "Safe" : "Vac Live Flags");
						PutSwitch("Disable When Smoked", 5.f, ImGui::GetFrameHeight() * 1.7, &TriggerBot::CheckSmoke, false, NULL, NULL, TriggerBot::CheckSmoke ? "Safe" : "Vac Live Flags");
						PutSwitch(Text::Trigger::StopOnly.c_str(), 5.f, ImGui::GetFrameHeight() * 1.7, &TriggerBot::StopedOnly);
						PutSwitch(Text::Trigger::TTDtimeout.c_str(), 5.f, ImGui::GetFrameHeight() * 1.7, &TriggerBot::TTDtimeout, false, NULL, NULL, Text::Aimbot::OnTip.c_str());
						PutSliderInt(Text::Trigger::DelaySlider.c_str(), 5.f, &TriggerBot::TriggerDelay, &DelayMin, &DelayMax, "%d ms", Text::Trigger::DelayTip.c_str());
                        PutSliderInt("Random Extra (ms)", 5.f, &TriggerBot::RandomDelayExtraMs, &RandExtraMin, &RandExtraMax, "%d ms");
						PutSliderInt(Text::Trigger::FakeShotSlider.c_str(), 5.f, &TriggerBot::ShotDuration, &DurationMin, &DurationMax, "%d ms");
					}

                    ImGui::NewLine();
                    LegitBotConfig::RageMode = false;
                    LegitBotConfig::SilentAim = false;
                    LegitBotConfig::NoSpread = false;
                    LegitBotConfig::AutoStop = false;
                    LegitBotConfig::NoRecoil = false;

					ImGui::Columns(1);
				}

				if (MenuConfig::WCS.MenuPage == 2)
				{
					static const int FovMin = 60, FovMax = 140;
					static const int NightMin = 0, NightMax = 150;
					static const float FlashMin = 0.f, FlashMax = 255.f;
					ImGui::Columns(2, nullptr, false);
					ImGui::SetCursorPos(ImVec2(15.f, 24.f));
					UI::SectionHeader("Miscellaneous Features");
					ImGui::Dummy(ImVec2(0, 5));
					PutSwitch(Text::Misc::bmbTimer.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &MiscCFG::bmbTimer, true, "###bmbTimerCol", reinterpret_cast<float*>(&MiscCFG::BombTimerCol));
					PutSwitch(Text::Misc::SpecList.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &MiscCFG::SpecList);
					PutSwitch(Text::Misc::Watermark.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &MiscCFG::WaterMark);
					PutSwitch(Text::Misc::HeadshotLine.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &MiscCFG::ShowHeadShootLine);
					ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10.f);
					ImGui::TextDisabled(Text::Misc::HitSound.c_str());
					ImGui::SameLine();
					AlignRight(160.f);
					ImGui::SetNextItemWidth(160.f);
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 1.f, 1.f, 1.f));
					ImGui::Combo("###HitSounds", &MiscCFG::HitSound, "None\0Neverlose\0Skeet\0");
					ImGui::PopStyleColor(1);
					PutSwitch(Text::Misc::HitMerker.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &MiscCFG::HitMarker);
					PutSwitch(Text::Misc::SniperCrosshair.c_str(), 10.f, ImGui::GetFrameHeight() * 1.7, &MiscCFG::SniperCrosshair, true, "###sniperCrosshair", reinterpret_cast<float*>(&MiscCFG::SniperCrosshairColor));
					PutSwitch("Auto Accept", 10.f, ImGui::GetFrameHeight() * 1.7, &MiscCFG::AutoAccept);
                    PutSwitch("Knife bot", 10.f, ImGui::GetFrameHeight() * 1.7, &MiscCFG::AutoKnife);
                    PutSwitch("Zeus bot", 10.f, ImGui::GetFrameHeight() * 1.7, &MiscCFG::AutoZeus);
                    PutSwitch("Anti-afk", 10.f, ImGui::GetFrameHeight() * 1.7, &MiscCFG::AntiAFKKick);


					ImGui::Columns(1);
				}

				if (MenuConfig::WCS.MenuPage == 4)
				{
					ConfigMenu::RenderCFGmenu();
				}

				if (MenuConfig::WCS.MenuPage == 3)
				{
					ImGui::Columns(2, nullptr, false);
					ImGui::SetCursorPos(ImVec2(15.f, 24.f));
					UI::SectionHeader("Core Movement");
					ImGui::Dummy(ImVec2(0, 5));

                    // Bunny Hop Section
					PutSwitch("Bunny Hop", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::BunnyHop);
					if (MovementCFG::BunnyHop)
					{
                        PutSwitch("BHop Auto Strafe", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::BHopAutoStrafe);
                        PutSwitch("Perfect Jump", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::BHopPerfectJump);
                        PutSwitch("Random Delay", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::BHopRandomDelay);
                        
                        static int MinDelayMin = 0, MinDelayMax = 50;
                        PutSliderInt("Min Delay", 10.f, &MovementCFG::BHopMinDelay, &MinDelayMin, &MinDelayMax, "%d");
                        
                        static int MaxDelayMin = 0, MaxDelayMax = 50;
                        PutSliderInt("Max Delay", 10.f, &MovementCFG::BHopMaxDelay, &MaxDelayMin, &MaxDelayMax, "%d");

						static int ChanceMin = 0, ChanceMax = 100;
						PutSliderInt("Hit Chance", 10.f, &MovementCFG::BHopHitChance, &ChanceMin, &ChanceMax, "%d%%");
					}

                    // Auto Strafe Section
					PutSwitch("Auto Strafe", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::AutoStrafe);
                    if (MovementCFG::AutoStrafe)
                    {
                        PutSwitch("Smooth", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::StrafeSmooth);
                        if (MovementCFG::StrafeSmooth) {
                            static float SmoothMin = 0.0f, SmoothMax = 1.0f;
                            PutSliderFloat("Smooth Factor", 10.f, &MovementCFG::StrafeSmoothFactor, &SmoothMin, &SmoothMax, "%.2f");
                        }
                        PutSwitch("Recoil Compensation", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::StrafeRecoilCompensation);
                        PutSwitch("Only In Air", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::StrafeOnlyInAir);
                        PutSwitch("Silent", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::StrafeSilent);
                        
                        static float AngleMin = 0.0f, AngleMax = 180.0f;
                        PutSliderFloat("Max Angle", 10.f, &MovementCFG::StrafeMaxAngle, &AngleMin, &AngleMax, "%.1f");
                    }

                    ImGui::NextColumn();
                    ImGui::SetCursorPosY(24.f);
                    UI::SectionHeader("Advanced Techniques");
					ImGui::Dummy(ImVec2(0, 5));

                    // Jump Features
                    PutSwitch("Edge Jump", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::EdgeJumpEnabled);
                    if (MovementCFG::EdgeJumpEnabled) {
                        static float EdgeDistMin = 0.0f, EdgeDistMax = 50.0f;
                        PutSliderFloat("Edge Dist", 10.f, &MovementCFG::EdgeJumpDistance, &EdgeDistMin, &EdgeDistMax, "%.1f");
                        PutSwitch("Duck In Air", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::EdgeJumpDuckInAir);
                    }

                    PutSwitch("Long Jump", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::LongJumpEnabled);
                    if (MovementCFG::LongJumpEnabled) {
                        PutSwitch("Auto Duck", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::LongJumpAutoDuck);
                        static int DuckDelayMin = 0, DuckDelayMax = 500;
                        PutSliderInt("Duck Delay", 10.f, &MovementCFG::LongJumpDuckDelay, &DuckDelayMin, &DuckDelayMax, "%d ms");
                    }

                    PutSwitch("Mini Jump", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::MiniJumpEnabled);
                    if (MovementCFG::MiniJumpEnabled) {
                        static int HoldTimeMin = 0, HoldTimeMax = 200;
                        PutSliderInt("Hold Time", 10.f, &MovementCFG::MiniJumpHoldTime, &HoldTimeMin, &HoldTimeMax, "%d ms");
                    }

                    PutSwitch("Jump Bug", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::JumpBugEnabled);
                    if (MovementCFG::JumpBugEnabled) {
                         PutSwitch("Auto Detect", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::JumpBugAutoDetect);
                         static float HeightMin = 0.0f, HeightMax = 200.0f;
                         PutSliderFloat("Trigger Height", 10.f, &MovementCFG::JumpBugTriggerHeight, &HeightMin, &HeightMax, "%.1f");
                    }
                    
                    PutSwitch("Radar Jump", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::RadarJumpEnabled);
                    if (MovementCFG::RadarJumpEnabled) {
                         static float RadarDistMin = 0.0f, RadarDistMax = 2000.0f;
                         PutSliderFloat("Distance", 10.f, &MovementCFG::RadarJumpDistance, &RadarDistMin, &RadarDistMax, "%.1f");
                    }

                    ImGui::Separator();
                    UI::SectionHeader("Movement Assistants");
					ImGui::Dummy(ImVec2(0, 5));

					PutSwitch("Fast Stop", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::FastStop);
                    if (MovementCFG::FastStop) {
                        static float StopThreshMin = 0.0f, StopThreshMax = 100.0f;
                        PutSliderFloat("Threshold", 10.f, &MovementCFG::FastStopThreshold, &StopThreshMin, &StopThreshMax, "%.1f");
                    }

                    PutSwitch("Slide Walk", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::SlideWalkEnabled);
                    if (MovementCFG::SlideWalkEnabled) {
                        PutSwitch("Automatic", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::SlideWalkAutomatic);
                    }

                    PutSwitch("Pre-Speed", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::PreSpeedEnabled);
                    if (MovementCFG::PreSpeedEnabled) {
                         static float SpeedMultMin = 1.0f, SpeedMultMax = 2.0f;
                         PutSliderFloat("Multiplier", 10.f, &MovementCFG::PreSpeedMultiplier, &SpeedMultMin, &SpeedMultMax, "%.2f");
                    }

					PutSwitch("Snap Tap", 10.f, ImGui::GetFrameHeight() * 1.7, &MovementCFG::SnapTap);

					ImGui::Columns(1);
				}

				ImGui::NewLine();
			} ImGui::EndChild();
		} ImGui::End();

		LoadDefaultConfig();
	}
}
