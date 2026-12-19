#include "Render.h"

#include <chrono>
#include <cmath>
#include <ctime>
#include <format>
#include <fstream>

#include "../Configs/Configs.h"
#include "../../Hooks/Direct3DDevice9.h"
#include <ImGui/imgui_impl_win32.h>
#include "Fonts/MaterialDesign/MaterialIcons.h"
#include "Fonts/MaterialDesign/IconDefinitions.h"
#include "Fonts/CascadiaMono/CascadiaMono.h"
#include "Fonts/Roboto/RobotoMedium.h"
#include "Fonts/Roboto/RobotoBlack.h"
#include "Menu/Menu.h"
#include "Menu/Components.h"

static double GetUsageSeconds()
{
	using clock = std::chrono::steady_clock;

	static double flTotal = 0.0;
	static clock::time_point tLast = clock::now();
	static clock::time_point tWrite = tLast;
	static bool bLoaded = false;

	if (!bLoaded)
	{
		bLoaded = true;
		if (std::ifstream f(F::Configs.m_sConfigPath + "slavicdl_usage.txt"); f)
			f >> flTotal;
	}

	const clock::time_point tNow = clock::now();
	const double flDelta = std::chrono::duration<double>(tNow - tLast).count();
	if (flDelta > 0.0 && flDelta < 86400.0)
		flTotal += flDelta;
	tLast = tNow;

	if (tNow - tWrite >= std::chrono::minutes(1))
	{
		std::ofstream f(F::Configs.m_sConfigPath + "slavicdl_usage.txt");
		if (f)
			f << std::fixed << flTotal;
		tWrite = tNow;
	}

	return flTotal;
}

static void DrawCornerKolovrat(ImDrawList* pDrawList, const ImVec2& vCenter, float flRadius, float flRot)
{
	const ImU32 tWhite = ImColor(245, 245, 245, 255);
	const ImU32 tBlack = ImColor(10, 10, 10, 255);
	const ImU32 tRed = ImColor(190, 40, 40, 255);

	const auto Point = [&](float flAngle, float flDist)
	{
		return ImVec2(vCenter.x + cosf(flAngle) * flDist, vCenter.y + sinf(flAngle) * flDist);
	};

	pDrawList->AddCircle(vCenter, flRadius * 1.25f, tRed, 40, 1.5f);
	pDrawList->AddCircle(vCenter, flRadius * 1.08f, tWhite, 40, 1.f);

	for (int i = 0; i < 8; i++)
	{
		const float flAngle = flRot + i * (3.14159265f / 4.f);
		const ImVec2 pInner = Point(flAngle, flRadius * 0.22f);
		const ImVec2 pOuter = Point(flAngle, flRadius);
		const ImVec2 pBend = Point(flAngle + 3.14159265f / 2.f, flRadius * 0.42f) + pOuter - vCenter;

		pDrawList->AddLine(pInner, pOuter, tWhite, 4.f);
		pDrawList->AddLine(pOuter, pBend, tWhite, 4.f);
		pDrawList->AddLine(pInner, pOuter, tBlack, 2.f);
		pDrawList->AddLine(pOuter, pBend, tBlack, 2.f);
		pDrawList->AddCircleFilled(pOuter, 2.f, tWhite, 8);
		pDrawList->AddCircleFilled(pBend, 2.f, tWhite, 8);
	}
}

