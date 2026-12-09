#include "AsdaPkSubsystem.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarAsdaFeaturePkSystem(
	TEXT("asda.Feature.PkSystem"),
	1,
	TEXT("Kill-switch for the PK System (1 = enabled, 0 = disabled/isolated)."),
	ECVF_Default);

void UAsdaPkSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	CurrentMode = EAsdaPkMode::Peace;
	PkPoints = 0;
	BlueUntilPlatformSeconds = 0.0;
	RemoteStates.Reset();
}

void UAsdaPkSubsystem::Deinitialize()
{
	OnPkStateChanged.Clear();
	RemoteStates.Reset();
	Super::Deinitialize();
}

bool UAsdaPkSubsystem::IsFeatureEnabled()
{
	return CVarAsdaFeaturePkSystem.GetValueOnAnyThread() != 0;
}

bool UAsdaPkSubsystem::IsBlueFlagged() const
{
	if (!IsFeatureEnabled()) { return false; }
	return BlueUntilPlatformSeconds > FPlatformTime::Seconds();
}

EAsdaPkColorTier UAsdaPkSubsystem::ComputeColorTier(int32 Points, double BlueUntilSec)
{
	if (!IsFeatureEnabled()) { return EAsdaPkColorTier::White; }
	if (Points >= BlackThreshold) { return EAsdaPkColorTier::Black; }
	if (Points >= RedThreshold)   { return EAsdaPkColorTier::Red; }
	if (BlueUntilSec > FPlatformTime::Seconds()) { return EAsdaPkColorTier::Blue; }
	return EAsdaPkColorTier::White;
}

FLinearColor UAsdaPkSubsystem::ColorForTier(EAsdaPkColorTier Tier)
{
	switch (Tier)
	{
	case EAsdaPkColorTier::Black: return FLinearColor(0.0f, 0.0f, 0.0f, 1.0f);
	case EAsdaPkColorTier::Red:   return FLinearColor(1.0f, 0.0f, 0.0f, 1.0f);
	case EAsdaPkColorTier::Blue:  return FLinearColor(0.0f, 0.02f, 1.0f, 1.0f);
	case EAsdaPkColorTier::White:
	default:                      return FLinearColor::White;
	}
}

EAsdaPkColorTier UAsdaPkSubsystem::GetColorTier() const
{
	return ComputeColorTier(PkPoints, BlueUntilPlatformSeconds);
}

FLinearColor UAsdaPkSubsystem::GetNameplateColor() const
{
	return ColorForTier(GetColorTier());
}

void UAsdaPkSubsystem::SetRemotePkState(int32 UserIdx, EAsdaPkMode NewMode, int32 NewPoints, float BlueRemainingSec)
{
	if (!IsFeatureEnabled() || UserIdx < 0) { return; }
	FAsdaRemotePkState& R = RemoteStates.FindOrAdd(UserIdx);
	R.Mode = NewMode;
	R.PkPoints = FMath::Max(0, NewPoints);
	R.BlueUntilPlatformSeconds = (BlueRemainingSec > 0.f) ? (FPlatformTime::Seconds() + BlueRemainingSec) : 0.0;
}

EAsdaPkColorTier UAsdaPkSubsystem::GetRemoteColorTier(int32 UserIdx) const
{
	if (!IsFeatureEnabled()) { return EAsdaPkColorTier::White; }
	if (const FAsdaRemotePkState* R = RemoteStates.Find(UserIdx))
	{
		return ComputeColorTier(R->PkPoints, R->BlueUntilPlatformSeconds);
	}
	return EAsdaPkColorTier::White;
}

EAsdaPkColorTier UAsdaPkSubsystem::GetBaseColorTier() const
{
	return ComputeColorTier(PkPoints, 0.0);
}

EAsdaPkColorTier UAsdaPkSubsystem::GetRemoteBaseColorTier(int32 UserIdx) const
{
	if (!IsFeatureEnabled()) { return EAsdaPkColorTier::White; }
	if (const FAsdaRemotePkState* R = RemoteStates.Find(UserIdx))
	{
		return ComputeColorTier(R->PkPoints, 0.0);
	}
	return EAsdaPkColorTier::White;
}

bool UAsdaPkSubsystem::IsRemoteBlueFlagged(int32 UserIdx) const
{
	if (!IsFeatureEnabled()) { return false; }
	if (const FAsdaRemotePkState* R = RemoteStates.Find(UserIdx))
	{
		return R->BlueUntilPlatformSeconds > FPlatformTime::Seconds();
	}
	return false;
}

FLinearColor UAsdaPkSubsystem::GetRemoteNameplateColor(int32 UserIdx) const
{
	return ColorForTier(GetRemoteColorTier(UserIdx));
}

bool UAsdaPkSubsystem::IsRemoteFlagged(int32 UserIdx) const
{
	return IsRemoteBlueFlagged(UserIdx);
}

bool UAsdaPkSubsystem::TogglePkMode(int32 PlayerLevel, FString& OutError)
{
	if (!IsFeatureEnabled())
	{
		OutError = TEXT("PK system is currently disabled.");
		return false;
	}
	if (PlayerLevel < MinPkLevel)
	{
		OutError = FString::Printf(TEXT("PK mode requires Level %d or higher."), MinPkLevel);
		return false;
	}

	CurrentMode = (CurrentMode == EAsdaPkMode::Pk) ? EAsdaPkMode::Peace : EAsdaPkMode::Pk;
	OnPkStateChanged.Broadcast();
	return true;
}

void UAsdaPkSubsystem::SetPkStateFromServer(EAsdaPkMode NewMode, int32 NewPoints, float BlueRemainingSec)
{
	if (!IsFeatureEnabled()) { return; }
	CurrentMode = NewMode;
	PkPoints = FMath::Max(0, NewPoints);
	BlueUntilPlatformSeconds = (BlueRemainingSec > 0.f) ? (FPlatformTime::Seconds() + BlueRemainingSec) : 0.0;
	OnPkStateChanged.Broadcast();
}

int32 UAsdaPkSubsystem::ComputeDropItemCount(int32 TradeableCandidateCount, EAsdaPkColorTier Tier, FRandomStream& Rng)
{
	if (TradeableCandidateCount <= 0) { return 0; }
	if (Tier != EAsdaPkColorTier::Red && Tier != EAsdaPkColorTier::Black) { return 0; }
	const int32 MinDrop = (Tier == EAsdaPkColorTier::Black) ? 2 : 1;
	const int32 MaxDrop = FMath::Min(3, TradeableCandidateCount);
	const int32 ClampedMin = FMath::Min(MinDrop, MaxDrop);
	return Rng.RandRange(ClampedMin, MaxDrop);
}

int32 UAsdaPkSubsystem::ComputeStackDropAmount(int32 StackCount, FRandomStream& Rng)
{
	if (StackCount <= 0) { return 0; }
	if (StackCount == 1) { return 1; }
	const int32 Pct = Rng.RandRange(10, 30);
	return FMath::Clamp((StackCount * Pct + 99) / 100, 1, StackCount);
}
