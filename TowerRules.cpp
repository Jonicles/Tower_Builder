#include "stdafx.h"
#include "TowerRules.h"

#include <queue>

namespace TowerSystems
{
	StairRule::StairRule()
	{
		myDescription = "Each floor must have atleast one stair block"_tgaid;
	}

	void StairRule::Evaluate(const Tower& aTower, FloorViolationData& aViolationData, const int aFloorIndex)
	{
		const FloorData& currentFloorData = aTower[aFloorIndex];

		const auto& currentFloorStairCoordinates = currentFloorData.blockTypeMetaData[static_cast<int>(BlockType::Stairs)];

		if (currentFloorStairCoordinates.empty())
		{
			aViolationData.hasFloorViolation = true;
			myIsValid = false;
		}

		//auto& violationMap{ aViolationData.coordinateViolationMap };

		//for (const auto& [rowCoordinate, columnCoordinate] : belowFloorStairCoordinates)
		//{
		//	const auto& currentFloorBlockData = currentFloorData.blockData[rowCoordinate][columnCoordinate];
		//	if (currentFloorBlockData.blockType != BlockType::Void)
		//	{
		//		aViolationData.hasFloorViolation = true;
		//		//violationMap[rowCoordinate][columnCoordinate] = true;
		//		myIsValid = false;
		//	}
		//}
	}

	WalkableRule::WalkableRule()
	{
		myDescription = "All walkable blocks must be connected to eachother"_tgaid;
	}

	void WalkableRule::Evaluate(const Tower& aTower, FloorViolationData& aViolationData, const int aFloorIndex)
	{
		const FloorData& currentFloorData = aTower[aFloorIndex];

		if (currentFloorData.walkableBlocksMetaData.empty())
		{
			return;
		}

		if (currentFloorData.walkableBlocksMetaData.size() != currentFloorData.walkableRegionMetaData.front().size())
		{
			myIsValid = false;
			aViolationData.hasFloorViolation = true;
		}

		if (aFloorIndex == 0)
		{
			return;
		}

		const FloorData& belowFloorData = aTower[aFloorIndex - 1];
		const auto& belowFloorStairCoordinates = belowFloorData.blockTypeMetaData[static_cast<int>(BlockType::Stairs)];

		if (belowFloorStairCoordinates.empty())
		{
			myIsValid = false;
			aViolationData.hasFloorViolation = true;
		}

		for (const BlockCoordinate& stairCoordinate : belowFloorStairCoordinates)
		{
			const BlockData& belowStairBlock = belowFloorData.blockData[stairCoordinate.row][stairCoordinate.column];
			const BlockData& aboveStairFloorBlockData = currentFloorData.blockData[stairCoordinate.row][stairCoordinate.column];

			if (aboveStairFloorBlockData.blockType != BlockType::Void)
			{
				myIsValid = false;
				aViolationData.hasFloorViolation = true;
				continue;
			}

			const BlockCoordinate belowAdjacentCoordinate = GetAdjacentCoordinate(stairCoordinate, belowStairBlock.direction);

			if (!IsCoordinateWithinBounds(belowAdjacentCoordinate))
			{
				continue;
			}

			const BlockData& aboveAdjacentStairBlock = currentFloorData.blockData[belowAdjacentCoordinate.row][belowAdjacentCoordinate.column];

			if (!IsBlockTypeWalkable(aboveAdjacentStairBlock.blockType))
			{
				myIsValid = false;
				aViolationData.hasFloorViolation = true;
			}

			if (!CanWalkFrom(aboveAdjacentStairBlock, GetOppositeDirection(belowStairBlock.direction)))
			{
				myIsValid = false;
				aViolationData.hasFloorViolation = true;
			}
		}
	}

	WalkableSurroundRule::WalkableSurroundRule()
	{
		myDescription = "Walkable blocks may NOT be adjacent to an empty tile"_tgaid;
	}

