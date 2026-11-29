#include "NightSchool/NightSchoolDirector.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NightSchool/NightSchoolArt.h"
#include "NightSchool/NightSchoolCharacter.h"
#include "NightSchool/NightSchoolLayout.h"
#include "NightSchool/NightSchoolProp.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	using PropId = ENightPropId;
	using Stage = ENightRulesStage;
	using namespace NightSchool;

	constexpr float RoomWest = -1050.f;
	constexpr float RoomEast = -370.f;
	constexpr float RoomBack = 1770.f;
	constexpr float ShelfY = 746.f;
	constexpr float WallHold = 4.f;
	constexpr float MirrorHold = 30.f;
	constexpr float BatteryCharge = 35.f;
	constexpr int32 InitialBookSlots[] = {2, 4, 1, 0, 3};
	const TCHAR* BookTitles[] = {
		TEXT("宿舍管理规定（旧版）"), TEXT("夜间值日手册"), TEXT("高三理科成绩汇总"),
		TEXT("未完成的试卷"), TEXT("致母亲的信")
	};

	const TCHAR* NoticeText = TEXT(
		"（202X年秋季学期修订版）\n\n"
		"1. 熄灯时间严格为22:30。熄灯后，任何人不得发出超过“正常呼吸”的声音。若你在熄灯后听到隔壁床位有人轻声说话，不要回应。本宿舍没有空床位。\n\n"
		"2. 夜间如需上厕所，必须先打开自己床头的小夜灯，再离开床位。若小夜灯无法点亮，请立即躺回原位，用被子完全盖住头部，等待天亮。禁止在黑暗中独自离开床位。\n\n"
		"3. 走廊尽头的应急灯若突然熄灭，请立刻蹲下并面向墙壁。等待应急灯重新亮起后，方可起身继续行动。（应急灯熄灭期间出现的“同学”，不属于本班编制。）\n\n"
		"4. 镜子是公共区域，使用后必须用镜布擦拭干净。若你在镜子中看到自己眨眼，而镜外的你并未眨眼，请立即关闭所有光源，背对镜子站立至少三十秒。不要试图触碰镜面。\n\n"
		"5. 值日生每天必须检查一次“空座位”。若发现原本空着的座位上出现了书包或水杯，请将物品移至宿管处，并在记录本上写下“已处理”。不要坐上那个座位。\n\n"
		"6. 母亲的来电必须接听。若电话铃声在熄灯后响起，且来电显示为“妈妈”，请正常接听。若来电显示为空白或乱码，请不要接听，并立刻用被子捂住双耳直到铃声停止。\n\n"
		"7. 本宿舍禁止存放任何“未完成的试卷”或“未批改的分数”。若你在自己的抽屉或枕头下发现陌生试卷，请在第二天早上交给班主任，并口头说明“这不是我的”。不要自行批改或填写姓名。\n\n"
		"8. 若你在夜间看到自己站在走廊尽头的灯光下，请立刻返回宿舍，锁好门，并反复确认床上只有一个人。确认完毕后，可正常休息。（此条为最高优先级。违反者将不再属于本宿舍。）\n\n"
		"9. 以上规则中，有一条是专门写给“已经不在这里的人”看的。请自行判断，并严格遵守其余八条。");

	FVector Upstairs(float X, float Y, float Z)
	{
		return AtFloor(X, Y, Z, 2);
	}

	float ShelfSlotX(int32 Index)
	{
		return RulesPassageX + 80.f - 40.f * Index;
	}

	bool AreBooksOrdered(const TArray<int32>& Books)
	{
		if (Books.Num() != UE_ARRAY_COUNT(BookTitles))
		{
			return false;
		}
		for (int32 Index = 0; Index < Books.Num(); ++Index)
		{
			if (Books[Index] != Index)
			{
				return false;
			}
		}
		return true;
	}
}

