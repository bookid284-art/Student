#include "NightSchool/NightSchoolDirector.h"

#include "Components/WidgetComponent.h"
#include "Components/StaticMeshComponent.h"
#include "NightSchool/NightSchoolArt.h"
#include "NightSchool/NightSchoolCharacter.h"
#include "NightSchool/NightSchoolLayout.h"
#include "NightSchool/NightSchoolProp.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	using P = ENightPropId;
	using Phase = ENightAnnexPhase;
	using namespace NightSchool;

	constexpr float StudyWest = -200.f;
	constexpr float StudyEast = 730.f;
	constexpr float StudySouth = 42.f;
	constexpr float StudyNorth = 550.f;
	constexpr float WashWest = -106.f;
	constexpr float WashEast = 540.f;
	constexpr float WashSouth = 810.f;
	constexpr float WashNorth = 1270.f;
	constexpr float WashTurnSouth = 895.f;
	constexpr float WashTurnNorth = 1065.f;

	FVector OnThird(float X, float Y, float Z) { return AtFloor(X, Y, Z, 2); }

	bool InTrial(Phase Value) { return Value >= Phase::ReadRules && Value <= Phase::Return; }

	const TCHAR* StudyRules = TEXT(
		"（年级组修订版 · 严禁外传）\n\n"
		"1. 晚自习必须准时开始。若你到达时，教室里已经坐满了人，请不要询问「还有没有空位」。本班没有空位。\n\n"
		"2. 座位表以当天张贴的版本为准。若你发现自己的名字同时出现在两个座位上，请选择靠窗的那个。另一个座位上的「你」不需要被打扰。\n\n"
		"3. 夜间不得中途离开座位。若你必须离开，请先把桌上的试卷反扣，并在离开前轻声说一句「我去一下」。不要等任何人回答。\n\n"
		"4. 若你在解题时听到有人用你的声音提问，请立即停止书写，闭上眼睛数到三十。数完后若提问声还在，说明提问的不是你。\n\n"
		"5. 草稿纸用完可以再取。但若你取到的草稿纸背面已经写满了你的字迹，且日期是明天，请立刻将其撕碎并吞下至少一张。\n\n"
		"6. 晚自习结束的铃声响起后，必须在三分钟内离开教室。若铃声响过之后你仍看到有人坐在原位继续写卷子，请不要叫他，也不要关灯。直接离开。\n\n"
		"7. 本守则的最终解释权不属于任何人。包括你。");

	const TCHAR* WashRules = TEXT(
		"（宿管会颁布 · 全体住宿生必须遵守）\n\n"
		"1. 晚上十点后，公共卫生间只开放靠内侧的两间隔间。若你看到第三间隔间的灯亮着，请不要靠近，也不要敲门。\n\n"
		"2. 洗漱时必须面对镜子。若你在镜子里看到自己的背影，请立刻关掉水龙头，保持原姿势不动，直到背影自行消失。\n\n"
		"3. 水龙头关闭后若仍有水流声，说明有人比你更需要用水。请把位置让出来，并在出门前把地垫摆正。\n\n"
		"4. 禁止在卫生间内说话。若有人从隔间里用你的名字叫你，请回答「我在外面」。不要问「你是谁」。\n\n"
		"5. 垃圾必须分类。若你在丢弃的试卷残页上看到自己的名字被红笔圈出，且旁边写着「已处理」，请把那张纸重新折好，放回自己的口袋，第二天再交。\n\n"
		"6. 离开卫生间前，请确认自己的影子还在。如果灯下没有影子，请回到刚才使用的隔间，关上门，等待有人从外面把门打开。\n\n"
		"7. 本规定生效期间，宿管不会进入公共卫生间。任何自称宿管的人，都不是。");
}

