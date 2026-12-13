#pragma once
#include "../../../SDK/SDK.h"

class CKunaiSkin
{
public:
	void Initialize();
	void Shutdown();

	IMaterial* m_pMaterial = nullptr;
};

ADD_FEATURE(CKunaiSkin, KunaiSkin);
