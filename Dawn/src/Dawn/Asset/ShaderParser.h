#pragma once

#include <string>
#include <vector>
#include <optional>

namespace Dawn
{
	struct ShaderSources
	{
		std::string vertex;
		std::string fragment;
		std::string geometry;
	};

	std::optional<ShaderSources> ParseShader(const std::string& path, const std::vector<std::string> &defines = {});
}