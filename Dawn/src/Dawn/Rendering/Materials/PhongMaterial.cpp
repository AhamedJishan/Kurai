#include "PhongMaterial.h"

#include "Dawn/Asset/Assets.h"
#include "Dawn/Asset/RawMaterial.h"
#include "Dawn/Rendering/Shader.h"
#include "Dawn/Rendering/Texture.h"

namespace Dawn
{
	PhongMaterial::PhongMaterial() {}

	PhongMaterial::~PhongMaterial() {}

	const char* PhongMaterial::GetName() const
	{
		return "Assets/Shaders/phong.glsl";
	}

	PhongMaterial* PhongMaterial::CreateFromRaw(const RawMaterial* rawMaterial)
	{
		if (!rawMaterial)
			return nullptr;

		PhongMaterial* phongMaterial = new PhongMaterial();

		Texture* albedoMap = nullptr;
		Texture* diffuseMap = nullptr;
		Texture* specularMap = nullptr;
		Texture* normalMap = nullptr;
		Texture* heightMap = nullptr;
		Texture* emissiveMap = nullptr;

		if (!rawMaterial->GetAlbedoTexturePath().empty())	albedoMap = Assets::GetTexture(rawMaterial->GetAlbedoTexturePath());
		if (!rawMaterial->GetDiffuseTexturePath().empty())	diffuseMap = Assets::GetTexture(rawMaterial->GetDiffuseTexturePath());
		if (!rawMaterial->GetSpecularTexturePath().empty()) specularMap = Assets::GetTexture(rawMaterial->GetSpecularTexturePath());
		if (!rawMaterial->GetNormalTexturePath().empty())	normalMap = Assets::GetTexture(rawMaterial->GetNormalTexturePath());
		if (!rawMaterial->GetHeightTexturePath().empty())	heightMap = Assets::GetTexture(rawMaterial->GetHeightTexturePath());
		if (!rawMaterial->GetEmissiveTexturePath().empty())	emissiveMap = Assets::GetTexture(rawMaterial->GetEmissiveTexturePath());

		phongMaterial->SetDiffuseColor(rawMaterial->GetDiffuseColor());
		phongMaterial->SetSpecularColor(rawMaterial->GetSpecularColor());
		phongMaterial->SetEmissiveColor(rawMaterial->GetEmissiveColor());
		phongMaterial->SetShininess(rawMaterial->GetShininess());

		if (diffuseMap)
			phongMaterial->SetDiffuseMap(diffuseMap);
		else if (albedoMap)	
			phongMaterial->SetDiffuseMap(albedoMap);

		if (specularMap)
			phongMaterial->SetSpecularMap(specularMap);

		if (normalMap) 
			phongMaterial->SetNormalMap(normalMap);
		else if (heightMap)
			phongMaterial->SetNormalMap(heightMap);

		if (emissiveMap)
			phongMaterial->SetEmissiveMap(emissiveMap);

		return phongMaterial;
	}
	
	void PhongMaterial::Apply(const Shader* shader)
	{
		// Renderer would bind Shader

		if (mDiffuseMap)
		{
			mDiffuseMap->Bind(1);
			shader->SetInt("u_DiffuseTexture", 1);
			shader->SetBool("u_HasDiffuseMap", true);
		}
		else
			shader->SetBool("u_HasDiffuseMap", false);

		if (mSpecularMap)
		{
			mSpecularMap->Bind(2);
			shader->SetInt("u_SpecularTexture", 2);
			shader->SetBool("u_HasSpecularMap", true);
		}
		else
			shader->SetBool("u_HasSpecularMap", false);

		if (mNormalMap)
		{
			mNormalMap->Bind(3);
			shader->SetInt("u_NormalTexture", 3);
			shader->SetBool("u_HasNormalMap", true);
		}
		else
			shader->SetBool("u_HasNormalMap", false);

		if (mEmissiveMap)
		{
			mEmissiveMap->Bind(4);
			shader->SetInt("u_EmissiveTexture", 4);
			shader->SetBool("u_HasEmissiveMap", true);
		}
		else
			shader->SetBool("u_HasEmissiveMap", false);

		shader->SetVec3("u_DiffuseColor", mDiffuseColor);
		shader->SetVec3("u_SpecularColor", mSpecularColor);
		shader->SetVec3("u_EmissiveColor", mEmissiveColor);
		shader->SetFloat("u_Shininess", mShininess);
	}
}