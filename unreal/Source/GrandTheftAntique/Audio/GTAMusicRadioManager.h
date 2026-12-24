#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GTAMusicRadioManager.generated.h"

class UAudioComponent;
class USoundWaveProcedural;

/**
 * Real-time procedural 1960s Beatles-style Brit-Rock radio synthesizer & vintage SFX mixer
 * for UE 5.9 using USoundWaveProcedural (zero external audio asset dependencies).
 *
 * Stations:
 *   0: FM 64.5 Merseybeat Gold       (136 BPM 1964 Liverpool Brit-Rock — jangly 12-string, Hofner bass, Vox lead, Ringo groove)
 *   1: FM 67.0 Pepper Lane Psych-Pop (116 BPM 1967 Abbey Road sunshine pop-rock — tack piano, walking bass, brassy organ hook)
 *   2: FM 101.3 Blue Ridge Folk-Rock (124 BPM 1965 acoustic folk-rock cruising)
 *   3: Radio Off                     (Quiet countryside — SFX like VW horn & antique chimes remain active)
 */
UCLASS()
class GRANDTHEFTANTIQUE_API AGTAMusicRadioManager : public AActor
{
	GENERATED_BODY()

public:
	AGTAMusicRadioManager();

	/** Returns the active music manager in the current world (if spawned by GTAGameMode). */
	static AGTAMusicRadioManager* Get(const UWorld* World);

	/** Trigger classic dual-tone vintage 1960s VW Bosch "MEEP-MEEP!" horn SFX. */
	void PlayVWHorn();

	/** Trigger bright cheerful vintage chime when picking up or banking an antique. */
	void PlayPickupChime();

	/** Trigger warm resonant mystical chord when decoding a cavern hieroglyphic. */
	void PlayClueChime();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	static constexpr int32 SampleRate = 22050;
	static constexpr int32 NumChannels = 2;

	UPROPERTY(VisibleAnywhere, Category = "GTA|Audio")
	TObjectPtr<UAudioComponent> StreamAudioComp;

	UPROPERTY()
	TObjectPtr<USoundWaveProcedural> StreamSoundWave;

	// Sequencer state
	int32 ActiveStation = 0;
	double SongTimeSec = 0.0;
	double CurrentMusicGain = 0.62;
	double TargetMusicGain = 0.62;

	// Vintage 1960s Abbey Road tape slapback delay ring buffer
	static constexpr int32 DelayBufLen = 4096;
	TArray<float> DelayBufferL;
	TArray<float> DelayBufferR;
	int32 DelayWriteIdx = 0;

	// Deterministic pseudo-random noise state for drums (snare / hi-hat / tambourine)
	uint32 NoiseState = 0x19640209u;

	// Active one-shot SFX timers (< 0 means inactive)
	double HornTimeSec = -1.0;
	double ChimeTimeSec = -1.0;
	double ClueChimeTimeSec = -1.0;

	// Reusable PCM chunk buffer
	TArray<int16> PcmChunk;

	void SynthesizeAndQueueChunk(int32 NumFrames);
	float NextWhiteNoise();
	static float MidiToFreq(int32 MidiNote);
	static float SoftClip(float X);
};
