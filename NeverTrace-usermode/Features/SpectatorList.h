#pragma once
#include "..\Game\Entity.h"
#include <unordered_set>

namespace SpecList
{
    struct SpecData
    {
        std::unordered_set<std::string> current_spectators;
        uintptr_t spectated_pawn; // Unused in this logic but kept for struct compatibility
        bool needs_refresh;
        uintptr_t prev_target_pawn = 0;
    };

    static SpecData g_spec_data;

    void GetSpectatorList(const std::vector<CEntity>& allEntities, CEntity& LocalEntity)
    {
        std::unordered_set<std::string> new_spectators;
        
        if (!LocalEntity.Controller.Address)
            return;

        // Iterate all entities (controllers)
        for (const auto& entity : allEntities)
        {
            if (!entity.Controller.Address || entity.Controller.PlayerName.empty())
                continue;

            if (entity.Controller.Address == LocalEntity.Controller.Address)
                continue;

            // We do NOT filter by IsAlive() because spectators are dead/observers.
            
            // 1. Get Pawn Handle from Controller
            uint32_t pawnHandle = 0;
            if (!memoryManager.ReadMemory<uint32_t>(entity.Controller.Address + Offset.Entity.PlayerPawn, pawnHandle) || !pawnHandle)
                continue;

            // 2. Get Pawn Address
            // If pawnHandle is 0 or invalid, the player might be dead or in spectator mode.
            // However, spectators usually have a Pawn too (Observer Pawn).
            uintptr_t pawnAddr = CEntity::ResolveEntityHandle(pawnHandle);
            if (!pawnAddr)
                continue;

            // 3. Get Observer Services
            // [FIX] m_pObserverServices is usually in PlayerPawn, but Offsets.h might define it relative to Controller or Pawn.
            // Checking Offsets.h: m_pObserverServices is in PlayerController struct, but its value is likely an offset for Pawn.
            // Standard CS2: m_pObserverServices is in C_BasePlayerPawn.
            uintptr_t observerServices = 0;
            if (!memoryManager.ReadMemory<uintptr_t>(pawnAddr + Offset.PlayerController.m_pObserverServices, observerServices) || !observerServices)
                continue;

            // 4. Get Observer Target Handle
            uint32_t targetHandle = 0;
            if (!memoryManager.ReadMemory<uint32_t>(observerServices + Offset.PlayerController.m_hObserverTarget, targetHandle) || !targetHandle)
                continue;

            // 5. Get Target Pawn Address
            uintptr_t targetPawnAddr = CEntity::ResolveEntityHandle(targetHandle);
            if (!targetPawnAddr)
                continue;

            // 6. Get Target Pawn's Controller Handle
            uint32_t targetControllerHandle = 0;
            if (!memoryManager.ReadMemory<uint32_t>(targetPawnAddr + Offset.PlayerController.m_hController, targetControllerHandle) || !targetControllerHandle)
                continue;

            // 7. Get Target Controller Address
            uintptr_t targetControllerAddr = CEntity::ResolveEntityHandle(targetControllerHandle);
            if (!targetControllerAddr)
                continue;

            // [NEW] Determine who we are tracking
            uintptr_t trackedTargetController = LocalEntity.Controller.Address;

            // Check if Local Player is spectating someone
            // Use the same logic to resolve Local Player's observer target
            uintptr_t localPawnAddr = LocalEntity.Pawn.Address;
            if (localPawnAddr) {
                uintptr_t localObserverServices = 0;
                if (memoryManager.ReadMemory<uintptr_t>(localPawnAddr + Offset.PlayerController.m_pObserverServices, localObserverServices) && localObserverServices) {
                     uint32_t localTargetHandle = 0;
                     if (memoryManager.ReadMemory<uint32_t>(localObserverServices + Offset.PlayerController.m_hObserverTarget, localTargetHandle) && localTargetHandle) {
                         uintptr_t localTargetPawn = CEntity::ResolveEntityHandle(localTargetHandle);
                         if (localTargetPawn) {
                             uint32_t localTargetControllerHandle = 0;
                             if (memoryManager.ReadMemory<uint32_t>(localTargetPawn + Offset.PlayerController.m_hController, localTargetControllerHandle) && localTargetControllerHandle) {
                                 uintptr_t resolvedLocalTarget = CEntity::ResolveEntityHandle(localTargetControllerHandle);
                                 if (resolvedLocalTarget) {
                                     trackedTargetController = resolvedLocalTarget;
                                 }
                             }
                         }
                     }
                }
            }

            // 8. Compare with Tracked Target
            if (targetControllerAddr == trackedTargetController)
            {
                new_spectators.insert(entity.Controller.PlayerName);
            }
        }

        // [NEW] If we are spectating someone, add ourselves to the list if not already there
        // (Since allEntities usually excludes LocalPlayer)
        uintptr_t localPawnAddr = LocalEntity.Pawn.Address;
        if (localPawnAddr) {
             uintptr_t localObserverServices = 0;
             if (memoryManager.ReadMemory<uintptr_t>(localPawnAddr + Offset.PlayerController.m_pObserverServices, localObserverServices) && localObserverServices) {
                 uint32_t localTargetHandle = 0;
                 if (memoryManager.ReadMemory<uint32_t>(localObserverServices + Offset.PlayerController.m_hObserverTarget, localTargetHandle) && localTargetHandle) {
                     // We are spectating someone
                     new_spectators.insert(LocalEntity.Controller.PlayerName.empty() ? "You" : LocalEntity.Controller.PlayerName);
                 }
             }
        }

        // Update global data only if changed
        if (g_spec_data.current_spectators != new_spectators) {
            g_spec_data.current_spectators = new_spectators;
            g_spec_data.needs_refresh = true;
        } else {
            g_spec_data.needs_refresh = false;
        }
    }

    void SpectatorWindowList(CEntity& LocalEntity)
    {
        if (!MiscCFG::SpecList || (LocalEntity.Pawn.TeamID == 0 && !MenuConfig::ShowMenu))
            return;

        ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize;

        static float fontHeight = ImGui::GetFontSize();
        float requiredHeight = 0.0f;
        
        requiredHeight = g_spec_data.current_spectators.size() * (fontHeight + 5) + 20;

        ImGui::SetNextWindowPos(MenuConfig::SpecWinPos, ImGuiCond_Once);
        ImGui::SetNextWindowSize({ 150.0f, requiredHeight }, ImGuiCond_Always);
        ImGui::GetStyle().WindowRounding = 8.0f;

        std::string title = "Spectators";
        ImGui::Begin(title.c_str(), NULL, flags);

        if (MenuConfig::SpecWinChengePos)
        {
            ImGui::SetWindowPos(title.c_str(), MenuConfig::SpecWinPos);
            MenuConfig::SpecWinChengePos = false;
        }

        if (!g_spec_data.current_spectators.empty())
        {
            for (const auto& spectator : g_spec_data.current_spectators)
            {
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 5);
                ImGui::Text(spectator.c_str());
            }
        }

        MenuConfig::SpecWinPos = ImGui::GetWindowPos();
        ImGui::End();
    }
}