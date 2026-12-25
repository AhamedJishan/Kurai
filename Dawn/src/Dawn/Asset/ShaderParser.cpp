#include "ShaderParser.h"

#include <fstream>
#include <sstream>
#include <Dawn/Utils/Log.h>

namespace Dawn
{
	namespace
	{
		// Helper functions
		void GetFirstAndSecondWords(const std::string& line, std::string& first, std::string& second)
		{
			std::istringstream stream(line);
			stream >> first >> second;
		}
	}

	std::optional<ShaderSources> ParseShader(const std::string& path, const std::vector<std::string>& defines)
	{
		std::ifstream file(path);
		if (!file.is_open())
		{
			LOG_ERROR("Failed to open shader file: %s", path.c_str());
			return std::nullopt;
		}

		ShaderSources sources;
		std::string* currentSrc = nullptr;
		std::string line;
		unsigned int lineNumber = 0;

		while (std::getline(file, line))
		{
			++lineNumber;

			std::string first, second;
			GetFirstAndSecondWords(line, first, second);
			if (first == "#type")
			{
				if (second == "vertex")			currentSrc = &sources.vertex;
				else if (second == "fragment")	currentSrc = &sources.fragment;
				else if (second == "geometry")	currentSrc = &sources.geometry;
				else
				{
					LOG_ERROR("%s:%d: Unknown shader type '%s'", path.c_str(), lineNumber, second.c_str());
					return std::nullopt;
				}

				if (!currentSrc->empty())
				{
					LOG_ERROR("%s:%d: duplicate '%s' section", path.c_str(), lineNumber, second.c_str());
					return std::nullopt;
				}

				continue;	// never pass '#type...' line to glsl
			}

			if (!currentSrc)
				continue;

			*currentSrc += line + "\n";

			if (first == "#version")
			{
				for (const std::string& define : defines)
					*currentSrc += "#define " + define + "\n";
				*currentSrc += "#line " + std::to_string(lineNumber + 1) + "\n";
			}
		}

		if (sources.vertex.empty() || sources.fragment.empty())
		{
			LOG_ERROR("%s needs both vertex and fragment section", path.c_str());
			return std::nullopt;
		}

		return sources;
	}
}