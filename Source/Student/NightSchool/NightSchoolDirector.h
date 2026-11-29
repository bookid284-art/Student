#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SaveGame.h"
#include "NightSchoolJournal.h"
#include "NightSchoolTypes.h"
#include "NightSchoolDirector.generated.h"

class ACameraActor;
class ANightSchoolApparition;
class ANightSchoolCharacter;
class ANightSchoolProp;
class APointLight;
class UMaterialInterface;
class UStaticMesh;
class USkeletalMesh;
class USoundAttenuation;
class USoundWave;
class USpotLightComponent;

enum class ENightArchiveHint : uint8
{
	Hidden,
	Offered,
	Revealed,
	Declined
};

/** 用于识别首次进入的房间，也用于小地图。 */
struct FNightRoomView
{
	FName Id;
	FBox Bounds;
	FString Name;
	bool bSeen = false;
	bool bShowPreview = true;
};

/** 印台记下的进度。解不开就退回这里，不是另一种结局。 */
USTRUCT()
struct FNightSave
{
	GENERATED_BODY()

	UPROPERTY()
	bool bValid = false;
	UPROPERTY()
	FVector Location = FVector::ZeroVector;
	UPROPERTY()
	FRotator View = FRotator::ZeroRotator;
	UPROPERTY()
	float Battery = 100.f;
	UPROPERTY()
	float Stamina = 3.6f;
	UPROPERTY()
	float Fear = 0.f;
	UPROPERTY()
	bool bCrouched = false;
	UPROPERTY()
	bool bLightOn = false;
	UPROPERTY()
	FString RoomName;
	UPROPERTY()
	bool bPhoneRead = false;
	UPROPERTY()
	bool bHasEarplugs = false;
	UPROPERTY()
	bool bWearingEarplugs = false;
	UPROPERTY()
	bool bHasCloth = false;
	UPROPERTY()
	bool bCameraCovered = false;
	UPROPERTY()
	bool bHallOpen = false;
	UPROPERTY()
	bool bHasSoda = false;
	UPROPERTY()
	bool bSatAlone = false;
	UPROPERTY()
	bool bHasExam = false;
	UPROPERTY()
	bool bExamGiven = false;
	UPROPERTY()
	bool bOfficeOpen = false;
	UPROPERTY()
	bool bTeacherRead = false;
	UPROPERTY()
	bool bInfirmaryOpen = false;
	UPROPERTY()
	bool bZhouHeard = false;
	UPROPERTY()
	bool bLightOpen = false;
	UPROPERTY()
	bool bClosetOpen = false;
	UPROPERTY()
	bool bGhostsSpawned = false;
	UPROPERTY()
	bool bPressureWarned = false;
	UPROPERTY()
	bool bDutyA = false;
	UPROPERTY()
	bool bDutyB = false;
	UPROPERTY()
	bool bDutyC = false;
	UPROPERTY()
	bool bCoin = false;
	UPROPERTY()
	bool bCoinSpent = false;
	UPROPERTY()
	bool bNoteSeat = false;
	UPROPERTY()
	bool bNoteHall = false;
	UPROPERTY()
	bool bNoteShop = false;
	UPROPERTY()
	bool bNoteLocker = false;
	UPROPERTY()
	bool bShopOpen = false;
	UPROPERTY()
	bool bLedgerHeld = false;
	UPROPERTY()
	bool bLedgerPosted = false;
	UPROPERTY()
	bool bGradeOpen = false;
	UPROPERTY()
	bool bMinSun = false;
	UPROPERTY()
	bool bMinLiang = false;
	UPROPERTY()
	bool bMinParent = false;
	UPROPERTY()
	bool bNoticeA = false;
	UPROPERTY()
	bool bNoticeB = false;
	UPROPERTY()
	bool bNoticeC = false;
	UPROPERTY()
	bool bNoticeD = false;
	UPROPERTY()
	bool bNoticeE = false;
	UPROPERTY()
	bool bNoticeF = false;
	UPROPERTY()
	bool bNoticeG = false;
	UPROPERTY()
	bool bNoticeH = false;
	UPROPERTY()
	bool bHasPencil = false;
	UPROPERTY()
	bool bHasBus = false;
	UPROPERTY()
	bool bHasTime = false;
	UPROPERTY()
	bool bItemsReturned = false;
	UPROPERTY()
	bool bZhouIntro = false;
	UPROPERTY()
	bool bComputerOpen = false;
	UPROPERTY()
	bool bEssayDorm = false;
	UPROPERTY()
	bool bEssayShop = false;
	UPROPERTY()
	bool bEssayGrade = false;
	UPROPERTY()
	bool bEssaysKept = false;
	UPROPERTY()
	bool bShopGhost = false;
	UPROPERTY()
	bool bNoticeGhost = false;
	UPROPERTY()
	bool bComputerGhost = false;
	UPROPERTY()
	bool bShopSodaTaken = false;
	UPROPERTY()
	bool bSpareTaken = false;
	UPROPERTY()
	bool bCallA = false;
	UPROPERTY()
	bool bCallB = false;
	UPROPERTY()
	bool bCallC = false;
	UPROPERTY()
	bool bClassA = false;
	UPROPERTY()
	bool bClassB = false;
	UPROPERTY()
	bool bClassC = false;
	UPROPERTY()
	bool bReceiptA = false;
	UPROPERTY()
	bool bReceiptB = false;
	UPROPERTY()
	bool bReceiptC = false;
	UPROPERTY()
	bool bDraftA = false;
	UPROPERTY()
	bool bDraftB = false;
	UPROPERTY()
	bool bDraftC = false;
	UPROPERTY()
	bool bChartA = false;
	UPROPERTY()
	bool bChartB = false;
	UPROPERTY()
	bool bChartC = false;
	UPROPERTY()
	bool bSeal1Held = false;
	UPROPERTY()
	bool bSeal1Set = false;
	UPROPERTY()
	bool bSeal2Held = false;
	UPROPERTY()
	bool bSeal2Set = false;
	UPROPERTY()
	bool bSeal3Held = false;
	UPROPERTY()
	bool bSeal3Set = false;
	UPROPERTY()
	bool bSeal4Held = false;
	UPROPERTY()
	bool bSeal4Set = false;
	UPROPERTY()
	bool bSeal5Held = false;
	UPROPERTY()
	bool bSeal5Set = false;
	UPROPERTY()
	bool bStoreOpen = false;
	UPROPERTY()
	bool bAnnexOpen = false;
	UPROPERTY()
	bool bAnnexGhost = false;
	UPROPERTY()
	bool bSawSelf = false;
	UPROPERTY()
	bool bPuzzle1 = false;
	UPROPERTY()
	bool bPuzzle2 = false;
	UPROPERTY()
	bool bPuzzle3 = false;
	UPROPERTY()
	bool bPuzzle4 = false;
	UPROPERTY()
	bool bPuzzle5 = false;
	UPROPERTY()
	bool bPuzzle6 = false;
	UPROPERTY()
	bool bPuzzle7 = false;
	UPROPERTY()
	bool bPuzzle8 = false;
	UPROPERTY()
	bool bPuzzle9 = false;
	UPROPERTY()
	bool bPuzzle10 = false;
	UPROPERTY()
	bool bHasSideKey = false;
	UPROPERTY()
	bool bSideOpen = false;
	UPROPERTY()
	bool bShedOpen = false;
	UPROPERTY()
	bool bReadOpen = false;
	UPROPERTY()
	bool bStudyA = false;
	UPROPERTY()
	bool bStudyB = false;
	UPROPERTY()
	bool bStudyC = false;
	UPROPERTY()
	bool bStudyD = false;
	UPROPERTY()
	bool bStudyKept = false;
	UPROPERTY()
	bool bToolCell = false;
	UPROPERTY()
	bool bSouthGhost = false;
	UPROPERTY()
	bool bShedGhost = false;
	UPROPERTY()
	bool bReadGhost = false;
	UPROPERTY()
	TArray<uint8> Consumed;
	UPROPERTY()
	TArray<uint8> OpenDoors;

