#include "NightSchool/NightSchoolDirector.h"

#include "Components/StaticMeshComponent.h"

void ANightSchoolDirector::BuildServiceRooms()
{
	const FLinearColor Wood(.145f, .098f, .06f);
	const FLinearColor Iron(.056f, .073f, .066f);
	const FLinearColor Linen(.35f, .34f, .28f);
	const FLinearColor Cabinet(.16f, .189f, .165f);
	const FLinearColor Metal(.29f, .31f, .295f);
	const FLinearColor Brass(.34f, .246f, .115f);
	const FLinearColor Enamel(.40f, .427f, .392f);
	const FLinearColor Rubber(.033f, .043f, .043f);
	const FLinearColor Glass(.045f, .09f, .106f);
	auto Box = [this](const FVector& P, const FVector& Size, const FLinearColor& Color, bool bSolid = false)
	{
		return AddBox(W(P.X, P.Y, P.Z), Size, Color, true, bSolid);
	};
	auto Pipe = [this](const FVector& A, const FVector& B, float Radius, const FLinearColor& Color)
	{
		const FVector Center = (A + B) * .5f;
		const FVector Span = B - A;
		const FRotator Rot = FQuat::FindBetweenNormals(FVector::UpVector, Span.GetSafeNormal()).Rotator();
		AddCylinder(W(Center.X, Center.Y, Center.Z), Radius, Span.Size(), Rot, Color, false);
	};
	auto Washstand = [&](const FVector2D& Wall, const FVector& Inward, bool bHasToiletries)
	{
		const FVector Across = FVector::CrossProduct(FVector::UpVector, Inward);
		auto At = [&](float Depth, float Along, float Z)
		{
			return FVector(Wall, Z) + Inward * Depth + Across * Along;
		};
		auto Part = [&](const FVector& Position, const FVector& Size, const FLinearColor& Color, bool bSolid = false)
		{
			const FVector SizeInRoom = Inward.X != 0.f ? Size : FVector(Size.Y, Size.X, Size.Z);
			Box(At(Position.X, Position.Y, Position.Z), SizeInRoom, Color, bSolid);
		};
		Part(FVector(39.f, 0.f, 113.f), FVector(70.f, 112.f, 9.f), Enamel, true);
		for (float Along : {-52.f, 52.f})
		{
			Part(FVector(39.f, Along, 122.f), FVector(70.f, 8.f, 14.f), Enamel, true);
			for (float Depth : {12.f, 66.f})
			{
				Pipe(At(Depth, Along, 40.f), At(Depth, Along, 116.f), 3.4f, Iron);
			}
		}
		Part(FVector(70.f, 0.f, 122.f), FVector(8.f, 100.f, 14.f), Enamel, true);
		Part(FVector(39.f, 0.f, 121.f), FVector(59.f, 6.f, 13.f), Enamel, true);
		Part(FVector(12.f, 0.f, 124.f), FVector(16.f, 100.f, 18.f), Enamel, true);
		Part(FVector(4.f, 0.f, 140.f), FVector(8.f, 112.f, 17.f), Enamel);
		for (float Along : {-27.f, 27.f})
		{
			Pipe(At(16.f, Along, 132.f), At(16.f, Along, 154.f), 2.4f, Metal);
			Pipe(At(15.f, Along, 152.f), At(35.f, Along, 152.f), 2.35f, Metal);
			Pipe(At(34.f, Along, 153.f), At(34.f, Along, 145.f), 2.5f, Metal);
			Pipe(At(16.f, Along - 6.f, 155.f), At(16.f, Along + 6.f, 155.f), 1.55f, Metal);
			Pipe(At(43.f, Along, 116.8f), At(43.f, Along, 118.2f), 3.1f, Rubber);
			Pipe(At(43.f, Along, 110.f), At(43.f, Along, 72.f), 3.4f, Iron);
			Pipe(At(44.f, Along, 73.f), At(0.f, Along, 73.f), 3.4f, Iron);
		}
		if (bHasToiletries)
		{
			Part(FVector(3.f, 0.f, 193.f), FVector(6.f, 88.f, 60.f), Iron);
			Part(FVector(6.f, 0.f, 193.f), FVector(2.f, 81.f, 53.f), FLinearColor(.165f, .21f, .209f));
			Part(FVector(14.f, 43.f, 134.5f), FVector(10.f, 12.f, 3.f), Cabinet);
			Part(FVector(14.f, 43.f, 137.f), FVector(7.f, 9.f, 3.f), Linen);
			Part(FVector(39.f, -51.f, 130.f), FVector(26.f, 11.f, 4.f), FLinearColor(.17f, .229f, .18f));
		}
	};

	// The route between the foyer and the telephone room stays clear of the duty staff's furniture.
	AddWorktable(W(-835.f, -1240.f, 116.f), 162.f, 66.f, Wood);
	Box(FVector(-886.f, -1241.f, 92.f), FVector(47.f, 63.f, 34.f), Wood, true);
	Box(FVector(-886.f, -1208.f, 96.f), FVector(41.f, 4.f, 21.f), Wood * .82f);
	Box(FVector(-886.f, -1208.f, 81.f), FVector(41.f, 4.f, 7.f), Wood * .91f);
	Pipe(FVector(-892.f, -1202.f, 81.f), FVector(-880.f, -1202.f, 81.f), 1.6f, Metal);

	AddSchoolChair(W(-763.f, -1197.f, 40.f), 3.f, 47.f, 44.f, Wood);
	AddSchoolChair(W(-471.f, -846.f, 40.f), -87.f, 47.f, 44.f, Wood);

	Box(FVector(-947.f, -665.f, 121.f), FVector(121.f, 64.f, 162.f), Cabinet, true);
	for (float X : {-976.f, -918.f})
	{
		Box(FVector(X, -700.f, 121.f), FVector(55.f, 6.f, 150.f), Cabinet * .91f);
		for (float Z : {173.f, 178.f, 183.f})
		{
			Box(FVector(X, -703.5f, Z), FVector(32.f, 1.8f, 2.4f), Iron);
		}
	}
	Pipe(FVector(-959.f, -707.f, 104.f), FVector(-959.f, -707.f, 121.f), 1.5f, Metal);
	Pipe(FVector(-931.f, -707.f, 104.f), FVector(-931.f, -707.f, 121.f), 1.5f, Metal);
	Box(FVector(-946.f, -703.5f, 145.f), FVector(43.f, 3.f, 29.f), Wood);

	// Tall staff wardrobe against the west wall, south of the telephone room doorway.
	const FLinearColor LockerPaint(.118f, .147f, .127f);
	Box(FVector(-1057.f, -1212.f, 130.f), FVector(58.f, 119.f, 180.f), LockerPaint, true);
	for (float Y : {-1241.f, -1183.f})
	{
		Box(FVector(-1027.f, Y, 131.f), FVector(5.f, 55.f, 169.f), LockerPaint * 1.18f);
		for (float Z : {188.f, 194.f, 200.f})
		{
			Box(FVector(-1024.f, Y, Z), FVector(1.7f, 31.f, 2.6f), Iron);
		}
		const float HandleY = FMath::Lerp(Y, -1212.f, .65f);
		for (float Z : {123.f, 139.f})
		{
			Pipe(FVector(-1025.f, HandleY, Z), FVector(-1019.f, HandleY, Z), 1.6f, Metal);
		}
		Pipe(FVector(-1019.f, HandleY, 122.f), FVector(-1019.f, HandleY, 140.f), 1.55f, Metal);
		Box(FVector(-1024.f, Y, 175.f), FVector(1.7f, 18.f, 7.f), Linen * .70f);
	}

	Box(FVector(-576.f, -618.f, 170.f), FVector(74.f, 8.f, 50.f), Wood, true);
	Box(FVector(-576.f, -622.f, 185.f), FVector(69.f, 2.5f, 6.f), Iron);
	for (float X : {-607.f, -545.f})
	{
		Pipe(FVector(X, -618.f, 190.f), FVector(X, -623.f, 190.f), 1.7f, Metal);
	}
	for (int32 Hook = 0; Hook < 4; ++Hook)
	{
		const float X = -601.5f + 17.f * Hook;
		const float RingY = -627.5f;
		const float RingZ = 173.f;
		Pipe(FVector(X, -621.f, 179.f), FVector(X, -630.f, 179.f), 1.25f, Iron);
		Pipe(FVector(X, -630.f, 179.f), FVector(X, -630.f, 182.5f), 1.25f, Iron);
		constexpr int32 RingSides = 12;
		for (int32 Side = 0; Side < RingSides; ++Side)
		{
			const float A = 2.f * PI * Side / RingSides;
			const float B = 2.f * PI * (Side + 1) / RingSides;
			Pipe(FVector(X + 5.8f * FMath::Cos(A), RingY, RingZ + 5.8f * FMath::Sin(A)),
				FVector(X + 5.8f * FMath::Cos(B), RingY, RingZ + 5.8f * FMath::Sin(B)), .85f, Metal);
		}
		for (float KeySide : {-1.f, 1.f})
		{
			const float KeyX = X + KeySide * 1.9f;
			const float KeyY = RingY - 1.4f + KeySide * 1.3f;
			const float BitZ = 151.f + 2.2f * (Hook % 2) + KeySide * 1.8f;
			const FLinearColor& KeyMetal = KeySide < 0.f ? Brass : Metal;
			Pipe(FVector(KeyX, KeyY - 1.f, 166.f), FVector(KeyX, KeyY + 1.f, 166.f), 2.8f, KeyMetal);
			Box(FVector(KeyX, KeyY, (164.7f + BitZ) * .5f), FVector(2.1f, 1.8f, 164.7f - BitZ), KeyMetal);
			Box(FVector(KeyX + KeySide * 1.9f, KeyY, BitZ + 1.f), FVector(3.3f, 1.8f, 2.f), KeyMetal);
		}
	}
	Washstand(FVector2D(-478.f, -614.f), FVector(0.f, -1.f, 0.f), true);

	// Put the frame against the finished south and east walls, while leaving the aisle at the foot clear.
	constexpr float BedWidth = 120.f;
	constexpr float BedLength = 216.f;
	constexpr float BedX = -364.f - BedWidth * .5f;
	constexpr float BedY = -1386.f + BedLength * .5f;
	Box(FVector(BedX, BedY, 77.f), FVector(BedWidth, BedLength, 9.f), Iron, true);
	Box(FVector(BedX, BedY, 88.f), FVector(BedWidth - 4.f, BedLength - 5.f, 13.f), Linen, true);
	Box(FVector(BedX, BedY - 74.f, 100.f), FVector(74.f, 39.f, 11.f), Linen * 1.27f);
	Box(FVector(BedX, BedY + 27.f, 97.f), FVector(BedWidth - 5.f, 151.f, 6.f), FLinearColor(.12f, .163f, .14f));
	Box(FVector(BedX - 57.f, BedY + 26.f, 86.f), FVector(5.f, 147.f, 20.f), FLinearColor(.10f, .14f, .12f));
	for (float X : {BedX - 56.f, BedX + 56.f})
	{
		Pipe(FVector(X, BedY - 104.f, 40.f), FVector(X, BedY - 104.f, 127.f), 2.9f, Iron);
		Pipe(FVector(X, BedY + 104.f, 40.f), FVector(X, BedY + 104.f, 104.f), 2.9f, Iron);
	}
	for (float Y : {BedY - 104.f, BedY + 104.f})
	{
		Pipe(FVector(BedX - 56.f, Y, 102.f), FVector(BedX + 56.f, Y, 102.f), 2.8f, Iron);
	}
	Pipe(FVector(BedX - 56.f, BedY - 104.f, 125.f), FVector(BedX + 56.f, BedY - 104.f, 125.f), 2.9f, Iron);

	// The laundry equipment lines the east wall, leaving both north and south doorways open.
	constexpr float WasherX = 251.f;
	for (float Y : {-1284.f, -1209.f, -1134.f, -1059.f, -984.f})
	{
		Box(FVector(WasherX, Y, 94.f), FVector(68.f, 69.f, 84.f), Enamel, true);
		Box(FVector(WasherX, Y, 46.f), FVector(68.f, 70.f, 12.f), Iron, true);
		Box(FVector(WasherX - 35.5f, Y, 124.f), FVector(3.f, 62.f, 16.f), Cabinet);
		Box(FVector(WasherX - 37.5f, Y + 17.f, 124.5f), FVector(2.f, 21.f, 7.f), Rubber);
		for (float Offset : {-19.f, -8.f})
		{
			Pipe(FVector(WasherX - 41.f, Y + Offset, 124.f), FVector(WasherX - 36.f, Y + Offset, 124.f), 3.f, Metal);
		}
		Pipe(FVector(WasherX - 39.f, Y, 85.f), FVector(WasherX - 33.f, Y, 85.f), 26.f, Rubber);
		Pipe(FVector(WasherX - 41.f, Y, 85.f), FVector(WasherX - 38.6f, Y, 85.f), 23.f, Metal);
		Pipe(FVector(WasherX - 43.5f, Y, 85.f), FVector(WasherX - 40.6f, Y, 85.f), 20.f, Glass);
		Pipe(FVector(WasherX - 45.f, Y + 21.5f, 81.f), FVector(WasherX - 45.f, Y + 21.5f, 91.f), 1.7f, Cabinet);
	}
	Washstand(FVector2D(286.f, -807.f), -FVector::ForwardVector, false);
	Box(FVector(267.f, -1134.f, 168.f), FVector(38.f, 217.f, 5.f), Wood, true);
	for (float Y : {-1219.f, -1049.f})
	{
		Box(FVector(283.f, Y, 156.f), FVector(6.f, 6.f, 24.f), Iron);
		Pipe(FVector(282.f, Y, 148.f), FVector(255.f, Y, 167.f), 2.5f, Iron);
	}
	for (float Y : {-1210.f, -1185.f, -1162.f})
	{
		const FLinearColor Bottle = Y < -1190.f ? FLinearColor(.19f, .265f, .18f) : FLinearColor(.29f, .25f, .14f);
		Pipe(FVector(268.f, Y, 170.5f), FVector(268.f, Y, 191.f), 6.5f, Bottle);
		Pipe(FVector(268.f, Y, 190.f), FVector(268.f, Y, 196.f), 3.9f, Enamel);
	}
	Box(FVector(264.f, -1063.f, 173.5f), FVector(23.f, 31.f, 6.f), Linen);
	Box(FVector(264.f, -1061.f, 179.f), FVector(22.f, 27.f, 5.f), FLinearColor(.105f, .161f, .137f));

	// An open laundry basket fills the gap between the washer row and the sinks.
	const FVector Basket(254.f, -904.f, 63.f);
	Box(Basket - FVector(0.f, 0.f, 20.f), FVector(43.f, 48.f, 6.f), Cabinet, true);
	for (float Side : {-1.f, 1.f})
	{
		Box(Basket + FVector(Side * 21.f, 0.f, 19.f), FVector(4.f, 51.f, 5.f), Cabinet, true);
		Box(Basket + FVector(0.f, Side * 24.f, 19.f), FVector(43.f, 4.f, 5.f), Cabinet, true);
		for (float Offset : {-18.f, -9.f, 0.f, 9.f, 18.f})
		{
			Box(Basket + FVector(Side * 20.f, Offset, 0.f), FVector(2.5f, 3.f, 38.f), Cabinet);
			Box(Basket + FVector(Offset, Side * 23.f, 0.f), FVector(3.f, 2.5f, 38.f), Cabinet);
		}
	}
	Box(Basket - FVector(0.f, 0.f, 12.f), FVector(28.f, 32.f, 12.f), Linen * .8f);

	Pipe(FVector(-110.f, -1356.f, 169.f), FVector(179.f, -1356.f, 169.f), 1.05f, Linen * .72f);
	for (float X : {-110.f, 179.f})
	{
		Pipe(FVector(X, -1355.f, 169.f), FVector(X, -1387.f, 169.f), 1.9f, Iron);
	}
	for (float X : {-83.f, -67.f})
	{
		Box(FVector(X, -1355.f, 168.f), FVector(2.5f, 7.5f, 6.f), Wood);
	}
}