void ANightSchoolDirector::AddWorldText(const FVector& Location, float Yaw, const TCHAR* Text, FVector2D Size, float FontCm, FColor Color)
{
	constexpr float Scale = 8.f;
	UWidgetComponent* Label = NewObject<UWidgetComponent>(this);
	Label->SetupAttachment(GetRootComponent());
	Label->SetWidgetSpace(EWidgetSpace::World);
	Label->SetBlendMode(EWidgetBlendMode::Transparent);
	Label->SetDrawSize(Size * Scale);
	Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Label->SetCastShadow(false);
	Label->SetManuallyRedraw(true);
	Label->SetSlateWidget(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[SNew(STextBlock).Text(FText::FromString(Text)).Font(NightSchoolArt::FontInfo(FontCm * Scale))
			.ColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(Color)))]);
	Label->RegisterComponent();
	Label->SetWorldScale3D(FVector(1.f / Scale));
	Label->SetWorldLocationAndRotation(Location, FRotator(0.f, Yaw, 0.f));
	Label->RequestRenderUpdate();
}

void ANightSchoolDirector::BuildAnnexRulesRooms()
{
	const FLinearColor Plaster(.15f, .17f, .165f);
	const FLinearColor Tile(.29f, .35f, .36f);
	const FLinearColor Timber(.15f, .09f, .055f);
	const FLinearColor Iron(.07f, .10f, .105f);
	const FLinearColor Paper(.52f, .49f, .37f);
	const FColor Chalk(200, 219, 215);
	auto Box = [&](float X, float Y, float Z, FVector Size, const FLinearColor& Color, bool bSolid = false)
	{
		return AddBox(OnThird(X, Y, Z), Size, Color, true, bSolid);
	};
	auto Deck = [&](float X0, float X1, float Y0, float Y1)
	{
		const FVector Size(X1 - X0, Y1 - Y0, 18.f);
		AddBox(OnThird((X0 + X1) * .5f, (Y0 + Y1) * .5f, 31.f), Size, Tile, true, true, WornTerrazzo);
		Box((X0 + X1) * .5f, (Y0 + Y1) * .5f, 306.f, Size, Iron, true);
	};
	auto XWall = [&](float X, float Y0, float Y1)
	{
		AddBox(OnThird(X, (Y0 + Y1) * .5f, 170.f), FVector(22.f, Y1 - Y0 + 8.f, 262.f),
			Plaster, true, true, DampPlaster);
	};
	auto YWall = [&](float Y, float X0, float X1)
	{
		AddBox(OnThird((X0 + X1) * .5f, Y, 170.f), FVector(X1 - X0 + 8.f, 22.f, 262.f),
			Plaster, true, true, DampPlaster);
	};
	auto Prop = [&](P Id, float X, float Y, float Z, const FVector& Ext, const FLinearColor& Color,
		const TCHAR* Prompt, const FVector& Slide = FVector::ZeroVector)
	{
		return SpawnProp(Id, OnThird(X, Y, Z), Ext, Color, FText::FromString(Prompt), Slide, 0.f, FString());
	};
	auto Door = [&](P Id, float Y, const TCHAR* Name)
	{
		Prop(Id, ReadingSideWallX, Y, 143.f, FVector(7.f, 84.f, 103.f), Timber, TEXT("用宿舍备用钥匙开门"),
			FVector(0.f, -192.f, 0.f));
		for (float Side : {-1.f, 1.f})
		{
			Box(ReadingSideWallX, Y + Side * 84.f, 143.f, FVector(34.f, 7.f, 207.f), Iron, true);
		}
		Box(ReadingSideWallX - 15.f, Y, 274.f, FVector(5.f, 124.f, 22.f), Iron);
		AddWorldText(OnThird(ReadingSideWallX - 19.f, Y, 274.f), 180.f, Name, FVector2D(119.f, 21.f), 11.f, Chalk);
		Box(ReadingSideWallX + 15.f, Y, 274.f, FVector(5.f, 100.f, 22.f), Iron);
		AddWorldText(OnThird(ReadingSideWallX + 19.f, Y, 274.f), 0.f, TEXT("返回旧阅览室"), FVector2D(96.f, 21.f), 8.f, Chalk);
	};

	const float StudyLow = StudyAnnexPassY - AnnexPassHalfWidth;
	const float StudyHigh = StudyAnnexPassY + AnnexPassHalfWidth;
	Deck(-412.f, StudyWest, StudyLow, StudyHigh);
	YWall(StudyLow, -400.f, StudyWest);
	YWall(StudyHigh, -400.f, StudyWest);
	Deck(StudyWest, StudyEast, StudySouth, StudyNorth);
	XWall(StudyWest, StudySouth, StudyLow);
	XWall(StudyWest, StudyHigh, StudyNorth);
	XWall(StudyEast, StudySouth, StudyNorth);
	YWall(StudySouth, StudyWest, StudyEast);
	YWall(StudyNorth, StudyWest, StudyEast);
	Door(P::StudyAnnexDoor, StudyAnnexPassY, TEXT("临时自习室"));

	Box(710.f, 284.f, 189.f, FVector(12.f, 350.f, 114.f), Timber);
	Box(701.f, 284.f, 192.f, FVector(6.f, 333.f, 102.f), FLinearColor(.033f, .075f, .06f));
	AddWorldText(OnThird(696.f, 284.f, 213.f), 180.f, TEXT("晚自习行为守则"), FVector2D(210.f, 32.f), 13.f, Chalk);
	Prop(P::StudyAnnexNotice, 695.f, 284.f, 169.f, FVector(3.f, 54.f, 25.f), Paper, TEXT("阅读晚自习行为守则"));
	AddWorktable(OnThird(627.f, 432.f, 102.f), 68.f, 123.f, Timber);
	for (float X : {8.f, 158.f, 308.f, 458.f})
	{
		for (float Y : {154.f, 299.f, 462.f})
		{
			AddWorktable(OnThird(X, Y, 92.f), 53.f, 93.f, Timber);
			const float Angle = X == 308.f && Y == 299.f ? 109.f : 90.f;
			AddSchoolChair(OnThird(X - 58.f, Y, 40.f), Angle, 34.f, 38.f, Timber);
		}
	}
	Prop(P::StudyAnnexPaper, 458.f, 462.f, 94.f, FVector(16.f, 13.f, 2.f), Paper, TEXT("将靠窗桌上的试卷反扣"));
	Prop(P::StudyAnnexReward, 153.f, 296.f, 100.f, FVector(6.f, 12.f, 6.f), Iron, TEXT("领取自习室的电池"));
	for (float X : {45.f, 315.f, 562.f})
	{
		Box(X, 537.f, 176.f, FVector(195.f, 8.f, 92.f), Iron);
		Box(X, 531.f, 176.f, FVector(178.f, 5.f, 76.f), FLinearColor(.028f, .043f, .054f));
		Box(X, 528.f, 176.f, FVector(5.f, 6.f, 78.f), Iron);
		AddLantern(X, 280.f, 231.f, 11.f, false, false, 2);
	}

	const float WashLow = WashAnnexPassY - AnnexPassHalfWidth;
	const float WashHigh = WashAnnexPassY + AnnexPassHalfWidth;
	constexpr float BendWest = -284.f;
	Deck(-412.f, WashWest, WashLow, WashHigh);
	Deck(BendWest, WashWest, WashHigh, WashTurnNorth);
	YWall(WashLow, -400.f, WashWest);
	YWall(WashHigh, -400.f, BendWest);
	XWall(BendWest, WashHigh, WashTurnNorth);
	XWall(WashWest, WashLow, WashSouth);
	YWall(WashTurnNorth, BendWest, WashWest);
	Deck(WashWest, WashEast, WashSouth, WashNorth);
	XWall(WashWest, WashSouth, WashTurnSouth);
	XWall(WashWest, WashTurnNorth, WashNorth);
	XWall(WashEast, WashSouth, WashNorth);
	YWall(WashSouth, WashWest, WashEast);
	YWall(WashNorth, WashWest, WashEast);
	Door(P::WashAnnexDoor, WashAnnexPassY, TEXT("旧盥洗室"));

	for (float X : {35.f, 156.f, 277.f})
	{
		Box(X, 1216.f, 80.f, FVector(95.f, 65.f, 74.f), Iron, true);
		Box(X, 1216.f, 119.f, FVector(103.f, 75.f, 8.f), Tile, true);
		Box(X, 1213.f, 124.f, FVector(61.f, 38.f, 3.f), FLinearColor(.07f, .09f, .095f));
		Box(X, 1237.f, 141.f, FVector(7.f, 8.f, 33.f), Iron);
		Box(X, 1228.f, 154.f, FVector(7.f, 22.f, 7.f), Iron);
		Box(X, 1257.f, 182.f, FVector(91.f, 5.f, 77.f), Iron);
		Box(X, 1253.f, 182.f, FVector(84.f, 3.f, 70.f), FLinearColor(.18f, .26f, .29f));
	}
	AnnexWashReflection = Box(156.f, 1250.f, 174.f, FVector(28.f, 2.f, 54.f), FLinearColor(.055f, .072f, .076f));
	Prop(P::WashAnnexTap, 156.f, 1228.f, 146.f, FVector(12.f, 8.f, 10.f), Iron, TEXT("关掉还在滴水的水龙头"));
	Prop(P::WashAnnexNotice, 158.f, 1250.f, 245.f, FVector(48.f, 3.f, 16.f), Paper, TEXT("阅读夜间用水与清洁规定"));
	AddWorldText(OnThird(158.f, 1246.f, 245.f), -90.f, TEXT("夜间用水与清洁规定"), FVector2D(92.f, 27.f), 8.f, FColor(35, 40, 41));
	ANightSchoolProp* Mat = Prop(P::WashAnnexMat, 12.f, 977.f, 43.f, FVector(37.f, 23.f, 2.f),
		FLinearColor(.15f, .22f, .20f), TEXT("把地垫摆正"));
	if (Mat)
	{
		Mat->SetActorRotation(FRotator(0.f, 18.f, 0.f));
	}
	AddWorktable(OnThird(-24.f, 858.f, 95.f), 63.f, 40.f, Iron);
	Prop(P::WashAnnexReward, -24.f, 858.f, 101.f, FVector(6.f, 12.f, 6.f), Iron, TEXT("领取盥洗室的电池"));
	for (float Y : {850.f, 973.f, 1096.f, 1219.f})
	{
		Box(454.f, Y, 129.f, FVector(165.f, 7.f, 175.f), Iron, true);
	}
	for (float Y : {911.f, 1034.f, 1157.f})
	{
		Box(371.f, Y, 192.f, FVector(8.f, 121.f, 49.f), Iron, true);
		Box(501.f, Y, 69.f, FVector(58.f, 38.f, 56.f), Tile, true);
	}
	Box(373.f, 911.f, 119.f, FVector(9.f, 121.f, 148.f), Iron, true);
	Box(369.f, 893.f, 119.f, FVector(4.f, 6.f, 13.f), Tile);
	Box(463.f, 912.f, 247.f, FVector(58.f, 16.f, 8.f), Tile, false);
	AddLantern(-221.f, 969.f, 222.f, 5.f, false, false, 2);
	AddLantern(145.f, 1050.f, 227.f, 10.f, false, false, 2);
	AddLantern(465.f, 911.f, 225.f, 5.f, false, false, 2);

	RefreshAnnexRulesRooms();
}