	UPROPERTY()
	FNightRulesProgress Rules;

	UPROPERTY()
	TArray<FName> SeenRooms;

	UPROPERTY()
	TArray<FName> SavedMilestones;

	UPROPERTY()
	TArray<uint8> DialValues;

	UPROPERTY()
	bool bArchiveInstructionsRead = false;

	UPROPERTY()
	FVector LurePoint = FVector::ZeroVector;

	UPROPERTY()
	float LureTime = 0.f;

	UPROPERTY()
	float FearLock = 0.f;
};
UCLASS()
class UNightSchoolCheckpoint : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FNightSave Snapshot;
};

USTRUCT()
struct FNightCheckpointRecord
{
	GENERATED_BODY()

	UPROPERTY()
	FNightSave Snapshot;

	UPROPERTY()
	FDateTime SavedAt;

	UPROPERTY()
	int32 Chapter = 1;

	UPROPERTY()
	bool bManual = false;
};

UCLASS()
class UNightSchoolCheckpointArchive : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 Revision = 0;

	UPROPERTY()
	TArray<FNightCheckpointRecord> Records;
};

class UAudioComponent;
class UNiagaraSystem;
class UPointLightComponent;
class USceneComponent;
class USoundWaveProcedural;
class UStaticMeshComponent;
class UTexture2D;

