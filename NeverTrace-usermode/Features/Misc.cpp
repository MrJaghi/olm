#include "Misc.h"
#include "..\Resources\Language.h"
#include <iostream>
#include <Shellapi.h>
#include <filesystem>
#include <random>
#include "../Helpers/Logger.h"
#include "../Core/Cheats.h"
#include "../Core/MemoryMgr.h"
namespace fs = std::filesystem;

namespace System {
	static inline void Key_Click_HWND(HWND hwnd, int vk, BOOL sleep_ = FALSE) noexcept {
		if (!hwnd) return;
		SendMessage(hwnd, WM_KEYDOWN, vk, 0);
		if (sleep_) Sleep(1);
		SendMessage(hwnd, WM_KEYUP, vk, 0);
		if (sleep_) Sleep(1);
	}
	static inline void Key_Con_HWND(HWND hwnd, int vk, BOOL way = FALSE) noexcept {
		if (!hwnd) return;
		SendMessage(hwnd, way ? WM_KEYDOWN : WM_KEYUP, vk, 0);
	}
}

namespace Misc
{
    void UnloadDriver()
    {
        // New driver (sys64x.sys / gdrv.sys): uses op_exit via shared memory
        memoryManager.DisconnectDriver();
    }
	HitMarker hitMarker(0, std::chrono::steady_clock::now());
	const float HitMarker::SIZE = 10.f;
	const float HitMarker::GAP = 3.f;

	void Watermark(const CEntity& LocalPlayer) noexcept
	{
		if (!MiscCFG::WaterMark)
			return;

		ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoBackground;
		
		if (!MenuConfig::ShowMenu)
			windowFlags |= ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoInputs;

		// Update FPS 
		static int currentFPS = 0;
		static auto lastFPSTime = std::chrono::steady_clock::now();
		if (std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - lastFPSTime).count() > 300) {
			currentFPS = static_cast<int>(ImGui::GetIO().Framerate);
			lastFPSTime = std::chrono::steady_clock::now();
		}

		std::string text = "NeverTrace | v" + MenuConfig::version + " | FPS: " + std::to_string(currentFPS);
		ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
		ImVec2 padding = ImVec2(15.f, 8.f);
		ImVec2 size = ImVec2(textSize.x + padding.x * 2.f, textSize.y + padding.y * 2.f);

		// محاسبه موقعیت سمت راست در هر فریم
		float screenW = ImGui::GetIO().DisplaySize.x;
		float rightMargin = 20.0f;
		float topPosition = 50.0f;
		
		ImVec2 rightPos = ImVec2(screenW - size.x - rightMargin, topPosition);
		
