#include <string>
#include <thread>
#include <future>
#include <iostream>
#include <chrono>

#include "Cheats.h"
#include "Render.h"
#include "../Core/Config.h"

#include "../Core/Init.h"

#include "../Features/ESP.h"
#include "../Features/EntityVisuals.h"
#include "../Core/GUI.h"
#include "../Features/RCS.H"
#include "../Features/BombTimer.h"
#include "../Features/BombTimer.h"
#include "../Features/SpectatorList.h"
#include "../Helpers/Logger.h"
#include "../Features/SoundESP.h"
#include "../Features/Movement.h"
#include "../vmaware.hpp"
#include "../Helpers/AntiDebug.h"
#include "../Features/BombTimer.h"

// 8================D
void DrawTroll() {
    auto drawList = ImGui::GetForegroundDrawList();
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    float scale = 3.0f; 
    
    // Balls
    drawList->AddCircleFilled(ImVec2(center.x - 40 * scale, center.y + 80 * scale), 35 * scale, IM_COL32(200, 100, 100, 255));
    drawList->AddCircleFilled(ImVec2(center.x + 40 * scale, center.y + 80 * scale), 35 * scale, IM_COL32(200, 100, 100, 255));
    
    // Shaft
    drawList->AddRectFilled(ImVec2(center.x - 25 * scale, center.y - 80 * scale), ImVec2(center.x + 25 * scale, center.y + 80 * scale), IM_COL32(220, 120, 120, 255), 20 * scale);
    
    // Head
    drawList->AddCircleFilled(ImVec2(center.x, center.y - 80 * scale), 38 * scale, IM_COL32(255, 100, 150, 255));
    
    // Stream
    drawList->AddLine(ImVec2(center.x, center.y - 120 * scale), ImVec2(center.x, center.y - 200 * scale), IM_COL32(255, 255, 255, 200), 5.0f);
    drawList->AddCircleFilled(ImVec2(center.x, center.y - 200 * scale), 10 * scale, IM_COL32(255, 255, 255, 200));

    // Text
    const char* text = "NICE DEBUGGER BRO!";
    drawList->AddText(NULL, 40.0f, ImVec2(center.x - 150, center.y + 150 * scale), IM_COL32(255, 0, 0, 255), text);
}

int PreviousTotalHits = 0;

void Menu();
void Visual(const CEntity&);
void Radar(Base_Radar, const CEntity&);
void Trigger(const CEntity&, const int&);
void AIM(const CEntity&, std::vector<Vec3>);
void MiscFuncs(CEntity&);
void RenderCrosshair(ImDrawList*, const CEntity&);
void RadarSetting(Base_Radar&);