void ANightSchoolDirector::RefreshAnnexRulesRooms()
{
	auto Apply = [&](Phase Value, P DoorId, P RewardId)
	{
		if (ANightSchoolProp* Door = FindProp(DoorId))
		{
			if (Value == Phase::Accessible || Value >= Phase::Return)
			{
				Door->OpenDoor();
			}
			else
			{
				Door->CloseDoor();
				Door->SetPrompt(FText::FromString(InTrial(Value) ? TEXT("门已锁上，先完成本室的规定") : TEXT("用宿舍备用钥匙开门")));
			}
		}
		if (ANightSchoolProp* Reward = FindProp(RewardId))
		{
			Reward->SetAvailable(Value == Phase::Reward);
		}
	};
	Apply(Rules.StudyAnnex, P::StudyAnnexDoor, P::StudyAnnexReward);
	Apply(Rules.WashAnnex, P::WashAnnexDoor, P::WashAnnexReward);
	if (ANightSchoolProp* Exam = FindProp(P::StudyAnnexPaper))
	{
		Exam->SetActorRotation(FRotator(0.f, 0.f, Rules.StudyAnnex >= Phase::Reward ? 180.f : 0.f));
		Exam->SetPrompt(FText::FromString(Rules.StudyAnnex >= Phase::Reward ? TEXT("试卷已反扣") : TEXT("将靠窗桌上的试卷反扣")));
	}
	if (ANightSchoolProp* Mat = FindProp(P::WashAnnexMat))
	{
		Mat->SetActorRotation(FRotator(0.f, Rules.WashAnnex >= Phase::Reward ? 0.f : 18.f, 0.f));
		Mat->SetPrompt(Rules.WashAnnex == Phase::SecondAction ? FText::FromString(TEXT("把地垫摆正")) : FText::GetEmpty());
	}
	if (ANightSchoolProp* Tap = FindProp(P::WashAnnexTap))
	{
		Tap->SetActorRotation(FRotator(0.f, Rules.WashAnnex >= Phase::SecondAction ? 90.f : 0.f, 0.f));
		Tap->SetPrompt(Rules.WashAnnex == Phase::FirstAction ? FText::FromString(TEXT("关掉还在滴水的水龙头")) : FText::GetEmpty());
	}
	if (AnnexWashReflection)
	{
		AnnexWashReflection->SetVisibility(Rules.WashAnnex < Phase::SecondAction);
	}
}

