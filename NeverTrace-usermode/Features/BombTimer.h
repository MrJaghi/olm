#pragma once
#include <chrono>
#include <iostream>
#include <utility>
#include <sstream>
#include <ctime>
#include <string>
#include "..\Game\Entity.h"
#include "..\Core\Config.h"

; // Defensive semicolon to catch unclosed declarations from headers
namespace BombTimer
{
	bool isPlanted = false;
	std::time_t plantTime;

	uint64_t currentTimeMillis() {
		using namespace std::chrono;
		return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
	}

	int getBombSite(bool Planted)
	{
		if (Planted)
		{
			int site;
			uintptr_t cPlantedC4;
			if (!memoryManager.ReadMemory<uintptr_t>(gGame.GetClientDLLAddress() + Offset.PlantedC4, cPlantedC4))
				return 0;
			if (!memoryManager.ReadMemory<uintptr_t>(cPlantedC4, cPlantedC4))
				return 0;
			if (!memoryManager.ReadMemory<int>(cPlantedC4 + Offset.C4.m_nBombSite, site))
				return 0;

			return site;
		}
		else
			return 0;
		
	}

	static float panelAlpha = 0.0f;
	static float defuseAlpha = 0.0f;

	void RenderWindow(int inGame)
	{
		if ((!MiscCFG::bmbTimer))
		{
			panelAlpha = 0.0f;
			defuseAlpha = 0.0f;
			return;
		}

		uintptr_t bomb = 0;
		bool isBombPlantedBool = false;
		bool IsBeingDefused = false;
		float DefuseTime = 0.f;
		
		auto plantedAddress = gGame.GetClientDLLAddress() + Offset.PlantedC4;
		uintptr_t cPlantedC4 = 0;
		
		// Read actual bomb planted status from offset
		memoryManager.ReadMemory(plantedAddress - 0x8, isBombPlantedBool);

		// Read bomb object pointer (needs double indirection in CS2)
		if (memoryManager.ReadMemory(plantedAddress, cPlantedC4) && cPlantedC4 != 0) {
			memoryManager.ReadMemory(cPlantedC4, bomb);
		}
		
		auto time = currentTimeMillis();

		// Handle plant state and round reset
		if (isBombPlantedBool && !isPlanted && (plantTime == NULL || time - plantTime > 60000))
		{
			isPlanted = true;
			plantTime = time;
		}
		else if (!isBombPlantedBool && isPlanted)
		{
			isPlanted = false;
			plantTime = 0;
		}

		if (isPlanted && bomb != 0) {
			memoryManager.ReadMemory(bomb + Offset.C4.m_bBeingDefused, IsBeingDefused);
			memoryManager.ReadMemory(bomb + Offset.C4.m_flDefuseCountDown, DefuseTime);
		}

		// Force hide if not planted or pointer is null (round reset)
		if (!isPlanted || bomb == 0 || (inGame == 0 && !MenuConfig::ShowMenu))
		{
			isPlanted = false;
			panelAlpha = 0.0f;
			defuseAlpha = 0.0f;
			return;
		}

		// Fade-in animation for main panel
		if (panelAlpha < 1.0f) {
			panelAlpha += ImGui::GetIO().DeltaTime * 2.0f; // 0.5s fade in
			if (panelAlpha > 1.0f) panelAlpha = 1.0f;
		}

		float remaining = (40000 - (int64_t)time + plantTime) / (float)1000;

		static float currentDefuseHeight = 0.0f;
		float targetDefuseHeight = (IsBeingDefused && remaining >= 0) ? 65.0f : 0.0f;
		float lerpSpeed = ImGui::GetIO().DeltaTime * 6.0f;
		currentDefuseHeight = currentDefuseHeight + (targetDefuseHeight - currentDefuseHeight) * lerpSpeed;

		static float windowWidth = 200.0f;
		ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar;
		ImGui::SetNextWindowPos(MenuConfig::BombWinPos, ImGuiCond_Once);
		ImGui::SetNextWindowSize({ windowWidth, 75.0f + currentDefuseHeight }, ImGuiCond_Always);

		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 15.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_Alpha, panelAlpha);
		ImGui::Begin("Bomb Timer", nullptr, flags);