static void DrawCornerInfo()
{
	static const char* szTitles[] = {
		"SlavicDL", "SlavicDL: Kolovrat", "SlavicDL: Steel Oath", "SlavicDL: Northern Wind",
		"SlavicDL: Ancient Rune", "SlavicDL: Iron Will", "SlavicDL: Winter Dawn", "SlavicDL: Eternal Circle"
	};

	const int iIndex = static_cast<int>(GetUsageSeconds() / 36000.0) % (sizeof(szTitles) / sizeof(szTitles[0]));

	const char* szUser = I::SteamFriends ? I::SteamFriends->GetPersonaName() : "Unknown";
	time_t tNow = time(nullptr);
	tm tLocal = {};
	localtime_s(&tLocal, &tNow);
	char szTime[64] = {};
	strftime(szTime, sizeof(szTime), "%H:%M:%S", &tLocal);

	ImDrawList* pDraw = ImGui::GetBackgroundDrawList();
	const ImVec2 vPos(16.f, 16.f);
	const ImU32 tText = ImColor(245, 245, 245, 255);

	pDraw->AddRectFilled(vPos - ImVec2(8.f, 8.f), vPos + ImVec2(400.f, 58.f), ImColor(8, 8, 8, 220), 6.f);
	pDraw->AddRect(vPos - ImVec2(8.f, 8.f), vPos + ImVec2(400.f, 58.f), ImColor(190, 40, 40, 200), 6.f, 1.f);

	DrawCornerKolovrat(pDraw, vPos + ImVec2(18.f, 18.f), 14.f, ImGui::GetTime() * 8.f);

	pDraw->AddText(vPos + ImVec2(42.f, 0.f), tText, std::format("SlavicDL | {}", szTitles[iIndex]).c_str());
	pDraw->AddText(vPos + ImVec2(42.f, 16.f), tText, std::format("Steam: {}", szUser).c_str());
	pDraw->AddText(vPos + ImVec2(42.f, 32.f), tText, std::format("Time: {}", szTime).c_str());
}

static void DrawStartupSplash()
{
	static std::chrono::steady_clock::time_point tStart = std::chrono::steady_clock::now();
	static bool bDone = false;
	if (bDone)
		return;

	const float flElapsed = std::chrono::duration<float>(std::chrono::steady_clock::now() - tStart).count();
	if (flElapsed > 2.5f)
	{
		bDone = true;
		return;
	}

	ImDrawList* pDraw = ImGui::GetBackgroundDrawList();
	const ImVec2 vCenter = ImGui::GetIO().DisplaySize * 0.5f;
	const ImVec2 vMin = vCenter - ImVec2(220.f, 90.f);
	const ImVec2 vMax = vCenter + ImVec2(220.f, 90.f);

	pDraw->AddRectFilled(vMin, vMax, ImColor(12, 14, 20, 245), 8.f);
	pDraw->AddRect(vMin, vMax, ImColor(190, 40, 40, 255), 8.f, 1.f);

	DrawCornerKolovrat(pDraw, vCenter + ImVec2(-140.f, 0.f), 52.f, ImGui::GetTime() * 14.f);
	pDraw->AddText(vCenter + ImVec2(-60.f, -30.f), ImColor(245, 245, 245, 255), "SlavicDL");
	pDraw->AddText(vCenter + ImVec2(-60.f, 6.f), ImColor(190, 40, 40, 255), "CHEAT");
}

void CRender::Render(IDirect3DDevice9* pDevice)
{
	static std::once_flag tFlag; std::call_once(tFlag, [&]
	{
		Initialize(pDevice);
	});

	LoadColors();
	{
		static float flStaticScale = Vars::Menu::Scale.Value;
		float flOldScale = flStaticScale;
		float flNewScale = flStaticScale = Vars::Menu::Scale.Value;
		if (flNewScale != flOldScale)
			Reload();
	}

	DWORD dwOldRGB; pDevice->GetRenderState(D3DRS_SRGBWRITEENABLE, &dwOldRGB);
	pDevice->SetRenderState(D3DRS_SRGBWRITEENABLE, false);
	ImGui_ImplDX9_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	if (Vars::Visuals::UI::CornerInfo.Value && !SDK::HideCheat())
		DrawCornerInfo();

	if (!SDK::HideCheat())
		DrawStartupSplash();

	{
		static Vec3 vLastAngles = {};
		const Vec3 vAngles = I::EngineClient->GetViewAngles();
		const float flDelta = fabsf(Math::NormalizeAngle(vAngles.y - vLastAngles.y)) + fabsf(Math::NormalizeAngle(vAngles.x - vLastAngles.x));
		vLastAngles = vAngles;

		if (Vars::Visuals::Comfort::MotionBlur.Value && flDelta > 0.f && !SDK::HideCheat())
		{
			float flAlpha = flDelta * Vars::Visuals::Comfort::MotionBlurStrength.Value / 90.f;
			if (flAlpha > 0.5f) flAlpha = 0.5f;

			const Color_t& tColor = Vars::Visuals::Comfort::OutlineColor.Value;
			ImGui::GetBackgroundDrawList()->AddRectFilled({ 0.f, 0.f }, ImGui::GetIO().DisplaySize,
				ImColor(tColor.r / 255.f, tColor.g / 255.f, tColor.b / 255.f, flAlpha));
		}
	}

	if (!SDK::HideCheat())
		F::Menu.Render();

	ImGui::EndFrame();
	ImGui::Render();
	ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
	pDevice->SetRenderState(D3DRS_SRGBWRITEENABLE, dwOldRGB);
}

