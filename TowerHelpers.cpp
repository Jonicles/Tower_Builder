#include "stdafx.h"
#include "TowerHelpers.h"

#include <queue>

namespace TowerSystems
{
	void FloorData::RemoveOldMetaData()
	{
		for (std::vector<BlockCoordinate>& blockCoordinates : blockTypeMetaData)
		{
			blockCoordinates.clear();
		}

		for (int currentRow = 0; currentRow < GRID_DEPTH; currentRow++)
		{
			for (int currentColumn = 0; currentColumn < GRID_WIDTH; currentColumn++)
			{
				roomIndexMetaData[currentRow][currentColumn] = -1;
			}
		}

		walkableBlocksMetaData.clear();
		supportingBlocksMetaData.clear();

		walkableRegionMetaData.clear();
		roomMetaData.clear();
	}

	void FloorData::CalculateMetaData()
	{
		RemoveOldMetaData();

		for (int currentRow = 0; currentRow < GRID_DEPTH; ++currentRow)
		{
			for (int currentColumn = 0; currentColumn < GRID_WIDTH; ++currentColumn)
			{
				const BlockData& currentBlockData{ blockData[currentRow][currentColumn] };
				blockTypeMetaData[static_cast<int>(currentBlockData.blockType)].emplace_back(currentRow, currentColumn);

				if (IsBlockTypeWalkable(currentBlockData.blockType))
				{
					walkableBlocksMetaData.emplace_back(currentRow, currentColumn);
				}

				if (IsBlockTypeSupporting(currentBlockData.blockType))
				{
					supportingBlocksMetaData.emplace_back(currentRow, currentColumn);
				}
			}
		}

		bool visitedRegionCoordinates[GRID_DEPTH][GRID_WIDTH] = {};
		for (const auto& walkableBlock : walkableBlocksMetaData)
		{
			std::vector<BlockCoordinate> currentRegion;

			std::queue<BlockCoordinate> coordinatesToVisit;
			coordinatesToVisit.push(walkableBlock);

			while (!coordinatesToVisit.empty())
			{
				const BlockCoordinate currentCoordinate = coordinatesToVisit.front();
				coordinatesToVisit.pop();

				const int currentRow = currentCoordinate.row;
				const int currentColumn = currentCoordinate.column;

				if (visitedRegionCoordinates[currentRow][currentColumn])
				{
					continue;
				}

				visitedRegionCoordinates[currentRow][currentColumn] = true;
				currentRegion.push_back(currentCoordinate);

				for (int directionIndex = 0; directionIndex < static_cast<int>(Direction::Count); ++directionIndex)
				{
					const Direction currentDirection = static_cast<Direction>(directionIndex);

					if (const std::optional<BlockCoordinate> nextCoordinate = CanWalkInDirection(*this, currentCoordinate, currentDirection);
						nextCoordinate.has_value())
					{
						const BlockCoordinate nextCoordinateValue = nextCoordinate.value();
						coordinatesToVisit.push(nextCoordinateValue);
					}
				}
			}

			if (currentRegion.empty())
			{
				continue;
			}

			walkableRegionMetaData.push_back(currentRegion);
		}

		bool visitedRoomCoordinates[GRID_DEPTH][GRID_WIDTH] = {};
		for (auto& walkableRegion : walkableRegionMetaData)
		{
			for (const BlockCoordinate& walkableCoordinate : walkableRegion)
			{
				{
					const BlockData& walkableBlockData = blockData[walkableCoordinate.row][walkableCoordinate.column];
					if (walkableBlockData.blockType == BlockType::Door)
					{
						continue;
					}
				}

				std::vector<BlockCoordinate> roomCoordinates;
				std::queue<BlockCoordinate> coordinatesToVisit;
				coordinatesToVisit.push(walkableCoordinate);

				while (!coordinatesToVisit.empty())
				{
					const BlockCoordinate currentCoordinate = coordinatesToVisit.front();
					coordinatesToVisit.pop();

					const int currentRow = currentCoordinate.row;
					const int currentColumn = currentCoordinate.column;

					if (visitedRoomCoordinates[currentRow][currentColumn])
					{
						continue;
					}

					visitedRoomCoordinates[currentRow][currentColumn] = true;
					roomCoordinates.push_back(currentCoordinate);
					roomIndexMetaData[currentRow][currentColumn] = static_cast<int>(roomMetaData.size());

					for (int directionIndex = 0; directionIndex < static_cast<int>(Direction::Count); ++directionIndex)
					{
						const Direction currentDirection = static_cast<Direction>(directionIndex);

						if (const std::optional<BlockCoordinate> nextCoordinate = CanWalkInDirection(*this, currentCoordinate, currentDirection);
							nextCoordinate.has_value())
						{
							const BlockCoordinate nextCoordinateValue = nextCoordinate.value();
							const BlockData& nextCoordinateBlockData = blockData[nextCoordinateValue.row][nextCoordinateValue.column];

							if (nextCoordinateBlockData.blockType == BlockType::Door)
							{
								continue;
							}

							coordinatesToVisit.push(nextCoordinateValue);
						}
					}
				}

				if (roomCoordinates.empty())
				{
					continue;
				}

				roomMetaData.push_back(roomCoordinates);
			}
		}
	}

