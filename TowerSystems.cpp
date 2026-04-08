#include "stdafx.h"
#include "TowerSystems.h"

#include "SceneObjectFunctions.h"
#include "TowerHelpers.h"
#include "TowerRules.h"

#include <algorithm>
#include <queue>
#include <tge/InGeo/InGeo.h>
#include <tge/InGeo/TgaMathToInGeo.hpp>
#include <tge/WASD/Util/Locator.h>
#include <WASD/Component/ModelComponent.h>
#include <WASD/Component/TagIDs.h>
#include <WASD/Component/TransformComponent.h>
#include <WASD/Picking/PlayerCursor.h>
#include <WASD/Util/FlagHelpers.h>

namespace TowerSystems
{
	namespace
	{
		constexpr float BUILDING_BLOCK_SIZE{ 1.f };
		constexpr float BUILDING_BLOCK_HEIGHT{ 2.f };
		constexpr float BUILDING_BLOCK_HALF_SIZE{ BUILDING_BLOCK_SIZE * 0.5f };
		constexpr float BUILDING_BLOCK_HALF_HEIGHT{ BUILDING_BLOCK_HEIGHT * 0.5f };

		constexpr float INTERACTABLE_GEOMETRY_PADDING{ 0.02f };
		constexpr float INTERACTABLE_GEOMETRY_SIZE{ BUILDING_BLOCK_SIZE + INTERACTABLE_GEOMETRY_PADDING };
		constexpr float INTERACTABLE_GEOMETRY_HEIGHT{ BUILDING_BLOCK_HEIGHT + INTERACTABLE_GEOMETRY_PADDING };
		constexpr float INTERACTABLE_GEOMETRY_HALF_HEIGHT{ INTERACTABLE_GEOMETRY_HEIGHT * 0.5f };

		const Tga::StringId TGO_NAME_WALL{ "O_TowerWall"_tgaid };
		const Tga::StringId TGO_NAME_FLOOR{ "O_TowerFloor"_tgaid };
		const Tga::StringId TGO_NAME_WINDOW{ "O_TowerWindow"_tgaid };
		const Tga::StringId TGO_NAME_DOOR{ "O_TowerDoor"_tgaid };
		const Tga::StringId TGO_NAME_STAIRS{ "O_TowerStairs"_tgaid };
		const Tga::StringId TGO_NAME_SHRINE{ "O_TowerShrine"_tgaid };

		constexpr InGeo::GridSettings FLOOR_GRID_SETTINGS{
			.geometryWidth = 0.9f,
			.geometryDepth = 0.9f,
			.geometryHeight = 0.9f,
			.columnSpacing = 0.1f,
			.rowSpacing = 0.1f
		};

		constexpr InGeo::Style GRID_STYLE;

		//constexpr InGeo::Vector4f BUILDING_BLOCK_BASE_COLOR{ 1.f, 0.835f, 0.302f, 1.f };
		constexpr InGeo::Vector4f INTERACTABLE_BLOCK_BASE_COLOR{ 0.f, 0.f, 0.f, 0.f }; // Base is invisible
		constexpr InGeo::Vector4f INTERACTABLE_BLOCK_HOVER_COLOR{ 1.f, 0.835f, 0.302f, 0.5f };
		constexpr InGeo::Vector4f INTERACTABLE_BLOCK_CLICKED_COLOR{ 0.7f, 0.6f, 0.2f, 0.5f };
		constexpr InGeo::Vector4f INTERACTABLE_BLOCK_HELD_COLOR{ 0.7f,  0.6f, 0.2f, 0.5f };

		constexpr InGeo::Style INTERACTABLE_BLOCK_STYLE{
			.geometryBaseColor = INTERACTABLE_BLOCK_BASE_COLOR,
			.geometryHoverColor = INTERACTABLE_BLOCK_HOVER_COLOR,
			.geometryClickedColor = INTERACTABLE_BLOCK_CLICKED_COLOR,
			.geometryHeldColor = INTERACTABLE_BLOCK_HELD_COLOR
		};

