#include "ConfigMenu.h"
#include "../Core/Config.h"
#include "ConfigSaver.h"
#include "../Features/TriggerBot.h"
#include "../Features/Aimbot.h"
#include <filesystem>
#include <string>
#include "../Resources/Language.h"
#include "../Features/RCS.h"
#include "../Helpers/KeyManager.h"
#include "../Core/UI_Widgets.h"
#include "../Core/Init.h"
#include "../Features/Misc.h"

namespace ConfigMenu {
	
	void RenderCFGmenu()
	{
		static char configNameBuffer[128] = "NewConfig";
		static int selectedConfig = -1;

		const std::string configDir = MenuConfig::path;
		static std::vector<std::string> configFiles;
		
		configFiles.clear();
		for (const auto& entry : std::filesystem::directory_iterator(configDir))
		{
			if (entry.is_regular_file() && entry.path().extension() == ".cfg")
			{
				configFiles.push_back(entry.path().filename().string());
			}
		}

		ImGui::SetCursorPos(ImVec2(15.f, 24.f));
		ImGui::Dummy(ImVec2(0, 10));

		// Centered Content
		float windowWidth = ImGui::GetContentRegionAvail().x;
		float panelWidth = windowWidth * 0.85f;
		ImGui::SetCursorPosX((windowWidth - panelWidth) * 0.5f);

		ImGui::BeginChild("ConfigPanel", ImVec2(panelWidth, 420), true, ImGuiWindowFlags_NoScrollbar);
		{
			ImGui::Columns(2, "SettingsCols", false);
			ImGui::SetColumnWidth(0, panelWidth * 0.6f);

			// --- Left Column: Preset Management ---
			UI::SectionHeader("Presets");
			ImGui::Dummy(ImVec2(0, 5));

			// Custom Styled List
			if (ImGui::BeginChild("ConfigList", ImVec2(ImGui::GetColumnWidth() - 20, 200), true))
			{
				for (int i = 0; i < configFiles.size(); i++)
				{
					bool isSelected = (selectedConfig == i);
					ImGui::PushID(i);
					if (UI::Button(configFiles[i].c_str(), ImVec2(ImGui::GetContentRegionAvail().x, 32))) selectedConfig = i;
					if (isSelected) {
						ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
						ImGui::GetWindowDrawList()->AddRect(min, max, UI::Palette::Accent, 6.0f, 0, 1.5f);
					}
					ImGui::PopID(); ImGui::Dummy(ImVec2(0, 2));
				}
				ImGui::EndChild();
			}

			ImGui::Dummy(ImVec2(0, 8));
			if (UI::Button("Load", ImVec2(65, 28)) && selectedConfig >= 0) MyConfigSaver::LoadConfig(configFiles[selectedConfig]);
			ImGui::SameLine();
			if (UI::Button("Save", ImVec2(65, 28)) && selectedConfig >= 0) MyConfigSaver::SaveConfig(configFiles[selectedConfig]);
			ImGui::SameLine();
			if (UI::Button("Del", ImVec2(65, 28)) && selectedConfig >= 0) ImGui::OpenPopup("DeleteConfirm");

			ImGui::Dummy(ImVec2(0, 8));
			ImGui::SetNextItemWidth(ImGui::GetColumnWidth() - 90);
			ImGui::InputText("##NewName", configNameBuffer, 128);
			ImGui::SameLine();
			if (UI::Button("Create", ImVec2(70, 26))) {
				std::string name = configNameBuffer;
				if (!name.empty()) MyConfigSaver::SaveConfig(name + ".cfg");
			}

			// --- Right Column: Global Settings ---
			ImGui::NextColumn();
			UI::SectionHeader("Global");
			ImGui::Dummy(ImVec2(0, 5));

			ImGui::TextDisabled("Menu Key");
			ImGui::SameLine();
			if (UI::Button(Text::Misc::HotKey.c_str(), ImVec2(80, 24))) {
				std::thread([&]() { KeyMgr::GetPressedKey(MenuConfig::HotKey, &Text::Misc::HotKey); }).detach();
			}

			UI::Toggle("Anti-Record", &MenuConfig::BypassOBS);
			UI::Toggle("Work in Spec", &MenuConfig::WorkInSpec);
			UI::Toggle("Team Check", &MenuConfig::TeamCheck);

			ImGui::Dummy(ImVec2(0, 20));
			UI::SectionHeader("Danger Zone");
			ImGui::Dummy(ImVec2(0, 10));

			// Premium Exit Button (Red Theme)
			{
				ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.8f, 0.2f, 0.2f, 0.5f));
				if (UI::Button("Close Cheat", ImVec2(ImGui::GetContentRegionAvail().x - 10, 32))) Init::Client::Exit();
				
				ImVec2 bMin = ImGui::GetItemRectMin(), bMax = ImGui::GetItemRectMax();
				if (ImGui::IsItemHovered()) 
					ImGui::GetWindowDrawList()->AddRect(bMin, bMax, ImColor(220, 50, 50, 200), 6.0f, 0, 2.0f);
				
				ImGui::PopStyleColor();
			}