void CRender::LoadColors()
{
	using namespace ImGui;

	Accent = ColorByteToFloat(Vars::Menu::Theme::Accent.Value);
	Background0 = ColorByteToFloat(Vars::Menu::Theme::Background.Value);
	Background0p5 = ColorByteToFloat(Vars::Menu::Theme::Background.Value.Lerp({ 127, 127, 127 }, 0.5f / 9, LerpEnum::NoAlpha));
	Background1 = ColorByteToFloat(Vars::Menu::Theme::Background.Value.Lerp({ 127, 127, 127 }, 1.f / 9, LerpEnum::NoAlpha));
	Background1p5 = ColorByteToFloat(Vars::Menu::Theme::Background.Value.Lerp({ 127, 127, 127 }, 1.5f / 9, LerpEnum::NoAlpha));
	Background1p5L = { Background1p5.Value.x * 1.1f, Background1p5.Value.y * 1.1f, Background1p5.Value.z * 1.1f, Background1p5.Value.w };
	Background2 = ColorByteToFloat(Vars::Menu::Theme::Background.Value.Lerp({ 127, 127, 127 }, 2.f / 9, LerpEnum::NoAlpha));
	Inactive = ColorByteToFloat(Vars::Menu::Theme::Inactive.Value);
	Active = ColorByteToFloat(Vars::Menu::Theme::Active.Value);

	ImVec4* colors = GetStyle().Colors;
	colors[ImGuiCol_Border] = Background2;
	colors[ImGuiCol_Button] = {};
	colors[ImGuiCol_ButtonHovered] = {};
	colors[ImGuiCol_ButtonActive] = {};
	colors[ImGuiCol_FrameBg] = Background1p5;
	colors[ImGuiCol_FrameBgHovered] = Background1p5L;
	colors[ImGuiCol_FrameBgActive] = Background1p5;
	colors[ImGuiCol_Header] = {};
	colors[ImGuiCol_HeaderHovered] = { Background1p5L.Value.x * 1.1f, Background1p5L.Value.y * 1.1f, Background1p5L.Value.z * 1.1f, Background1p5.Value.w }; // divd by 1.1
	colors[ImGuiCol_HeaderActive] = Background1p5;
	colors[ImGuiCol_ModalWindowDimBg] = { Background0.Value.x, Background0.Value.y, Background0.Value.z, 0.4f };
	colors[ImGuiCol_PopupBg] = Background1p5L;
	colors[ImGuiCol_ResizeGrip] = {};
	colors[ImGuiCol_ResizeGripActive] = {};
	colors[ImGuiCol_ResizeGripHovered] = {};
	colors[ImGuiCol_ScrollbarBg] = {};
	colors[ImGuiCol_Text] = Active;
	colors[ImGuiCol_WindowBg] = {};
}