		constexpr InGeo::Style INTERACTABLE_BLOCK_ERASER_STYLE{
			.geometryBaseColor = INTERACTABLE_BLOCK_BASE_COLOR,
			.geometryHoverColor = { 1.f, 0.f, 0.f, 0.5f },
			.geometryClickedColor = INTERACTABLE_BLOCK_CLICKED_COLOR,
			.geometryHeldColor = INTERACTABLE_BLOCK_HELD_COLOR
		};

		constexpr InGeo::Vector4f ERROR_INVISIBLE_COLOR{ 1.f, 0.f, 0.f, 0.f };
		constexpr InGeo::Vector4f ERROR_VISIBLE_COLOR{ 1.f, 0.f, 0.f, 0.5f };

		Tower locTower(1);

		BlockType locCurrentBlockType{ BlockType::Wall };

		std::vector<std::unique_ptr<Rule>> locActiveRules;
		std::queue<std::unique_ptr<Rule>> locPendingRules;

		std::vector<FloorViolationData> locFloorViolationData;

		int locCurrentFloorIndex{ 0 };

		bool locShowInteractableGeometry{ true };
		bool locIsPanning{ false };
		bool locIsEraserActive{ false };
		bool locHasFloorChanged{ false };
		bool locIsHidingGeometry{ false };

		bool locHasWon{ false };
	}

	namespace
	{
		Tga::StringId to_TGO(const BlockType aBlockType)
		{
			switch (aBlockType)
			{
			case BlockType::Wall:
			{
				return TGO_NAME_WALL;
			}
			case BlockType::Floor:
			{
				return TGO_NAME_FLOOR;
			}
			case BlockType::Door:
			{
				return TGO_NAME_DOOR;
			}
			case BlockType::Window:
			{
				return TGO_NAME_WINDOW;
			}
			case BlockType::Stairs:
			{
				return TGO_NAME_STAIRS;
			}
			case BlockType::Shrine:
			{
				return TGO_NAME_SHRINE;
			}
			default:
			{
#ifndef _RETAIL
				LOG_ERROR("Block Type has no matching TGO");
#endif
				return TGO_NAME_WALL;
			}
			}
		}

		void ShowBuildMenu()
		{
			if (ImGui::Begin("BuildMenu"))
			{
				std::string currentPieceText = "Current Piece ";

				BlockType blockTypeSelection{ locCurrentBlockType };

				ImGui::Text("1: ");
				ImGui::SameLine();
				if (InGeo::IsInputStopped(InGeo::Input::Num1) || ImGui::Button("Wall"))
				{
					blockTypeSelection = BlockType::Wall;
					locIsEraserActive = false;
				}

				if (!locIsEraserActive && locCurrentBlockType == BlockType::Wall)
				{
					ImGui::SameLine();
					ImGui::Text("Active");
				}

				ImGui::Text("2: ");
				ImGui::SameLine();
				if (InGeo::IsInputStopped(InGeo::Input::Num2) || ImGui::Button("Floor"))
				{
					blockTypeSelection = BlockType::Floor;
					locIsEraserActive = false;
				}

				if (!locIsEraserActive && locCurrentBlockType == BlockType::Floor)
				{
					ImGui::SameLine();
					ImGui::Text("Active");
				}


				ImGui::Text("3: ");
				ImGui::SameLine();
				if (InGeo::IsInputStopped(InGeo::Input::Num3) || ImGui::Button("Door"))
				{
					blockTypeSelection = BlockType::Door;
					locIsEraserActive = false;
				}

				if (!locIsEraserActive && locCurrentBlockType == BlockType::Door)
				{
					ImGui::SameLine();
					ImGui::Text("Active");
				}

				ImGui::Text("4: ");
				ImGui::SameLine();
				if (InGeo::IsInputStopped(InGeo::Input::Num4) || ImGui::Button("Window"))
				{
					blockTypeSelection = BlockType::Window;
					locIsEraserActive = false;
				}

				if (!locIsEraserActive && locCurrentBlockType == BlockType::Window)
				{
					ImGui::SameLine();
					ImGui::Text("Active");
				}


				ImGui::Text("5: ");
				ImGui::SameLine();
				if (InGeo::IsInputStopped(InGeo::Input::Num5) || ImGui::Button("Stairs"))
				{
					blockTypeSelection = BlockType::Stairs;
					locIsEraserActive = false;
				}

				if (!locIsEraserActive && locCurrentBlockType == BlockType::Stairs)
				{
					ImGui::SameLine();
					ImGui::Text("Active");
				}


				ImGui::Text("6: ");
				ImGui::SameLine();
				if (InGeo::IsInputStopped(InGeo::Input::Num6) || ImGui::Button("Shrine"))
				{
					blockTypeSelection = BlockType::Shrine;
					locIsEraserActive = false;
				}

				if (!locIsEraserActive && locCurrentBlockType == BlockType::Shrine)
				{
					ImGui::SameLine();
					ImGui::Text("Active");
				}


				ImGui::Text("0: ");
				ImGui::SameLine();
				if (InGeo::IsInputStopped(InGeo::Input::Num0) || ImGui::Button("Eraser"))
				{
					locIsEraserActive = true;
				}

				if (locIsEraserActive)
				{
					ImGui::SameLine();
					ImGui::Text("Active");
				}

				if (locCurrentBlockType != blockTypeSelection)
				{
					locIsEraserActive = false;
					locCurrentBlockType = blockTypeSelection;
				}
			}
			ImGui::End();
		}