		if (MenuConfig::BombWinChengePos)
		{
			ImGui::SetWindowPos("Bomb Timer", MenuConfig::BombWinPos);
			MenuConfig::BombWinChengePos = false;
		}

		float startPosX = ((ImGui::GetWindowSize().x - 180) * 0.5f) + 3;
		ImGui::SetCursorPosX(startPosX);
		float barLength = remaining <= 0.0f ? 0.0f : remaining >= 40 ? 1.0f : (remaining / 40.0f);
		
		ImColor color = MiscCFG::BombTimerCol;
		if (isPlanted && remaining >= 0)
		{
			if (IsBeingDefused && remaining >= 5)
			{
				color = ImColor(32, 178, 170);
			}	
			else if (remaining <= 10)
			{
				color = ImColor(160, 48, 73);
			}

			std::ostringstream ss;
			ss.precision(3);
			ss << "Bomb on " << (!getBombSite(true) ? "A" : "B") << ": " << std::fixed << std::round(remaining * 1000.0) / 1000.0 << " s";
			Gui.MyText(std::move(ss).str().c_str(), true);
		}
		
		Gui.MyProgressBar(barLength, { 180, 15 }, "", color);

		// Defuse Panel Logic

		if (IsBeingDefused && remaining >= 0)
		{
			// Fade-in for defuse info
			if (defuseAlpha < 1.0f) {
				defuseAlpha += ImGui::GetIO().DeltaTime * 2.0f; 
				if (defuseAlpha > 1.0f) defuseAlpha = 1.0f;
			}
		}
		else
		{
			defuseAlpha -= ImGui::GetIO().DeltaTime * 4.0f; // Fade out
			if (defuseAlpha < 0.0f) defuseAlpha = 0.0f;
		}

		if (currentDefuseHeight > 1.0f)
		{
			ImGui::PushStyleVar(ImGuiStyleVar_Alpha, defuseAlpha * panelAlpha);
			
			// Use a dummy to reserve space for the expanding height
			ImGui::Dummy(ImVec2(0, currentDefuseHeight));
			
			// Draw the content on top of the dummy area
			ImVec2 contentPos = ImGui::GetCursorPos();
			ImGui::SetCursorPosY(contentPos.y - currentDefuseHeight);
			
			float defuseRemaining = 0.0f;
			DWORD64 globalVars = 0;
			if (memoryManager.ReadMemory<DWORD64>(gGame.GetClientDLLAddress() + Offset.GlobalVars, globalVars) && globalVars)
			{
				globalvars gv{ globalVars };
				if (gv.GetcurrentTime() && gv.g_fCurrentTime > 0.0f)
				{
					float defuseEndTime = 0.0f;
					if (memoryManager.ReadMemory<float>(bomb + Offset.C4.m_flDefuseCountDown, defuseEndTime) && defuseEndTime > 0.0f)
					{
						defuseRemaining = defuseEndTime - gv.g_fCurrentTime;
						if (defuseRemaining < 0.0f || defuseRemaining > 10.0f) defuseRemaining = 0.0f;
					}
				}
			}

			ImColor defuseCol = ImColor(32, 178, 170, 255); 
			ImGui::Separator();
			ImGui::Spacing();

			ImGui::TextColored(defuseCol, "Defusing...");
			ImGui::SameLine(ImGui::GetWindowWidth() - 60);
			ImGui::Text("%.3f s", defuseRemaining);

			float defuseMaxTime = 10.0f; 
			float progress = (defuseMaxTime - defuseRemaining) / defuseMaxTime;
			if (progress < 0.0f) progress = 0.0f;
			if (progress > 1.0f) progress = 1.0f;

			ImGui::PushStyleColor(ImGuiCol_PlotHistogram, (ImVec4)defuseCol);
			ImGui::ProgressBar(progress, ImVec2(-1, 8), "");
			ImGui::PopStyleColor();
			
			ImGui::PopStyleVar();
		}

		if (isPlanted && (remaining < -1.0f))
		{
			isPlanted = false;
		}

		MenuConfig::BombWinPos = ImGui::GetWindowPos();
		ImGui::End();
		ImGui::PopStyleVar(2);
	}
}