			ImGui::Dummy(ImVec2(0, 8));

			// Premium Clear Button (Orange Theme)
			{
				ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.9f, 0.5f, 0.1f, 0.5f));
				if (UI::Button("Clear & Full Exit", ImVec2(ImGui::GetContentRegionAvail().x - 10, 32))) {
					Misc::UnloadDriver();
					Misc::CleanTraces();
					Init::Client::Exit();
				}
				
				ImVec2 bMin = ImGui::GetItemRectMin(), bMax = ImGui::GetItemRectMax();
				if (ImGui::IsItemHovered()) 
					ImGui::GetWindowDrawList()->AddRect(bMin, bMax, ImColor(240, 140, 40, 200), 6.0f, 0, 2.0f);
				
				ImGui::PopStyleColor();
			}

			ImGui::Columns(1);

			if (ImGui::BeginPopupModal("DeleteConfirm", NULL, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar))
			{
				ImGui::Text("Delete this config permanently?");
				ImGui::Dummy(ImVec2(0, 10));
				if (UI::Button("Cancel", ImVec2(80, 25))) ImGui::CloseCurrentPopup();
				ImGui::SameLine();
				if (UI::Button("Confirm", ImVec2(80, 25))) {
					std::string fullPath = configDir + "\\" + configFiles[selectedConfig];
					std::remove(fullPath.c_str());
					selectedConfig = -1;
					ImGui::CloseCurrentPopup();
				}
				ImGui::EndPopup();
			}
		}
		ImGui::EndChild();
	}

	void ResetToDefault() {
		TriggerBot::HeadOnly = false;
		TriggerBot::CheckFlash = true;
		TriggerBot::CheckSmoke = true;
		TriggerBot::RandomDelayExtraMs = 0;
		TriggerBot::StopedOnly = false;
		TriggerBot::ScopeOnly = true;
		AimControl::IgnoreFlash = false;
		AimControl::HumanizeVar = true;
		AimControl::HumanizationStrength = 15;

		ESPConfig::ArmorBar = false;
		ESPConfig::ShowArmorNum = false;
		ESPConfig::ShowIsScoped = true;
		ESPConfig::ShowIsBlind = false;
		ESPConfig::FlashCheck = false;
		ESPConfig::AmmoBar = false;
		ESPConfig::OutLine = true;
		ESPConfig::ShowHealthNum = false;
		ESPConfig::FilledColor = ImColor(59, 71, 148, 128);
		ESPConfig::FilledColor2 = ImColor(59, 71, 148, 128);
		ESPConfig::MultiColor = false;
		ESPConfig::BoxFilledVisColor = ImColor(0, 98, 98, 128);
		ESPConfig::FilledVisBox = false;

		MiscCFG::SpecList = false;
		MiscCFG::BombTimerCol = ImColor(131, 137, 150, 255);
		MiscCFG::bmbTimer = true;
		MovementCFG::FastStop = false;
		MovementCFG::FastStopDelay = 100;

		ESPConfig::VisibleColor = ImColor(59, 71, 148, 180);
		ESPConfig::VisibleCheck = false;

		MenuConfig::WindowStyle = 0;
		ESPConfig::ShowPreview = true;
		ESPConfig::ShowHeadBox = true;
		ESPConfig::HeadBoxColor = ImColor(131, 137, 150, 180);

		ESPConfig::ShowDistance = false;
		ESPConfig::ShowBoneESP = true;
		ESPConfig::HotKey = VK_F6;
		ESPConfig::ShowBoxESP = true;
		ESPConfig::ShowHealthBar = true;
		ESPConfig::ShowWeaponESP = true;
		ESPConfig::ShowEyeRay = false;
		ESPConfig::ShowPlayerName = true;
		ESPConfig::BoxRounding = 15.0f; // Increased for softer look
		ESPConfig::OutOfFOVRadiusFactor = 0.45f;
		ESPConfig::ShowOutOfFOVArrow = false;
		ESPConfig::OutOfFOVArrowColor = ImColor(59, 71, 148, 128);

		LegitBotConfig::AimBot = true;
		LegitBotConfig::AimToggleMode = false;
		LegitBotConfig::AimPosition = 0;
        LegitBotConfig::AimPositionIndex = head;
		LegitBotConfig::HitboxUpdated = false;

		ESPConfig::BoxType = 0;
		ESPConfig::BoneColor = ImColor(131, 137, 150, 180);
		ESPConfig::BoxColor = ImColor(59, 71, 148, 180);
		ESPConfig::EyeRayColor = ImVec4(0, 98, 98, 255);

		MenuConfig::ShowMenu = true;
		MenuConfig::WorkInSpec = true;

		RadarCFG::ShowRadar = false;
		RadarCFG::RadarRange = 125;
		RadarCFG::ShowRadarCrossLine = false;
		RadarCFG::RadarCrossLineColor = ImColor(131, 137, 150, 180);
		RadarCFG::RadarType = 2;
		RadarCFG::RadarPointSizeProportion = 1.f;
		RadarCFG::RadarBgAlpha = 0.1f;
		RadarCFG::Proportion = 2700.f;

		LegitBotConfig::TriggerBot = true;
		LegitBotConfig::TriggerAlways = false;
		TriggerBot::HotKey = 6;
		TriggerBot::TTDtimeout = false;
		Text::Trigger::HotKey = KeyMgr::GetKeyName(TriggerBot::HotKey);

		MenuConfig::TeamCheck = true;
		MenuConfig::BypassOBS = false;
		LegitBotConfig::VisibleCheck = true;

		MiscCFG::ShowHeadShootLine = false;
		MiscCFG::HeadShootLineColor = ImColor(131, 137, 150, 200);

		MiscCFG::AutoAccept = false;

		ESPConfig::EnemySound = false;
		ESPConfig::EnemySoundColor = ImColor(255, 255, 255, 255);

        MiscCFG::AutoKnife = false;
        MiscCFG::AutoKnifeDistance = 70.0f;
        MiscCFG::AutoZeus = false;
        MiscCFG::AutoZeusDistance = 130.0f;

        MiscCFG::AntiAFKKick = false;

		AimControl::HotKey = 1;
		Text::Aimbot::HotKey = KeyMgr::GetKeyName(AimControl::HotKey);
		AimControl::AimFov = 10;
		AimControl::AimFovMin = 0.4f;
		AimControl::Smooth = 2.5f;

		ESPConfig::ShowLineToEnemy = false;
		LegitBotConfig::FovLineSize = 60.0f;
		TriggerBot::TriggerDelay = 20;
		TriggerBot::ShotDuration = 400;

		RCS::RCSBullet = 1;
		LegitBotConfig::RCS = true;

		RCS::RCSScale = ImVec2(1.4f, 1.4f);
		AimControl::onlyAuto = false;
		AimControl::ScopeOnly = true;
		AimControl::AimBullet = 1;

		LegitBotConfig::FovLineColor = ImVec4(0, 98, 98, 220);
		ESPConfig::LineToEnemyColor = ImVec4(59, 71, 148, 180);

		//CrosshairsCFG::ShowCrossHair = false;
		//CrosshairsCFG::CrossHairColor = ImColor(0, 255, 0, 255);
		//CrosshairsCFG::CrossHairSize = 75;
		//CrosshairsCFG::drawDot = true;
		//CrosshairsCFG::tStyle = false;
		//CrosshairsCFG::HorizontalLength = 6;
		//CrosshairsCFG::VerticalLength = 6;
		//CrosshairsCFG::drawOutLine = true;
		//CrosshairsCFG::Gap = 8;
		//CrosshairsCFG::drawCrossline = true;
		//CrosshairsCFG::drawCircle = false;
		//CrosshairsCFG::TargetingCrosshairs = false;
		//CrosshairsCFG::TargetedColor = ImColor(255, 0, 0, 255);
		//CrosshairsCFG::CircleRadius = 3.f;
		//CrosshairsCFG::DynamicGap = false;
		//CrosshairsCFG::DotSize = 1.0f;
		//CrosshairsCFG::Thickness = 1;
		//CrosshairsCFG::TeamCheck = true;

		MiscCFG::WaterMark = true;
		MovementCFG::BunnyHop = false;
		MiscCFG::HitSound = 0;
		MiscCFG::HitMarker = false;
		MiscCFG::SniperCrosshair = true;
		MiscCFG::SniperCrosshairColor = ImColor(32, 178, 170, 255);

		ESPConfig::ESPenabled = true;
		ESPConfig::DrawFov = false;
        ESPConfig::EnablePerformanceMode = false;
        ESPConfig::UpdateIntervalMs = 1;
        ESPConfig::MaxEntitiesPerFrame = 0;
        ESPConfig::MaxRenderDistanceESP = 0;

		LegitBotConfig::FovCircleColor = ImColor(131, 137, 150, 180);

		MenuConfig::MarkWinPos = ImVec2(ImGui::GetIO().DisplaySize.x - 300.0f, 100.f);
		MenuConfig::RadarWinPos = ImVec2(25.f, 25.f);
		MenuConfig::SpecWinPos = ImVec2(10.0f, ImGui::GetIO().DisplaySize.y / 2 - 200);
		MenuConfig::BombWinPos = ImVec2((ImGui::GetIO().DisplaySize.x - 200.0f) / 2.0f, 80.0f);

		MenuConfig::MarkWinChengePos = true;
		MenuConfig::BombWinChengePos = true;
		MenuConfig::RadarWinChengePos = true;
		MenuConfig::SpecWinChengePos = true;

		MenuConfig::HotKey = VK_END;

	}
}