		void TickInteractableGrid()
		{
			InGeo::PushStyle(GRID_STYLE);

			const InGeo::Vector3f gridPosition = {
				BUILDING_BLOCK_HALF_SIZE,
				(BUILDING_BLOCK_HEIGHT * static_cast<float>(locCurrentFloorIndex)) + INTERACTABLE_GEOMETRY_PADDING,
				BUILDING_BLOCK_HALF_SIZE
			};

			InGeo::BeginGrid("FloorGrid", gridPosition, {}, FLOOR_GRID_SETTINGS);
			for (int currentRow = 0; currentRow < GRID_DEPTH; ++currentRow)
			{
				for (int currentColumn = 0; currentColumn < GRID_WIDTH; ++currentColumn)
				{
					BlockData& currentBlockData = locTower[locCurrentFloorIndex].blockData[currentRow][currentColumn];

					if (currentBlockData.objectID == INVALID_ID) // Tile does not have an object placed on it yet
					{
						Tga::Vector3f newPosition = InGeo::to_tga(InGeo::GetCurrentGridCellPosition());
						newPosition.y -= INTERACTABLE_GEOMETRY_PADDING; // Ensure that geometry is created below grid to avoid Z-fighting
						InGeo::NextGridCell(InGeo::GeometryType::Quad);

						if (!locIsEraserActive && InGeo::IsGeometryClicked()) // Initial placement of block
						{
							Tga::TRSf trs;
							trs.SetPosition(newPosition);

							const WASD::SceneObjectData sceneObjectData{ .trs = trs };
							const WASD::UniqueID newObjectID = SceneLoading::CreateRunTimeObject(to_TGO(locCurrentBlockType), sceneObjectData);

							currentBlockData = {
								.objectID = newObjectID,
								.blockType = locCurrentBlockType,
								.direction = Direction::North
							};

							locHasFloorChanged = true;
						}
					}
					else
					{
						InGeo::NextGridCell(InGeo::GeometryType::None);
					}
				}

				InGeo::NextGridRow();
			}
			InGeo::EndGrid();
			InGeo::PopStyle();
		}