UCLASS()
class STUDENT_API ANightSchoolDirector : public AActor
{
	GENERATED_BODY()

public:
	ANightSchoolDirector();

	virtual void Tick(float DeltaSeconds) override;

	void BuildWorld();
	void HandleProp(ANightSchoolProp* Prop);
	void OnCaughtByApparition();
	void CloseNote();

	bool IsNoteOpen() const { return bNoteOpen; }
	bool IsPreviewing() const { return bPreviewing; }
	bool IsEnding() const { return CurrentEnding != ENightEnding::None; }
	void SkipPreview();
	bool IsWearingEarplugs() const { return bWearingEarplugs; }
	bool IsPuzzleActive() const { return ActivePuzzle >= 0; }
	bool GetLurePoint(const FBox& Room, FVector& OutPoint) const;
	const FString& GetNoteTitle() const { return NoteTitle; }
	const FString& GetNoteBody() const { return NoteBody; }
	ENightIllustration GetNoteIllustration() const { return NoteIllustration; }
	const FString& GetStatusLine() const { return StatusLine; }
	const FString& GetEndingTitle() const { return EndingTitle; }
	const FString& GetEndingBody() const { return EndingBody; }
	float GetFear() const { return Fear; }
	ENightEnding GetEnding() const { return CurrentEnding; }
	void BuildJournal(TArray<FNightSchoolJournalEntry>& Entries) const;
	void GetJournalRooms(TArray<FNightSchoolJournalRoom>& Rooms) const;
	TOptional<FNightSchoolJournalStep> GetTimedObjective() const;
	int32 GetPuzzleSecondsLeft() const { return ActivePuzzle < 0 ? -1 : FMath::CeilToInt(PuzzleTime); }
	ENightArchiveHint GetArchiveHint() const { return ActivePuzzle == 0 ? ArchiveHint : ENightArchiveHint::Hidden; }
	void AnswerArchiveHint(bool bShowHint);
	void BuildBackpack(TArray<FNightSchoolBagItem>& Items) const;
	void ToggleEarplugs();
	UFUNCTION(BlueprintCallable, Category = "Night School|Inventory")
	bool UseRulesBattery();
	bool IsInsideRulesQuest() const;
	FName GetActiveRulesJournal() const;
	int32 GetRulesHoldSeconds() const;
	const TArray<FNightCheckpointRecord>& GetCheckpointRecords() const;

	UFUNCTION(BlueprintCallable, Category = "Night School|Checkpoint")
	bool LoadCheckpointAt(int32 Index);
	int32 GetChapterIndex() const;

	static ANightSchoolDirector* Find(UWorld* World);

private:
	FVector W(float X, float Y, float Z) const;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> DampPlaster;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> WornTerrazzo;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> WornTimber;

	UPROPERTY()
	TObjectPtr<UStaticMesh> RoundedWall;

	UPROPERTY()
	TObjectPtr<UStaticMesh> RoundedTable;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SchoolSeat;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SchoolBackrest;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SelfModel;

	UPROPERTY()
	TObjectPtr<USkeletalMesh> SelfRig;

