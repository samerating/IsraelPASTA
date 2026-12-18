#include "Music.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <windows.h>
#include <mciapi.h>

#pragma comment(lib, "winmm.lib")

namespace
{
	constexpr const char* s_szAlias = "slavicpasta_music";

	extern "C" IMAGE_DOS_HEADER __ImageBase;

	std::filesystem::path GetMusicPath()
	{
		HMODULE hModule = nullptr;
		GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(&__ImageBase), &hModule);
		if (hModule)
		{
			char szPath[MAX_PATH] = {};
			if (GetModuleFileNameA(hModule, szPath, MAX_PATH))
			{
				std::filesystem::path tDir = std::filesystem::path(szPath).parent_path();
				std::filesystem::path tPath = tDir / "music";
				if (std::filesystem::exists(tPath))
					return tPath;

				std::filesystem::path tParent = tDir.parent_path() / "music";
				if (std::filesystem::exists(tParent))
					return tParent;
			}
		}

		std::filesystem::path tWorking = std::filesystem::current_path() / "SlavicPASTA" / "music";
		if (std::filesystem::exists(tWorking))
			return tWorking;

		std::filesystem::path tLocal = std::filesystem::current_path() / "music";
		if (std::filesystem::exists(tLocal))
			return tLocal;

		static const std::filesystem::path s_apFallbacks[] = {
			"C:/Program Files (x86)/Steam/steamapps/common/Team Fortress 2/SlavicPASTA/music",
			"C:/Program Files/Steam/steamapps/common/Team Fortress 2/SlavicPASTA/music"
		};
		for (const auto& tPath : s_apFallbacks)
		{
			if (std::filesystem::exists(tPath))
				return tPath;
		}

		return {};
	}

	bool OpenTrack(const std::string& sPath)
	{
		if (mciSendStringA(std::format("open \"{}\" alias {}", sPath, s_szAlias).c_str(), nullptr, 0, nullptr) == 0)
			return true;

		std::string sExt = std::filesystem::path(sPath).extension().string();
		std::transform(sExt.begin(), sExt.end(), sExt.begin(), ::tolower);
		const char* szType = sExt == ".wav" ? "waveaudio" : "mpegaudio";
		return mciSendStringA(std::format("open \"{}\" type {} alias {}", sPath, szType, s_szAlias).c_str(), nullptr, 0, nullptr) == 0;
	}

	void Send(const char* sFormat, ...)
	{
		char szCommand[1024] = {};
		va_list args;
		va_start(args, sFormat);
		vsnprintf(szCommand, sizeof(szCommand), sFormat, args);
		va_end(args);
		mciSendStringA(szCommand, nullptr, 0, nullptr);
	}
}

void CMusic::Shutdown()
{
	if (m_bPlaying)
	{
		Send("stop {}", s_szAlias);
		Send("close {}", s_szAlias);
		m_bPlaying = false;
	}
	m_vTracks.clear();
}

void CMusic::Initialize()
{
	Shutdown();
	m_sLastError.clear();

	auto tPath = GetMusicPath();
	if (tPath.empty())
	{
		m_sLastError = "music folder not found";
		return;
	}

	std::error_code tError;
	for (const auto& tEntry : std::filesystem::directory_iterator(tPath, tError))
	{
		if (tError || !tEntry.is_regular_file(tError))
			continue;

		std::string sExt = tEntry.path().extension().string();
		std::transform(sExt.begin(), sExt.end(), sExt.begin(), ::tolower);
		if (sExt != ".mp3" && sExt != ".wav" && sExt != ".ogg" && sExt != ".m4a" && sExt != ".aac")
			continue;

		m_vTracks.push_back({ tEntry.path().filename().string(), tEntry.path().string() });
	}

	std::sort(m_vTracks.begin(), m_vTracks.end(), [](const MusicTrack_t& a, const MusicTrack_t& b)
	{
		return a.m_sName < b.m_sName;
	});

	m_iCurrent = 0;
}

void CMusic::Play()
{
	if (m_bPlaying || m_vTracks.empty())
		return;

	const std::string& sPath = m_vTracks[m_iCurrent].m_sPath;
	if (OpenTrack(sPath))
	{
		Send("play {}", s_szAlias);
		m_bPlaying = true;
	}
	else
		m_sLastError = "could not open track";
}

void CMusic::Next()
{
	if (m_vTracks.empty())
		return;

	if (m_bPlaying)
	{
		Send("stop {}", s_szAlias);
		Send("close {}", s_szAlias);
		m_bPlaying = false;
	}

	m_iCurrent = (m_iCurrent + 1) % m_vTracks.size();
	const std::string& sPath = m_vTracks[m_iCurrent].m_sPath;
	if (OpenTrack(sPath))
	{
		Send("play {}", s_szAlias);
		m_bPlaying = true;
	}
}

void CMusic::Update()
{
	if (!m_bEnabled || !m_bPlaying || m_vTracks.empty())
	{
		if (m_bPlaying && !m_bEnabled)
		{
			Send("stop {}", s_szAlias);
			Send("close {}", s_szAlias);
			m_bPlaying = false;
		}
		return;
	}

	char szMode[64] = {};
	mciSendStringA(std::format("status {} mode", s_szAlias).c_str(), szMode, sizeof(szMode), nullptr);
	if (std::string(szMode) == "stopped")
		Next();
}
