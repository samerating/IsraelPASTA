#include "KunaiSkin.h"

#include <cmath>
#include <string>

namespace
{
	constexpr const char* s_szTexture = "slavicpasta_kunai";
	constexpr const char* s_szMaterial = "slavicpasta_kunai_mat";

	struct Point_t
	{
		float x, y;
	};

	float DistToSegmentSq(const Point_t& p, const Point_t& a, const Point_t& b)
	{
		const float fABx = b.x - a.x, fABy = b.y - a.y;
		const float fAPx = p.x - a.x, fAPy = p.y - a.y;
		const float flDenom = fABx * fABx + fABy * fABy;
		float flT = flDenom > 0.f ? (fAPx * fABx + fAPy * fABy) / flDenom : 0.f;
		if (flT < 0.f) flT = 0.f;
		if (flT > 1.f) flT = 1.f;
		const float fDx = fAPx - fABx * flT, fDy = fAPy - fABy * flT;
		return fDx * fDx + fDy * fDy;
	}

	bool OnKolovrat(const Point_t& p, const Point_t& tCenter, float flRadius)
	{
		const float flThick = flRadius * 0.055f;
		const float flThickSq = flThick * flThick;

		for (int i = 0; i < 8; i++)
		{
			const float flAngle = i * (3.14159265f / 4.f);
			const float fCos = cosf(flAngle), fSin = sinf(flAngle);
			const Point_t tInner = { tCenter.x + fCos * flRadius * 0.22f, tCenter.y + fSin * flRadius * 0.22f };
			const Point_t tOuter = { tCenter.x + fCos * flRadius, tCenter.y + fSin * flRadius };
			const Point_t tBend = { tOuter.x - fSin * flRadius * 0.42f, tOuter.y + fCos * flRadius * 0.42f };

			if (DistToSegmentSq(p, tInner, tOuter) < flThickSq ||
				DistToSegmentSq(p, tOuter, tBend) < flThickSq)
				return true;
		}
		return false;
	}

	class CKunaiTextureRegenerator : public ITextureRegenerator
	{
	public:
		void RegenerateTextureBits(ITexture* pTexture, IVTFTexture* pVTFTexture, Rect_t* pRect) override
		{
			if (!pVTFTexture)
				return;

			const int iWidth = pVTFTexture->Width(), iHeight = pVTFTexture->Height();
			unsigned char* pBits = pVTFTexture->ImageData(0, 0, 0);
			if (!pBits)
				return;

			const Point_t tCenter = { iWidth * 0.5f, iHeight * 0.5f };
			const float flRadius = iWidth * 0.22f;

			for (int y = 0; y < iHeight; y++)
			{
				for (int x = 0; x < iWidth; x++)
				{
					unsigned char* pPixel = pBits + (y * iWidth + x) * 4;
					const Point_t tPoint = { x + 0.5f, y + 0.5f };
					const bool bHandle = static_cast<float>(y) / iHeight > 0.66f;
					const bool bKolovrat = OnKolovrat(tPoint, tCenter, flRadius);

					if (bHandle || bKolovrat)
					{
						pPixel[0] = 190; pPixel[1] = 40; pPixel[2] = 40; pPixel[3] = 255;
					}
					else
					{
						pPixel[0] = 245; pPixel[1] = 245; pPixel[2] = 245; pPixel[3] = 255;
					}
				}
			}
		}

		void Release() override {}
	};

	static CKunaiTextureRegenerator s_Regen;
}

void CKunaiSkin::Initialize()
{
	if (m_bInitialized)
		return;
	m_bInitialized = true;

	ITexture* pTexture = I::MaterialSystem->CreateProceduralTexture(s_szTexture, "World", 256, 256, IMAGE_FORMAT_RGBA8888, 0);
	if (!pTexture)
		return;

	pTexture->SetTextureRegenerator(&s_Regen);
	pTexture->Download();

	const std::string sVMT =
		"\"UnlitGeneric\""
		"\n{"
		"\n\t\"$basetexture\" \"" + std::string(s_szTexture) + "\""
		"\n\t\"$vertexcolor\" \"1\""
		"\n\t\"$vertexalpha\" \"1\""
		"\n\t\"$nolod\" \"1\""
		"\n}";

	KeyValues* kv = new KeyValues(s_szMaterial);
	if (!kv->LoadFromBuffer(s_szMaterial, sVMT.c_str()))
		return;

	m_pMaterial = I::MaterialSystem->CreateMaterial(s_szMaterial, kv);
	if (m_pMaterial)
		m_pMaterial->IncrementReferenceCount();
}

void CKunaiSkin::Shutdown()
{
	if (!m_bInitialized)
		return;
	m_bInitialized = false;

	if (!m_pMaterial)
		return;

	m_pMaterial->DecrementReferenceCount();
	m_pMaterial->DeleteIfUnreferenced();
	m_pMaterial = nullptr;
}