void Cheats::Run()
{
    // 0: Init & Menu
    Menu();
    // Misc::AutoAccept::UpdateAutoAccept(); // Moved to MiscFuncs

    // 1: Driver Check - MOVED TO BACKGROUND WATCHDOG
    // static auto last_driver_check = std::chrono::steady_clock::now();
    // if (std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - last_driver_check).count() >= 1) {
    //     last_driver_check = std::chrono::steady_clock::now();
    //     // if (!memoryManager.IsDriverResponsive()) { ... }
    // }

    // 2: Anti-Debug & Troll - DISABLED
    // AntiDebug::RunLightweightChecks(); // DISABLED

    // 3: Game State & Focus
    static bool wasGameActive = true;
    bool isGameActive = Init::Client::isGameWindowActive();
    
    #ifndef DBDEBUG
    if (isGameActive) {
        if ((GetAsyncKeyState(VK_MENU) & 0x8000) && (GetAsyncKeyState(VK_TAB) & 0x8000)) {
            MenuConfig::ShowMenu = false;
        }
    }
    if (!isGameActive && !MenuConfig::ShowMenu) {
        wasGameActive = false;
        std::this_thread::sleep_for(std::chrono::milliseconds(1)); // Reduced from 100ms to 1ms to prevent lag
        return;
    }
    #else
    state = 4;
    #endif

    // 4: Resume Logic
    if (!wasGameActive && Init::Client::isGameWindowActive()) {
        // Optimized Resume: Don't clear EVERYTHING unless necessary to prevent lag spike
        // cachedResults.clear(); // Keep cache to prevent flickering
        // ESP::ClearCache();
        // Visuals::EntityVisuals::Get().Clear();
        
        g_globalVars->UpdateGlobalvars();
        memoryManager.ReadMemory(gGame.GetMatrixAddress(), gGame.View.Matrix, 64);
        
        // Invalidate cached addresses only if needed (usually safe to keep)
        // gGame.ClearEntityListEntry();
        
        wasGameActive = true;
    }

    // 5: Matrix Update
    if (!memoryManager.ReadMemory(gGame.GetMatrixAddress(), gGame.View.Matrix, 64))
        return;

    // 6: Entity List Update
    // gGame.UpdateEntityListEntry() is now cached internally, safe to call every frame
    gGame.UpdateEntityListEntry();

    // 7: Local Player Update
    static DWORD64 LocalControllerAddress = 0;
    static DWORD64 LocalPawnAddress = 0;

    // [FIX] Map Change Detection
    static std::string lastMapName = "";
    std::string currentMapName = GetCurrentMapName();
    if (currentMapName != lastMapName && !currentMapName.empty()) {
        gGame.ClearEntityListEntry();
        LocalControllerAddress = 0;
        LocalPawnAddress = 0;
        cachedResults.clear();
        lastMapName = currentMapName;
        g_globalVars->UpdateGlobalvars();
    }
    
    // Only read addresses if they are 0 (first run or reset)
    // Note: We should probably re-read LocalControllerAddress occasionally in case of pointer change, 
    // but usually it's stable per match.
    // If invalid, we reset them.
    if (LocalControllerAddress == 0)
    {
        if (!memoryManager.ReadMemory(gGame.GetLocalControllerAddress(), LocalControllerAddress))
            return;
    }
    
    // Pawn changes on death/respawn, so we might need to re-read it from controller?
    // Actually gGame.GetLocalPawnAddress() returns client.dll + offset.
    // So LocalPawnAddress (the pointer value) changes when player respawns.
    // We must read it every frame?
    // Let's optimize: Read it. If it fails, return.
    if (!memoryManager.ReadMemory(gGame.GetLocalPawnAddress(), LocalPawnAddress))
    {
         return;
    }

    if (LocalPawnAddress == 0 || LocalControllerAddress == 0) {
        g_globalVars->UpdateGlobalvars();
        cachedResults.clear();
        return;
    }

    CEntity LocalEntity;
    int LocalPlayerControllerIndex = 0;
    LocalEntity.UpdateClientData();
    if (!LocalEntity.UpdateController(LocalControllerAddress)) 
    {
        // If update fails, maybe address changed? Reset cache
        LocalControllerAddress = 0;
        return;
    }
    
    if (!LocalEntity.UpdatePawn(LocalPawnAddress) && !MenuConfig::WorkInSpec) 
    {
        return;
    }

    // Update m_currentTick
    bool success = memoryManager.ReadMemory<DWORD>(LocalEntity.Controller.Address + Offset.PlayerController.m_nTickBase, m_currentTick);
    if (!success) m_currentTick = 0;

    std::vector<Vec3> AimPosList;
    Base_Radar GameRadar;
    if ((RadarCFG::ShowRadar && LocalEntity.Controller.TeamID != 0) || (RadarCFG::ShowRadar && MenuConfig::ShowMenu))
        RadarSetting(GameRadar);

    auto entityResults = ProcessEntities(LocalEntity, LocalPlayerControllerIndex);
    HandleEnts(entityResults, LocalEntity, LocalPlayerControllerIndex, GameRadar, AimPosList);
    
    Visual(LocalEntity);

    Radar(GameRadar, LocalEntity);
    MiscFuncs(LocalEntity);
    
    Trigger(LocalEntity, LocalPlayerControllerIndex);

    AIM(LocalEntity, AimPosList);

    if (m_currentTick != m_previousTick) {
        std::vector<CEntity> allEntities;
        for (const auto& pair : cachedResults) {
            allEntities.push_back(pair.second);
        }
        SpecList::GetSpectatorList(allEntities, LocalEntity);
        m_previousTick = m_currentTick;
    }

    // ================== Performance Optimization ==================
    // Frame Limiter to prevent High CPU Usage / DWM Stuttering
    static auto lastFrameTime = std::chrono::steady_clock::now();
    auto currentTime = std::chrono::steady_clock::now();
    
    // Calculate elapsed time in milliseconds
    long long elapsedTimeMs = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - lastFrameTime).count();

    // Enforce UpdateIntervalMs if set (Manual Throttle)
    if (ESPConfig::UpdateIntervalMs > 0)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(ESPConfig::UpdateIntervalMs));
    }
    else
    {
        // Dynamic FPS Limiter based on RenderFPS
        int targetFPS = MenuConfig::RenderFPS > 0 ? MenuConfig::RenderFPS : 144;
        long long targetFrameTimeMs = 1000 / targetFPS;

        if (elapsedTimeMs < targetFrameTimeMs)
        {
            // Sleep the remaining time to match target FPS
            std::this_thread::sleep_for(std::chrono::milliseconds(targetFrameTimeMs - elapsedTimeMs));
        }
        else
        {
            // If we are behind or just right, just yield to be nice to CPU
            std::this_thread::yield();
        }
    }
    lastFrameTime = std::chrono::steady_clock::now();
}

