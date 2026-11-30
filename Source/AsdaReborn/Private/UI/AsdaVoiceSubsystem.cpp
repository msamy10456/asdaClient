// UAsdaVoiceSubsystem - заглушка, см. заголовок.
#include "UI/AsdaVoiceSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogAsdaVoice, Log, All);

void UAsdaVoiceSubsystem::SetSelfMuted(bool bMuted)
{
	if (bSelfMuted == bMuted) { return; }
	bSelfMuted = bMuted;
	UE_LOG(LogAsdaVoice, Log, TEXT("[voice] self muted = %d (stub, no audio)"), bMuted ? 1 : 0);
	// TODO(LiveKit): включить/выключить публикацию микрофона здесь.
	OnMuteChanged.Broadcast();
}

void UAsdaVoiceSubsystem::SetPeerMuted(int32 CharId, bool bMuted)
{
	if (bMuted == MutedPeers.Contains(CharId)) { return; }
	if (bMuted) { MutedPeers.Add(CharId); } else { MutedPeers.Remove(CharId); }
	UE_LOG(LogAsdaVoice, Log, TEXT("[voice] peer %d muted = %d (stub, no audio)"), CharId, bMuted ? 1 : 0);
	// TODO(LiveKit): отписаться от дорожки участника / обнулить громкость.
	OnMuteChanged.Broadcast();
}
