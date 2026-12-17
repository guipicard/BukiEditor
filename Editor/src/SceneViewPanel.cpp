#pragma once
#include "SceneViewPanel.h"

#include "EditorViewportHelpers.h"

#include "imgui.h"
#include "imgui_internal.h"

#include "Engine.h"
#include "Entity.h"
#include "IAssetBehavior.h"
#include "AssetType.h"
#include "EditorViewportNavigation.h"
#include "CameraComponent.h"
#include "Camera2DUtils.h"
#include "Units.h"

#include <cstdint>
#include <algorithm>
#include <fstream>

namespace fs = std::filesystem;

namespace
{
	static void DrawCameraGizmos(const buki::EditorState& state)
	{
		using namespace buki;

		const ImVec2 imageMin = ImGui::GetItemRectMin();
		const ImVec2 imageSize = ImGui::GetItemRectSize();

		if (imageSize.x <= 0.0f || imageSize.y <= 0.0f || state.sceneFramebufferWidth <= 0 || state.sceneFramebufferHeight <= 0)
		{
			return;
		}

		const auto& settings = state.scenePreviewSession.cameraSettings;

		Camera2D view{};
		view.position = { settings.position.x, settings.position.y };
		view.zoom = std::clamp(settings.zoom, 0.05f, 32.0f);
		view.viewportWidth = static_cast<float>(state.sceneFramebufferWidth);
		view.viewportHeight = static_cast<float>(state.sceneFramebufferHeight);

		const float toImageX = imageSize.x / view.viewportWidth;
		const float toImageY = imageSize.y / view.viewportHeight;

		const ProjectSettings& project = Engine::Get().Project();

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->PushClipRect(imageMin, ImVec2(imageMin.x + imageSize.x, imageMin.y + imageSize.y), true);

		for (Entity* entity : Engine::Get().World().GetEntitiesInWorld())
		{
			if (entity == nullptr)
			{
				continue;
			}

			CameraComponent* cameraComponent = entity->GetComponent<CameraComponent>();

			if (cameraComponent == nullptr)
			{
				continue;
			}

			const Vector2 center = entity->Tm().GetPosition();
			const float zoomValue = std::max(cameraComponent->zoom, 0.01f);
			const float halfWidth = Units::ToMeters(static_cast<float>(project.referenceWidth)) * 0.5f / zoomValue;
			const float halfHeight = Units::ToMeters(static_cast<float>(project.referenceHeight)) * 0.5f / zoomValue;

			const glm::vec2 topLeft = WorldToScreen({ center.x - halfWidth, center.y + halfHeight }, view);
			const glm::vec2 bottomRight = WorldToScreen({ center.x + halfWidth, center.y - halfHeight }, view);

			const ImVec2 a(imageMin.x + topLeft.x * toImageX, imageMin.y + topLeft.y * toImageY);
			const ImVec2 b(imageMin.x + bottomRight.x * toImageX, imageMin.y + bottomRight.y * toImageY);

			const ImU32 color = cameraComponent->isMain ? IM_COL32(255, 220, 80, 255) : IM_COL32(150, 150, 170, 255);
			const float thickness = entity == state.selectedEntity ? 3.0f : 1.5f;

			drawList->AddRect(a, b, color, 0.0f, 0, thickness);
			drawList->AddText(ImVec2(a.x + 4.0f, a.y + 2.0f), color, cameraComponent->isMain ? "Main Camera" : "Camera");
		}

		drawList->PopClipRect();
	}

	static void ApplyViewportPreset(buki::EditorState& state, int width, int height)
	{
		state.lockViewportRenderSize = true;
		state.lockedViewportWidth = width;
		state.lockedViewportHeight = height;
	}

	static void ClampViewportSize(buki::EditorState& state)
	{
		if (state.lockedViewportWidth < 1) state.lockedViewportWidth = 1;
		if (state.lockedViewportHeight < 1) state.lockedViewportHeight = 1;
	}
}