// collect entity data
std::vector<std::pair<int, CEntity>> Cheats::CollectEntityData(CEntity& localEntity, int& localPlayerControllerIndex)
{
	std::vector<std::pair<int, CEntity>> entities;
	entities.reserve(64);

	DWORD64 entityListEntry = gGame.GetEntityListEntry();
	DWORD64 entitySystem = 0;
	if (!memoryManager.ReadMemory<DWORD64>(gGame.GetEntityListAddress(), entitySystem))
		return {};

	if (entityListEntry == 0) return {};

	// Optimization: Batch read all controller addresses
	std::vector<DWORD64> batchAddresses;
	batchAddresses.reserve(64);
	for (int i = 0; i < 64; ++i) {
		batchAddresses.push_back(entityListEntry + (i + 1) * 0x70);
	}

	std::vector<DWORD64> controllerAddresses;
	if (!memoryManager.BatchReadStructured(batchAddresses, controllerAddresses))
		return {};

    std::vector<EntityBatchData> batchData;
    batchData.reserve(64);

    // Optimized: Multi-stage batch reading to reduce kernel transitions
    // Stage 1: Get Pawn Handle Addresses
    std::vector<DWORD64> pawnHandleAddrs;
    pawnHandleAddrs.reserve(64);
    for (int i = 0; i < 64; ++i) {
        if (controllerAddresses[i] != 0 && controllerAddresses[i] != localEntity.Controller.Address) {
            pawnHandleAddrs.push_back(controllerAddresses[i] + Offset.Entity.PlayerPawn);
        } else {
            pawnHandleAddrs.push_back(0); // Placeholder
        }
    }

    // Stage 2: Batch Read Pawn Handles
    std::vector<DWORD> pawnHandles;
    if (!memoryManager.BatchReadStructured(pawnHandleAddrs, pawnHandles))
        return {};

    // Stage 3: Get List Entry Addresses
    std::vector<DWORD64> listEntryAddrs;
    listEntryAddrs.reserve(64);
    for (int i = 0; i < 64; ++i) {
        if (pawnHandles[i] != 0) {
            listEntryAddrs.push_back(entitySystem + 0x8 * ((pawnHandles[i] & 0x7FFF) >> 9) + 0x10);
        } else {
            listEntryAddrs.push_back(0);
        }
    }

    // Stage 4: Batch Read List Entries
    std::vector<DWORD64> listEntries;
    if (!memoryManager.BatchReadStructured(listEntryAddrs, listEntries))
        return {};

    // Stage 5: Get Pawn Addresses
    std::vector<DWORD64> pawnAddrPtrs;
    pawnAddrPtrs.reserve(64);
    for (int i = 0; i < 64; ++i) {
        if (listEntries[i] != 0) {
            pawnAddrPtrs.push_back(listEntries[i] + 0x70 * (pawnHandles[i] & 0x1FF));
        } else {
            pawnAddrPtrs.push_back(0);
        }
    }

    // Stage 6: Batch Read Pawn Addresses (Final)
    std::vector<DWORD64> finalPawnAddresses;
    if (!memoryManager.BatchReadStructured(pawnAddrPtrs, finalPawnAddresses))
        return {};

    // Stage 7: Assemble Data
	for (int i = 0; i < 64; ++i)
	{
		DWORD64 controllerAddress = controllerAddresses[i];
        DWORD64 pawnAddress = finalPawnAddresses[i];

		if (controllerAddress == 0)
			continue;

		if (controllerAddress == localEntity.Controller.Address)
		{
			localPlayerControllerIndex = i;
			continue;
		}

		if (pawnAddress == 0)
			continue;

		if (pawnAddress == localEntity.Pawn.Address)
			continue;

        batchData.emplace_back(i, controllerAddress, pawnAddress);
	}

    EntityBatchProcessor processor;
    if (!processor.ProcessAllEntities(entities, batchData))
        return {};

	cachedResults = entities;
	return cachedResults;
}