		void TickInteractableBlocks()
		{
			auto getNextDirection = [](const Direction currentDirection)
				{
					switch (currentDirection)
					{
					case Direction::North:
					{
						return Direction::East;
					}
					case Direction::East:
					{
						return Direction::South;
					}
					case Direction::South:
					{
						return Direction::West;
					}
					case Direction::West:
					{
						return Direction::North;
					}
					default:
					{
#ifndef _RETAIL
						LOG_ERROR("Could not get next direction, invalid direction type");
#endif
						return Direction::North;
					}
					}
				};

			if (locIsEraserActive)
			{
				InGeo::PushStyle(INTERACTABLE_BLOCK_ERASER_STYLE);
			}
			else
			{
				InGeo::PushStyle(INTERACTABLE_BLOCK_STYLE);
			}

			for (int currentRow = 0; currentRow < GRID_DEPTH; ++currentRow)
			{
				for (int currentColumn = 0; currentColumn < GRID_WIDTH; ++currentColumn)
				{
					BlockData& currentBlockData = locTower[locCurrentFloorIndex].blockData[currentRow][currentColumn];
					const WASD::UniqueID currentBlockID{ currentBlockData.objectID };

					if (currentBlockID == INVALID_ID)
					{
						continue;
					}

					const WASD::Entity blockEntity{ currentBlockID };

					auto* transformComponent = blockEntity.AccessComponent<WASD::TransformComponent>();
					const Tga::TRSf trsCopy = transformComponent->GetTRS();

					const InGeo::Vector3f currentPosition = InGeo::to_ingeo(trsCopy.GetPosition()) +
						InGeo::Vector3f{ 0.f, BUILDING_BLOCK_HALF_HEIGHT, 0.f }; // Compensate for geometry being created AROUND position

					constexpr InGeo::CuboidData interactableCubeData{
						.width = INTERACTABLE_GEOMETRY_SIZE,
						.depth = INTERACTABLE_GEOMETRY_SIZE,
						.height = INTERACTABLE_GEOMETRY_HEIGHT
					};

					InGeo::CreateGeometry(std::to_string(currentBlockID), interactableCubeData, currentPosition);

					if (InGeo::IsGeometryHovered()) // Also sets the whole geometry to the hover color
					{
						if (InGeo::IsInputStopped(InGeo::Input::Delete))
						{
							blockEntity.AddTag(WASD::TAG_ID_DESTROY_ENTITY);
							currentBlockData = BlockData{};
							locHasFloorChanged = true;
							continue;
						}

						if (InGeo::IsInputStopped(InGeo::Input::R))
						{
							auto& trs = transformComponent->AccessTRS();
							trs.RotateWithPitchYawRoll({ 0.f, 90.f, 0.f });
							currentBlockData.direction = getNextDirection(currentBlockData.direction);
							locHasFloorChanged = true;
						}
					}

					if (InGeo::IsGeometryClicked())
					{
						blockEntity.AddTag(WASD::TAG_ID_DESTROY_ENTITY);

						if (locIsEraserActive)
						{
							currentBlockData = BlockData{};
						}
						else
						{
							const WASD::SceneObjectData sceneObjectData{ .trs = trsCopy };
							const WASD::UniqueID newObjectID = SceneLoading::CreateRunTimeObject(to_TGO(locCurrentBlockType), sceneObjectData);

							currentBlockData = {
								.objectID = newObjectID,
								.blockType = locCurrentBlockType,
								.direction = currentBlockData.direction
							};

						}

						locHasFloorChanged = true;
					}
				}
			}
			InGeo::PopStyle();
		}

		void HideAboveFloorBlocks()
		{
			for (int floorIndex = locCurrentFloorIndex + 1; floorIndex < locTower.size(); floorIndex++)
			{
				FloorData& currentFloorData = locTower[floorIndex];

				for (int currentRow = 0; currentRow < GRID_DEPTH; ++currentRow)
				{
					for (int currentColumn = 0; currentColumn < GRID_WIDTH; ++currentColumn)
					{
						const BlockData& currentBlockData = currentFloorData.blockData[currentRow][currentColumn];

						if (currentBlockData.objectID == INVALID_ID) // No object occupies block
						{
							continue;
						}

						const WASD::Entity blockEntity{ currentBlockData.objectID };
						auto* modelComponent = blockEntity.AccessComponent<WASD::ModelComponent>();
						WASD::AddFlag(modelComponent->flags, WASD::ModelFlag::Hidden);
					}
				}
			}

			locIsHidingGeometry = true;
		}

