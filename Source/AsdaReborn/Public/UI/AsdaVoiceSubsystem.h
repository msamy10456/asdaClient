// UAsdaVoiceSubsystem - ЗАГЛУШКА голосового чата (ТОЛЬКО СОСТОЯНИЕ, ЗВУКА НЕТ, НЕ ПРОВЕРЕНО).
//   Хранит: заглушён ли мой микрофон и каких игроков (по CharId) я не слушаю локально.
//   Позже сюда подключается клиент LiveKit: SetSelfMuted -> отключить/включить публикацию микрофона,
//   SetPeerMuted -> отписаться от дорожки участника или обнулить громкость. UI панели отряда зовёт только эти методы.
//
// ЧТО ДОБАВИТЬ В РЕДАКТОРЕ (иначе кнопок не будет видно): открыть WBP_PARTY_WIN и в КАЖДУЮ из 6 строк отряда
//   добавить Button с именем PARTY_MIC00 ... PARTY_MIC05 (номер = номер строки, как у PARTY_NAME00..05).
//   Необязательно: TextBlock PARTY_MIC00_Text ... PARTY_MIC05_Text рядом (подпись "Mic" / "Mic X").
//   Кнопка должна лежать внутри группы строки PARTY_WIN{NN}_grp, чтобы прятаться вместе с ней.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AsdaVoiceSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE(FAsdaVoiceMuteChanged);

UCLASS()
class ASDAREBORN_API UAsdaVoiceSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	bool IsSelfMuted() const { return bSelfMuted; }
	void SetSelfMuted(bool bMuted);

	bool IsPeerMuted(int32 CharId) const { return MutedPeers.Contains(CharId); }
	void SetPeerMuted(int32 CharId, bool bMuted);

	/** Вызывается при любом изменении (для обновления UI). */
	FAsdaVoiceMuteChanged OnMuteChanged;

private:
	bool bSelfMuted = false;
	TSet<int32> MutedPeers;   // CharId игроков, заглушённых локально
};
