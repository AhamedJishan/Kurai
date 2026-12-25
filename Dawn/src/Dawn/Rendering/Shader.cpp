#include "Shader.h"
#include "Dawn/Utils/Log.h"

#include <fstream>
#include <sstream>
#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

namespace Dawn
{
	Shader::Shader(const std::string& vertexSrc, const std::string& fragmentSrc, const std::string& geometrySrc)
	{
		bool isGeometrySrcAvailable = !geometrySrc.empty();

		unsigned int vertexShader = 0;
		unsigned int fragmentShader = 0;
		unsigned int geometryShader = 0;

		vertexShader = CreateShader(vertexSrc, GL_VERTEX_SHADER);
		if (vertexShader == 0)
		{
			return;
		}

		fragmentShader = CreateShader(fragmentSrc, GL_FRAGMENT_SHADER);
		if (fragmentShader == 0)
		{
			glDeleteShader(vertexShader);
			return;
		}

		if (isGeometrySrcAvailable)
		{
			geometryShader = CreateShader(geometrySrc, GL_GEOMETRY_SHADER);
			if (fragmentShader == 0)
			{
				glDeleteShader(vertexShader);
				glDeleteShader(fragmentShader);
				return;
			}
		}

		LoadProgram(vertexShader, fragmentShader, geometryShader);

		glDeleteShader(vertexShader);
		glDeleteShader(fragmentShader);
		glDeleteShader(geometryShader);
	}

	Shader::~Shader()
	{
		if (mId != 0)
			glDeleteProgram(mId);
	}

	void Shader::Bind()
	{
		if (mId == 0)
		{
			LOG_WARN("Tried to bind and invalid shader program!");
			return;
		}

		glUseProgram(mId);
	}

	bool Shader::LoadProgram(unsigned int vertexShaderId, unsigned int fragmentShaderId, unsigned int geometryShaderId)
	{
		mId = glCreateProgram();
		glAttachShader(mId, vertexShaderId);
		glAttachShader(mId, fragmentShaderId);
		if (geometryShaderId != 0) 
			glAttachShader(mId, geometryShaderId);
		glLinkProgram(mId);

		int program_linked;
		glGetProgramiv(mId, GL_LINK_STATUS, &program_linked);
		if (program_linked != GL_TRUE)
		{
			int log_length = 0;
			char message[1024];
			glGetProgramInfoLog(mId, 1024, &log_length, message);

			LOG_ERROR("Shader program creation Error: %s", message);

			glDeleteProgram(mId);
			mId = 0;

			return false;
		}

		return true;
	}

	unsigned int Shader::CreateShader(const std::string& shaderSrc, int glShaderType)
	{
		unsigned int shaderId = glCreateShader(glShaderType);

		const char* contents = shaderSrc.c_str();
		glShaderSource(shaderId, 1, &contents, NULL);
		glCompileShader(shaderId);
		if (!IsCompiled(shaderId))
		{
			glDeleteShader(shaderId);
			return 0;
		}

		return shaderId;
	}

	bool Shader::IsCompiled(unsigned int shaderId)
	{
		int shaderCompiled;
		glGetShaderiv(shaderId, GL_COMPILE_STATUS, &shaderCompiled);
		if (shaderCompiled != GL_TRUE)
		{
			int log_length = 0;
			char message[1024];
			glGetShaderInfoLog(shaderId, 1024, &log_length, message);
			LOG_ERROR("Compilation Error: %s", message);
			return false;
		}

		return true;
	}


	// Uniforms ------------------------------
	int Shader::GetUniformLocation(const std::string& name) const
	{
		if (mId == 0)
		{
			LOG_WARN("Tried to set uniform '%s' set on invalid shader program", name.c_str());
			return -1;
		}

		int location = glGetUniformLocation(mId, name.c_str());

		// This is needed but not every frame
		// so disabling for now
		//if (location == -1)
		//	LOG_WARN("Uniform not found: %s", name.c_str());

		return location;
	}

	void Shader::SetInt(const std::string& name, int value) const
	{
		int location = GetUniformLocation(name);
		if (location != -1)
			glUniform1i(location, value);
	}

	void Shader::SetBool(const std::string& name, bool value) const
	{
		int location = GetUniformLocation(name);
		if (location != -1)
			glUniform1i(location, value ? 1 : 0);
	}

	void Shader::SetFloat(const std::string& name, float value) const
	{
		int location = GetUniformLocation(name);
		if (location != -1)
			glUniform1f(location, value);
	}

	void Shader::SetFloats(const std::string& name, const float* values, int count) const
	{
		int location = GetUniformLocation(name);
		if (location != -1 && count != 0)
			glUniform1fv(location, count, values);
	}

	void Shader::SetVec2(const std::string& name, const glm::vec2& value) const
	{
		int location = GetUniformLocation(name);
		if (location != -1)
			glUniform2f(location, value.x, value.y);
	}

	void Shader::SetVec3(const std::string& name, const glm::vec3& value) const
	{
		int location = GetUniformLocation(name);
		if (location != -1)
			glUniform3f(location, value.x, value.y, value.z);
	}

	void Shader::SetVec3s(const std::string& name, const const glm::vec3* values, int count) const
	{
		int location = GetUniformLocation(name);
		if (location != -1 && count != 0)
			glUniform3fv(location, count, glm::value_ptr(values[0]));
	}

	void Shader::SetVec4s(const std::string& name, const glm::vec4* values, int count) const
	{
		int location = GetUniformLocation(name);
		if (location != -1 && count != 0)
			glUniform4fv(location, count, glm::value_ptr(values[0]));
	}

	void Shader::SetMat4(const std::string& name, const glm::mat4& value) const
	{
		int location = GetUniformLocation(name);
		if (location != -1)
			glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value));
	}

	void Shader::SetMat4s(const std::string& name, const std::vector<glm::mat4>& values) const
	{
		int location = GetUniformLocation(name);
		if (location != -1 && values.size() != 0)
			glUniformMatrix4fv(location, values.size(), GL_FALSE, glm::value_ptr(values[0]));
	}
}