		void ShowAboveFloorBlocks()
		{
			for (int floorIndex = locCurrentFloorIndex + 1; floorIndex < locTower.size(); floorIndex++)
			{
				const FloorData& currentFloorData = locTower[floorIndex];

				for (int currentRow = 0; currentRow < GRID_DEPTH; ++currentRow)
				{
					for (int currentColumn = 0; currentColumn < GRID_WIDTH; ++currentColumn)
					{
						const BlockData& currentBlockData = currentFloorData.blockData[currentRow][currentColumn];

						if (currentBlockData.objectID == INVALID_ID)  // No object occupies block
						{
							continue;
						}

						const WASD::Entity blockEntity{ currentBlockData.objectID };
						auto* modelComponent = blockEntity.AccessComponent<WASD::ModelComponent>();
						WASD::RemoveFlag(modelComponent->flags, WASD::ModelFlag::Hidden);
					}
				}
			}

			locIsHidingGeometry = false;
		}

		void TickBuildSystem()
		{
			ShowBuildMenu();

			if (InGeo::IsInputStarted(InGeo::Input::G))
			{
				locShowInteractableGeometry = !locShowInteractableGeometry;
			}

			if (InGeo::IsInputStarted(InGeo::Input::Shift))
			{
				HideAboveFloorBlocks();

			}
			else if (InGeo::IsInputStopped(InGeo::Input::Shift))
			{
				ShowAboveFloorBlocks();
			}

			if (!locIsHidingGeometry)
			{

				if (InGeo::IsScrollingUp())
				{
					if (locCurrentFloorIndex < locTower.size() - 1)
					{
						++locCurrentFloorIndex;
					}
				}
				else if (InGeo::IsScrollingDown())
				{
					--locCurrentFloorIndex;
					locCurrentFloorIndex = std::max(locCurrentFloorIndex, 0);
				}
			}


			if (!locShowInteractableGeometry)
			{
				return;
			}

			TickInteractableGrid();
			TickInteractableBlocks();
		}

		void DisplayRules()
		{
			if (ImGui::Begin("Rule Menu"))
			{
				for (int i = 0; i < locActiveRules.size(); ++i)
				{
					const auto& currentRule = locActiveRules[i];

					const std::string ruleString = "Rule " + std::to_string(i) + " -  ";
					ImGui::Text(ruleString.c_str());

					ImGui::SameLine();
					if (currentRule->IsValid())
					{
						ImGui::TextColored(ImVec4{ 0.f, 1.f, 0.f, 1.f }, "VALID");
					}
					else
					{
						ImGui::TextColored(ImVec4{ 1.f, 0.f, 0.f, 1.f }, "INVALID");
					}

					ImGui::Indent();
					const Tga::StringId description = currentRule->GetDescription();
					ImGui::Text(description.GetString());
					ImGui::Unindent();
				}
			}
			ImGui::End();

		};

