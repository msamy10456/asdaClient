#include "AsdaPkSubsystem.h"
#include "AsdaDevConsole.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

static void RunAsdaPkSelfTest(const TArray<FString>& Args)
{
	int32 Pass = 0, Fail = 0;
	auto Check = [&](bool bCond, const TCHAR* Name)
	{
		if (bCond) { ++Pass; }
		else
		{
			++Fail;
			UE_LOG(LogTemp, Error, TEXT("[PK-SELFTEST] FAIL: %s"), Name);
		}
	};

	UGameInstance* GI = nullptr;
	if (GEngine)
	{
		for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
		{
			if (Ctx.OwningGameInstance) { GI = Ctx.OwningGameInstance; break; }
		}
	}
	UAsdaPkSubsystem* Pk = GI ? GI->GetSubsystem<UAsdaPkSubsystem>() : NewObject<UAsdaPkSubsystem>();
	Check(Pk != nullptr, TEXT("PkSubsystem instance available"));
	if (!Pk) { return; }

	// 1. Level 20 gate
	FString Err;
	Check(!Pk->TogglePkMode(19, Err), TEXT("Level 19 blocked from enabling PK"));
	Check(Pk->GetPkMode() == EAsdaPkMode::Peace, TEXT("Mode stays Peace after Lv19 block"));
	Check(Pk->TogglePkMode(20, Err), TEXT("Level 20 allowed to enable PK"));
	Check(Pk->GetPkMode() == EAsdaPkMode::Pk, TEXT("Mode switched to PK at Lv20"));
	Check(Pk->TogglePkMode(20, Err), TEXT("Toggle back to Peace"));
	Check(Pk->GetPkMode() == EAsdaPkMode::Peace, TEXT("Mode switched back to Peace"));

	// 2. Color thresholds: White (<30), Blue (attacker 20s), Red (30..99), Black (100+)
	Pk->SetPkStateFromServer(EAsdaPkMode::Peace, 0, 0.f);
	Check(Pk->GetColorTier() == EAsdaPkColorTier::White, TEXT("0 pts -> White"));
	Pk->SetPkStateFromServer(EAsdaPkMode::Pk, 10, 20.f);
	Check(Pk->GetColorTier() == EAsdaPkColorTier::Blue, TEXT("10 pts + Blue timer -> Blue"));
	Pk->SetPkStateFromServer(EAsdaPkMode::Pk, 30, 0.f);
	Check(Pk->GetColorTier() == EAsdaPkColorTier::Red, TEXT("30 pts -> Red"));
	Pk->SetPkStateFromServer(EAsdaPkMode::Pk, 100, 0.f);
	Check(Pk->GetColorTier() == EAsdaPkColorTier::Black, TEXT("100 pts -> Black"));

	// 3. Tradeable drop count (1..3) & stackable drop % (10..30%)
	FRandomStream Rng(12345);
	Check(UAsdaPkSubsystem::ComputeDropItemCount(5, EAsdaPkColorTier::White, Rng) == 0, TEXT("White drops 0 items"));
	const int32 RedDrop = UAsdaPkSubsystem::ComputeDropItemCount(5, EAsdaPkColorTier::Red, Rng);
	Check(RedDrop >= 1 && RedDrop <= 3, TEXT("Red drops 1..3 items"));
	const int32 BlackDrop = UAsdaPkSubsystem::ComputeDropItemCount(5, EAsdaPkColorTier::Black, Rng);
	Check(BlackDrop >= 2 && BlackDrop <= 3, TEXT("Black drops 2..3 items"));
	const int32 StackDrop = UAsdaPkSubsystem::ComputeStackDropAmount(100, Rng);
	Check(StackDrop >= 10 && StackDrop <= 30, TEXT("Stack of 100 drops 10..30"));

	// 4. Kill-switch CVar isolation
	if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("asda.Feature.PkSystem")))
	{
		Var->Set(0);
		Check(!UAsdaPkSubsystem::IsFeatureEnabled(), TEXT("Kill-switch CVar disables PK"));
		Check(Pk->GetColorTier() == EAsdaPkColorTier::White, TEXT("Kill-switch forces White tier"));
		Check(!Pk->TogglePkMode(50, Err), TEXT("Kill-switch blocks PK toggle"));
		Var->Set(1);
		Check(UAsdaPkSubsystem::IsFeatureEnabled(), TEXT("Kill-switch CVar re-enables PK"));
	}

	UE_LOG(LogTemp, Display, TEXT("[PK-SELFTEST] Completed: Pass=%d Fail=%d"), Pass, Fail);
	if (Args.Contains(TEXT("quit")))
	{
		FPlatformMisc::RequestExitWithStatus(false, Fail == 0 ? 0 : 1);
	}
}

static FAutoConsoleCommand CmdAsdaPkSelfTest(
	TEXT("asda.SelfTest.PkSystem"),
	TEXT("Run offline PK System verification tests. Pass 'quit' to exit with status code."),
	FConsoleCommandWithArgsDelegate::CreateStatic(&RunAsdaPkSelfTest));

#endif
