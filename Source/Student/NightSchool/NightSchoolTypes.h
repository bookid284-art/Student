#pragma once

#include "CoreMinimal.h"
#include "NightSchoolTypes.generated.h"

enum class ENightIllustration : uint8
{
	None,
	KeyArt,
	ReadingRoom,
	StudyRoom,
	Washroom,
	DormCorridor,
	DormRules,
	Protagonist,
	KeyAndBatteries,
	EmptySeat,
	MotherCall,
	Count
};

/** 只有两种结局。压力会涨，但不会另外把人判进第三种结尾。 */
UENUM(BlueprintType)
enum class ENightEnding : uint8
{
	None,
	InnerLight,
	Sealed
};

/** 可交互物。门、纸、道具和两个结局都走同一套交互。 */
UENUM(BlueprintType)
enum class ENightPropId : uint8
{
	Phone,
	Earplugs,
	LensCloth,
	DormCamera,
	HallDoor,
	Soda,
	LureHall,
	LureClass,
	UnwantedDesk,
	ExamPaper,
	HideScore,
	OfficeDoor,
	TeacherNote,
	InfirmaryDoor,
	Zhou,
	LightDoor,
	FinalCamera,
	FaceSwitch,
	ClosetDoor,
	ClosetLock,
	DutyLogA,
	DutyLogB,
	DutyLogC,
	Coin,
	NoteSeat,
	NoteHall,
	NoteShop,
	NoteLocker,
	ShopDoor,
	Ledger,
	LedgerBoard,
	GradeDoor,
	MinutesSun,
	MinutesLiang,
	MinutesParent,
	NoticeA,
	NoticeB,
	NoticeC,
	NoticeD,
	PencilCase,
	BusPass,
	Timetable,
	ComputerDoor,
	ReturnTray,
	EssayDorm,
	EssayShop,
	EssayGrade,
	EssayBench,
	SodaShop,
	LureShop,
	LureNotice,
	SpareCell,
	CallA,
	CallB,
	CallC,
	CallDoor,
	ClassLogA,
	ClassLogB,
	ClassLogC,
	ReceiptA,
	ReceiptB,
	ReceiptC,
	StoreDoor,
	DraftA,
	DraftB,
	DraftC,
	NoticeE,
	NoticeF,
	NoticeG,
	NoticeH,
	AnnexDoor,
	ChartA,
	ChartB,
	ChartC,
	StampAnte,
	StampDuty,
	StampCall,
	StampClass,
	StampDorm,
	LureAnnex,
	SelfFigure,
	InkPad,
	Dial,
	DialConfirm,
	SideKey,
	SouthDoor,
	ToolDoor,
	SideDoor,
	ShedDoor,
	ReadDoor,
	StudyA,
	StudyB,
	StudyC,
	StudyD,
	StudyBench,
	ToolCabinet,
	DormEntrance,
	DormSignIn,
	DormAnnouncement,
	DialClue,
	RulesKey,
	RulesShelf,
	RulesPush,
	RulesBook,
	RulesReset,
	RulesClue,
	RulesDoor,
	RulesNotice,
	RulesLamp,
	RulesMirror,
	RulesCup,
	RulesLedger,
	RulesReward,
	Dorm201Door,
	Dorm203Door,
	StudyAnnexDoor,
	StudyAnnexNotice,
	StudyAnnexPaper,
	StudyAnnexReward,
	WashAnnexDoor,
	WashAnnexNotice,
	WashAnnexTap,
	WashAnnexMat,
	WashAnnexReward
};

UENUM()
enum class ENightAnnexPhase : uint8
{
	Sealed,
	Accessible,
	ReadRules,
	FirstAction,
	SecondAction,
	Reward,
	Return,
	Complete
};

UENUM()
enum class ENightRulesStage : uint8
{
	Outside,
	ReadNotice,
	LightBedside,
	WalkToAisle,
	FaceWall,
	InspectMirror,
	TurnAway,
	TakeCup,
	ReturnCup,
	CollectReward,
	Leave,
	Complete
};

USTRUCT()
struct FNightRulesProgress
{
	GENERATED_BODY()

	UPROPERTY()
	bool bKeyPicked = false;

	UPROPERTY()
	TArray<int32> Books;

	UPROPERTY()
	bool bShelfMoved = false;

	UPROPERTY()
	bool bDoorUnlocked = false;

	UPROPERTY()
	ENightRulesStage Stage = ENightRulesStage::Outside;

	UPROPERTY()
	float HoldSeconds = 0.f;

	UPROPERTY()
	int32 Batteries = 0;

	UPROPERTY()
	ENightAnnexPhase StudyAnnex = ENightAnnexPhase::Sealed;

	UPROPERTY()
	ENightAnnexPhase WashAnnex = ENightAnnexPhase::Sealed;
};