		void TickTowerValidation()
		{
			if (!locHasFloorChanged)
			{
				return;
			}

			locTower[locCurrentFloorIndex].CalculateMetaData();

			for (const std::unique_ptr<Rule>& rule : locActiveRules)
			{
				rule->SetIsValid(true); // Reset values to for reevaluation
			}

			locFloorViolationData.clear();

			for (int floorIndex = 0; floorIndex < locTower.size(); ++floorIndex)
			{
				locFloorViolationData.emplace_back();

				for (const auto& rule : locActiveRules)
				{
					rule->Evaluate(locTower, locFloorViolationData.back(), floorIndex);
				}
			}

			bool isTowerValid = true;
			for (const std::unique_ptr<Rule>& rule : locActiveRules)
			{
				if (!rule->IsValid())
				{
					isTowerValid = false;
					break;
				}
			}

			locHasFloorChanged = false;

			if (isTowerValid)
			{
				if (locPendingRules.empty())
				{
					return;
				}

				locActiveRules.push_back(std::move(locPendingRules.front()));
				locPendingRules.pop();
				locTower.emplace_back();

				if (locIsHidingGeometry)
				{
					ShowAboveFloorBlocks();
				}

				locCurrentFloorIndex = static_cast<int>(locTower.size()) - 1;
				locHasFloorChanged = true; // Just to trigger reevaluation of rules
			}
		}

		void DrawFloorViolations()
		{
			const InGeo::Style errorStyle{ ERROR_VISIBLE_COLOR };
			InGeo::PushStyle(errorStyle);

			for (int i = 0; i < locFloorViolationData.size(); i++)
			{
				const FloorViolationData& floorViolationData = locFloorViolationData[i];

				if (!floorViolationData.hasFloorViolation)
				{
					continue;
				}

				const std::string errorId = "FloorError" + std::to_string(i);

				constexpr InGeo::CuboidData xAlignedBlock{ GRID_WIDTH * BUILDING_BLOCK_SIZE + 0.75f, 0.25f, 0.25f };
				const InGeo::Vector3f bottomPosition{ (GRID_WIDTH * BUILDING_BLOCK_SIZE) * 0.5f, static_cast<float>(i) * BUILDING_BLOCK_HEIGHT, -0.25f };
				const InGeo::Vector3f topPosition{ (GRID_WIDTH * BUILDING_BLOCK_SIZE) * 0.5f, static_cast<float>(i) * BUILDING_BLOCK_HEIGHT, (GRID_DEPTH * BUILDING_BLOCK_SIZE) + 0.25f };
				InGeo::CreateGeometry(errorId + "Bottom", xAlignedBlock, bottomPosition);
				InGeo::CreateGeometry(errorId + "Top", xAlignedBlock, topPosition);

				constexpr InGeo::CuboidData zAlignedBlock{ 0.25f, GRID_DEPTH * BUILDING_BLOCK_SIZE + 0.25f, 0.25f };
				const InGeo::Vector3f leftPosition{ -0.25f, static_cast<float>(i) * BUILDING_BLOCK_HEIGHT, GRID_DEPTH * BUILDING_BLOCK_SIZE * 0.5f };
				const InGeo::Vector3f rightPosition{ GRID_WIDTH * BUILDING_BLOCK_SIZE + 0.25f, static_cast<float>(i) * BUILDING_BLOCK_HEIGHT, GRID_DEPTH * BUILDING_BLOCK_SIZE * 0.5f };
				InGeo::CreateGeometry(errorId + "Left", zAlignedBlock, leftPosition);
				InGeo::CreateGeometry(errorId + "Right", zAlignedBlock, rightPosition);
			}

			InGeo::PopStyle();
		}
	}

	void InitializeTowerSystems()
	{
		locActiveRules.push_back(std::make_unique<StairRule>()); // no room
		locActiveRules.push_back(std::make_unique<WalkableRule>()); // room
		locPendingRules.push(std::make_unique<WalkableSurroundRule>()); // no room, shrine
		locPendingRules.push(std::make_unique<RoomRule>()); // room
		locPendingRules.push(std::make_unique<SupportRule>()); // no room
		locPendingRules.push(std::make_unique<ShrineRoomRule>()); // room, shrine
		locPendingRules.push(std::make_unique<WindowRoomRule>()); // no room
		locPendingRules.push(std::make_unique<WindowAdjacentRule>()); // room
		locPendingRules.push(std::make_unique<HoleRule>()); // shrine
	}

	void TickTowerSystems()
	{
		TickBuildSystem();
		TickTowerValidation();
		DrawFloorViolations();
		DisplayRules();
	}
}
