#pragma once
#include "../../../SDK/SDK.h"

class CKunaiSkin
{
public:
	void Initialize();
	void Shutdown();

	IMaterial* m_pMaterial = nullptr;
	bool m_bInitialized = false;
};

ADD_FEATURE(CKunaiSkin, KunaiSkin);
