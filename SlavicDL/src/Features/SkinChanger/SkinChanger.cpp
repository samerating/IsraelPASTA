#include "SkinChanger.h"

#include <cstring>
#include <fstream>

#include "../Configs/Configs.h"

static inline float IntToFloat(int iValue)
{
	float flValue = 0.f;
	std::memcpy(&flValue, &iValue, sizeof(flValue));
	return flValue;
}

static inline int FloatToInt(float flValue)
{
	int iValue = 0;
	std::memcpy(&iValue, &flValue, sizeof(iValue));
	return iValue;
}

void CSkinChanger::Initialize()
{
	Load();
}

void CSkinChanger::Save()
{
	const std::string sPath = F::Configs.m_sConfigPath + "skins.txt";
	std::ofstream f(sPath);
	if (!f)
		return;

	for (const auto& [iWeapon, vAttributes] : m_mSkins)
	{
		for (const auto& tAttribute : vAttributes)
			f << iWeapon << ' ' << tAttribute.m_iIndex << ' ' << tAttribute.m_flValue << '\n';
	}
}

void CSkinChanger::Load()
{
	if (m_bLoaded)
		return;
	m_bLoaded = true;

	const std::string sPath = F::Configs.m_sConfigPath + "skins.txt";
	std::ifstream f(sPath);
	if (!f)
		return;

	int iWeapon = 0, iAttribute = 0;
	float flValue = 0.f;
	while (f >> iWeapon >> iAttribute >> flValue)
		m_mSkins[iWeapon].push_back({ iAttribute, flValue });
}

void CSkinChanger::SetAttribute(int iWeapon, int iAttribute, float flValue)
{
	if (iWeapon < 0 || iAttribute <= 0)
		return;

	auto& vAttributes = m_mSkins[iWeapon];
	for (auto& tAttribute : vAttributes)
	{
		if (tAttribute.m_iIndex == iAttribute)
		{
			tAttribute.m_flValue = flValue;
			Save();
			m_bForceUpdate = true;
			return;
		}
	}

	vAttributes.push_back({ iAttribute, flValue });
	Save();
	m_bForceUpdate = true;
}

void CSkinChanger::SetPreset(int iPreset)
{
	if (m_iCurrentIndex < 0)
		return;

	ResetCurrent();

	switch (iPreset)
	{
	case 1: // Festivizer
		SetAttribute(m_iCurrentIndex, SkinAttributes::is_festivized, 1.f);
		break;
	case 2: // Australium
		SetAttribute(m_iCurrentIndex, SkinAttributes::is_australium_item, 1.f);
		break;
	case 3: // Unusual gun (hot)
		SetAttribute(m_iCurrentIndex, SkinAttributes::set_attached_particle, FloatToInt(701.f));
		SetAttribute(m_iCurrentIndex, SkinAttributes::set_attached_particle_static, FloatToInt(701.f));
		break;
	case 4: // Paintkit
		SetAttribute(m_iCurrentIndex, SkinAttributes::paintkit_proto_def_index, FloatToInt(1));
		break;
	default:
		break;
	}
}

void CSkinChanger::ResetCurrent()
{
	if (m_iCurrentIndex < 0)
		return;

	m_mSkins.erase(m_iCurrentIndex);
	Save();
	m_bForceUpdate = true;
}

void CSkinChanger::ApplySkins()
{
	Load();

	auto pLocal = H::Entities.GetLocal();
	if (!pLocal)
		return;

	if (m_bForceUpdate && I::ClientState)
	{
		S::CClientState_ForceFullUpdate.Call<void>(I::ClientState);
		m_bForceUpdate = false;
	}

	for (int iSlot = 0; iSlot < 3; iSlot++)
	{
		auto pWeapon = pLocal->GetWeaponFromSlot(iSlot);
		if (!pWeapon)
			continue;

		const int iIndex = pWeapon->m_iItemDefinitionIndex();
		if (iIndex == m_iCurrentIndex)
			continue;

		auto it = m_mSkins.find(iIndex);
		if (it == m_mSkins.end() || it->second.empty())
			continue;

		const auto pAttributeList = reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(pWeapon) + 3512);
		const int iCount = *reinterpret_cast<int*>(reinterpret_cast<uintptr_t>(pAttributeList) + 24);
		if (iCount > 0)
			continue;

		void* pSchema = S::GetItemSchema.Call<void*>();
		if (!pSchema)
			continue;

		for (const auto& tAttribute : it->second)
		{
			void* pDefinition = S::CEconItemSchema_GetAttributeDefinition.Call<void*>(pSchema, tAttribute.m_iIndex);
			if (!pDefinition)
				continue;
			S::CAttributeList_SetRuntimeAttributeValue.Call<void>(pAttributeList, pDefinition, tAttribute.m_flValue);
		}
	}

	auto pActive = H::Entities.GetWeapon();
	m_iCurrentIndex = pActive ? pActive->m_iItemDefinitionIndex() : -1;
}