void ANightSchoolDirector::BuildRulesQuest()
{
	const FLinearColor Wood(.12f, .076f, .048f);
	const FLinearColor Iron(.095f, .113f, .108f);
	const FLinearColor Tile(.15f, .16f, .14f);
	const FLinearColor Paper(.52f, .46f, .31f);
	const FColor Chalk(204, 213, 201);
	auto Print = [this](const FVector& At, float Yaw, const TCHAR* Copy, float Width, float Height,
		float FontSize, FColor Color, USceneComponent* Parent = nullptr)
	{
		constexpr float PixelsPerCentimeter = 9.f;
		UWidgetComponent* Label = NewObject<UWidgetComponent>(this);
		Label->SetupAttachment(Parent ? Parent : GetRootComponent());
		Label->SetWidgetSpace(EWidgetSpace::World);
		Label->SetBlendMode(EWidgetBlendMode::Transparent);
		Label->SetDrawSize(FVector2D(Width, Height) * PixelsPerCentimeter);
		Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Label->SetCastShadow(false);
		Label->SetManuallyRedraw(true);
		Label->SetSlateWidget(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
					.Text(FText::FromString(Copy))
					.Font(NightSchoolArt::FontInfo(FontSize * PixelsPerCentimeter))
					.ColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(Color)))
					.Justification(ETextJustify::Center)
			]);
		Label->RegisterComponent();
		Label->SetWorldScale3D(FVector(1.f / PixelsPerCentimeter));
		Label->SetWorldLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
		Label->RequestRenderUpdate();
	};
	auto Prop = [this](PropId Id, const FVector& At, const FVector& Extent, const FLinearColor& Color,
		const TCHAR* Prompt, FVector Slide = FVector::ZeroVector)
	{
		return SpawnProp(Id, At, Extent, Color, FText::FromString(Prompt), Slide, 0.f, FString());
	};
	auto Floor = [this, &Tile](float X0, float X1, float Y0, float Y1)
	{
		const FVector Size(X1 - X0, Y1 - Y0, 18.f);
		AddBox(Upstairs((X0 + X1) * .5f, (Y0 + Y1) * .5f, 31.f), Size, Tile, true, true, WornTerrazzo);
		AddBox(Upstairs((X0 + X1) * .5f, (Y0 + Y1) * .5f, 307.f), Size, Tile * .48f, true, true);
	};
	auto WallX = [this, &Tile](float X, float Y0, float Y1)
	{
		AddBox(Upstairs(X, (Y0 + Y1) * .5f, 168.f), FVector(22.f, Y1 - Y0 + 4.f, 260.f), Tile, true, true, DampPlaster);
	};
	auto WallY = [this, &Tile](float Y, float X0, float X1)
	{
		AddBox(Upstairs((X0 + X1) * .5f, Y, 168.f), FVector(X1 - X0 + 4.f, 22.f, 260.f), Tile, true, true, DampPlaster);
	};
	const float PassageWest = RulesPassageX - RulesPassageHalfWidth;
	const float PassageEast = RulesPassageX + RulesPassageHalfWidth;
	Floor(PassageWest - 11.f, PassageEast + 11.f, ReadingBackWallY - 10.f, RulesDoorY + 1.f);
	Floor(RoomWest, RoomEast, RulesDoorY, RoomBack);
	WallX(PassageWest - 6.f, ReadingBackWallY, RulesDoorY);
	WallX(PassageEast + 6.f, ReadingBackWallY, RulesDoorY);
	WallY(RulesDoorY, RoomWest, PassageWest);
	WallY(RulesDoorY, PassageEast, RoomEast);
	WallX(RoomWest, RulesDoorY, RoomBack);
	WallX(RoomEast, RulesDoorY, RoomBack);
	WallY(RoomBack, RoomWest, RoomEast);
	AddBox(Upstairs(RulesPassageX, RulesDoorY, 276.f), FVector(178.f, 26.f, 46.f), Iron, true, true);
	AddBox(Upstairs(PassageWest - 3.f, RulesDoorY, 145.f), FVector(8.f, 22.f, 210.f), Iron, true, true);
	AddBox(Upstairs(PassageEast + 3.f, RulesDoorY, 145.f), FVector(8.f, 22.f, 210.f), Iron, true, true);
	Prop(PropId::RulesDoor, Upstairs(RulesPassageX, RulesDoorY, 147.f), FVector(88.f, 8.f, 107.f),
		Wood, TEXT("用宿舍备用钥匙开门"), FVector(195.f, 0.f, 0.f));
	Print(Upstairs(RulesPassageX, RulesDoorY - 16.f, 274.f), -90.f, TEXT("熄灯后请保持安静"), 155.f, 24.f, 8.f, Chalk);
	Print(Upstairs(RulesPassageX, RulesDoorY + 16.f, 274.f), 90.f, TEXT("返程出口"), 122.f, 24.f, 9.f, Chalk);
	AddLantern(RulesPassageX, 907.f, 218.f, 5.5f, false, false, 2);

	AddWorktable(W(2142.f, 332.f, 94.f), 78.f, 48.f, Wood);
	Prop(PropId::RulesKey, W(2142.f, 332.f, 99.f), FVector(10.f, 6.f, 3.f),
		FLinearColor(.42f, .32f, .15f), TEXT("拿走宿舍备用钥匙"));

	ANightSchoolProp* Shelf = Prop(PropId::RulesShelf, Upstairs(RulesPassageX, ShelfY, 153.f),
		FVector(100.f, 22.f, 113.f), Wood, TEXT(""), FVector(196.f, 0.f, 0.f));
	if (Shelf)
	{
		auto ShelfPiece = [&](float X, float Y, float Z, const FVector& Size, const FLinearColor& Color)
		{
			if (UStaticMeshComponent* Piece = AddBox(Upstairs(RulesPassageX + X, Y, Z), Size, Color, true, false, WornTimber))
			{
				Piece->AttachToComponent(Shelf->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
			}
		};
		ShelfPiece(0.f, 763.f, 153.f, FVector(190.f, 8.f, 220.f), Wood * .72f);
		for (float Edge : {-96.f, 96.f})
		{
			ShelfPiece(Edge, ShelfY, 153.f, FVector(9.f, 44.f, 226.f), Wood);
		}
		for (float Z : {45.f, 96.f, 120.f, 166.f, 211.f, 262.f})
		{
			ShelfPiece(0.f, 742.f, Z, FVector(196.f, 46.f, 6.f), Wood);
		}
		// Decorative spines fill the upper bays, above the five interactive return slots.
		const FLinearColor BookColors[] =
		{
			FLinearColor(.23f, .21f, .15f), FLinearColor(.10f, .14f, .16f),
			FLinearColor(.25f, .18f, .14f), FLinearColor(.13f, .19f, .14f)
		};
		for (float Z : {169.f, 214.f})
		{
			for (int32 Index = 0; Index < 17; ++Index)
			{
				if (Index == 5 || Index == 12 || (Z > 200.f && Index >= 7 && Index <= 10))
				{
					continue;
				}
				const float Height = 20.f + 3.f * (Index % 4);
				const FVector At = Upstairs(RulesPassageX - 83.f + Index * 10.4f, 742.f, Z + Height * .5f);
				if (UStaticMeshComponent* Book = AddBox(At, FVector(5.f + (Index % 3), 26.f, Height),
					BookColors[Index % UE_ARRAY_COUNT(BookColors)], true, false))
				{
					Book->AttachToComponent(Shelf->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
				}
			}
		}
		const TCHAR* Spines[] = {
			TEXT("宿舍管理\n规定\n（旧版）"), TEXT("夜间\n值日手册"), TEXT("高三理科\n成绩汇总"),
			TEXT("未完成\n的试卷"), TEXT("致母亲\n的信")
		};
		const FLinearColor Covers[] = {
			FLinearColor(.24f, .35f, .26f), FLinearColor(.32f, .15f, .11f), FLinearColor(.13f, .24f, .40f),
			FLinearColor(.45f, .38f, .23f), FLinearColor(.36f, .23f, .31f)
		};
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(BookTitles); ++Index)
		{
			const FVector At = Upstairs(ShelfSlotX(InitialBookSlots[Index]), 716.f, 142.f);
			ANightSchoolProp* Book = Prop(PropId::RulesBook, At, FVector(13.f, 8.f, 17.f), Covers[Index], BookTitles[Index]);
			RulesBooks.Add(Book);
			if (!Book)
			{
				continue;
			}
			Book->AttachToActor(Shelf, FAttachmentTransformRules::KeepWorldTransform);
			Print(At + FVector(0.f, -8.5f, 0.f), -90.f, Spines[Index], 24.f, 30.f, 3.65f, Chalk, Book->GetRootComponent());
		}
		Print(Upstairs(RulesPassageX, 717.f, 223.f), -90.f, TEXT("归还栏 · 从左到右"), 158.f, 22.f, 8.f, Chalk, Shelf->GetRootComponent());
	}
	Prop(PropId::RulesPush, Upstairs(-638.f, 708.f, 110.f), FVector(7.f, 5.f, 9.f), Iron, TEXT("推动书架"));
	Prop(PropId::RulesReset, Upstairs(-842.f, 709.f, 109.f), FVector(9.f, 4.f, 5.f), Iron, TEXT("清空归还栏"));

	auto Clue = [&](const FVector& At, const FVector& Extent, const TCHAR* Id, const TCHAR* Title, const FLinearColor& Color)
	{
		if (ANightSchoolProp* Note = Prop(PropId::RulesClue, At, Extent, Color, Title))
		{
			Note->SetMarker(FName(Id));
		}
	};
	Clue(Upstairs(-835.f, 423.f, 110.f), FVector(12.f, 9.f, 2.f), TEXT("ReadingScrap"), TEXT("读阅览桌上的残页"), Paper);
	Clue(Upstairs(-1010.f, 585.f, 181.f), FVector(3.f, 19.f, 23.f), TEXT("DutyPoster"), TEXT("辨认旧值日表上的标注"), Paper * .65f);
	Print(Upstairs(-1006.f, 585.f, 208.f), 0.f, TEXT("旧值日表"), 53.f, 21.f, 8.f, Chalk);
	Clue(Upstairs(-457.f, 456.f, 173.f), FVector(9.f, 12.f, 12.f), TEXT("RedAnnotation"), TEXT("翻看《楼务记事》里的红批注"),
		FLinearColor(.29f, .12f, .10f));
	AddLantern(-750.f, 642.f, 218.f, 14.f, false, false, 2);
	AddWorktable(Upstairs(-979.f, 664.f, 88.f), 58.f, 47.f, Wood);
	if (ANightSchoolProp* Pad = Prop(PropId::InkPad, Upstairs(-979.f, 664.f, 92.f), FVector(10.f, 9.f, 4.f),
		FLinearColor(.42f, .06f, .05f), TEXT("在旧阅览室存档")))
	{
		Pad->SetMarker(TEXT("旧阅览室"));
	}

	AddBox(Upstairs(-740.f, 1286.f, 153.f), FVector(130.f, 13.f, 185.f), Wood, true, true);
	Prop(PropId::RulesNotice, Upstairs(-740.f, 1277.f, 169.f), FVector(58.f, 3.f, 48.f), Paper * .75f, TEXT("阅读宿舍夜间行为守则"));
	Print(Upstairs(-740.f, 1272.f, 208.f), -90.f, TEXT("宿舍夜间行为守则"), 104.f, 18.f, 8.5f, FColor(47, 48, 43));
	Print(Upstairs(-740.f, 1272.f, 188.f), -90.f, TEXT("高三理科实验班"), 93.f, 14.f, 6.8f, FColor(52, 53, 46));
	for (float Z : {168.f, 153.f, 138.f})
	{
		AddBox(Upstairs(-740.f, 1273.f, Z), FVector(89.f, 2.f, 1.5f), Iron, false, false);
	}
	AddLantern(-741.f, 1190.f, 224.f, 10.f, false, true, 2);

	// Bedside fixture, blackout position, and the two stations along the rear wall.
	AddBox(Upstairs(-982.f, 1363.f, 58.f), FVector(92.f, 179.f, 35.f), Iron, true, true);
	AddBox(Upstairs(-982.f, 1363.f, 83.f), FVector(85.f, 168.f, 17.f), FLinearColor(.22f, .29f, .26f), true, false);
	AddBox(Upstairs(-982.f, 1419.f, 94.f), FVector(67.f, 34.f, 8.f), Paper * .8f, true, false);
	AddBox(Upstairs(-982.f, 1328.f, 96.f), FVector(84.f, 102.f, 10.f), FLinearColor(.14f, .19f, .23f), true, false);
	AddWorktable(Upstairs(-993.f, 1240.f, 85.f), 61.f, 44.f, Wood);
	Prop(PropId::RulesLamp, Upstairs(-993.f, 1240.f, 99.f), FVector(12.f, 10.f, 12.f), Iron, TEXT("打开床头小夜灯"));
	AddBox(Upstairs(-993.f, 1240.f, 113.f), FVector(25.f, 19.f, 7.f), Paper, true, false);

	AddBox(Upstairs(-426.f, 1450.f, 42.f), FVector(92.f, 83.f, 3.5f), FLinearColor(.37f, .36f, .28f), false, false);
	AddBox(Upstairs(-383.f, 1450.f, 155.f), FVector(5.f, 72.f, 66.f), Iron, true, false);
	Print(Upstairs(-387.f, 1450.f, 150.f), 180.f, TEXT("面向此墙"), 67.f, 28.f, 9.f, Chalk);
	AddBox(Upstairs(-397.f, 1450.f, 264.f), FVector(39.f, 16.f, 12.f), Iron, true, false);
	AddBox(Upstairs(-402.f, 1450.f, 256.f), FVector(30.f, 8.f, 3.f), Paper, false, false);

	AddBox(Upstairs(-740.f, 1751.f, 177.f), FVector(152.f, 15.f, 169.f), Iron, true, true);
	Prop(PropId::RulesMirror, Upstairs(-740.f, 1740.f, 177.f), FVector(70.f, 4.f, 76.f),
		FLinearColor(.22f, .31f, .32f), TEXT("观察镜子里的倒影"));
	AddBox(Upstairs(-740.f, 1735.f, 144.f), FVector(47.f, 3.f, 40.f), Iron * .35f, true, false);
	AddSphere(Upstairs(-740.f, 1733.f, 183.f), 17.f, Iron * .36f, false);
	for (float X : {-746.f, -734.f})
	{
		RulesMirrorEyes.Add(AddBox(Upstairs(X, 1717.f, 185.f), FVector(4.2f, 2.f, 2.2f),
			FLinearColor(.42f, .32f, .24f), false, false, CampusTube));
	}

	AddWorktable(Upstairs(-438.f, 1648.f, 91.f), 75.f, 59.f, Wood);
	AddBox(Upstairs(-490.f, 1631.f, 63.2f), FVector(34.f, 33.f, 4.6f), Wood, true, true, WornTimber, SchoolSeat);
	if (UStaticMeshComponent* Back = AddBox(Upstairs(-504.f, 1631.f, 93.f),
		FVector(33.f, 8.f, 24.f), Wood, true, true, WornTimber, SchoolBackrest))
	{
		Back->SetWorldRotation(FRotator(0.f, 90.f, 0.f));
	}
	for (float Y : {1619.f, 1644.f})
	{
		for (float X : {-503.f, -477.f})
		{
			AddBox(Upstairs(X, Y, 50.f), FVector(5.f, 5.f, 22.f), Iron, true, false);
		}
	}
	Prop(PropId::RulesCup, Upstairs(-442.f, 1648.f, 102.f), FVector(8.f, 8.f, 9.f),
		FLinearColor(.38f, .34f, .23f), TEXT("拿走空座位上的水杯"));
	Print(Upstairs(-384.f, 1648.f, 134.f), 180.f, TEXT("空座位"), 57.f, 24.f, 8.f, Chalk);

	AddWorktable(Upstairs(-966.f, 1597.f, 95.f), 106.f, 84.f, Wood);
	Prop(PropId::RulesLedger, Upstairs(-969.f, 1588.f, 101.f), FVector(19.f, 13.f, 3.f), Paper, TEXT("在宿管记录本上登记"));
	Print(Upstairs(-1025.f, 1588.f, 158.f), 0.f, TEXT("宿管登记"), 78.f, 28.f, 9.f, Chalk);
	// The caller-ID rule refers to the dorm's public landline.
	AddBox(Upstairs(-992.f, 1568.f, 103.f), FVector(27.f, 15.f, 10.f), Iron, true, false);
	AddBox(Upstairs(-992.f, 1565.f, 110.f), FVector(24.f, 5.f, 4.f), Wood, true, false);
	AddBox(Upstairs(-991.f, 1571.f, 109.5f), FVector(11.f, 5.f, 1.6f), Iron * .55f, false, false);
	ANightSchoolProp* Reward = Prop(PropId::RulesReward, Upstairs(-949.f, 1623.f, 102.f), FVector(15.f, 10.f, 6.f),
		FLinearColor(.29f, .31f, .22f), TEXT("领取三节手电筒电池"));
	if (Reward)
	{
		for (float X : {-957.f, -949.f, -941.f})
		{
			if (UStaticMeshComponent* Cell = AddBox(Upstairs(X, 1623.f, 109.f), FVector(5.f, 14.f, 5.f), Paper, false, false))
			{
				Cell->AttachToComponent(Reward->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
			}
		}
	}
	if (ANightSchoolProp* Pad = Prop(PropId::InkPad, Upstairs(-987.f, 1617.f, 100.f), FVector(10.f, 9.f, 3.f),
		FLinearColor(.42f, .06f, .05f), TEXT("在守则房存档")))
	{
		Pad->SetMarker(TEXT("夜间宿舍"));
	}

	auto Light = [this](const FVector& At, FLinearColor Color, float Intensity, float Radius)
	{
		UPointLightComponent* Component = NewObject<UPointLightComponent>(this);
		Component->SetupAttachment(GetRootComponent());
		Component->SetMobility(EComponentMobility::Movable);
		Component->bUseInverseSquaredFalloff = false;
		Component->SetLightColor(Color);
		Component->SetIntensity(Intensity);
		Component->SetAttenuationRadius(Radius);
		Component->SetCastShadows(true);
		Component->RegisterComponent();
		Component->SetWorldLocation(At);
		return Component;
	};
	RulesBedLight = Light(Upstairs(-984.f, 1260.f, 135.f), FLinearColor(.65f, .72f, .64f), 6.4f, 385.f);
	RulesEmergencyLight = Light(Upstairs(-432.f, 1450.f, 249.f), FLinearColor(.58f, .76f, .84f), 7.f, 610.f);
	RulesEntryLight = Light(Upstairs(-741.f, 1190.f, 224.f), FLinearColor(.66f, .78f, .81f), 4.5f, 455.f);
	RefreshRulesQuest();
}

void ANightSchoolDirector::PlayRulesShelfSound(bool bUnlocked, const FVector& Location) const
{
	const TCHAR* Path = bUnlocked ? TEXT("/Game/NightSchool/Campus/Audio/SW_VentKnock.SW_VentKnock")
		: TEXT("/Game/NightSchool/Campus/Audio/SW_DistantDesk.SW_DistantDesk");
	if (USoundBase* Cue = LoadObject<USoundBase>(nullptr, Path))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Cue, Location, bUnlocked ? .68f : .88f, bUnlocked ? 1.18f : .68f);
	}
}