// process, prepare results
std::vector<EntityResult> Cheats::ProcessEntities(CEntity& localEntity, int& localPlayerControllerIndex)
{
	// get batch-processed entities
	auto entities = CollectEntityData(localEntity, localPlayerControllerIndex);
	std::vector<EntityResult> results;
	results.reserve(entities.size());

	// process each entity
    uintptr_t observedPawnAddr = 0;
    if (localEntity.Pawn.Address != 0) {
        uintptr_t observerServices = 0;
        if (memoryManager.ReadMemory(localEntity.Pawn.Address + Offset.PlayerController.m_pObserverServices, observerServices) && observerServices) {
            uint32_t targetHandle = 0;
            if (memoryManager.ReadMemory(observerServices + Offset.PlayerController.m_hObserverTarget, targetHandle) && targetHandle) {
                uintptr_t entityList = gGame.GetEntityListAddress();
                uintptr_t listEntry = 0;
                memoryManager.ReadMemory(entityList + 0x8 * ((targetHandle & 0x7FFF) >> 9) + 0x10, listEntry);
                if (listEntry) {
                    memoryManager.ReadMemory(listEntry + 0x70 * (targetHandle & 0x1FF), observedPawnAddr);
                }
            }
        }
    }

	for (auto& [entityIndex, entity] : entities)
	{
		EntityResult result;
		result.entityIndex = entityIndex;
		result.entity = entity;

        // Spectator Fix: Skip the entity we are spectating
        if (observedPawnAddr != 0 && entity.Pawn.Address == observedPawnAddr)
            continue;

		if (!entity.IsAlive())
			continue;

		// skip teammates unless DeathMatchMode is enabled
        // [FIX] Use Controller TeamID for local player as Pawn might be dead/null (causing TeamID 0)
        int localTeamID = localEntity.Controller.TeamID;
		if (!ESPConfig::DeathMatchMode && entity.Pawn.TeamID == localTeamID)
			continue;

		// check if in screen
		result.isInScreen = entity.IsInScreen();

		// calculate distance
		result.distance = static_cast<int>(entity.Pawn.Pos.DistanceTo(localEntity.Pawn.Pos) / 100);

		// calculate esp box rect
		if (ESPConfig::ESPenabled && result.isInScreen)
			result.espRect = ESP::GetBoxRect(entity, ESPConfig::BoxType);

		// sound esp
		if (ESPConfig::ESPenabled && ESPConfig::EnemySound && result.entity.Controller.Address != localEntity.Controller.Address)
			SoundESP::ProcessSound(result.entity, localEntity);

		result.isValid = true;
		results.push_back(result);
	}
	
	return results;
}

