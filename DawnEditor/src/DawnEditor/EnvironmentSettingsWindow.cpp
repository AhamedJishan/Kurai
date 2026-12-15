#include "EnvironmentSettingsWindow.h"

#include <string>
#include <vector>
#include <imgui/imgui.h>
#include <imgui/imgui_stdlib.h>
#include <Dawn/Core/Application.h>
#include <Dawn/Core/Scene.h>
#include <Dawn/Core/EnvironmentSettings.h>

namespace Dawn
{
	void EnvironmentSettingsWindow::Draw()
	{
		ImGui::Begin("Environment Settings");

		Scene* scene = Application::Get()->GetScene();
		if (!scene)
		{
			ImGui::End();
			return;
		}
		bool isSceneDirty = false;

		EnvironmentSettings& envSettings = scene->GetEnvironmentSettings();

		if (ImGui::BeginTable("Environment Settings properties", 2))
		{
			float availableWidth = ImGui::GetContentRegionAvail().x;
			ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthFixed, 0.4f * availableWidth);
			ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Bloom Radius");
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(-1);
			isSceneDirty |= ImGui::DragFloat("##Bloom Radius", &envSettings.bloomRadius, 0.01f, 0.0f, 0.0f, "%.6g");

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Bloom Strength");
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(-1);
			isSceneDirty |= ImGui::DragFloat("##Bloom Strength", &envSettings.bloomStrength, 0.01f, 0.0f, 0.0f, "%.6g");

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Fog Density");
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(-1);
			isSceneDirty |= ImGui::DragFloat("##Fog Density", &envSettings.fogDensity, 0.01f, 0.0f, 0.0f, "%.6g");

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Fog Color");
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(-1);
			isSceneDirty |= ImGui::DragFloat3("##Fog Color", &envSettings.fogColor[0], 0.1f, 0.0f, 0.0f, "%.6g");

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Ambient Color");
			ImGui::TableNextColumn();
			ImGui::SetNextItemWidth(-1);
			isSceneDirty |= ImGui::DragFloat3("##Ambient Color", &envSettings.ambientColor[0], 0.1f, 0.0f, 0.0f, "%.6g");

			ImGui::EndTable();
		}

		if (ImGui::CollapsingHeader("Directional Light", ImGuiTreeNodeFlags_DefaultOpen))
		{
			if (ImGui::BeginTable("Directional Light properties", 2))
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::Text("Intensity");
				ImGui::TableNextColumn();
				ImGui::SetNextItemWidth(-1);
				isSceneDirty |= ImGui::DragFloat("##Intensity", &envSettings.directionalLight.intensity, 0.01f, 0.0f, 0.0f, "%.6g");

				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::Text("Direction");
				ImGui::TableNextColumn();
				ImGui::SetNextItemWidth(-1);
				isSceneDirty |= ImGui::DragFloat3("##Direction", &envSettings.directionalLight.direction[0], 0.1f, 0.0f, 0.0f, "%.6g");

				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::Text("Color");
				ImGui::TableNextColumn();
				ImGui::SetNextItemWidth(-1);
				isSceneDirty |= ImGui::DragFloat3("##Color", &envSettings.directionalLight.color[0], 0.1f, 0.0f, 0.0f, "%.6g");

				ImGui::EndTable();
			}
		}

		if (ImGui::CollapsingHeader("Skybox", ImGuiTreeNodeFlags_DefaultOpen))
		{
			if (ImGui::BeginTable("Skybox properties", 2))
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::Text("Enable");
				ImGui::TableNextColumn();
				ImGui::SetNextItemWidth(-1);
				isSceneDirty |= ImGui::Checkbox("##Skybox Enable", &envSettings.skybox.enabled);

				static const std::vector<std::string> skyboxFaceNames = {"Right", "Left", "Top", "Bottom", "Front", "Back"};
				static std::vector<std::string> skyboxFaceTempPaths(6);

				for (unsigned int i = 0; i < SKYBOX_NUM_FACES; i++)
				{
					ImGui::PushID(skyboxFaceNames[i].c_str());
					ImGui::TableNextRow();
					ImGui::TableNextColumn();
					ImGui::Text("%s", skyboxFaceNames[i].c_str());
					ImGui::TableNextColumn();
					ImGui::SetNextItemWidth(-1);
					ImGui::InputText("##path", &skyboxFaceTempPaths[i], ImGuiInputTextFlags_EnterReturnsTrue);
					if (ImGui::IsItemDeactivatedAfterEdit())
					{
						envSettings.skybox.faces[i] = skyboxFaceTempPaths[i];
						isSceneDirty = true;
					}
					ImGui::PopID();
				}

				ImGui::EndTable();
			}
		}

		if (isSceneDirty)
			scene->MarkDirty();

		ImGui::End();
	}
}