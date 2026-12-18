#pragma once
#include "../../SDK/SDK.h"

#include <string>
#include <vector>

struct MusicTrack_t
{
	std::string m_sName;
	std::string m_sPath;
};

class CMusic
{
public:
	void Initialize();
	void Shutdown();
	void Play();
	void Update();
	void Next();

	bool m_bEnabled = true;
	bool m_bPlaying = false;
	size_t m_iCurrent = 0;
	std::vector<MusicTrack_t> m_vTracks = {};
	std::string m_sLastError = {};
};

ADD_FEATURE(CMusic, Music);