void ANightSchoolDirector::RefreshRulesQuest()
{
	ANightSchoolProp* Shelf = FindProp(PropId::RulesShelf);
	if (Shelf)
	{
		if (Rules.bShelfMoved)
		{
			Shelf->OpenDoor();
		}
		else
		{
			Shelf->CloseDoor();
		}
		for (int32 Index = 0; Index < RulesBooks.Num(); ++Index)
		{
			ANightSchoolProp* Book = RulesBooks[Index];
			if (!Book)
			{
				continue;
			}
			const int32 Slot = Rules.Books.Find(Index);
			const bool bPlaced = Slot != INDEX_NONE;
			const float BookX = ShelfSlotX(bPlaced ? Slot : InitialBookSlots[Index]);
			Book->SetActorRelativeLocation(FVector(BookX - RulesPassageX, 716.f - ShelfY, bPlaced ? 184.f - 153.f : 142.f - 153.f));
			Book->SetActorEnableCollision(!Rules.bShelfMoved);
			Book->SetPrompt(FText::FromString(FString::Printf(TEXT("%s《%s》"),
				bPlaced ? TEXT("取回") : TEXT("摆放"), BookTitles[Index])));
		}
	}
	for (PropId Id : {PropId::RulesPush, PropId::RulesReset})
	{
		if (ANightSchoolProp* Control = FindProp(Id))
		{
			Control->SetAvailable(!Rules.bShelfMoved);
		}
	}
	if (ANightSchoolProp* Key = FindProp(PropId::RulesKey))
	{
		Key->SetAvailable(!Rules.bKeyPicked);
	}
	if (ANightSchoolProp* Door = FindProp(PropId::RulesDoor))
	{
		if (Rules.bDoorUnlocked && (Rules.Stage == Stage::Outside || Rules.Stage >= Stage::Leave))
		{
			Door->OpenDoor();
		}
		else
		{
			Door->CloseDoor();
			Door->SetPrompt(FText::FromString(Rules.bDoorUnlocked ? TEXT("门已从里面锁住") : TEXT("用宿舍备用钥匙开门")));
		}
	}
	if (ANightSchoolProp* Cup = FindProp(PropId::RulesCup))
	{
		const bool bReturned = Rules.Stage >= Stage::CollectReward;
		const bool bOnSeat = Rules.Stage == Stage::TakeCup;
		Cup->SetActorLocation(bReturned ? Upstairs(-930.f, 1588.f, 105.f) : Upstairs(-442.f, 1648.f, 102.f));
		Cup->SetAvailable(bOnSeat || bReturned);
		Cup->SetActorEnableCollision(bOnSeat);
	}
	if (ANightSchoolProp* Reward = FindProp(PropId::RulesReward))
	{
		Reward->SetAvailable(Rules.Stage == Stage::CollectReward);
	}
	RulesBedLight->SetVisibility(Rules.Stage >= Stage::WalkToAisle && Rules.Stage != Stage::TurnAway);
	RulesEmergencyLight->SetVisibility(Rules.Stage != Stage::FaceWall && Rules.Stage != Stage::TurnAway);
	RulesEntryLight->SetVisibility(Rules.Stage != Stage::TurnAway);
	for (UStaticMeshComponent* Eyes : RulesMirrorEyes)
	{
		if (Eyes)
		{
			Eyes->SetVisibility(Rules.Stage == Stage::InspectMirror);
		}
	}
}