	void WalkableSurroundRule::Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex)
	{
		const FloorData& currentFloorData = aTower[aFloorIndex];

		if (currentFloorData.walkableBlocksMetaData.empty())
		{
			return;
		}

		for (const BlockCoordinate& walkableCoordinate : currentFloorData.walkableBlocksMetaData)
		{
			for (int i = 0; i < static_cast<int>(Direction::Count); ++i)
			{
				const BlockCoordinate adjacentCoordinate = GetAdjacentCoordinate(walkableCoordinate, static_cast<Direction>(i));

				if (!IsCoordinateWithinBounds(adjacentCoordinate))
				{
					myIsValid = false;
					aViolationData.hasFloorViolation = true;
					break;
				}

				const BlockData& adjacentBlockData = currentFloorData.blockData[adjacentCoordinate.row][adjacentCoordinate.column];

				if (adjacentBlockData.blockType == BlockType::Void)
				{
					if (aFloorIndex == 0)
					{
						myIsValid = false;
						aViolationData.hasFloorViolation = true;
						break;
					}

					const FloorData& belowFloorData = aTower[aFloorIndex - 1];
					const BlockData& adjacentBelowBlockData = belowFloorData.blockData[adjacentCoordinate.row][adjacentCoordinate.column];

					if (adjacentBelowBlockData.blockType == BlockType::Stairs)
					{
						continue;
					}

					myIsValid = false;
					aViolationData.hasFloorViolation = true;
				}
			}
		}


	}

	RoomRule::RoomRule()
	{
		myDescription = "Every other floor must have one empty room. Empty rooms must have atleast 3 walkable tiles. "_tgaid;
	}

	void RoomRule::Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex)
	{
		if (aFloorIndex % 2 == 0)
		{
			return;
		}

		const FloorData& currentFloorData = aTower[aFloorIndex];

		bool hasEmptyRoom = false;
		for (const std::vector<BlockCoordinate>& roomCoordinates : currentFloorData.roomMetaData)
		{
			if (roomCoordinates.size() < 3)
			{
				continue;
			}

			bool isRoomEmpty = true;
			for (const BlockCoordinate& roomCoordinate : roomCoordinates)
			{
				const BlockData currentBlockData = currentFloorData.blockData[roomCoordinate.row][roomCoordinate.column];
				if (currentBlockData.blockType == BlockType::Shrine || currentBlockData.blockType == BlockType::Stairs)
				{
					isRoomEmpty = false;
				}
			}

			if (isRoomEmpty)
			{
				hasEmptyRoom = true;
			}
		}

		if (!hasEmptyRoom)
		{
			myIsValid = false;
			aViolationData.hasFloorViolation = true;
		}
	}

	SupportRule::SupportRule()
	{
		myDescription = "Each supporting piece must have a supporting piece adjacent on the floor below"_tgaid;
	}

	void SupportRule::Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex)
	{
		if (aFloorIndex == 0)
		{
			return;
		}

		const FloorData& currentFloorData = aTower[aFloorIndex];

		if (currentFloorData.supportingBlocksMetaData.empty())
		{
			return;
		}

		const FloorData& belowFloorData = aTower[aFloorIndex - 1];
		for (const BlockCoordinate& supportingCoordinate : currentFloorData.supportingBlocksMetaData)
		{
			bool hasSupport = false;
			const BlockData& belowBlock = belowFloorData.blockData[supportingCoordinate.row][supportingCoordinate.column];

			if (IsBlockTypeSupporting(belowBlock.blockType))
			{
				hasSupport = true;
			}

			for (int i = 0; i < static_cast<int>(Direction::Count); ++i)
			{
				const BlockCoordinate adjacentCoordinate = GetAdjacentCoordinate(supportingCoordinate, static_cast<Direction>(i));

				if (!IsCoordinateWithinBounds(adjacentCoordinate))
				{
					continue;
				}

				const BlockData& belowAdjacentBlock = belowFloorData.blockData[adjacentCoordinate.row][adjacentCoordinate.column];

				if (IsBlockTypeSupporting(belowAdjacentBlock.blockType))
				{
					hasSupport = true;
				}
			}

			if (!hasSupport)
			{
				myIsValid = false;
				aViolationData.hasFloorViolation = true;
			}
		}
	}

	ShrineRoomRule::ShrineRoomRule()
	{
		myDescription = "Every 3rd floor must have a room with a shrine. There may be nothing in the room except the shrine"_tgaid;
	}

	void ShrineRoomRule::Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex)
	{
		if ((aFloorIndex + 1) % 3 != 0)
		{
			return;
		}

		const FloorData& currentFloorData = aTower[aFloorIndex];
		bool hasShrineRoom = false;

		for (const std::vector<BlockCoordinate>& roomCoordinates : currentFloorData.roomMetaData)
		{
			bool hasShrine = false;
			bool hasStairs = false;

			for (const BlockCoordinate& roomCoordinate : roomCoordinates)
			{
				const BlockData currentBlockData = currentFloorData.blockData[roomCoordinate.row][roomCoordinate.column];

				if (currentBlockData.blockType == BlockType::Shrine)
				{
					hasShrine = true;
				}

				if (currentBlockData.blockType == BlockType::Stairs)
				{
					hasStairs = true;
				}
			}

			if (!hasStairs && hasShrine)
			{
				hasShrineRoom = true;
			}
		}

		if (!hasShrineRoom)
		{
			myIsValid = false;
			aViolationData.hasFloorViolation = true;
		}
	}

	WindowRoomRule::WindowRoomRule()
	{
		myDescription = "Each Room must have atleast 1 window. Windows must be adjacent to an empty tile"_tgaid;
	}

	void WindowRoomRule::Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex)
	{
		const FloorData& currentFloor = aTower[aFloorIndex];

		if (currentFloor.roomMetaData.empty())
		{
			return;
		}

		const auto& windowCoordinates = currentFloor.blockTypeMetaData[static_cast<int>(BlockType::Window)];
		std::vector roomHasWindow(currentFloor.roomMetaData.size(), false);

		for (const BlockCoordinate& windowCoordinate : windowCoordinates)
		{
			const BlockData& windowBlock = currentFloor.blockData[windowCoordinate.row][windowCoordinate.column];

			const bool isVertical = IsDirectionVertical(windowBlock.direction);

			auto checkDirection = [&currentFloor, &windowCoordinate, &roomHasWindow](const Direction aDirection)
				{
					const BlockCoordinate adjacentCoordinate = GetAdjacentCoordinate(
						windowCoordinate,
						aDirection
					);

					if (!IsCoordinateWithinBounds(adjacentCoordinate))
					{
						return;
					}

					const int roomIndex = currentFloor.roomIndexMetaData[adjacentCoordinate.row][adjacentCoordinate.column];

					if (roomIndex == -1) // Not a valid room block
					{
						return;
					}

					const BlockCoordinate oppositeAdjacentCoordinate = GetAdjacentCoordinate(
						windowCoordinate,
						GetOppositeDirection(aDirection)
					);

					if (!IsCoordinateWithinBounds(oppositeAdjacentCoordinate))
					{
						roomHasWindow[roomIndex] = true;
						return;
					}

					const BlockData& oppositeAdjacentBlock = currentFloor.blockData[oppositeAdjacentCoordinate.row][oppositeAdjacentCoordinate.column];

					if (oppositeAdjacentBlock.blockType == BlockType::Void)
					{
						roomHasWindow[roomIndex] = true;
					}
				};

			if (isVertical)
			{
				checkDirection(Direction::North);
				checkDirection(Direction::South);
			}
			else
			{
				checkDirection(Direction::East);
				checkDirection(Direction::West);
			}
		}

		for (const bool hasWindow : roomHasWindow)
		{
			if (!hasWindow)
			{
				myIsValid = false;
				aViolationData.hasFloorViolation = true;
			}
		}
	}

	WindowAdjacentRule::WindowAdjacentRule()
	{
		myDescription = "Windows may not be adjacent to shrines or stairs"_tgaid;
	}

	void WindowAdjacentRule::Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex)
	{
		const FloorData& currentFloorData = aTower[aFloorIndex];
		const auto& windowCoordinates = currentFloorData.blockTypeMetaData[static_cast<int>(BlockType::Window)];

		if (windowCoordinates.empty())
		{
			return;
		}

		for (const BlockCoordinate& windowCoordinate: windowCoordinates)
		{
			for (int i = 0; i < static_cast<int>(Direction::Count); i++)
			{
				const BlockCoordinate adjacentCoordinate = GetAdjacentCoordinate(windowCoordinate, static_cast<Direction>(i));

				if (!IsCoordinateWithinBounds(adjacentCoordinate))
				{
					continue;
				}

				const BlockData& adjacentBlock = currentFloorData.blockData[adjacentCoordinate.row][adjacentCoordinate.column];

				if (adjacentBlock.blockType == BlockType::Shrine || adjacentBlock.blockType == BlockType::Stairs)
				{
					myIsValid = false;
					aViolationData.hasFloorViolation = true;
				}
			}
		}
	}

	HoleRule::HoleRule()
	{
		myDescription = "No floor may have holes in the roof"_tgaid;
	}

	void HoleRule::Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex)
	{
		if (aFloorIndex == aTower.size() - 1)
		{
			return;
		}

		const FloorData& currentFloorData = aTower[aFloorIndex];
		const FloorData& aboveFloorData = aTower[aFloorIndex + 1];

		for (const BlockCoordinate& walkableCoordinate : currentFloorData.walkableBlocksMetaData)
		{
			const BlockData& walkableBlock = currentFloorData.blockData[walkableCoordinate.row][walkableCoordinate.column];

			if (walkableBlock.blockType == BlockType::Door)
			{
				continue;
			}

			const BlockData& aboveBlock = aboveFloorData.blockData[walkableCoordinate.row][walkableCoordinate.column];

			if (aboveBlock.blockType == BlockType::Void)
			{
				myIsValid = false;
				aViolationData.hasFloorViolation = true;
			}
		}
	}
}
