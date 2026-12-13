#include "KunaiSkin.h"

#include <cmath>
#include <string>

namespace
{
	constexpr const char* s_szTexture = "israelpasta_kunai";
	constexpr const char* s_szMaterial = "israelpasta_kunai_mat";

	struct Point_t
	{
		float x, y;
	};

	bool InTriangle(const Point_t& p, const Point_t& a, const Point_t& b, const Point_t& c)
	{
		const float d1 = (p.x - b.x) * (a.y - b.y) - (a.x - b.x) * (p.y - b.y);
		const float d2 = (p.x - c.x) * (b.y - c.y) - (b.x - c.x) * (p.y - c.y);
		const float d3 = (p.x - a.x) * (c.y - a.y) - (c.x - a.x) * (p.y - a.y);
		const bool bNeg = d1 < 0.f || d2 < 0.f || d3 < 0.f;
		const bool bPos = d1 > 0.f || d2 > 0.f || d3 > 0.f;
		return !(bNeg && bPos);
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
			const auto Vertex = [&](float flDeg)
			{
				const float flRad = flDeg * 3.14159265f / 180.f;
				return Point_t{ tCenter.x + cosf(flRad) * flRadius, tCenter.y + sinf(flRad) * flRadius };
			};

			const Point_t a = Vertex(-90.f), b = Vertex(30.f), c = Vertex(150.f);
			const Point_t d = Vertex(90.f), e = Vertex(-30.f), f = Vertex(210.f);

			for (int y = 0; y < iHeight; y++)
			{
				for (int x = 0; x < iWidth; x++)
				{
					unsigned char* pPixel = pBits + (y * iWidth + x) * 4;
					const Point_t tPoint = { x + 0.5f, y + 0.5f };
					const bool bHandle = static_cast<float>(y) / iHeight > 0.66f;
					const bool bStar = InTriangle(tPoint, a, b, c) || InTriangle(tPoint, d, e, f);

					if (bHandle || bStar)
					{
						pPixel[0] = 36; pPixel[1] = 84; pPixel[2] = 185; pPixel[3] = 255;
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
