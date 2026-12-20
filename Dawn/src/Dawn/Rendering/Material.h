#pragma once

namespace Dawn
{
	// forward declaration
	class Shader;

	class Material
	{
	public:
		virtual ~Material() = default;

		// Texture slot 0 is reserved for Shadowmap
		virtual void Apply(const Shader* shader) = 0;
		virtual const char* GetName() const = 0;
	};
}