bool ANightSchoolDirector::HandleRulesProp(ANightSchoolProp& Prop)
{
	switch (Prop.GetPropId())
	{
	case PropId::RulesKey:
		if (!Rules.bKeyPicked)
		{
			Rules.bKeyPicked = true;
			RefreshRulesQuest();
			ShowStatus(TEXT("已放入背包 · 宿舍备用钥匙。钥匙背面刻着「旧阅览」。"), 4.f);
		}
		return true;
	case PropId::RulesClue:
		if (Prop.GetMarker() == TEXT("ReadingScrap"))
		{
			ShowNote(TEXT("阅览桌上的残页"), TEXT("按值日表从左往右归还。规则在前，成绩在后。信一直压在归还栏的最后一格。"), ENightIllustration::ReadingRoom);
		}
		else if (Prop.GetMarker() == TEXT("DutyPoster"))
		{
			ShowNote(TEXT("旧值日表"), TEXT("开头两格原先写着「管理」和「值日」。成绩册紧挨着值日手册，笔迹被擦过一次。"));
		}
		else
		{
			ShowNote(TEXT("《楼务记事》的红批注"), TEXT("成绩出来后才交试卷。没有写完的那张放在成绩册和家书之间。"));
		}
		return true;
	case PropId::RulesBook:
	{
		const int32 Index = RulesBooks.IndexOfByKey(&Prop);
		if (Rules.bShelfMoved || !RulesBooks.IsValidIndex(Index))
		{
			return true;
		}
		if (Rules.Books.RemoveSingle(Index) > 0)
		{
			ShowStatus(FString::Printf(TEXT("已取回《%s》。"), BookTitles[Index]), 2.f);
		}
		else
		{
			const int32 Position = Rules.Books.Add(Index) + 1;
			const bool bCorrect = AreBooksOrdered(Rules.Books);
			if (bCorrect)
			{
				PlayRulesShelfSound(true, Prop.GetActorLocation());
				ShowStatus(TEXT("书架里传来一声咔哒。现在可以推动书架。"), 3.4f);
			}
			else
			{
				ShowStatus(FString::Printf(TEXT("归还栏第 %d 格 · 《%s》"), Position, BookTitles[Index]), 2.4f);
			}
		}
		RefreshRulesQuest();
		return true;
	}
	case PropId::RulesReset:
		Rules.Books.Reset();
		RefreshRulesQuest();
		ShowStatus(TEXT("五本书回到了原位。"), 2.4f);
		return true;
	case PropId::RulesPush:
		if (!Rules.bShelfMoved && AreBooksOrdered(Rules.Books))
		{
			Rules.bShelfMoved = true;
			PlayRulesShelfSound(false, Prop.GetActorLocation());
			RefreshRulesQuest();
			const TCHAR* DustPath = TEXT("/Game/Variant_Horror/Blueprints/Light/Assets/NS_DustMote.NS_DustMote");
			if (UNiagaraSystem* Dust = LoadObject<UNiagaraSystem>(nullptr, DustPath))
			{
				if (UNiagaraComponent* Cloud = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Dust,
					Upstairs(RulesPassageX, ReadingBackWallY, 88.f)))
				{
					FTimerHandle FadeHandle;
					GetWorld()->GetTimerManager().SetTimer(FadeHandle,
						FTimerDelegate::CreateUObject(Cloud, &UNiagaraComponent::Deactivate), 2.f, false);
				}
			}
			ShowStatus(TEXT("书架滑开了。灰尘后面是一条暗道。"), 3.5f);
		}
		else if (!Rules.bShelfMoved)
		{
			PlayRulesShelfSound(false, Prop.GetActorLocation());
			ShowStatus(TEXT("书架只响了一声，纹丝不动。可以重新排列五本书。"), 3.2f);
		}
		return true;
	case PropId::RulesDoor:
		if (Rules.bDoorUnlocked)
		{
			ShowStatus(TEXT("门从里面锁住了。完成守则验证才能出去。"), 3.f);
		}
		else if (!Rules.bShelfMoved || !Rules.bKeyPicked)
		{
			ShowStatus(TEXT("需要宿舍备用钥匙。钥匙可能留在小卖部的后仓。"), 3.5f);
		}
		else if (IsPuzzleActive())
		{
			ShowStatus(TEXT("先结束正在进行的限时解谜。"), 3.f);
		}
		else
		{
			Rules.bDoorUnlocked = true;
			RefreshRulesQuest();
			ShowStatus(TEXT("钥匙转动了。门后亮着一盏小灯。"), 3.f);
		}
		return true;
	case PropId::RulesNotice:
		if (Rules.Stage == Stage::ReadNotice)
		{
			Rules.Stage = Stage::LightBedside;
		}
		ShowNote(TEXT("高三理科实验班 · 宿舍夜间行为守则"), NoticeText);
		return true;
	case PropId::RulesLamp:
		if (Rules.Stage == Stage::LightBedside)
		{
			Rules.Stage = Stage::WalkToAisle;
			RefreshRulesQuest();
			ShowStatus(TEXT("小夜灯亮了。沿右侧过道走向应急灯。"), 4.f);
		}
		else
		{
			ShowStatus(Rules.Stage == Stage::ReadNotice ? TEXT("先读进门正对面的守则。") : TEXT("继续遵守当前的规则。"), 3.f);
		}
		return true;
	case PropId::RulesMirror:
		if (Rules.Stage == Stage::InspectMirror)
		{
			Rules.Stage = Stage::TurnAway;
			Rules.HoldSeconds = 0.f;
			RefreshRulesQuest();
			PlayRulesShelfSound(true, Prop.GetActorLocation());
			ShowStatus(TEXT("倒影眨了眼。关闭手电，背对镜子站立三十秒。"), 5.f);
		}
		else
		{
			ShowStatus(TEXT("玻璃上没有留下可触碰的东西。"), 2.5f);
		}
		return true;
	case PropId::RulesCup:
		if (Rules.Stage == Stage::TakeCup)
		{
			Rules.Stage = Stage::ReturnCup;
			RefreshRulesQuest();
			ShowStatus(TEXT("拿到了水杯。放到宿管桌上，登记「已处理」。"), 4.f);
		}
		else
		{
			ShowStatus(TEXT("椅子是空的。先完成前面的守则。"), 2.8f);
		}
		return true;
	case PropId::RulesLedger:
		if (Rules.Stage == Stage::ReturnCup)
		{
			Rules.Stage = Stage::CollectReward;
			RefreshRulesQuest();
			ShowStatus(TEXT("水杯已归还。登记簿写下了「已处理」。桌上多出一盒电池。"), 4.2f);
		}
		else
		{
			ShowStatus(TEXT("登记簿留着一行空位，等空座位上的东西送回来。"), 3.f);
		}
		return true;
	case PropId::RulesReward:
		if (Rules.Stage == Stage::CollectReward)
		{
			Rules.Batteries += 3;
			Rules.Stage = Stage::Leave;
			RefreshRulesQuest();
			RequestAutoCheckpoint(TEXT("NightDormReward"), TEXT("夜间宿舍 · 已领电池"));
			ShowStatus(TEXT("三节手电筒电池已放入背包。出口解锁，沿暗道返回。"), 5.f);
		}
		return true;
	default:
		return false;
	}
}