	UStaticMeshComponent* AddBox(const FVector& Center, const FVector& Size, const FLinearColor& Color, bool bShadow,
		bool bCollision, UMaterialInterface* Surface = nullptr, UStaticMesh* Shape = nullptr);
	void AddSphere(const FVector& Center, float Radius, const FLinearColor& Color, bool bCollision);
	void AddCylinder(const FVector& Center, float Radius, float Height, const FRotator& Rotation, const FLinearColor& Color,
		bool bCollision, UMaterialInterface* Surface = nullptr);
	void AddLabel(const FVector& Location, float Yaw, const FString& Text, float WorldSize, const FColor& Color);
	void AddWorldText(const FVector& Location, float Yaw, const TCHAR* Text, FVector2D Size, float FontCm, FColor Color);
	void AddLantern(float X, float Y, float Z, float Intensity, bool bCalm, bool bPracticalOnly = false, int32 Floor = 0);
	void AddWorktable(const FVector& Top, float Width, float Depth, const FLinearColor& Color);
	void AddSchoolChair(const FVector& Floor, float Yaw, float SeatHeight, float Width, const FLinearColor& Wood);
	void AddSprite(const FVector& Location, float Yaw, UTexture2D* Texture, float WidthCm, float HeightCm);
	ANightSchoolProp* SpawnProp(ENightPropId Id, const FVector& Location, const FVector& Extent, const FLinearColor& Color, const FText& Prompt, const FVector& Slide, float LabelYaw, const FString& Label);
	ANightSchoolApparition* SpawnGhost(const FBox& Room, const TArray<FVector>& Points, const FString& Glyph);
	ANightSchoolProp* FindProp(ENightPropId Id) const;
	ANightSchoolProp* FindMarked(FName Marker) const;
	FBox HallRoom() const;
	FBox ClassRoom() const;
	bool IsInDorm(const FVector& Location) const;
	bool AnyGhostContains(const FVector& Point) const;
	void RefreshEarplugPrompt();
	void SpawnHallGhosts();
	void SpawnShopGhost();
	void SpawnNoticeGhost();
	void SpawnComputerGhost();
	void SpawnAnnexGhost();
	void SpawnSouthGhost();
	void SpawnShedGhost();
	void SpawnReadGhost();
	void BuildSideMap();
	void BuildRulesQuest();
	void BuildAnnexRulesRooms();
	bool HandleRulesProp(ANightSchoolProp& Prop);
	bool HandleAnnexRulesProp(ANightSchoolProp& Prop);
	void TickRulesQuest(float DeltaSeconds);
	void TickAnnexRulesRooms();
	void RefreshRulesQuest();
	void RefreshAnnexRulesRooms();
	void AddRulesJournal(TArray<FNightSchoolJournalEntry>& Entries) const;
	void AddAnnexRulesJournal(TArray<FNightSchoolJournalEntry>& Entries) const;
	void PlayRulesShelfSound(bool bUnlocked, const FVector& Location) const;
	FNightRulesProgress Rules;

	UPROPERTY()
	TArray<TObjectPtr<ANightSchoolProp>> RulesBooks;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> RulesBedLight;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> RulesEmergencyLight;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> RulesEntryLight;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> RulesMirrorEyes;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> AnnexWashReflection;
	void TryOpenReadingRoom();
	int32 StudyCount() const;
	int32 DutyCount() const;
	int32 NoteCount() const;
	int32 MinutesCount() const;
	int32 NoticeCount() const;
	int32 EssayCount() const;
	int32 CallCount() const;
	int32 ClassCount() const;
	int32 ReceiptCount() const;
	int32 DraftCount() const;
	int32 ChartCount() const;
	bool HasAllItems() const;
	void GrantSeals();
	void TryOpenGrade();
	void BuildRooms();
	void BuildSelfFigure();
	void TickPreview(float DeltaSeconds);
	void TryBeginPreview();
	void BeginRoomPreview(FNightRoomView& Room);
	void BuildCheckpoints();
	void EnsureOpeningCheckpoint();
	void LoadCheckpointArchive();
	bool RecordCheckpoint(bool bManual);
	void RequestAutoCheckpoint(FName Milestone, const TCHAR* Label);
	void TickAutoCheckpoint();
	void RecoverCheckpoint(const TCHAR* Reason);
	void CaptureCheckpoint(const FString& RoomName, const FVector& Location);
	void RestoreCheckpoint();
	void TickPuzzle(float DeltaSeconds);
	void UseInkPad(ANightSchoolProp* Prop);
	void UseDial(ANightSchoolProp* Prop);
	void UseDialConfirm(ANightSchoolProp* Prop);
	void ReadArchiveInstructions();
	void RefreshArchiveConfirmPrompt();
	bool PuzzleReady(int32 Index) const;
	bool IsPuzzleDone(int32 Index) const;
	void SetPuzzleDone(int32 Index);
	void BeginPuzzle(int32 Index);
	void FinishPuzzle(int32 Index);
	void FailPuzzle();
	void SpawnPuzzleChaser(int32 Index);
	void ClearPuzzleChaser();
	void RebuildGhosts(bool bHall, bool bShop, bool bNotice, bool bComputer, bool bAnnex, bool bSouth, bool bShed, bool bRead);
	const TCHAR* PuzzleLockedText(int32 Index) const;

