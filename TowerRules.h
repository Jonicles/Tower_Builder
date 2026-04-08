#pragma once
#include "TowerHelpers.h"

namespace TowerSystems
{
	struct FloorViolationData
	{
		std::array<std::array<bool, GRID_WIDTH>, GRID_DEPTH> coordinateViolationMap;
		bool hasFloorViolation{ false };
		bool hasMultiFloorViolation{ false };
	};

	class Rule
	{
	public:
		virtual ~Rule() = default;
		virtual void Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex) = 0;
		
		Tga::StringId GetDescription() const
		{
			return myDescription;
		};

		bool IsValid() const
		{
			return myIsValid;
		}

		void SetIsValid(const bool aValue)
		{
			myIsValid = aValue;
		}

	protected:
		Tga::StringId myDescription;
		bool myIsValid{ false };
	};

	class StairRule : public Rule
	{
	public:
		StairRule();
		void Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex) override;
	};

	class WalkableRule : public Rule
	{
	public:
		WalkableRule();
		void Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex) override;
	};

	class WalkableSurroundRule : public Rule
	{
	public:
		WalkableSurroundRule();
		void Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex) override;
	};

	class RoomRule : public Rule
	{
	public:
		RoomRule();
		void Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex) override;
	};

	class SupportRule : public Rule
	{
	public:
		SupportRule();
		void Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex) override;
	};

	class ShrineRoomRule : public Rule
	{
	public:
		ShrineRoomRule();
		void Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex) override;
	};

	class WindowRoomRule : public Rule
	{
	public:
		WindowRoomRule();
		void Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex) override;
	};

	class WindowAdjacentRule : public Rule
	{
	public:
		WindowAdjacentRule();
		void Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex) override;
	};

	class HoleRule : public Rule
	{
	public:
		HoleRule();
		void Evaluate(const Tower& aTower, FloorViolationData& aViolationData, int aFloorIndex) override;
	};
}