// render, collect aim data
void Cheats::HandleEnts(const std::vector<EntityResult>& entities, CEntity& localEntity, 
	int localPlayerControllerIndex, Base_Radar& gameRadar, std::vector<Vec3>& aimPosList)
{
	// healthbar map (static)
	static std::map<DWORD64, Render::HealthBar> HealthBarMap;

	// aimbot data
	float MaxAimDistance = 100000;

    int processedCount = 0;
    for (const auto& result : entities)
    {
        if (!result.isValid)
        {
            if (HealthBarMap.count(result.entity.Controller.Address))
                HealthBarMap.erase(result.entity.Controller.Address);
            continue;
        }

		const auto& entity = result.entity;
		const int entityIndex = result.entityIndex;

        // distance filter for ESP/aim
        if (ESPConfig::MaxRenderDistanceESP > 0 && result.distance > ESPConfig::MaxRenderDistanceESP)
        {
            continue;
        }

        // add entity to radar
        if (RadarCFG::ShowRadar)
        {
            gameRadar.AddPoint(localEntity.Pawn.Pos, localEntity.Pawn.ViewAngle.y, 
                entity.Pawn.Pos, ImColor(237, 85, 106, 200), RadarCFG::RadarType, entity.Pawn.ViewAngle.y);
        }

		// Out-of-FOV arrow
		if (localEntity.IsAlive()) {
			ESP::RenderOutOfFOVArrow(localEntity, result.entity);
		}

        // skip not in screen
		if (!result.isInScreen)
		{
			continue;
		}

        // process aimbot data
        if (!AimControl::HitboxList.empty()) {
            float minDistance = FLT_MAX;
            Vec3 bestAimPos = { 0, 0, 0 };
            ImVec2 screenCenter{ Gui.Window.Size.x / 2, Gui.Window.Size.y / 2 };
            const float DEG_TO_RAD = 3.14159265358979323846f / 180.f;
            const float STATIC_FOV = 90.0f;
            float halfWindowSize = Gui.Window.Size.x / 2.f;
            float staticFovTan = tan(STATIC_FOV * DEG_TO_RAD / 2.f);
            float aimFovTan = tan(AimControl::AimFov * DEG_TO_RAD / 2.f);
            float aimFovRadius = (aimFovTan / staticFovTan) * halfWindowSize;
            const auto& bones = entity.GetBone().BonePosList;
            if (bones.empty()) continue;
            for (size_t i = 0; i < AimControl::HitboxList.size(); ++i) {
                int hitboxID = AimControl::HitboxList[i];
                if (hitboxID < 0 || static_cast<size_t>(hitboxID) >= bones.size()) continue;
                float distanceToSight = bones[hitboxID].ScreenPos.DistanceTo({ screenCenter.x, screenCenter.y });
                if (distanceToSight < minDistance && distanceToSight <= aimFovRadius) {
                    minDistance = distanceToSight;
                    bestAimPos = bones[hitboxID].Pos;
                }
            }

            if (minDistance < FLT_MAX) {
                // Optimization: Perform Visible Check ONLY for the best target
                bool checkPassed = true;
                if (LegitBotConfig::VisibleCheck) {
                    DWORD64 playerMask = (DWORD64(1) << localPlayerControllerIndex);
                    bool targetVisible = (entity.Pawn.bSpottedByMask & playerMask) != 0;
                    checkPassed = targetVisible;
                }
                
                if (checkPassed) {
                    aimPosList.push_back(bestAimPos);
                    MaxAimDistance = minDistance;
                }
            }
        }

        if (ESPConfig::MaxEntitiesPerFrame > 0 && processedCount >= ESPConfig::MaxEntitiesPerFrame)
            break;

        if (ESPConfig::MaxRenderDistanceESP > 0 && result.distance > ESPConfig::MaxRenderDistanceESP)
            continue;

		if (ESPConfig::ESPenabled && (!ESPConfig::FlashCheck || localEntity.Pawn.FlashDuration < 0.1f))
		{
			const ImVec4& Rect = result.espRect;
			const int distance = result.distance;

			if (MenuConfig::RenderDistance == 0 || (distance <= MenuConfig::RenderDistance && MenuConfig::RenderDistance > 0))
			{
				ESP::RenderPlayerESP(localEntity, entity, Rect, localPlayerControllerIndex, entityIndex);
				
				Render::DrawDistance(localEntity, entity, Rect);
				
                processedCount++;

				// healthbar
				if(ESPConfig::ShowHealthBar || ESPConfig::ShowHealthNum)
				{
					ImVec2 HealthBarPos = { Rect.x - 6.f, Rect.y };
					ImVec2 HealthBarSize = { 4, Rect.w };
					
					Render::DrawHealthBar(entity.Controller.Address, 100, entity.Pawn.Health, HealthBarPos, HealthBarSize);
				}


				// ammo
				// When player is using knife or nade, Ammo = -1.
				if (ESPConfig::AmmoBar && entity.Pawn.Ammo != -1)
				{
					ImVec2 AmmoBarPos = { Rect.x, Rect.y + Rect.w + 2 };
					ImVec2 AmmoBarSize = { Rect.z, 4 };
					
					Render::DrawAmmoBar(entity.Controller.Address, entity.Pawn.Ammo + entity.Pawn.ShotsFired, 
						entity.Pawn.Ammo, AmmoBarPos, AmmoBarSize);
				}

				// armor
				// It is meaningless to render a empty bar
				if ((ESPConfig::ArmorBar || ESPConfig::ShowArmorNum) && entity.Pawn.Armor > 0)
				{
					bool HasHelmet;
					ImVec2 ArmorBarPos;
					memoryManager.ReadMemory(entity.Controller.Address + Offset.PlayerController.HasHelmet, HasHelmet);
					
					if (ESPConfig::ShowHealthBar)
						ArmorBarPos = { Rect.x - 10.f, Rect.y };
					else
						ArmorBarPos = { Rect.x - 6.f, Rect.y };
					
					ImVec2 ArmorBarSize = { 4.f, Rect.w };
					
					Render::DrawArmorBar(entity.Controller.Address, 100, entity.Pawn.Armor, HasHelmet, ArmorBarPos, ArmorBarSize);
				}
			}
		}
	}
}