	void ShowNote(const TCHAR* InTitle, const TCHAR* InBody, ENightIllustration Illustration = ENightIllustration::None);
	void ShowStatus(const FString& Line, float Seconds);
	void TriggerEnding(ENightEnding Ending);
	ANightSchoolCharacter* Player() const;
	void QueueDrone(float Seconds);
	bool IsInWarmLight(const FVector& Location) const;

	void BuildShell();
	void BuildStructure();
	void BuildDressing();
	void BuildServiceRooms();
	void BuildDormFloors();
	void BuildLights();
	void BuildAudio();
	void BuildDormExterior();
	void BuildDormExteriorLighting();
	void BuildCampusDressing();
	void BuildCampusLighting();
	void BuildCampusAudio();
	void TickCampus(float Time, float DeltaSeconds);

	UPROPERTY()
	TObjectPtr<UMaterialInterface> DormSignIn;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> DormAnnouncement;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> DormRulesPrint;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> DormEntranceSign;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> DormNightSky;

	UPROPERTY()
	TObjectPtr<UStaticMesh> DormCourtyardTree;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> DormExteriorTile;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> CampusTube;

	UPROPERTY()
	TObjectPtr<USoundWave> CampusAir;

	UPROPERTY()
	TObjectPtr<USoundWave> CampusBallast;

	UPROPERTY()
	TObjectPtr<USoundWave> CampusKnock;

	UPROPERTY()
	TObjectPtr<USoundWave> CampusScrape;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> CampusEchoAttenuation;

	UPROPERTY(Transient)
	TObjectPtr<USpotLightComponent> UnsteadyTubeLight;

	FRandomStream CampusSoundRandom;
	float CampusCueDelay = 0.f;
	bool bNextCampusKnock = true;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TArray<TObjectPtr<ANightSchoolProp>> Props;

	UPROPERTY()
	TArray<TObjectPtr<ANightSchoolApparition>> Apparitions;

	UPROPERTY()
	TArray<TObjectPtr<APointLight>> FlickerLights;

	UPROPERTY()
	TArray<TObjectPtr<UTexture2D>> OwnedTextures;

	UPROPERTY()
	TObjectPtr<USoundWaveProcedural> DroneWave;

	UPROPERTY()
	TObjectPtr<UAudioComponent> DroneAudio;

	TArray<float> FlickerBase;
	TArray<float> FlickerPhase;
	TArray<FVector> WarmLights;

	FString NoteTitle;
	FString NoteBody;
	ENightIllustration NoteIllustration = ENightIllustration::None;
	FString StatusLine;
	FString EndingTitle;
	FString EndingBody;
	FVector LurePoint = FVector::ZeroVector;