	Direction GetOppositeDirection(const Direction aDirection)
	{
		switch (aDirection)
		{
		case Direction::North:
		{
			return Direction::South;
		}
		case Direction::East:
		{
			return Direction::West;
		}
		case Direction::South:
		{
			return Direction::North;
		}
		case Direction::West:
		{
			return Direction::East;
		}
		default:
		{
#ifndef _RETAIL
			LOG_ERROR("Tried getting opposite direction of an invalid direction");
#endif
			return Direction::North;
		}
		}
	}

	bool IsDirectionVertical(const Direction aDirection)
	{
		return aDirection == Direction::North || aDirection == Direction::South;
	}

	bool IsBlockTypeWalkable(const BlockType aBlockType)
	{
		if (aBlockType == BlockType::Void || aBlockType == BlockType::Wall || aBlockType == BlockType::Window)
		{
			return false;
		}

		return true;
	}

	bool IsBlockTypeSupporting(const BlockType aBlockType)
	{
		if (aBlockType == BlockType::Door || aBlockType == BlockType::Wall || aBlockType == BlockType::Window)
		{
			return true;
		}

		return false;
	};


	BlockCoordinate GetAdjacentCoordinate(const BlockCoordinate aCurrentCoordinate, const Direction aDirection)
	{
		switch (aDirection)
		{
		case Direction::North:
		{
			return BlockCoordinate{ .row = aCurrentCoordinate.row + 1, .column = aCurrentCoordinate.column };
		}
		case Direction::East:
		{
			return BlockCoordinate{ .row = aCurrentCoordinate.row, .column = aCurrentCoordinate.column + 1 };
		}
		case Direction::South:
		{
			return BlockCoordinate{ .row = aCurrentCoordinate.row - 1, .column = aCurrentCoordinate.column };
		}
		case Direction::West:
		{
			return BlockCoordinate{ .row = aCurrentCoordinate.row, .column = aCurrentCoordinate.column - 1 };
		}
		default:
		{
#ifndef _RETAIL
			LOG_WARNING("Tried getting an adjacent coordinate from a direction that does not exist");
#endif
			return aCurrentCoordinate;
		}
		}
	}

	bool IsCoordinateWithinBounds(const BlockCoordinate& aCoordinate)
	{
		return aCoordinate.row >= 0 && aCoordinate.row < GRID_DEPTH && aCoordinate.column >= 0 && aCoordinate.column < GRID_WIDTH;
	}

	bool CanWalkFrom(const BlockData& aFromBlock, const Direction aWalkingDirection)
	{
		if (aFromBlock.blockType == BlockType::Door)
		{
			if (IsDirectionVertical(aFromBlock.direction) && IsDirectionVertical(aWalkingDirection))
			{
				return true;
			}

			if (!IsDirectionVertical(aFromBlock.direction) && !IsDirectionVertical(aWalkingDirection))
			{
				return true;
			}

			return false;
		}

		if (aFromBlock.blockType == BlockType::Stairs)
		{
			return aWalkingDirection == GetOppositeDirection(aFromBlock.direction);
		}

		return true;
	}

	std::optional<BlockCoordinate> CanWalkInDirection(const FloorData& aFloorData, const BlockCoordinate& aWalkableFromCoordinate, const Direction aWalkingDirection)
	{
		const BlockCoordinate toCoordinate = GetAdjacentCoordinate(aWalkableFromCoordinate, aWalkingDirection);

		if (!IsCoordinateWithinBounds(toCoordinate))
		{
			return std::nullopt;
		}

		const BlockData& fromBlockData = aFloorData.blockData[aWalkableFromCoordinate.row][aWalkableFromCoordinate.column];

		if (!CanWalkFrom(fromBlockData, aWalkingDirection))
		{
			return std::nullopt;
		}

		const BlockData& toBlockData = aFloorData.blockData[toCoordinate.row][toCoordinate.column];

		if (!IsBlockTypeWalkable(toBlockData.blockType))
		{
			return std::nullopt;
		}

		if (!CanWalkFrom(toBlockData, GetOppositeDirection(aWalkingDirection)))
		{
			return std::nullopt;
		}

		return std::optional{ toCoordinate };
	}
}