bool ANightSchoolDirector::IsInsideRulesQuest() const
{
	return Rules.Stage >= Stage::ReadNotice && Rules.Stage <= Stage::Leave;
}

int32 ANightSchoolDirector::GetRulesHoldSeconds() const
{
	if (Rules.Stage == Stage::FaceWall || Rules.Stage == Stage::TurnAway)
	{
		const float Duration = Rules.Stage == Stage::FaceWall ? WallHold : MirrorHold;
		return FMath::CeilToInt(FMath::Max(0.f, Duration - Rules.HoldSeconds));
	}
	return INDEX_NONE;
}

void ANightSchoolDirector::TickRulesQuest(float DeltaSeconds)
{
	ANightSchoolCharacter* Current = Player();
	if (!Current || bNoteOpen || bPreviewing || IsEnding() || !Rules.bDoorUnlocked || Rules.Stage == Stage::Complete)
	{
		return;
	}
	const FVector Loc = Current->GetActorLocation();
	const bool bInRoom = Loc.Z >= Upstairs(0.f, 0.f, 40.f).Z && Loc.Z < Upstairs(0.f, 0.f, 300.f).Z
		&& Loc.X > RoomWest && Loc.X < RoomEast && Loc.Y > RulesDoorY + 57.f && Loc.Y < RoomBack;
	if (Rules.Stage == Stage::Leave && Loc.Y < ReadingBackWallY - 48.f)
	{
		Rules.Stage = Stage::Complete;
		ShowStatus(TEXT("回到了旧阅览室。夜间守则支线已完成。"), 4.f);
		return;
	}
	if (!bInRoom)
	{
		return;
	}
	if (Rules.Stage == Stage::Outside)
	{
		Rules.Stage = Stage::ReadNotice;
		RefreshRulesQuest();
		RequestAutoCheckpoint(TEXT("NightDormEntered"), TEXT("进入夜间宿舍"));
		PlayRulesShelfSound(true, Upstairs(RulesPassageX, RulesDoorY, 145.f));
		ShowStatus(TEXT("门在身后锁上了。先读正前方的守则告示。"), 4.f);
		return;
	}
	if (Rules.Stage == Stage::WalkToAisle && Loc.Y > 1390.f && Loc.X > -580.f)
	{
		Rules.Stage = Stage::FaceWall;
		Rules.HoldSeconds = 0.f;
		RefreshRulesQuest();
		PlayRulesShelfSound(false, Upstairs(-400.f, 1450.f, 256.f));
		ShowStatus(TEXT("应急灯灭了。蹲下，面向贴有提示的东墙。"), 4.3f);
		return;
	}
	if (Rules.Stage != Stage::FaceWall && Rules.Stage != Stage::TurnAway)
	{
		return;
	}
	FVector Eye;
	FRotator View;
	Current->GetActorEyesViewPoint(Eye, View);
	const FVector Forward = View.Vector().GetSafeNormal2D();
	const bool bWall = Rules.Stage == Stage::FaceWall;
	const FVector Mirror = Upstairs(-740.f, 1740.f, 177.f);
	const bool bCorrect = bWall
		? Current->IsCrouched() && Loc.X > -570.f && FMath::Abs(Loc.Y - 1450.f) < 120.f && Forward.X > .65f
		: !Current->IsFlashlightOn() && !Current->IsCrouched() && Current->GetVelocity().SizeSquared2D() < FMath::Square(12.f)
			&& FVector::DotProduct(Forward, (Mirror - Loc).GetSafeNormal2D()) < -.55f;
	Rules.HoldSeconds = bCorrect ? Rules.HoldSeconds + DeltaSeconds : 0.f;
	if (Rules.HoldSeconds >= (bWall ? WallHold : MirrorHold))
	{
		Rules.Stage = bWall ? Stage::InspectMirror : Stage::TakeCup;
		Rules.HoldSeconds = 0.f;
		RefreshRulesQuest();
		ShowStatus(bWall ? TEXT("应急灯重新亮了。去看后墙的镜子。")
			: TEXT("倒影没有再动。去检查空座位，把水杯送回宿管桌。"), 4.4f);
	}
}

