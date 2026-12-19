#pragma once
#include "../../SDK/SDK.h"

#include <string>
#include <unordered_map>
#include <vector>

MAKE_SIGNATURE(GetItemSchema, "client.dll", "48 83 EC ? E8 ? ? ? ? 48 83 C0 ? 48 83 C4 ? C3 CC CC CC", 0x0);
MAKE_SIGNATURE(CEconItemSchema_GetAttributeDefinition, "client.dll", "89 54 24 ? 53 48 83 EC ? 48 8B D9 48 8D 54 24 ? 48 81 C1 ? ? ? ? E8 ? ? ? ? 8B D0 3B 83 ? ? ? ? 73 ? 8B 83 ? ? ? ? 83 F8 ? 74 ? 3B D0 7F ? 48 81 C3 ? ? ? ? 44 8B C2 83 FA ? 74 ? 48 8B 03 8B CA", 0x0);
MAKE_SIGNATURE(CAttributeList_SetRuntimeAttributeValue, "client.dll", "48 89 5C 24 10 55 56 57 48 8B EC 48 83 EC 50 44", 0x0);
MAKE_SIGNATURE(CClientState_ForceFullUpdate, "engine.dll", "40 53 48 83 EC ? 83 B9 ? ? ? ? ? 48 8B D9 74 ? E8", 0x0);

namespace SkinAttributes
{
	constexpr int paintkit_proto_def_index = 834;
	constexpr int is_festivized = 2053;
	constexpr int is_australium_item = 2027;
	constexpr int set_attached_particle = 134;
	constexpr int set_attached_particle_static = 370;
}

struct SkinAttribute_t
{
	int m_iIndex;
	float m_flValue;
};

class CSkinChanger
{
	std::unordered_map<int, std::vector<SkinAttribute_t>> m_mSkins = {};
	bool m_bLoaded = false;
	bool m_bForceUpdate = false;

public:
	void Initialize();
	void ApplySkins();

	void SetAttribute(int iWeapon, int iAttribute, float flValue);
	void SetPreset(int iPreset);
	void ResetCurrent();

	inline const std::vector<SkinAttribute_t>& GetAttributes(int iWeapon)
	{
		static const std::vector<SkinAttribute_t> s_Empty = {};
		auto it = m_mSkins.find(iWeapon);
		return it == m_mSkins.end() ? s_Empty : it->second;
	}

	int GetCurrentIndex() const { return m_iCurrentIndex; }

private:
	int m_iCurrentIndex = -1;
	void Save();
	void Load();
};

ADD_FEATURE(CSkinChanger, SkinChanger);