void CRender::LoadFonts()
{
	using namespace ImGui;

	auto& io = GetIO();

	if (static bool bLoaded = false; !bLoaded)
		bLoaded = true;
	else
		io.Fonts->Clear();

	ImFontConfig tFontConfig;
	tFontConfig.OversampleH = 2;
#ifndef SLAVICDL_CUSTOM_FONTS
	FontSmall = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\verdana.ttf)", H::Draw.Scale(11), &tFontConfig);
	FontRegular = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\verdana.ttf)", H::Draw.Scale(13), &tFontConfig);
	FontBold = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\verdanab.ttf)", H::Draw.Scale(13), &tFontConfig);
	FontLarge = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\verdana.ttf)", H::Draw.Scale(14), &tFontConfig);
	FontMono = io.Fonts->AddFontFromFileTTF(R"(C:\Windows\Fonts\cour.ttf)", H::Draw.Scale(16), &tFontConfig); // windows mono font installed by default
#else
	FontSmall = io.Fonts->AddFontFromMemoryCompressedTTF(RobotoMedium_compressed_data, RobotoMedium_compressed_size, H::Draw.Scale(12), &tFontConfig);
	FontRegular = io.Fonts->AddFontFromMemoryCompressedTTF(RobotoMedium_compressed_data, RobotoMedium_compressed_size, H::Draw.Scale(13), &tFontConfig);
	FontBold = io.Fonts->AddFontFromMemoryCompressedTTF(RobotoBlack_compressed_data, RobotoBlack_compressed_size, H::Draw.Scale(13), &tFontConfig);
	FontLarge = io.Fonts->AddFontFromMemoryCompressedTTF(RobotoMedium_compressed_data, RobotoMedium_compressed_size, H::Draw.Scale(15), &tFontConfig);
	FontMono = io.Fonts->AddFontFromMemoryCompressedTTF(CascadiaMono_compressed_data, CascadiaMono_compressed_size, H::Draw.Scale(15), &tFontConfig);
#endif

	ImFontConfig tIconConfig;
	tIconConfig.PixelSnapH = true;
	IconFont = io.Fonts->AddFontFromMemoryCompressedTTF(MaterialIcons_compressed_data, MaterialIcons_compressed_size, H::Draw.Scale(16), &tIconConfig);

	io.Fonts->Build();
	io.ConfigDebugHighlightIdConflicts = false;
}

void CRender::LoadStyle()
{
	using namespace ImGui;

	auto& style = GetStyle();
	style.ButtonTextAlign = { 0.5f, 0.5f };
	style.CellPadding = { H::Draw.Scale(4), 0 };
	style.ChildBorderSize = 0.f;
	style.ChildRounding = H::Draw.Scale(4);
	style.FrameBorderSize = 0.f;
	style.FramePadding = { 0, 0 };
	style.FrameRounding = H::Draw.Scale(4);
	style.ItemInnerSpacing = { 0, 0 };
	style.ItemSpacing = { H::Draw.Scale(8), H::Draw.Scale(8) };
	style.PopupBorderSize = 0.f;
	style.PopupRounding = H::Draw.Scale(4);
	style.ScrollbarSize = 6.f + H::Draw.Scale(3);
	style.ScrollbarRounding = 0.f;
	style.WindowBorderSize = 0.f;
	style.WindowPadding = { 0, 0 };
	style.WindowRounding = H::Draw.Scale(4);
}

void CRender::Initialize(IDirect3DDevice9* pDevice)
{
	ImGui::CreateContext();
	ImGui_ImplWin32_Init(WndProc::hwWindow);
	ImGui_ImplDX9_Init(pDevice);

	auto& io = ImGui::GetIO();
	//io.IniFilename = nullptr;
	io.LogFilename = nullptr;

	LoadFonts();
	LoadStyle();

	m_bLoaded = true;
}

void CRender::Reload()
{
	m_bLoaded = false;

	LoadFonts();
	LoadStyle();

	m_bLoaded = true;
}