bool ANightSchoolDirector::HandleAnnexRulesProp(ANightSchoolProp& Prop)
{
	auto Open = [&](Phase& Value)
	{
		if (Value != Phase::Sealed)
		{
			ShowStatus(TEXT("先完成房间里的验证。"), 2.5f);
		}
		else if (!Rules.bKeyPicked)
		{
			ShowStatus(TEXT("需要宿舍备用钥匙。可以在小卖部后仓找。"), 3.3f);
		}
		else if (IsPuzzleActive())
		{
			ShowStatus(TEXT("先结束当前的限时解谜。"), 2.8f);
		}
		else
		{
			Value = Phase::Accessible;
			RefreshAnnexRulesRooms();
		}
	};
	auto Claim = [&](Phase& Value)
	{
		if (Value == Phase::Reward)
		{
			++Rules.Batteries;
			Value = Phase::Return;
			RefreshAnnexRulesRooms();
			ShowStatus(TEXT("一节手电筒电池已放入背包。沿来路回旧阅览室。"), 4.f);
		}
	};
	switch (Prop.GetPropId())
	{
	case P::StudyAnnexDoor: Open(Rules.StudyAnnex); return true;
	case P::WashAnnexDoor: Open(Rules.WashAnnex); return true;
	case P::StudyAnnexNotice:
		if (Rules.StudyAnnex == Phase::ReadRules) { Rules.StudyAnnex = Phase::FirstAction; }
		ShowNote(TEXT("高三理科实验班 · 晚自习行为守则"), StudyRules, ENightIllustration::StudyRoom);
		return true;
	case P::WashAnnexNotice:
		if (Rules.WashAnnex == Phase::ReadRules)
		{
			Rules.WashAnnex = Phase::FirstAction;
			RefreshAnnexRulesRooms();
		}
		ShowNote(TEXT("宿舍楼 · 夜间用水与清洁规定"), WashRules, ENightIllustration::Washroom);
		return true;
	case P::StudyAnnexPaper:
		if (Rules.StudyAnnex == Phase::FirstAction)
		{
			Rules.StudyAnnex = Phase::Reward;
			RefreshAnnexRulesRooms();
			PlayRulesShelfSound(true, Prop.GetActorLocation());
			ShowStatus(TEXT("「我去一下。」后排仍有人写字。把电池带走，灯留着。"), 4.f);
		}
		else
		{
			ShowStatus(TEXT("先读黑板上的守则。"), 2.5f);
		}
		return true;
	case P::WashAnnexTap:
		if (Rules.WashAnnex == Phase::FirstAction)
		{
			Rules.WashAnnex = Phase::SecondAction;
			RefreshAnnexRulesRooms();
			PlayRulesShelfSound(false, Prop.GetActorLocation());
			ShowStatus(TEXT("水龙头关了。背影淡下去，响声还在。让开位置，把地垫摆正。"), 4.5f);
		}
		else
		{
			ShowStatus(TEXT("先读镜子上方的规定。"), 2.5f);
		}
		return true;
	case P::WashAnnexMat:
		if (Rules.WashAnnex == Phase::SecondAction)
		{
			Rules.WashAnnex = Phase::Reward;
			RefreshAnnexRulesRooms();
			ShowStatus(TEXT("地垫已摆正。出口旁的架子上有一节电池。"), 3.6f);
		}
		else
		{
			ShowStatus(TEXT("先确认洗手台的水龙头已经关好。"), 2.8f);
		}
		return true;
	case P::StudyAnnexReward: Claim(Rules.StudyAnnex); return true;
	case P::WashAnnexReward: Claim(Rules.WashAnnex); return true;
	default: return false;
	}
}