void Menu() 
{
	GUI::DrawEndTip();
	if (MenuConfig::ShowMenu)
		GUI::DrawGui();

	GUI::InitHitboxList();
}

void Visual(const CEntity& LocalEntity)
{
	// Fov circle
	if (LocalEntity.Controller.TeamID != 0 && !MenuConfig::ShowMenu)
		Render::DrawFovCircle(ImGui::GetBackgroundDrawList(), LocalEntity);

	// Fov line
	Render::DrawFov(LocalEntity, LegitBotConfig::FovLineSize, LegitBotConfig::FovLineColor, 1);

	// HeadShoot Line
	Render::HeadShootLine(LocalEntity, MiscCFG::HeadShootLineColor);

	RenderCrosshair(ImGui::GetBackgroundDrawList(), LocalEntity);
}

	void Radar(Base_Radar Radar, const CEntity& LocalEntity)
	{
		// Radar render
		if (RadarCFG::ShowRadar)
		{
			Radar.LocalYaw = LocalEntity.Pawn.ViewAngle.y;
			Radar.Render();

			MenuConfig::RadarWinPos = ImGui::GetWindowPos();
			ImGui::End();
			ImGui::PopStyleVar();
		}
	}

void Trigger(const CEntity& LocalEntity, const int& LocalPlayerControllerIndex)
{
	// TriggerBot
	if (LegitBotConfig::TriggerBot && (GetAsyncKeyState(TriggerBot::HotKey) || LegitBotConfig::TriggerAlways))
		TriggerBot::Run(LocalEntity, LocalPlayerControllerIndex);
}

void AIM(const CEntity& LocalEntity, std::vector<Vec3> AimPosList)
{
	DWORD lastTick = 0;
	DWORD currentTick = GetTickCount64();

	if (!LegitBotConfig::AimBot) {
		RCS::RecoilControl(LocalEntity);
		return;
	}

	bool shouldAim = LegitBotConfig::AimAlways || GetAsyncKeyState(AimControl::HotKey);
	if (shouldAim && !AimPosList.empty())
		AimControl::AimBot(LocalEntity, LocalEntity.Pawn.CameraPos, AimPosList);

	if (LegitBotConfig::AimToggleMode && (GetAsyncKeyState(AimControl::HotKey) & 0x8000) &&
		currentTick - lastTick >= 200) {
		AimControl::switchToggle();
		lastTick = currentTick;
	}
}