		ImGui::SetNextWindowPos(rightPos, ImGuiCond_Once);
		ImGui::Begin("WatermarkOverlay", nullptr, windowFlags);
		{
			ImVec2 pos = ImGui::GetCursorScreenPos();
			ImDrawList* drawList = ImGui::GetWindowDrawList();

			ImVec2 tl = pos;
			ImVec2 br = ImVec2(pos.x + size.x, pos.y + size.y);

			// Premium Gradient Background
			ImU32 col1 = ImColor(15, 15, 25, 230);
			ImU32 col2 = ImColor(25, 25, 45, 230);
			drawList->AddRectFilledMultiColor(tl, br, col1, col2, col2, col1);

			// Subtle Glow/Glow Border (Modern Blue)
			ImU32 accentCol = ImColor(65, 120, 240, 255);
			drawList->AddRect(tl, br, accentCol, 4.f, 0, 1.5f);
			
			// Optional: Glow effect
			for (int i = 0; i < 5; i++) {
				drawList->AddRect(
					{ tl.x - i, tl.y - i }, { br.x + i, br.y + i },
					ImColor(65, 120, 240, (int)(100 * (1.0f - i / 5.0f))), 4.f, 0, 1.0f
				);
			}

			// Text
			drawList->AddText(ImVec2(pos.x + padding.x, pos.y + padding.y), ImColor(255, 255, 255, 255), text.c_str());

			ImGui::Dummy(size);
		}
		ImGui::End();
	}

	void HitSound() noexcept
	{
		switch (MiscCFG::HitSound)
		{
		case 1:
			PlaySoundA(reinterpret_cast<char*>(neverlose_sound), NULL, SND_ASYNC | SND_MEMORY);
			break;
		case 2:
			PlaySoundA(reinterpret_cast<char*>(skeet_sound), NULL, SND_ASYNC | SND_MEMORY);
			break;
		default:
			break;
		}
	}

	void HitManager(CEntity& LocalPlayer, int& PreviousTotalHits) noexcept
	{
		if ((!MiscCFG::HitSound && !MiscCFG::HitMarker) || LocalPlayer.Controller.TeamID == 0 || MenuConfig::ShowMenu || !LocalPlayer.IsAlive())
			return;

		uintptr_t pBulletServices;
		int totalHits;
		memoryManager.ReadMemory(LocalPlayer.Pawn.Address + Offset.Pawn.BulletServices, pBulletServices);
		memoryManager.ReadMemory(pBulletServices + Offset.Pawn.TotalHit, totalHits);

		if (totalHits != PreviousTotalHits) {
			if (totalHits == 0 && PreviousTotalHits != 0)
			{
				// `totalHits` changed from non-zero to zero, do nothing
			}
			else
			{
				if (MiscCFG::HitSound)
				{
					HitSound();
				}
				if (MiscCFG::HitMarker)
				{
					hitMarker = HitMarker(255.f, std::chrono::steady_clock::now());
					hitMarker.Draw();
				}
			}
		}

		hitMarker.Update();
		PreviousTotalHits = totalHits;
	}

	void CleanTraces()
	{
		try 
		{
			fs::rename(MenuConfig::path, MenuConfig::docPath +"\\Adobe Software Data");
			fs::remove("settings.yml");

			//std::string current_path = fs::current_path().string();
			//std::string current_dir = fs::current_path().parent_path().string();
		}
		catch (...) {}
	}


	void ExecuteCommand(const std::string& Command_Str) noexcept
	{
		HWND hwnd_cs2 = FindWindowA(NULL, "Counter-Strike 2");
		if (!hwnd_cs2) return;
	
		COPYDATASTRUCT cds;
		cds.cbData = static_cast<DWORD>(Command_Str.size() + 1);
		cds.dwData = 0;
		cds.lpData = (void*)Command_Str.c_str();
		SendMessage(hwnd_cs2, WM_COPYDATA, 0, (LPARAM)&cds);
	
		// Key/mouse fallbacks mirroring original behavior
		if (Command_Str == "+jump") System::Key_Con_HWND(hwnd_cs2, VK_SPACE, TRUE);
		else if (Command_Str == "-jump") System::Key_Con_HWND(hwnd_cs2, VK_SPACE, FALSE);
	
		if (Command_Str == "+duck") System::Key_Con_HWND(hwnd_cs2, VK_CONTROL, TRUE);
		else if (Command_Str == "-duck") System::Key_Con_HWND(hwnd_cs2, VK_CONTROL, FALSE);
	
		if (Command_Str == "+lookatweapon") System::Key_Con_HWND(hwnd_cs2, 0x46, TRUE); // 'F'
		else if (Command_Str == "-lookatweapon") System::Key_Con_HWND(hwnd_cs2, 0x46, FALSE);
	
		if (Command_Str == "drop") System::Key_Click_HWND(hwnd_cs2, 0x47, TRUE); // 'G'
	
		if (Command_Str == "+attack") mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
		else if (Command_Str == "-attack") mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
	
		if (Command_Str == "+attack2") mouse_event(MOUSEEVENTF_RIGHTDOWN, 0, 0, 0, 0);
		else if (Command_Str == "-attack2") mouse_event(MOUSEEVENTF_RIGHTUP, 0, 0, 0, 0);
	
		if (Command_Str == "+forward") System::Key_Con_HWND(hwnd_cs2, 0x57, TRUE); // 'W'
		else if (Command_Str == "-forward") System::Key_Con_HWND(hwnd_cs2, 0x57, FALSE);
	
		if (Command_Str == "+back") System::Key_Con_HWND(hwnd_cs2, 0x53, TRUE); // 'S'
		else if (Command_Str == "-back") System::Key_Con_HWND(hwnd_cs2, 0x53, FALSE);
	
		if (Command_Str == "+left") System::Key_Con_HWND(hwnd_cs2, 0x41, TRUE); // 'A'
		else if (Command_Str == "-left") System::Key_Con_HWND(hwnd_cs2, 0x41, FALSE);
	
		if (Command_Str == "+right") System::Key_Con_HWND(hwnd_cs2, 0x44, TRUE); // 'D'
		else if (Command_Str == "-right") System::Key_Con_HWND(hwnd_cs2, 0x44, FALSE);
	
	}


	void KnifeBot(const CEntity& Local, const std::vector<CEntity>& Entities, int autoKnifeKey) noexcept
	{
        static bool isAttacking = false;
        static DWORD attackStartTime = 0;
        static std::string attackCmd = "";

        if (isAttacking) {
            if (GetTickCount64() - attackStartTime >= 1) {
                ExecuteCommand("-" + attackCmd);
                isAttacking = false;
            }
            return;
        }

		if (!(Local.Pawn.WeaponName == "ct_knife" || Local.Pawn.WeaponName == "t_knife"))
			return;

		if (autoKnifeKey != 0 && !(GetAsyncKeyState(autoKnifeKey) & 0x8000))
			return;
	
		const Vec3 localPos = Local.Pawn.Pos;
		const Vec3 eyePos = Local.Pawn.CameraPos;
		const Vec2 viewAngles = Local.Pawn.ViewAngle;
	
		auto normalizeAngle = [](float a) -> float {
			while (a > 180.0f) a -= 360.0f;
			while (a < -180.0f) a += 360.0f;
			return a;
		};
	
		auto calcAngleDelta = [&](const Vec3& src, const Vec3& dst, const Vec2& current) -> Vec2 {
			const float dx = dst.x - src.x;
			const float dy = dst.y - src.y;
			const float dz = dst.z - src.z;
			const float hyp = sqrtf(dx * dx + dy * dy);
			Vec2 aim;
			aim.x = -atan2f(dz, hyp) * 57.2957795f;
			aim.y = atan2f(dy, dx) * 57.2957795f;
			Vec2 delta;
			delta.x = normalizeAngle(aim.x - current.x);
			delta.y = normalizeAngle(aim.y - current.y);
			return delta;
		};
	
		for (const auto& E : Entities)
		{
			if (!E.IsAlive())
				continue;
			// skip teammates unless DeathMatchMode is enabled
			if (!ESPConfig::DeathMatchMode && E.Controller.TeamID == Local.Controller.TeamID)
				continue;
	
			const Vec3 enemyPos = E.Pawn.Pos;
			Vec3 targetPos = enemyPos;
			const auto bone = E.GetBone();
			if (!bone.BonePosList.empty()) {
                size_t headIndex = head;
				if (headIndex < bone.BonePosList.size()) {
					targetPos = bone.BonePosList[headIndex].Pos;
				}
			}

			const float dx = localPos.x - enemyPos.x;
			const float dy = localPos.y - enemyPos.y;
			const float dz = localPos.z - enemyPos.z;
			const float dist = sqrtf(dx * dx + dy * dy + dz * dz);
			if (dist > 70.0f)
				continue;

			const Vec2 delta = calcAngleDelta(eyePos, targetPos, viewAngles);
			if (hypotf(delta.x, delta.y) > 40.0f)
				continue;

			const int enemyHp = E.Pawn.Health;
			const bool facing = fabsf(normalizeAngle(viewAngles.y - E.Pawn.ViewAngle.y)) <= 50.0f;
			if ((enemyHp <= 55 && enemyHp > 30) || facing)
			{
                attackCmd = "attack2";
				ExecuteCommand("+attack2");
                isAttacking = true;
                attackStartTime = GetTickCount64();
                return;
			}
			else
			{
                attackCmd = "attack";
				ExecuteCommand("+attack");
                isAttacking = true;
                attackStartTime = GetTickCount64();
                return;
			}
		}
	}

	void ZeusBot(const CEntity& Local) noexcept
	{
		if (Local.Pawn.WeaponName != "zeus") return;

        static bool isAttacking = false;
        static DWORD attackStartTime = 0;

        if (isAttacking) {
            if (GetTickCount64() - attackStartTime >= 1) {
                ExecuteCommand("-attack");
                isAttacking = false;
            }
            return;
        }

		DWORD uHandle = 0;
		if (!memoryManager.ReadMemory<DWORD>(Local.Pawn.Address + Offset.Pawn.iIDEntIndex, uHandle)) return;
		if (uHandle == -1) return;
		DWORD64 PawnAddress = CEntity::ResolveEntityHandle(uHandle);
		if (PawnAddress == 0) return;
		CEntity targetEntity;
		if (!targetEntity.UpdatePawn(PawnAddress)) return;
		if (targetEntity.Pawn.Address == 0 || MenuConfig::TeamCheck && targetEntity.Controller.TeamID == Local.Controller.TeamID) return;

		const Vec3 localPos = Local.Pawn.Pos;
		const Vec3 enemyPos = targetEntity.Pawn.Pos;
		const float dx = localPos.x - enemyPos.x;
		const float dy = localPos.y - enemyPos.y;
		const float dz = localPos.z - enemyPos.z;
		const float dist = sqrtf(dx * dx + dy * dy + dz * dz);

		if (dist > MiscCFG::AutoZeusDistance)
			return;

		ExecuteCommand("+attack");
        isAttacking = true;
        attackStartTime = GetTickCount64();
	}

	void AntiAFKKickUpdate() noexcept
	{
		if (!MiscCFG::AntiAFKKick) return;
		static DWORD64 s_lastTick = 0;
        static bool isMoving = false;

		DWORD64 now = GetTickCount64();
        
        if (isMoving) {
            mouse_event(MOUSEEVENTF_MOVE, -1, 0, 0, 0);
            isMoving = false;
            s_lastTick = now;
            return;
        }

		if (now - s_lastTick >= 5000) { // fixed 5s
			mouse_event(MOUSEEVENTF_MOVE, 1, 0, 0, 0);
            isMoving = true;
		}
	}

	namespace AutoAccept
	{
		static bool EnsureForegroundCS2()
		{
			HWND hwnd_cs2 = FindWindowA(NULL, "Counter-Strike 2");
			if (!hwnd_cs2)
				return false;
	
			// Attach thread input to allow us to set foreground window
			HWND hwndForeground = GetForegroundWindow();
			DWORD fgThread = hwndForeground ? GetWindowThreadProcessId(hwndForeground, nullptr) : 0;
			DWORD thisThread = GetCurrentThreadId();
			if (fgThread && fgThread != thisThread)
				AttachThreadInput(fgThread, thisThread, TRUE);
	
			ShowWindow(hwnd_cs2, SW_RESTORE);
			BringWindowToTop(hwnd_cs2);
			SetWindowPos(hwnd_cs2, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
			SetWindowPos(hwnd_cs2, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
			SetForegroundWindow(hwnd_cs2);
			SetActiveWindow(hwnd_cs2);
			SetFocus(hwnd_cs2);
	
			if (fgThread && fgThread != thisThread)
				AttachThreadInput(fgThread, thisThread, FALSE);
	
			// Small delay to let focus settle
			Sleep(80);
			return GetForegroundWindow() == hwnd_cs2;
		}
	
		static std::thread autoAcceptThread;
		static std::atomic<bool> autoAcceptRunning(false);
		static std::atomic<int> iterationCount(0);
		static const int kColorTolerance = 20; // tolerance for RGB matching
		static const int kDefaultIntervalMs = 1500; // baked-in interval
		static const int kDefaultMinPixels = 10000; // baked-in threshold
		
		void StartAutoAccept()
		{
			if (autoAcceptRunning.load()) return;
			
			autoAcceptRunning.store(true);
			autoAcceptThread = std::thread([]() {
				while (autoAcceptRunning.load())
				{
					if (MiscCFG::AutoAccept)
					{
						iterationCount++;
						
						if (DetectAcceptButton())
						{
							Log::Debug(std::string("[AutoAccept] [") + std::to_string(iterationCount.load()) + "] Found accept button! Clicking...");
						}
					}
					
					std::this_thread::sleep_for(std::chrono::milliseconds(kDefaultIntervalMs));
				}
			});
		}
		
		void StopAutoAccept()
		{
			if (!autoAcceptRunning.load()) return;
			
			autoAcceptRunning.store(false);
			
			if (autoAcceptThread.joinable())
			{
				autoAcceptThread.join();
			}
		}
		
		bool DetectAcceptButton()
		{
			// Use virtual screen to be robust on multi-monitor setups
			int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
			int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
			int screenWidth = GetSystemMetrics(SM_CXVIRTUALSCREEN);
			int screenHeight = GetSystemMetrics(SM_CYVIRTUALSCREEN);
			
			// Define region of interest around CS2 window if available, otherwise center of virtual screen
			RECT wndRect{};
			HWND hwnd_cs2_roi = FindWindowA(NULL, "Counter-Strike 2");
			int roiLeft = 0, roiTop = 0, roiRight = screenWidth, roiBottom = screenHeight;
			
			if (hwnd_cs2_roi && GetWindowRect(hwnd_cs2_roi, &wndRect))
			{
				int wndW = wndRect.right - wndRect.left;
				int wndH = wndRect.bottom - wndRect.top;
				int roiW = static_cast<int>(wndW * 0.6f);
				int roiH = static_cast<int>(wndH * 0.6f);
				int wndCX = wndRect.left + wndW / 2;
				int wndCY = wndRect.top + wndH / 2;
				roiLeft = max(0, wndCX - roiW / 2 - vx);
				roiTop = max(0, wndCY - roiH / 2 - vy);
				roiRight = min(screenWidth, roiLeft + roiW);
				roiBottom = min(screenHeight, roiTop + roiH);
			}
			else
			{
				int roiWidth = static_cast<int>(screenWidth * 0.5f);
				int roiHeight = static_cast<int>(screenHeight * 0.5f);
				roiLeft = (screenWidth - roiWidth) / 2;
				roiTop = (screenHeight - roiHeight) / 2;
				roiRight = roiLeft + roiWidth;
				roiBottom = roiTop + roiHeight;
			}

            int roiW = roiRight - roiLeft;
            int roiH = roiBottom - roiTop;
            if (roiW <= 0 || roiH <= 0) return false;

			// Create device context for screen
			HDC hdcScreen = GetDC(NULL);
			HDC hdcMem = CreateCompatibleDC(hdcScreen);
			HBITMAP hbmScreen = CreateCompatibleBitmap(hdcScreen, roiW, roiH);
			HBITMAP hbmOld = (HBITMAP)SelectObject(hdcMem, hbmScreen);
			
			// Copy ONLY the ROI
			BitBlt(hdcMem, 0, 0, roiW, roiH, hdcScreen, vx + roiLeft, vy + roiTop, SRCCOPY | CAPTUREBLT);
			
            // Get pixels using GetDIBits for performance
            BITMAPINFO bmi = {0};
            bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bmi.bmiHeader.biWidth = roiW;
            bmi.bmiHeader.biHeight = -roiH; // Top-down
            bmi.bmiHeader.biPlanes = 1;
            bmi.bmiHeader.biBitCount = 32;
            bmi.bmiHeader.biCompression = BI_RGB;

            std::vector<RGBQUAD> pixels(roiW * roiH);
            GetDIBits(hdcMem, hbmScreen, 0, roiH, pixels.data(), &bmi, DIB_RGB_COLORS);

			// Search for green pixels (CS2 accept button colors) within ROI
			long long sumX = 0, sumY = 0;
			int greenPixelCount = 0;
			int minX = INT_MAX, minY = INT_MAX, maxX = 0, maxY = 0;
			
			for (int i = 0; i < pixels.size(); ++i)
            {
                int y = i / roiW;
                int x = i % roiW;
                
                RGBQUAD& p = pixels[i];
                // Note: RGBQUAD is BGR (Blue, Green, Red, Reserved)
                if (IsGreenPixel(RGB(p.rgbRed, p.rgbGreen, p.rgbBlue)))
                {
                    greenPixelCount++;
                    int absX = x + vx + roiLeft; // Convert back to absolute screen coords
                    int absY = y + vy + roiTop;
                    sumX += absX;
                    sumY += absY;
                    if (absX < minX) minX = absX;
                    if (absY < minY) minY = absY;
                    if (absX > maxX) maxX = absX;
                    if (absY > maxY) maxY = absY;
                }
            }
			
			// Clean up GDI objects
			SelectObject(hdcMem, hbmOld);
			DeleteObject(hbmScreen);
			DeleteDC(hdcMem);
			ReleaseDC(NULL, hdcScreen);
			
			// Prefer bounding-box center to avoid centroid bias from gradients
			int bboxW = (maxX >= minX) ? (maxX - minX + 1) : 0;
			int bboxH = (maxY >= minY) ? (maxY - minY + 1) : 0;
			if (greenPixelCount >= kDefaultMinPixels && bboxW > 80 && bboxH > 30)
			{
				int centerX = (minX + maxX) / 2;
				int centerY = (minY + maxY) / 2;
				ClickAcceptButton(centerX, centerY);
				return true;
			}
	
			// Fallback: use centroid if bbox looks too small or fragmented
			if (greenPixelCount >= kDefaultMinPixels)
			{
				int centroidX = static_cast<int>(sumX / greenPixelCount);
				int centroidY = static_cast<int>(sumY / greenPixelCount);
				ClickAcceptButton(centroidX, centroidY);
				return true;
			}
			
			return false;
		}
		
		void ClickAcceptButton(int x, int y)
		{
			// Bring CS2 window to foreground to ensure click is received
			HWND hwnd_cs2 = FindWindowA(NULL, "Counter-Strike 2");
			if (hwnd_cs2)
				EnsureForegroundCS2();
	
			// Helper lambda to perform one click (SendInput + client messages)
			auto performClick = [&](int cx, int cy)
			{
				INPUT inputs[2] = {};
				inputs[0].type = INPUT_MOUSE;
				inputs[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
				inputs[1].type = INPUT_MOUSE;
				inputs[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
				SendInput(2, inputs, sizeof(INPUT));
	
				if (hwnd_cs2)
				{
					POINT ptClientTopLeft{ 0, 0 };
					ClientToScreen(hwnd_cs2, &ptClientTopLeft);
					int clientX = cx - ptClientTopLeft.x;
					int clientY = cy - ptClientTopLeft.y;
					LPARAM lParam = MAKELPARAM(clientX, clientY);
					PostMessage(hwnd_cs2, WM_LBUTTONDOWN, MK_LBUTTON, lParam);
					PostMessage(hwnd_cs2, WM_LBUTTONUP, 0, lParam);
				}
			};
	
			// Retry strategy: 3 rapid attempts with slight jitter (faster timings)
			for (int attempt = 0; attempt < 3; ++attempt)
			{
				int jitterX = x + (attempt == 0 ? 0 : (attempt == 1 ? 2 : -2));
				int jitterY = y-10;
				SetCursorPos(jitterX, jitterY);
				Sleep(attempt == 0 ? 45 : 25);
				performClick(jitterX, jitterY);
				Sleep(35); // allow UI to respond
			}
		}
		
		bool IsGreenPixel(COLORREF color)
		{
			// Extract RGB components
			int r = GetRValue(color);
			int g = GetGValue(color);
			int b = GetBValue(color);
			
			// Target colors for the Accept button
			const int r1 = 54, g1 = 183, b1 = 82;
			const int r2 = 20, g2 = 61, b2 = 11;
			
			auto withinTol = [&](int cr, int cg, int cb, int tr, int tg, int tb) -> bool {
				return abs(cr - tr) <= kColorTolerance && abs(cg - tg) <= kColorTolerance && abs(cb - tb) <= kColorTolerance;
			};
			
			// Strong match with tolerance or general green dominance
			if (withinTol(r, g, b, r1, g1, b1) || withinTol(r, g, b, r2, g2, b2))
				return true;
			
			if (g > r + 40 && g > b + 40 && g > 90)
				return true;
			
			return false;
		}
		
		void UpdateAutoAccept(const CEntity& LocalEntity)
		{
			// Run only if current map name indicates lobby (empty or "<empty>")
			const std::string mapName = Cheats::GetCurrentMapName();
			const bool lobby = (mapName.empty() || mapName == "<empty>" || LocalEntity.Controller.TeamID == 0);
			const bool shouldRun = MiscCFG::AutoAccept && lobby;
			if (shouldRun)
			{
				if (!autoAcceptRunning.load())
					StartAutoAccept();
			}
			else
			{
				if (autoAcceptRunning.load())
					StopAutoAccept();
			}
		}
	}
}
