#include "NightSchool/NightSchoolDirector.h"

#include "Components/StaticMeshComponent.h"
#include "NightSchool/NightSchoolLayout.h"

namespace
{
	const FLinearColor Concrete(.075f, .083f, .09f);
	const FLinearColor Plaster(.105f, .114f, .115f);
	const FLinearColor Iron(.05f, .065f, .068f);
	const FLinearColor StepEdge(.19f, .21f, .21f);
	const FLinearColor Cabinet(.105f, .116f, .104f);
	const FLinearColor PaintedWood(.105f, .078f, .052f);
	const FColor Sign(183, 198, 184);
}

void ANightSchoolDirector::AddWorktable(const FVector& Top, float Width, float Depth, const FLinearColor& Color)
{
	constexpr float Thickness = 3.8f;
	const FVector Floor(Top.X, Top.Y, NightSchool::AtFloor(0.f, 0.f, NightSchool::FloorTop, NightSchool::FloorAt(Top)).Z);
	const float Height = Top.Z - Floor.Z;
	const float LegHeight = Height - Thickness + .9f;
	const float InsetX = Width * .5f - 7.f;
	const float InsetY = Depth * .5f - 6.f;
	AddBox(Top - FVector(0.f, 0.f, Thickness * .5f), FVector(Width, Depth, Thickness), Color, true, true, WornTimber, RoundedTable);
	for (float X : {-InsetX, InsetX})
	{
		for (float Y : {-InsetY, InsetY})
		{
			const FVector Foot = Floor + FVector(X * 1.025f, Y * 1.045f, 0.f);
			const FVector Anchor = Floor + FVector(X, Y, LegHeight);
			const FVector Span = Anchor - Foot;
			AddCylinder((Foot + Anchor) * .5f, 2.6f, Span.Size(),
				FQuat::FindBetweenNormals(FVector::UpVector, Span.GetSafeNormal()).Rotator(), Iron, false);
			AddCylinder(Foot + FVector(0.f, 0.f, 1.35f), 2.92f, 2.7f, FRotator::ZeroRotator, Iron * .74f, false);
		}
	}
	if (Height > 40.f)
	{
		for (float Y : {-InsetY, InsetY})
		{
			AddCylinder(Top + FVector(0.f, Y, -8.5f), 1.65f, 2.f * InsetX,
				FRotator(90.f, 0.f, 0.f), Iron, false);
		}
	}
}

void ANightSchoolDirector::AddSchoolChair(const FVector& Floor, float Yaw, float SeatHeight, float Width, const FLinearColor& Wood)
{
	const FRotator Rotation(0.f, Yaw, 0.f);
	const auto At = [&](float X, float Y, float Z) { return Floor + Rotation.RotateVector(FVector(X, Y, Z)); };
	const auto Pipe = [&](const FVector& Start, const FVector& End, float Radius)
	{
		const FVector Span = End - Start;
		AddCylinder((Start + End) * .5f, Radius, Span.Size(),
			FQuat::FindBetweenNormals(FVector::UpVector, Span.GetSafeNormal()).Rotator(), Iron, false);
	};
	if (UStaticMeshComponent* Seat = AddBox(At(0.f, 0.f, SeatHeight - 1.9f),
		FVector(Width, Width - 1.f, 3.8f), Wood, true, true, WornTimber, SchoolSeat))
	{
		Seat->SetWorldRotation(Rotation);
	}
	if (UStaticMeshComponent* Back = AddBox(At(0.f, 19.5f, SeatHeight + 29.f),
		FVector(Width - 1.5f, 8.8f, 21.f), Wood, true, false, WornTimber, SchoolBackrest))
	{
		Back->SetWorldRotation(Rotation);
	}
	for (const float Side : {-1.f, 1.f})
	{
		const float X = Side * (Width * .5f - 4.2f);
		const FVector FrontFoot = At(X * 1.10f, -18.5f, 0.f);
		const FVector BackFoot = At(X * 1.10f, 18.8f, 0.f);
		const FVector BackBend = At(X, 15.5f, SeatHeight - 2.5f);
		Pipe(FrontFoot, At(X, -14.5f, SeatHeight - 1.5f), 1.85f);
		Pipe(BackFoot, BackBend, 1.85f);
		Pipe(BackBend, At(X, 21.f, SeatHeight + 35.f), 1.72f);
		Pipe(At(X, -16.5f, 16.f), At(X, 17.8f, 16.f), 1.28f);
	}
}