void buki::SceneViewPanel::Render(EditorState& state)
{
	if (state.requestSceneWindowFocus)
	{
		ImGui::SetNextWindowFocus();
	}

	if (ImGui::Begin("Scene", &state.showSceneView))
	{
		if (state.requestSceneWindowFocus)
		{
			ImGui::FocusWindow(ImGui::GetCurrentWindow());
			state.requestSceneWindowFocus = false;
		}

		ImGuiWindow* sceneWindow = ImGui::GetCurrentWindow();
		if (sceneWindow != nullptr && sceneWindow->DockNode != nullptr)
		{
			state.assetEditorWindows.SetAssetDockNodeId(sceneWindow->DockNode->ID);
		}

		const bool focusedNow = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) || ImGui::IsWindowAppearing();

		const bool wasFocused = !state.scenePreviewSession.focused && focusedNow;

		state.scenePreviewSession.focused = focusedNow;
		state.scenePreviewSession.hovered = ImGui::IsWindowHovered();

		if (state.selectedScenePath.empty())
		{
			ImGui::TextUnformatted("Selected scene: <none>");
		}
		else
		{
			ImGui::Text("Selected scene: %s", state.selectedScenePath.filename().string().c_str());
		}

		ImGui::Separator();

		const bool hasFreeCamera = !state.scenePreviewSession.path.empty();

		const auto persistFreeCamera = [&state]()
			{
				if (!state.scenePreviewSession.path.empty())
				{
					state.scenePreviewSession.cameraSettings.Serialize(state.scenePreviewSession.path);
				}
			};

		ImGui::BeginDisabled(!hasFreeCamera);

		if (ImGui::Button("Reset zoom"))
		{
			ResetFreeCameraZoom(state);
			persistFreeCamera();
		}

		ImGui::SameLine();

		const bool focusKey = ImGui::IsWindowHovered() && !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F);

		if (ImGui::Button("Focus selected") || (hasFreeCamera && focusKey))
		{
			FocusFreeCameraOnEntity(state, state.selectedEntity);
			persistFreeCamera();
		}

		ImGui::SameLine();

		if (ImGui::Button("Set as scene camera"))
		{
			SetSceneCameraFromFreeCamera(state);
		}

		ImGui::EndDisabled();

		ImGui::SameLine();
		ImGui::TextDisabled("|");
		ImGui::SameLine();
		m_Gizmos.DrawToolbar();
		m_Gizmos.HandleShortcuts();

		ImGui::Separator();

		const char* displayModes[] = { "Stretch", "Fit", "Native" };
		int currentMode = static_cast<int>(state.viewportDisplayMode);
		ImGui::SetNextItemWidth(120.0f);
		if (ImGui::Combo("Display", &currentMode, displayModes, IM_ARRAYSIZE(displayModes)))
		{
			state.viewportDisplayMode = static_cast<ViewportDisplayMode>(currentMode);
		}

		ImGui::SameLine();
		ImGui::Checkbox("Lock Render Size", &state.lockViewportRenderSize);
		ImGui::SameLine();
		ImGui::Checkbox("Show Render Info", &state.canSeeViewportRenderInfo);

		if (state.lockViewportRenderSize)
		{
			ImGui::SameLine();
			ImGui::Checkbox("Show Render Size", &state.canSeeViewportRenderSize);
			if (state.canSeeViewportRenderSize)
			{
				ImGui::SetNextItemWidth(90.0f);
				ImGui::InputInt("Width", &state.lockedViewportWidth);

				ImGui::SameLine();
				ImGui::SetNextItemWidth(90.0f);
				ImGui::InputInt("Height", &state.lockedViewportHeight);

				ClampViewportSize(state);

				if (ImGui::Button("16:9 1280x720"))
				{
					ApplyViewportPreset(state, 1280, 720);
				}
				ImGui::SameLine();
				if (ImGui::Button("16:9 1920x1080"))
				{
					ApplyViewportPreset(state, 1920, 1080);
				}
				ImGui::SameLine();
				if (ImGui::Button("4:3 1024x768"))
				{
					ApplyViewportPreset(state, 1024, 768);
				}
				ImGui::SameLine();
				if (ImGui::Button("3:2 960x640"))
				{
					ApplyViewportPreset(state, 960, 640);
				}
				ImGui::SameLine();
				if (ImGui::Button("Square 1024x1024"))
				{
					ApplyViewportPreset(state, 1024, 1024);
				}
				ImGui::SameLine();
				if (ImGui::Button("Portrait 720x1280"))
				{
					ApplyViewportPreset(state, 720, 1280);
				}
				ImGui::SameLine();
				if (ImGui::Button("Use Panel Size"))
				{
					state.lockViewportRenderSize = false;
				}
			}
		}

		ImGui::Separator();

		const ImVec2 avail = ImGui::GetContentRegionAvail();

		state.viewportWidth = avail.x;
		state.viewportHeight = avail.y;
		if (state.canSeeViewportRenderInfo)
		{
			ImGui::BeginTable("Info Table", 4, ImGuiTableFlags_Borders | ImGuiTabItemFlags_NoTooltip);
			ImGui::TableHeadersRow();

			ImGui::TableSetColumnIndex(0);
			ImGui::Text("Viewport Region: %.0f x %.0f", state.viewportWidth, state.viewportHeight);

			//ImGui::SameLine();
			ImGui::TableSetColumnIndex(1);
			ImGui::Text("Focused: %s", state.scenePreviewSession.focused ? "true" : "false");

			//ImGui::SameLine();
			ImGui::TableSetColumnIndex(2);
			ImGui::Text("Hovered: %s", state.scenePreviewSession.hovered ? "true" : "false");

			//ImGui::SameLine();

			ImGui::TableSetColumnIndex(3);
			if (state.lockViewportRenderSize)
			{
				ImGui::Text("Render Size: %d x %d", state.lockedViewportWidth, state.lockedViewportHeight);
			}
			else
			{
				ImGui::TextUnformatted("Render Size: panel size");
			}

			ImGui::EndTable();
		}

		DrawViewportTexture(
			state.sceneColorTexture,
			state.sceneFramebufferWidth,
			state.sceneFramebufferHeight,
			state.viewportDisplayMode,
			state.viewportWidth,
			state.viewportHeight
		);

		const bool imageAvailable =
			state.sceneColorTexture != 0 &&
			state.sceneFramebufferWidth > 0 &&
			state.sceneFramebufferHeight > 0;

		if (imageAvailable)
		{
			state.scenePreviewSession.hovered = ImGui::IsItemHovered();
			DrawCameraGizmos(state);
			m_Gizmos.Update(state, state.scenePreviewSession.hovered);
			if (!state.scenePreviewSession.path.empty())
			{
				UpdateEditorViewportNavigation(
					state.scenePreviewSession.cameraSettings,
					m_CameraNavigation,
					state.sceneFramebufferWidth,
					state.sceneFramebufferHeight);
			}
			else
			{
				m_CameraNavigation.Reset();
			}
		}
		else
		{
			state.scenePreviewSession.hovered = false;
			m_CameraNavigation.Reset();
		}

		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("PREFAB"))
			{
				const char* droppedPath =
					static_cast<const char*>(payload->Data);

				if (droppedPath && *droppedPath)
				{
					if (IAssetBehavior* behavior =
						state.assetBehaviors.Find(AssetType::Prefab))
					{
						behavior->OnDropped(
							state,
							droppedPath,
							"");
					}
				}
			}

			ImGui::EndDragDropTarget();
		}

		if (!state.scenePreviewSession.path.empty())
		{
			auto& settings = state.scenePreviewSession.cameraSettings;

			settings.displayMode = state.viewportDisplayMode;

			settings.viewportWidth = state.viewportWidth;

			settings.viewportHeight = state.viewportHeight;

			const bool panFinished = ImGui::IsMouseReleased(ImGuiMouseButton_Middle);

			const bool wheelUsed = state.scenePreviewSession.hovered && ImGui::GetIO().MouseWheel != 0.0f;

			if (panFinished || wheelUsed)
			{
				settings.Serialize(state.scenePreviewSession.path);
			}
		}
	}
	ImGui::End();
}
