#pragma once

namespace TowerSystems
{
	constexpr int GRID_WIDTH{ 7 };
	constexpr int GRID_DEPTH{ 7 };

	enum class BlockType
	{
		Void,
		Wall,
		Floor,
		Door,
		Window,
		Stairs,
		Shrine,
		Count
	};

	enum class Direction
	{
		North,
		East,
		South,
		West,
		Count,
	};

	struct BlockCoordinate
	{
		int row = -1;
		int column = -1;
	};

	struct BlockData
	{
		WASD::UniqueID objectID{ INVALID_ID };
		BlockType blockType{ BlockType::Void };
		Direction direction{ Direction::North };
	};

	struct FloorData
	{
		std::array<std::vector<BlockCoordinate>, static_cast<size_t>(BlockType::Count)> blockTypeMetaData;

		std::vector<BlockCoordinate> walkableBlocksMetaData;
		std::vector<BlockCoordinate> supportingBlocksMetaData;
		std::vector<std::vector<BlockCoordinate>> walkableRegionMetaData;
		std::vector<std::vector<BlockCoordinate>> roomMetaData;
		std::array<std::array<int, GRID_DEPTH>, GRID_WIDTH> roomIndexMetaData;


		std::array<std::array<BlockData, GRID_DEPTH>, GRID_WIDTH> blockData;

		void RemoveOldMetaData();
		void CalculateMetaData();
	};

	using Tower = std::vector<FloorData>;

	Direction GetOppositeDirection(const Direction aDirection);
	bool IsDirectionVertical(const Direction aDirection);

	bool IsBlockTypeWalkable(const BlockType aBlockType);
	bool IsBlockTypeSupporting(BlockType aBlockType);
	bool IsCoordinateWithinBounds(const BlockCoordinate& aCoordinate);

	bool CanWalkFrom(const BlockData& aFromBlock, const Direction aWalkingDirection);
	BlockCoordinate GetAdjacentCoordinate(const BlockCoordinate aCurrentCoordinate, const Direction aDirection);
	std::optional<BlockCoordinate> CanWalkInDirection(const FloorData& aFloorData, const BlockCoordinate& aWalkableFromCoordinate, const Direction aWalkingDirection);
}