void ANightSchoolDirector::BuildDormFloors()
{
	using namespace NightSchool;
	constexpr float LobbyWest = -2240.f;
	constexpr float LobbyEast = -300.f;
	constexpr float LobbySouth = -600.f;
	constexpr float WallWidth = 24.f;
	constexpr float CeilingHeight = 306.f;
	constexpr float DoorHalfWidth = 85.f;

	auto Deck = [&](int32 Floor, float X0, float X1, float Y0, float Y1, float Top, float Depth = 22.f)
	{
		AddBox(AtFloor((X0 + X1) * .5f, (Y0 + Y1) * .5f, Top - Depth * .5f, Floor),
			FVector(X1 - X0, Y1 - Y0, Depth), Concrete, true, true, WornTerrazzo);
	};
	auto WallX = [&](int32 Floor, float X, float Y0, float Y1)
	{
		AddBox(AtFloor(X, (Y0 + Y1) * .5f, 175.f, Floor), FVector(WallWidth, Y1 - Y0, 270.f),
			Plaster, true, true, DampPlaster);
	};
	auto WallY = [&](int32 Floor, float Y, float X0, float X1)
	{
		AddBox(AtFloor((X0 + X1) * .5f, Y, 175.f, Floor), FVector(X1 - X0, WallWidth, 270.f),
			Plaster, true, true, DampPlaster);
	};
	auto Header = [&](int32 Floor, float X, float Y)
	{
		AddBox(AtFloor(X, Y, 274.f, Floor), FVector(DoorHalfWidth * 2.f, WallWidth, 72.f),
			Plaster, true, true, DampPlaster);
		for (float Offset : {-1.f, 1.f})
		{
			AddBox(AtFloor(X + Offset * (DoorHalfWidth - 3.f), Y, 142.f, Floor), FVector(6.f, 35.f, 204.f), Iron, true, true);
		}
		AddBox(AtFloor(X, Y, 243.f, Floor), FVector(DoorHalfWidth * 2.f, 35.f, 8.f), Iron, true, true);
	};

	// The stair enclosure spans both half-landings and the floor-to-floor bands.
	const float ShaftTop = 2.f * FloorRise + CeilingHeight + 2.f;
	const float ShaftHeight = ShaftTop - FloorTop;
	const float ShaftCenter = (ShaftTop + FloorTop) * .5f;
	for (float X : {StairWestEdge, StairEastEdge})
	{
		AddBox(W(X, (StairStartY + StairNorth) * .5f, ShaftCenter),
			FVector(WallWidth, StairNorth - StairStartY + WallWidth, ShaftHeight), Plaster, true, true, DampPlaster);
	}
	AddBox(W((StairWestEdge + StairEastEdge) * .5f, StairNorth, ShaftCenter),
		FVector(StairEastEdge - StairWestEdge, WallWidth, ShaftHeight), Plaster, true, true, DampPlaster);
	WallX(0, StairWestEdge, LobbySouth, StairStartY);
	Deck(0, StairWestEdge, StairEastEdge, LobbySouth, StairStartY, FloorTop + 1.f);
	for (int32 Floor : {1, 2})
	{
		Deck(Floor, LobbyWest, StairWestEdge, LobbySouth, 12.f, FloorTop);
		Deck(Floor, StairEastEdge, LobbyEast, LobbySouth, 12.f, FloorTop);
		Deck(Floor, StairWestEdge, StairEastEdge, LobbySouth, StairStartY, FloorTop);
		WallX(Floor, LobbyWest, LobbySouth, 0.f);
		WallX(Floor, LobbyEast, LobbySouth, 0.f);
		WallY(Floor, LobbySouth, LobbyWest, LobbyEast);
		if (Floor == 2)
		{
			WallY(Floor, StairStartY, StairSplitX, StairEastEdge);
		}
	}

	constexpr int32 StepsPerFlight = 10;
	constexpr float StepHeight = FloorRise / (StepsPerFlight * 2);
	constexpr float Tread = (StairTurnY - StairStartY) / StepsPerFlight;
	for (int32 Floor : {0, 1})
	{
		Deck(Floor, StairWestEdge, StairEastEdge, StairTurnY, StairNorth,
			FloorTop + FloorRise * .5f);
		AddBox(AtFloor(-1340.f, -321.f, 278.f, Floor), FVector(8.f, 39.f, 13.f), Iron, true, false);
		AddBox(AtFloor(-1335.f, -321.f, 278.f, Floor), FVector(2.f, 31.f, 7.f),
			FLinearColor(.29f, .37f, .46f), false, false, CampusTube);
		AddBox(AtFloor(StairWestX, -40.5f, 449.f, Floor), FVector(39.f, 13.f, 13.f), Iron, true, false);
		AddBox(AtFloor(StairWestX, -47.8f, 449.f, Floor), FVector(32.f, 2.f, 7.f),
			FLinearColor(.29f, .37f, .46f), false, false, CampusTube);
		for (int32 Step = 0; Step < StepsPerFlight; ++Step)
		{
			for (bool bSecondFlight : {false, true})
			{
				const float X = bSecondFlight ? StairWestX : StairEastX;
				const float Y = bSecondFlight ? StairTurnY - (Step + .5f) * Tread : StairStartY + (Step + .5f) * Tread;
				const float Top = FloorTop + (Step + 1 + (bSecondFlight ? StepsPerFlight : 0)) * StepHeight;
				AddBox(AtFloor(X, Y, Top - 9.5f, Floor), FVector(244.f, Tread + .15f, 19.f),
					Concrete, true, true, WornTerrazzo);
				const float Nose = Y + (bSecondFlight ? 1.f : -1.f) * (Tread * .5f - 2.f);
				AddBox(AtFloor(X, Nose, Top - .8f, Floor), FVector(243.f, 3.5f, 1.6f), StepEdge, false, false);
			}
		}
	}
	// Solid central spine, separated from the common landing at each end.
	AddBox(W(StairSplitX, (StairStartY + StairTurnY) * .5f, ShaftCenter),
		FVector(22.f, StairTurnY - StairStartY, ShaftHeight), Plaster, true, true, DampPlaster);
	const float ServiceTop = FloorTop + FloorRise - 19.f;
	AddBox(W((StairWestEdge + StairSplitX) * .5f, StairStartY - 9.f, (ServiceTop + FloorTop) * .5f),
		FVector(StairSplitX - StairWestEdge + 2.f, 20.f, ServiceTop - FloorTop), Plaster, true, true, DampPlaster);
	AddBox(W(StairWestX, StairStartY - 22.f, 143.f), FVector(96.f, 7.f, 206.f), Iron, true, true);
	AddLabel(W(StairWestX, StairStartY - 26.f, 150.f), -90.f, TEXT("设备间"), 16.f, Sign);
	AddLabel(W(StairEastEdge + 8.f, StairEntryY, 258.f), 0.f, TEXT("宿舍楼梯  ↑"), 17.f, Sign);
	for (int32 Floor : {1, 2})
	{
		AddLabel(AtFloor(StairSplitX, LobbySouth + 14.f, 217.f, Floor), 90.f, FloorName(Floor), 24.f, Sign);
		AddLantern(-1010.f, -504.f, 234.f, 5.f, false, false, Floor);
		AddLantern(-1790.f, -340.f, 234.f, 4.f, false, false, Floor);
	}

	// 2F dorms share the landing, with the stairwell between their approaches.
	Deck(1, -2252.f, -1138.f, 0.f, 802.f, FloorTop);
	Deck(1, -2252.f, -1138.f, 0.f, 802.f, CeilingHeight + 16.f, 16.f);
	Deck(1, -1112.f, -288.f, 0.f, 812.f, FloorTop);
	Deck(1, -1112.f, -288.f, -612.f, 812.f, CeilingHeight + 16.f, 16.f);
	Deck(1, LobbyWest, StairWestEdge, LobbySouth, 0.f, CeilingHeight + 16.f, 16.f);
	WallX(1, -2240.f, 0.f, 790.f);
	WallX(1, -1150.f, 0.f, 790.f);
	WallY(1, 790.f, -2240.f, -1150.f);
	WallX(1, -1100.f, 0.f, 800.f);
	WallX(1, -300.f, 0.f, 800.f);
	WallY(1, 800.f, -1100.f, -300.f);
	WallY(1, 0.f, LobbyWest, Dorm201DoorX - DoorHalfWidth);
	WallY(1, 0.f, Dorm201DoorX + DoorHalfWidth, DormRoomDoorX - DoorHalfWidth);
	WallY(1, 0.f, DormRoomDoorX + DoorHalfWidth, LobbyEast);
	Header(1, Dorm201DoorX, 0.f);
	Header(1, DormRoomDoorX, 0.f);
	auto DormDoor = [&](float X, ENightPropId Id, const TCHAR* Number, const TCHAR* Prompt)
	{
		SpawnProp(Id, Dorm(X, 0.f, 142.f), FVector(81.f, 6.f, 102.f), PaintedWood,
			FText::FromString(Prompt), FVector(-100.f, 0.f, 0.f), 0.f, FString());
		AddBox(Dorm(X, -14.f, 271.f), FVector(88.f, 4.f, 29.f), Iron, true, false);
		AddWorldText(Dorm(X, -17.f, 271.f), -90.f, Number, FVector2D(82.f, 26.f), 15.f, Sign);
	};
	DormDoor(Dorm201DoorX, ENightPropId::Dorm201Door, TEXT("201"), TEXT("打开 201 宿舍门"));
	DormDoor(DormRoomDoorX, ENightPropId::Dorm203Door, TEXT("203"), TEXT("打开 203 宿舍门"));
	AddWorktable(Dorm(-520.f, 360.f, 94.f), 80.f, 46.f, PaintedWood);

	const FLinearColor Mattress(.25f, .31f, .29f);
	const FLinearColor Blanket(.16f, .22f, .29f);
	const FLinearColor Linen(.39f, .40f, .34f);
	for (float BedX : {-2078.f, -1310.f})
	{
		for (float X : {-47.f, 47.f})
		{
			for (float Y : {-102.f, 102.f})
			{
				AddBox(Dorm(BedX + X, 498.f + Y, 142.f), FVector(6.f, 6.f, 204.f), Iron, true, true);
			}
		}
		for (float Z : {74.f, 190.f})
		{
			AddBox(Dorm(BedX, 498.f, Z), FVector(101.f, 217.f, 9.f), Iron, true, true);
			AddBox(Dorm(BedX, 498.f, Z + 10.f), FVector(96.f, 211.f, 12.f), Mattress, true, false);
			AddBox(Dorm(BedX, 571.f, Z + 19.f), FVector(72.f, 39.f, 7.f), Linen, true, false);
			AddBox(Dorm(BedX, 460.f, Z + 17.f), FVector(96.f, 124.f, 7.f), Blanket, true, false);
		}
		for (float Offset : {-17.f, 17.f})
		{
			AddBox(Dorm(BedX + Offset, 388.f, 125.f), FVector(5.f, 5.f, 170.f), Iron, true, false);
		}
		for (float Z : {59.f, 88.f, 117.f, 146.f, 175.f, 204.f})
		{
			AddBox(Dorm(BedX, 388.f, Z), FVector(37.f, 5.f, 5.f), Iron, true, false);
		}
	}
	for (float X : {-2110.f, -1330.f})
	{
		AddBox(Dorm(X, 136.f, 129.f), FVector(99.f, 64.f, 178.f), Cabinet, true, true);
		AddBox(Dorm(X, 171.f, 129.f), FVector(92.f, 5.f, 168.f), Iron, true, false);
		AddBox(Dorm(X + 26.f, 176.f, 126.f), FVector(5.f, 4.f, 17.f), FLinearColor(.26f, .25f, .19f), true, false);
	}
	AddWorktable(Dorm(-1745.f, 710.f, 105.f), 145.f, 57.f, PaintedWood);
	AddBox(Dorm(-1745.f, 641.f, 68.f), FVector(35.f, 35.f, 8.f), PaintedWood, true, true);
	for (float X : {-13.f, 13.f})
	{
		for (float Y : {-13.f, 13.f})
		{
			AddBox(Dorm(-1745.f + X, 641.f + Y, 52.f), FVector(5.f, 5.f, 24.f), Iron, true, false);
		}
	}
	AddBox(Dorm(-1730.f, 711.f, 108.f), FVector(26.f, 18.f, 6.f), Linen, true, false);
	AddBox(Dorm(-1745.f, 776.f, 175.f), FVector(242.f, 7.f, 108.f), Iron, true, false);
	AddBox(Dorm(-1745.f, 771.f, 176.f), FVector(226.f, 4.f, 94.f), FLinearColor(.027f, .042f, .056f), true, false);
	for (float X : {-1820.f, -1745.f, -1670.f})
	{
		AddBox(Dorm(X, 767.f, 176.f), FVector(5.f, 8.f, 94.f), Iron, true, false);
	}
	AddLantern(-1760.f, 345.f, 233.f, 12.f, false, false, 1);

	// 3F hall, the long board to the west, and the old reading room to the east.
	Deck(2, LobbyWest, LobbyEast, LobbySouth, 0.f, CeilingHeight + 16.f, 16.f);
	Deck(2, -2242.f, -1139.f, 0.f, 812.f, FloorTop);
	Deck(2, -2242.f, -1139.f, StairNorth, 812.f, CeilingHeight + 16.f, 16.f);
	Deck(2, -1032.f, -388.f, 0.f, 792.f, FloorTop);
	Deck(2, -1032.f, -388.f, StairNorth, 792.f, CeilingHeight + 16.f, 16.f);
	WallX(2, -2230.f, 0.f, 800.f);
	WallX(2, -1151.f, 0.f, 800.f);
	WallX(2, -1020.f, 0.f, 780.f);
	WallX(2, ReadingSideWallX, 0.f, StudyAnnexPassY - AnnexPassHalfWidth);
	WallX(2, ReadingSideWallX, StudyAnnexPassY + AnnexPassHalfWidth, WashAnnexPassY - AnnexPassHalfWidth);
	WallX(2, ReadingSideWallX, WashAnnexPassY + AnnexPassHalfWidth, ReadingBackWallY);
	for (float Y : {StudyAnnexPassY, WashAnnexPassY})
	{
		AddBox(AtFloor(ReadingSideWallX, Y, 276.f, 2), FVector(24.f, AnnexPassHalfWidth * 2.f + 4.f, 66.f),
			Plaster, true, true, DampPlaster);
	}
	WallY(2, 800.f, -2230.f, -1151.f);
	WallY(2, ReadingBackWallY, -1020.f, RulesPassageX - RulesPassageHalfWidth);
	WallY(2, ReadingBackWallY, RulesPassageX + RulesPassageHalfWidth, -400.f);
	AddBox(AtFloor(RulesPassageX, ReadingBackWallY, 284.f, 2),
		FVector(RulesPassageHalfWidth * 2.f + 4.f, 24.f, 64.f), Plaster, true, true, DampPlaster);
	WallY(2, 0.f, LobbyWest, AnnexRoomDoorX - DoorHalfWidth);
	WallY(2, 0.f, AnnexRoomDoorX + DoorHalfWidth, ReadingRoomDoorX - DoorHalfWidth);
	WallY(2, 0.f, ReadingRoomDoorX + DoorHalfWidth, LobbyEast);
	Header(2, AnnexRoomDoorX, 0.f);
	Header(2, ReadingRoomDoorX, 0.f);
	auto RoomSign = [&](float X, const TCHAR* Name)
	{
		AddBox(AtFloor(X, -16.f, 269.f, 2), FVector(132.f, 8.f, 23.f), Iron, true, false);
		AddLabel(AtFloor(X, -21.f, 269.f, 2), -90.f, Name, 14.f, Sign);
		AddBox(AtFloor(X, -19.f, 290.f, 2), FVector(78.f, 14.f, 10.f), Iron, true, false);
		AddBox(AtFloor(X, -20.f, 284.f, 2), FVector(65.f, 7.f, 2.f), Plaster, false, false, CampusTube);
	};
	RoomSign(AnnexRoomDoorX, TEXT("长榜展室"));
	RoomSign(ReadingRoomDoorX, TEXT("旧阅览室"));
	AddLantern(-1820.f, 405.f, 232.f, 6.f, false, false, 2);
	AddLantern(-725.f, 355.f, 232.f, 5.f, false, false, 2);

	AddBox(Annex(1550.f, 2681.f, 167.f), FVector(895.f, 14.f, 118.f), Cabinet, true, true);
	AddBox(Annex(1550.f, 2672.f, 109.f), FVector(928.f, 20.f, 7.f), Iron, true, false);
	AddWorktable(Reading(3100.f, 1200.f, 107.f), 95.f, 81.f, PaintedWood);
	AddWorktable(Reading(3370.f, 1390.f, 88.f), 104.f, 72.f, PaintedWood);
	for (float Y : {85.f, 451.f})
	{
		AddBox(AtFloor(-425.f, Y, 129.f, 2), FVector(41.f, 172.f, 178.f), Cabinet, true, true);
		for (float Z : {80.f, 124.f, 167.f, 208.f})
		{
			AddBox(AtFloor(-443.f, Y, Z, 2), FVector(15.f, 163.f, 5.f), Iron, true, false);
		}
	}
}
