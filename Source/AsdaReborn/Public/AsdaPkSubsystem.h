#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AsdaPkSubsystem.generated.h"

UENUM(BlueprintType)
enum class EAsdaPkMode : uint8
{
	Peace   = 0,
	Pk      = 1,
	Capture = 2
};

UENUM(BlueprintType)
enum class EAsdaPkColorTier : uint8
{
	White = 0, // < 30 PK points
	Blue  = 1, // Temporary attacker flag (20s)
	Red   = 2, // 30 .. 99 PK points
	Black = 3  // 100+ PK points
};

struct FAsdaRemotePkState
{
	EAsdaPkMode Mode = EAsdaPkMode::Peace;
	int32 PkPoints = 0;
	double BlueUntilPlatformSeconds = 0.0;
};

DECLARE_MULTICAST_DELEGATE(FOnAsdaPkStateChanged);

/**
 * Fault-isolated PK System subsystem.
 * Controlled by CVar `asda.Feature.PkSystem` (1=enabled, 0=disabled fallback).
 */
UCLASS()
class ASDAREBORN_API UAsdaPkSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 MinPkLevel      = 20;
	static constexpr int32 RedThreshold    = 30;
	static constexpr int32 BlackThreshold  = 100;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static bool IsFeatureEnabled();

	UFUNCTION(BlueprintPure, Category = "Asda|PK")
	EAsdaPkMode GetPkMode() const { return CurrentMode; }

	UFUNCTION(BlueprintPure, Category = "Asda|PK")
	int32 GetPkPoints() const { return PkPoints; }

	UFUNCTION(BlueprintPure, Category = "Asda|PK")
	bool IsBlueFlagged() const;

	UFUNCTION(BlueprintPure, Category = "Asda|PK")
	EAsdaPkColorTier GetColorTier() const;

	UFUNCTION(BlueprintPure, Category = "Asda|PK")
	FLinearColor GetNameplateColor() const;

	static EAsdaPkColorTier ComputeColorTier(int32 Points, double BlueUntilSec);
	static FLinearColor ColorForTier(EAsdaPkColorTier Tier);

	/** Remote player PK state (synced via packet 6751). */
	void SetRemotePkState(int32 UserIdx, EAsdaPkMode NewMode, int32 NewPoints, float BlueRemainingSec);
	EAsdaPkColorTier GetRemoteColorTier(int32 UserIdx) const;
	EAsdaPkColorTier GetBaseColorTier() const;
	EAsdaPkColorTier GetRemoteBaseColorTier(int32 UserIdx) const;
	bool IsRemoteBlueFlagged(int32 UserIdx) const;
	FLinearColor GetRemoteNameplateColor(int32 UserIdx) const;
	bool IsRemoteFlagged(int32 UserIdx) const;

	/** Toggles Peace <-> PK. Enforces Level 20 gate; returns false if blocked or disabled. */
	UFUNCTION(BlueprintCallable, Category = "Asda|PK")
	bool TogglePkMode(int32 PlayerLevel, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "Asda|PK")
	void SetPkStateFromServer(EAsdaPkMode NewMode, int32 NewPoints, float BlueRemainingSec);

	/** Pure helper used by self-tests & drop logic: computes how many tradeable items drop (1..3) and stack drop count (10%..30%). */
	static int32 ComputeDropItemCount(int32 TradeableCandidateCount, EAsdaPkColorTier Tier, FRandomStream& Rng);
	static int32 ComputeStackDropAmount(int32 StackCount, FRandomStream& Rng);

	FOnAsdaPkStateChanged OnPkStateChanged;

private:
	EAsdaPkMode CurrentMode = EAsdaPkMode::Peace;
	int32 PkPoints = 0;
	double BlueUntilPlatformSeconds = 0.0;
	TMap<int32, FAsdaRemotePkState> RemoteStates;
};