void MiscFuncs(CEntity& LocalEntity)
{
    SpecList::SpectatorWindowList(LocalEntity);
    BombTimer::RenderWindow(LocalEntity.Controller.TeamID);
    SoundESP::Render();

    Misc::HitManager(LocalEntity, PreviousTotalHits);
    Movement::Update(LocalEntity);
    Misc::AutoAccept::UpdateAutoAccept(LocalEntity);
    Misc::Watermark(LocalEntity);
    Misc::AntiAFKKickUpdate();
    if (MiscCFG::AutoKnife && !MenuConfig::ShowMenu) {
        std::vector<CEntity> enemyList;
        enemyList.reserve(Cheats::cachedResults.size());
        for (const auto& r : Cheats::cachedResults) enemyList.push_back(r.second);
        Misc::KnifeBot(LocalEntity, enemyList);
    }
    if (MiscCFG::AutoZeus && !MenuConfig::ShowMenu) {
        Misc::ZeusBot(LocalEntity);
    }
}

	void RadarSetting(Base_Radar& Radar)
	{
		// Radar window
		ImGui::SetNextWindowBgAlpha(RadarCFG::RadarBgAlpha);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 15.0f);
		ImGui::Begin("Radar", 0, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove);
	ImGui::SetWindowSize({ RadarCFG::RadarRange * 2,RadarCFG::RadarRange * 2 });
	ImGui::SetWindowPos(MenuConfig::RadarWinPos, ImGuiCond_Once);

	if (MenuConfig::RadarWinChengePos)
	{
		ImGui::SetWindowPos("Radar", MenuConfig::RadarWinPos);
		MenuConfig::RadarWinChengePos = false;
	}

	if (!RadarCFG::customRadar)
	{
		RadarCFG::ShowRadarCrossLine = false;
		RadarCFG::Proportion = 2700.f;
		RadarCFG::RadarPointSizeProportion = 1.f;
		RadarCFG::RadarRange = 125.f;
		RadarCFG::RadarBgAlpha = 0.1f;
	}


	// Radar.SetPos({ Gui.Window.Size.x / 2,Gui.Window.Size.y / 2 });
	Radar.SetDrawList(ImGui::GetWindowDrawList());
	Radar.SetPos({ ImGui::GetWindowPos().x + RadarCFG::RadarRange, ImGui::GetWindowPos().y + RadarCFG::RadarRange });
	Radar.SetProportion(RadarCFG::Proportion);
        Radar.SetRange(RadarCFG::RadarRange);
        Radar.SetSize(RadarCFG::RadarRange * 2);
        Radar.SetCrossColor(RadarCFG::RadarCrossLineColor);

        Radar.PointType = RadarCFG::RadarType;
        Radar.ArcArrowSize *= RadarCFG::RadarPointSizeProportion;
        Radar.ArrowSize *= RadarCFG::RadarPointSizeProportion;
        Radar.CircleSize *= RadarCFG::RadarPointSizeProportion;
        Radar.LocalSize *= RadarCFG::RadarPointSizeProportion;

		Radar.ShowCrossLine = RadarCFG::ShowRadarCrossLine;
		Radar.ShowBorder = RadarCFG::ShowBorder;
		Radar.BorderColor = RadarCFG::RadarBorderColor;
		Radar.ShowLocal = RadarCFG::ShowLocal;
		Radar.LocalColor = RadarCFG::LocalMarkerColor;
		Radar.Opened = true;
	}

void RenderCrosshair(ImDrawList* drawList, const CEntity& LocalEntity)
{
	if (!MiscCFG::SniperCrosshair || LocalEntity.Controller.TeamID == 0 || MenuConfig::ShowMenu)
		return;

	bool isScoped;
	memoryManager.ReadMemory<bool>(LocalEntity.Pawn.Address + Offset.Pawn.isScoped, isScoped);
	std::string curWeapon = TriggerBot::GetWeapon(LocalEntity);

	if (!TriggerBot::CheckScopeWeapon(curWeapon) || isScoped)
		return;

	Render::DrawCrossHair(drawList, ImVec2(ImGui::GetIO().DisplaySize.x / 2, ImGui::GetIO().DisplaySize.y / 2), MiscCFG::SniperCrosshairColor);
}

std::string Cheats::GetCurrentMapName() {
    if (!g_globalVars || !g_globalVars->g_cCurrentMap) {
        return "";
    }

    char currentMap[256] = { 0 };
    if (!memoryManager.ReadMemory(reinterpret_cast<DWORD64>(g_globalVars->g_cCurrentMap),
        currentMap, sizeof(currentMap) - 1)) {
        return "";
    }

    currentMap[255] = '\0';
    return std::string(currentMap);
}