	ENightEnding CurrentEnding = ENightEnding::None;
	float Fear = 0.f;
	float FearLock = 0.f;
	float StatusTime = 0.f;
	float DronePhase = 0.f;
	float HeartPhase = 0.f;
	float LureTime = 0.f;
	bool bWorldBuilt = false;
	bool bNoteOpen = false;
	bool bPhoneRead = false;
	bool bHasEarplugs = false;
	bool bWearingEarplugs = false;
	bool bHasCloth = false;
	bool bCameraCovered = false;
	bool bHallOpen = false;
	bool bHasSoda = false;
	bool bSatAlone = false;
	bool bHasExam = false;
	bool bExamGiven = false;
	bool bOfficeOpen = false;
	bool bTeacherRead = false;
	bool bInfirmaryOpen = false;
	bool bZhouHeard = false;
	bool bLightOpen = false;
	bool bClosetOpen = false;
	bool bGhostsSpawned = false;
	bool bPressureWarned = false;
	bool bDutyA = false;
	bool bDutyB = false;
	bool bDutyC = false;
	bool bCoin = false;
	bool bCoinSpent = false;
	bool bNoteSeat = false;
	bool bNoteHall = false;
	bool bNoteShop = false;
	bool bNoteLocker = false;
	bool bShopOpen = false;
	bool bLedgerHeld = false;
	bool bLedgerPosted = false;
	bool bGradeOpen = false;
	bool bMinSun = false;
	bool bMinLiang = false;
	bool bMinParent = false;
	bool bNoticeA = false;
	bool bNoticeB = false;
	bool bNoticeC = false;
	bool bNoticeD = false;
	bool bHasPencil = false;
	bool bHasBus = false;
	bool bHasTime = false;
	bool bItemsReturned = false;
	bool bZhouIntro = false;
	bool bComputerOpen = false;
	bool bEssayDorm = false;
	bool bEssayShop = false;
	bool bEssayGrade = false;
	bool bEssaysKept = false;
	bool bShopGhost = false;
	bool bNoticeGhost = false;
	bool bComputerGhost = false;
	bool bShopSodaTaken = false;
	bool bSpareTaken = false;
	bool bCallA = false;
	bool bCallB = false;
	bool bCallC = false;
	bool bClassA = false;
	bool bClassB = false;
	bool bClassC = false;
	bool bReceiptA = false;
	bool bReceiptB = false;
	bool bReceiptC = false;
	bool bDraftA = false;
	bool bDraftB = false;
	bool bDraftC = false;
	bool bChartA = false;
	bool bChartB = false;
	bool bChartC = false;
	bool bNoticeE = false;
	bool bNoticeF = false;
	bool bNoticeG = false;
	bool bNoticeH = false;
	bool bSeal1Held = false;
	bool bSeal1Set = false;
	bool bSeal2Held = false;
	bool bSeal2Set = false;
	bool bSeal3Held = false;
	bool bSeal3Set = false;
	bool bSeal4Held = false;
	bool bSeal4Set = false;
	bool bSeal5Held = false;
	bool bSeal5Set = false;
	bool bStoreOpen = false;
	bool bAnnexOpen = false;
	bool bAnnexGhost = false;
	bool bSawSelf = false;
	bool bPreviewing = false;
	bool bPreviewReturning = false;
	bool bPuzzle1 = false;
	bool bPuzzle2 = false;
	bool bPuzzle3 = false;
	bool bPuzzle4 = false;
	bool bPuzzle5 = false;
	bool bPuzzle6 = false;
	bool bPuzzle7 = false;
	bool bPuzzle8 = false;
	bool bPuzzle9 = false;
	bool bPuzzle10 = false;
	bool bHasSideKey = false;
	bool bSideOpen = false;
	bool bShedOpen = false;
	bool bReadOpen = false;
	bool bStudyA = false;
	bool bStudyB = false;
	bool bStudyC = false;
	bool bStudyD = false;
	bool bStudyKept = false;
	bool bToolCell = false;
	bool bSouthGhost = false;
	bool bShedGhost = false;
	bool bReadGhost = false;

	FNightSave Checkpoint;
	UPROPERTY()
	TObjectPtr<UNightSchoolCheckpointArchive> CheckpointArchive;

	TArray<FName> SavedMilestones;
	FName PendingAutoCheckpoint;
	FString PendingAutoLabel;
	float CheckpointRecoveryGrace = 0.f;
	int32 ActivePuzzle = -1;
	float PuzzleTime = 0.f;
	ENightArchiveHint ArchiveHint = ENightArchiveHint::Hidden;
	bool bArchiveInstructionsRead = false;
	int32 Dials[10][3] = {};

	UPROPERTY()
	TObjectPtr<ANightSchoolApparition> PuzzleGhost;

	TArray<FNightRoomView> RoomViews;
	TArray<FVector> PreviewPoints;
	TArray<FVector> PreviewLookPoints;
	FVector PreviewLook = FVector::ZeroVector;
	float PreviewTime = 0.f;
	float PreviewDuration = 1.f;
	float PreviewReturnLeft = 0.f;
	float PreviewHold = 1.f;

	UPROPERTY()
	TObjectPtr<ACameraActor> PreviewCamera;
};