void ANightSchoolDirector::TickAnnexRulesRooms()
{
	const ANightSchoolCharacter* Current = Player();
	if (!Current || IsEnding() || bNoteOpen || bPreviewing)
	{
		return;
	}
	const FVector At = Current->GetActorLocation();
	if (FloorAt(At) != 2)
	{
		return;
	}
	auto Check = [&](Phase& Value, bool bInside, float DoorY, FName Enter, const TCHAR* EnterLabel, FName Exit, const TCHAR* ExitLabel)
	{
		if (Value == Phase::Accessible && bInside)
		{
			Value = Phase::ReadRules;
			RefreshAnnexRulesRooms();
			RequestAutoCheckpoint(Enter, EnterLabel);
			ShowStatus(TEXT("门在身后锁上了。先看墙上的规定。"), 3.6f);
		}
		else if (Value == Phase::Return && At.X < ReadingSideWallX - 60.f && At.X > -1020.f
			&& FMath::Abs(At.Y - DoorY) < AnnexPassHalfWidth)
		{
			Value = Phase::Complete;
			RequestAutoCheckpoint(Exit, ExitLabel);
			ShowStatus(TEXT("已回到旧阅览室。"), 3.f);
		}
	};
	Check(Rules.StudyAnnex, At.X > -145.f && At.X < StudyEast && At.Y > StudySouth && At.Y < StudyNorth,
		StudyAnnexPassY, TEXT("StudyEntered"), TEXT("进入临时自习室"), TEXT("StudyCleared"), TEXT("临时自习室 · 完成"));
	Check(Rules.WashAnnex, At.X > -51.f && At.X < WashEast && At.Y > WashSouth && At.Y < WashNorth,
		WashAnnexPassY, TEXT("WashEntered"), TEXT("进入旧盥洗室"), TEXT("WashCleared"), TEXT("旧盥洗室 · 完成"));
}

