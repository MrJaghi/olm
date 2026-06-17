#pragma once
#include "..\Game\Entity.h"
#include "..\Core\Config.h"

namespace Movement
{
	// Main update function - manages all movement features
	void Update(const CEntity& LocalEntity) noexcept;

	// Individual feature functions (better organization)
	void BunnyHop(const CEntity& LocalEntity) noexcept;
	void AutoStrafe(const CEntity& LocalEntity) noexcept;
	void FastStop(const CEntity& LocalEntity) noexcept;
	void EdgeJump(const CEntity& LocalEntity) noexcept;
	void MiniJump(const CEntity& LocalEntity) noexcept;
	void LongJump(const CEntity& LocalEntity) noexcept;
	void JumpBug(const CEntity& LocalEntity) noexcept;
	void SnapTap(const CEntity& LocalEntity) noexcept;
	
	// Helper function for state management
	void UpdateMovementState(const CEntity& LocalEntity) noexcept;
}