bool ANightSchoolDirector::UseRulesBattery()
{
	ANightSchoolCharacter* Current = Player();
	if (Rules.Batteries <= 0 || !Current || Current->GetBattery() >= 99.9f)
	{
		return false;
	}
	--Rules.Batteries;
	Current->RefillBattery(BatteryCharge);
	ShowStatus(TEXT("已安装一节电池。"), 2.8f);
	return true;
}

void ANightSchoolDirector::AddRulesJournal(TArray<FNightSchoolJournalEntry>& Entries) const
{
	if (!Rules.bKeyPicked || Rules.Stage == Stage::Complete)
	{
		return;
	}
	FNightSchoolJournalEntry& Entry = Entries.AddDefaulted_GetRef();
	Entry.Id = TEXT("DormRules");
	Entry.Title = TEXT("熄灯以后");
	Entry.Summary = TEXT("宿舍备用钥匙背面刻着「旧阅览」。");
	FNightSchoolJournalStep& Step = Entry.Steps.AddDefaulted_GetRef();
	Step.Place = IsInsideRulesQuest() ? TEXT("夜间宿舍") : TEXT("三楼旧阅览室");
	auto Objective = [&](const TCHAR* Id, const TCHAR* Title, const TCHAR* Hint, const FVector& Goal)
	{
		Step.Id = FName(Id);
		Step.Title = Title;
		Step.Hint = Hint;
		Step.Destination = Goal;
	};
	switch (Rules.Stage)
	{
	case Stage::Outside:
		if (!bReadOpen)
		{
			Objective(TEXT("ReachReadingRoom"), TEXT("打开旧阅览室"), TEXT("沿旧阅览室的原有线索解开车棚三环。"),
				W(3180.f, 450.f, 100.f));
			Step.Place = TEXT("一楼车棚");
		}
		else if (!Rules.bShelfMoved)
		{
			Objective(TEXT("ArrangeBooks"), TEXT("摆好书架上的五本书"), TEXT("查看桌上残页、墙上值日表和《楼务记事》。按从左到右的顺序摆好，再推动书架。"),
				Upstairs(RulesPassageX, 715.f, 160.f));
		}
		else
		{
			Objective(TEXT("UnlockRulesRoom"), TEXT("沿暗道打开宿舍门"), TEXT("使用后仓找到的宿舍备用钥匙。"),
				Upstairs(RulesPassageX, RulesDoorY, 145.f));
		}
		break;
	case Stage::ReadNotice:
		Objective(TEXT("ReadRules"), TEXT("阅读夜间行为守则"), TEXT("守则贴在进门正对面的告示板上。"), Upstairs(-740.f, 1275.f, 169.f));
		break;
	case Stage::LightBedside:
		Objective(TEXT("BedsideLamp"), TEXT("打开床头小夜灯"), TEXT("先点亮左侧床头，再离开床位。"), Upstairs(-993.f, 1240.f, 107.f));
		break;
	case Stage::WalkToAisle:
		Objective(TEXT("EmergencyAisle"), TEXT("走向右侧应急灯"), TEXT("绕过告示板，到右侧划线的过道。"), Upstairs(-426.f, 1450.f, 110.f));
		break;
	case Stage::FaceWall:
		Objective(TEXT("CrouchAndFaceWall"), TEXT("蹲下并面向东墙"), TEXT("在划线处按 Ctrl 蹲下，面向「面向此墙」，等应急灯复亮。"), Upstairs(-390.f, 1450.f, 135.f));
		break;
	case Stage::InspectMirror:
		Objective(TEXT("InspectDormMirror"), TEXT("观察墙上的镜子"), TEXT("到后墙，观察倒影。"), Upstairs(-740.f, 1740.f, 177.f));
		break;
	case Stage::TurnAway:
		Objective(TEXT("StandAwayFromMirror"), TEXT("关手电，背对镜子站 30 秒"), TEXT("按 F 关闭手电，站稳并背对后墙的镜子。转回去或移动会重新计时。"), Upstairs(-740.f, 1570.f, 130.f));
		break;
	case Stage::TakeCup:
		Objective(TEXT("CollectEmptySeatCup"), TEXT("取走空座位上的水杯"), TEXT("空座位在房间右后方。"), Upstairs(-442.f, 1648.f, 102.f));
		break;
	case Stage::ReturnCup:
		Objective(TEXT("RecordReturnedCup"), TEXT("归还水杯并登记"), TEXT("到左侧宿管桌前，在记事簿上登记「已处理」。"), Upstairs(-969.f, 1588.f, 101.f));
		break;
	case Stage::CollectReward:
		Objective(TEXT("TakeRulesReward"), TEXT("领取三节手电筒电池"), TEXT("电池已出现在登记簿旁边。"), Upstairs(-949.f, 1623.f, 102.f));
		break;
	case Stage::Leave:
		Objective(TEXT("ReturnToReadingRoom"), TEXT("沿暗道返回旧阅览室"), TEXT("原门已经解锁。穿过门，沿暗道返回。"), Upstairs(RulesPassageX, RulesDoorY - 90.f, 130.f));
		break;
	default:
		break;
	}
}