FName ANightSchoolDirector::GetActiveRulesJournal() const
{
	if (IsInsideRulesQuest()) { return TEXT("DormRules"); }
	if (InTrial(Rules.StudyAnnex)) { return TEXT("NightStudy"); }
	if (InTrial(Rules.WashAnnex)) { return TEXT("NightWash"); }
	return NAME_None;
}

void ANightSchoolDirector::AddAnnexRulesJournal(TArray<FNightSchoolJournalEntry>& Entries) const
{
	if (!bReadOpen || !Rules.bKeyPicked)
	{
		return;
	}
	auto Add = [&](bool bStudy, Phase Value)
	{
		if (Value == Phase::Complete)
		{
			return;
		}
		const float EntryY = bStudy ? StudyAnnexPassY : WashAnnexPassY;
		FNightSchoolJournalEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.Id = bStudy ? TEXT("NightStudy") : TEXT("NightWash");
		Entry.Title = bStudy ? TEXT("晚自习守则") : TEXT("夜间用水");
		Entry.Summary = bStudy ? TEXT("旧阅览室侧门后的座位表贴着两次同一个名字。")
			: TEXT("旧阅览室侧门的走廊通往一座还亮着灯的盥洗室。");
		FNightSchoolJournalStep& Step = Entry.Steps.AddDefaulted_GetRef();
		Step.Place = Value < Phase::ReadRules ? TEXT("三楼旧阅览室") : bStudy ? TEXT("临时自习室") : TEXT("旧盥洗室");
		auto Goal = [&](const TCHAR* Id, const TCHAR* Title, const TCHAR* Hint, FVector Where)
		{
			Step.Id = FName(Id);
			Step.Title = Title;
			Step.Hint = Hint;
			Step.Destination = Where;
		};
		switch (Value)
		{
		case Phase::Sealed:
		case Phase::Accessible:
			Goal(TEXT("AnnexEntry"), bStudy ? TEXT("进入临时自习室") : TEXT("进入旧盥洗室"),
				TEXT("从旧阅览室带房牌的侧门进入。"), OnThird(ReadingSideWallX, EntryY, 145.f));
			break;
		case Phase::ReadRules:
			Goal(TEXT("AnnexNotice"), bStudy ? TEXT("读黑板上的守则") : TEXT("读镜子上方的规定"),
				bStudy ? TEXT("走到教室最里面的黑板前。") : TEXT("规定贴在中间洗手台的镜子上方。"),
				bStudy ? OnThird(695.f, 284.f, 169.f) : OnThird(158.f, 1250.f, 245.f));
			break;
		case Phase::FirstAction:
			Goal(TEXT("AnnexFirst"), bStudy ? TEXT("反扣靠窗的试卷") : TEXT("关掉滴水的水龙头"),
				bStudy ? TEXT("检查靠近黑板的那张窗边课桌。") : TEXT("在中间那面镜子前关掉水龙头。"),
				bStudy ? OnThird(458.f, 462.f, 94.f) : OnThird(156.f, 1228.f, 146.f));
			break;
		case Phase::SecondAction:
			Goal(TEXT("PlaceMat"), TEXT("让开洗手台，摆正地垫"), TEXT("地垫在进门附近。"), OnThird(12.f, 977.f, 45.f));
			break;
		case Phase::Reward:
			Goal(TEXT("AnnexReward"), TEXT("取走一节手电筒电池"), TEXT("领取后就能沿原路离开。"),
				bStudy ? OnThird(153.f, 296.f, 100.f) : OnThird(-24.f, 858.f, 101.f));
			break;
		case Phase::Return:
			Goal(TEXT("AnnexReturn"), TEXT("返回旧阅览室"), TEXT("沿进入时的走廊返回。"), OnThird(-451.f, EntryY, 132.f));
			break;
		default: break;
		}
	};
	Add(true, Rules.StudyAnnex);
	Add(false, Rules.WashAnnex);
}
