#include "Audio/GTAMusicRadioManager.h"

#include "Components/AudioComponent.h"
#include "Core/GTAGameState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
	struct FChordDef
	{
		int32 Notes[4];
		int32 BassRoot;
		int32 BassWalk[4]; // 4-step walking bass pattern per bar (quarter-note / eighth-note guide)
	};

	// Station 0: FM 64.5 "MERSEYBEAT GOLD" — 1964 Liverpool Brit-Rock (Key of G Major, 136 BPM, 16 bars)
	const FChordDef GMerseybeatChords[16] =
	{
		// Bars 0-3: Classic Merseybeat I - vi - IV - V7
		{ { 55, 59, 62, 67 }, 43, { 43, 47, 50, 52 } }, // G
		{ { 52, 55, 59, 64 }, 40, { 40, 43, 47, 50 } }, // Em
		{ { 48, 52, 55, 60 }, 36, { 36, 40, 43, 45 } }, // C
		{ { 50, 54, 57, 60 }, 38, { 38, 42, 45, 48 } }, // D7
		// Bars 4-7: I - iii - IV - V7
		{ { 55, 59, 62, 67 }, 43, { 43, 47, 50, 47 } }, // G
		{ { 54, 59, 62, 66 }, 47, { 47, 45, 42, 47 } }, // Bm
		{ { 48, 52, 55, 60 }, 36, { 36, 40, 43, 47 } }, // C
		{ { 50, 54, 57, 60 }, 38, { 38, 45, 42, 40 } }, // D7
		// Bars 8-11: Bridge (vi - IV - ii7 - V7)
		{ { 52, 55, 59, 64 }, 40, { 40, 47, 50, 47 } }, // Em
		{ { 48, 52, 55, 60 }, 36, { 36, 43, 48, 43 } }, // C
		{ { 52, 57, 60, 64 }, 45, { 45, 48, 52, 48 } }, // Am7
		{ { 50, 54, 57, 60 }, 38, { 38, 42, 45, 50 } }, // D7
		// Bars 12-15: Upbeat Chorus & Turnaround (IV - V - I - V7)
		{ { 48, 52, 55, 60 }, 36, { 36, 40, 43, 45 } }, // C
		{ { 50, 54, 57, 62 }, 38, { 38, 42, 45, 47 } }, // D
		{ { 55, 59, 62, 67 }, 43, { 43, 47, 50, 45 } }, // G
		{ { 50, 54, 57, 60 }, 38, { 38, 42, 45, 43 } }  // D7 turnaround
	};

	// Catchy 16-bar Merseybeat melody (8 eighth-note slots per bar; 0 = rest, -1 = hold previous note)
	const int32 GMerseybeatLead[16][8] =
	{
		{ 71, 71, 74, 71, 67, -1, 69, 71 }, // Bar 0 (G)
		{ 71, 67, 64, -1,  0, 67, 69, 71 }, // Bar 1 (Em)
		{ 72, 72, 74, 72, 71, 67, 64, -1 }, // Bar 2 (C)
		{ 69, -1, 71, 69, 66, -1,  0, 67 }, // Bar 3 (D7)
		{ 74, 74, 76, 74, 71, -1, 67, 71 }, // Bar 4 (G)
		{ 74, 71, 66, -1,  0, 71, 74, 76 }, // Bar 5 (Bm)
		{ 76, 74, 72, 71, 67, -1, 71, 72 }, // Bar 6 (C)
		{ 74, -1, 72, 69, 66, -1,  0, 71 }, // Bar 7 (D7)
		{ 76, -1, 76, 74, 71, -1, 67, 71 }, // Bar 8 (Em bridge!)
		{ 76, -1, 79, 76, 72, -1, 71, 72 }, // Bar 9 (C)
		{ 76, 74, 72, 69, 72, -1, 74, 76 }, // Bar 10 (Am7)
		{ 74, -1, -1, 72, 69, -1, 67, 69 }, // Bar 11 (D7)
		{ 72, 76, 79, 76, 72, -1, 74, 76 }, // Bar 12 (C chorus)
		{ 74, 78, 81, 78, 74, -1, 76, 74 }, // Bar 13 (D)
		{ 79, -1, 76, 74, 71, -1, 67, 71 }, // Bar 14 (G)
		{ 74, 72, 69, 66, 69, -1,  0,  0 }  // Bar 15 (D7)
	};

	// Station 1: FM 67.0 "PEPPER LANE PSYCH-POP" — 1967 Abbey Road Sunshine Brit-Rock (Key of D Major, 116 BPM, 16 bars)
	const FChordDef GPepperChords[16] =
	{
		{ { 50, 54, 57, 62 }, 38, { 38, 42, 45, 49 } }, // D
		{ { 49, 52, 57, 61 }, 45, { 45, 49, 52, 49 } }, // A
		{ { 54, 59, 62, 66 }, 47, { 47, 45, 42, 45 } }, // Bm
		{ { 54, 57, 61, 66 }, 42, { 42, 45, 49, 45 } }, // F#m
		{ { 55, 59, 62, 67 }, 43, { 43, 47, 50, 47 } }, // G
		{ { 50, 54, 57, 62 }, 38, { 38, 42, 45, 42 } }, // D
		{ { 55, 59, 62, 67 }, 43, { 43, 45, 47, 50 } }, // G
		{ { 52, 55, 57, 61 }, 45, { 45, 49, 52, 43 } }, // A7
		// Bridge with signature Beatles iv-minor (Gm) color chord!
		{ { 54, 59, 62, 66 }, 47, { 47, 50, 54, 50 } }, // Bm
		{ { 51, 54, 57, 59 }, 47, { 47, 45, 42, 39 } }, // B7
		{ { 52, 55, 59, 64 }, 40, { 40, 43, 47, 52 } }, // Em
		{ { 55, 58, 62, 67 }, 43, { 43, 46, 50, 46 } }, // Gm (classic Rubber Soul/Pepper bittersweet turn!)
		{ { 50, 54, 57, 62 }, 38, { 38, 42, 45, 50 } }, // D
		{ { 52, 55, 57, 61 }, 45, { 45, 49, 52, 49 } }, // A7
		{ { 55, 59, 62, 67 }, 43, { 43, 47, 45, 42 } }, // G
		{ { 52, 55, 57, 61 }, 45, { 45, 43, 42, 40 } }  // A7 walkdown
	};

	const int32 GPepperLead[16][8] =
	{
		{ 74, -1, 78, 76, 74, -1, 69, 74 }, // D
		{ 73, -1, 76, 73, 69, -1, 71, 73 }, // A
		{ 74, 71, 74, 78, 74, -1, 71, -1 }, // Bm
		{ 73, -1, 76, 73, 69, -1,  0, 71 }, // F#m
		{ 71, 74, 79, 78, 74, -1, 71, 74 }, // G
		{ 78, -1, 74, 69, 74, -1,  0, 74 }, // D
		{ 79, -1, 78, 74, 71, -1, 74, 76 }, // G
		{ 76, -1, 73, 69, 73, -1,  0, 74 }, // A7
		{ 78, -1, 78, 76, 74, -1, 71, 74 }, // Bm
		{ 78, -1, 75, 71, 75, -1, 78, -1 }, // B7
		{ 79, -1, 76, 71, 76, -1, 79, 76 }, // Em
		{ 79, -1, 77, 74, 70, -1, 74, 77 }, // Gm!
		{ 78, -1, 74, 69, 74, 78, 81, -1 }, // D
		{ 79, 76, 73, 69, 73, -1, 76, 73 }, // A7
		{ 74, 71, 67, 71, 74, -1, 76, 74 }, // G
		{ 73, -1, 76, 73, 69, -1,  0,  0 }  // A7
	};

	// Station 2: FM 101.3 "BLUE RIDGE MERSEY FOLK" — 1965 Acoustic Folk-Rock (Key of A Major, 124 BPM, 16 bars)
	const FChordDef GFolkChords[16] =
	{
		{ { 57, 61, 64, 69 }, 45, { 45, 49, 52, 49 } }, // A
		{ { 54, 57, 61, 66 }, 42, { 42, 45, 49, 45 } }, // F#m
		{ { 50, 54, 57, 62 }, 38, { 38, 42, 45, 42 } }, // D
		{ { 52, 56, 59, 62 }, 40, { 40, 44, 47, 44 } }, // E7
		{ { 57, 61, 64, 69 }, 45, { 45, 49, 52, 54 } }, // A
		{ { 56, 61, 64, 68 }, 49, { 49, 47, 44, 42 } }, // C#m
		{ { 50, 54, 57, 62 }, 38, { 38, 42, 45, 47 } }, // D
		{ { 52, 56, 59, 62 }, 40, { 40, 44, 47, 50 } }, // E7
		{ { 50, 54, 57, 62 }, 38, { 38, 45, 50, 45 } }, // D
		{ { 52, 56, 59, 64 }, 40, { 40, 47, 52, 47 } }, // E
		{ { 57, 61, 64, 69 }, 45, { 45, 49, 52, 49 } }, // A
		{ { 54, 57, 61, 66 }, 42, { 42, 45, 49, 45 } }, // F#m
		{ { 54, 59, 62, 66 }, 47, { 47, 50, 54, 50 } }, // Bm
		{ { 52, 56, 59, 62 }, 40, { 40, 44, 47, 49 } }, // E7
		{ { 57, 61, 64, 69 }, 45, { 45, 49, 52, 45 } }, // A
		{ { 52, 56, 59, 62 }, 40, { 40, 44, 47, 44 } }  // E7
	};

	const int32 GFolkLead[16][8] =
	{
		{ 73, 76, 73, 69, 73, -1, 76, 73 }, // A
		{ 73, 71, 69, 66, 69, -1, 71, 73 }, // F#m
		{ 74, -1, 76, 74, 73, 69, 66, -1 }, // D
		{ 71, -1, 73, 71, 68, -1,  0, 69 }, // E7
		{ 76, 76, 78, 76, 73, -1, 69, 73 }, // A
		{ 76, 73, 68, -1,  0, 73, 76, 78 }, // C#m
		{ 78, 76, 74, 73, 69, -1, 73, 74 }, // D
		{ 76, -1, 74, 71, 68, -1,  0, 73 }, // E7
		{ 74, 78, 81, 78, 74, -1, 76, 78 }, // D
		{ 76, 80, 83, 80, 76, -1, 78, 76 }, // E
		{ 81, -1, 78, 76, 73, -1, 69, 73 }, // A
		{ 76, 73, 69, 66, 69, -1, 73, 71 }, // F#m
		{ 74, -1, 71, 69, 74, -1, 76, 74 }, // Bm
		{ 76, -1, 74, 71, 68, -1, 71, 76 }, // E7
		{ 73, 76, 81, -1, 76, 73, 69, -1 }, // A
		{ 71, 74, 71, 68,  0,  0,  0,  0 }  // E7
	};

	// Warm plucked guitar / tack-piano harmonic voice (upper overtones decay faster than fundamental!)
	float EvalPluckedString(float Freq, float TimeSincePluck, float BrightDecay, float BodyDecay, bool bTwelveStringShimmer)
	{
		if (TimeSincePluck < 0.0f || TimeSincePluck > 1.6f)
		{
			return 0.0f;
		}
		const float Attack = FMath::Min(1.0f, TimeSincePluck * 180.0f);
		const float Env1 = Attack * FMath::Exp(-TimeSincePluck * BodyDecay);
		const float Env2 = Attack * FMath::Exp(-TimeSincePluck * (BodyDecay + BrightDecay));
		const float Env3 = Attack * FMath::Exp(-TimeSincePluck * (BodyDecay + BrightDecay * 2.1f));

		const float Ph = TWO_PI * Freq * TimeSincePluck;
		float Sig = FMath::Sin(Ph) * Env1 * 0.56f
			+ FMath::Sin(Ph * 2.0f) * Env2 * 0.28f
			+ FMath::Sin(Ph * 3.0f) * Env3 * 0.14f
			+ FMath::Sin(Ph * 4.0f) * Env3 * 0.06f;

		if (bTwelveStringShimmer)
		{
			// Iconic Rickenbacker 12-string octave chorus shimmer (slight +0.35% detune)
			const float ShimmerPh = TWO_PI * (Freq * 2.007f) * TimeSincePluck;
			Sig += FMath::Sin(ShimmerPh) * Env2 * 0.18f;
		}
		return Sig;
	}
}

AGTAMusicRadioManager::AGTAMusicRadioManager()
{
	PrimaryActorTick.bCanEverTick = true;

	StreamAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("StreamAudioComp"));
	RootComponent = StreamAudioComp;
	StreamAudioComp->bAutoActivate = false;
	StreamAudioComp->bIsUISound = true;
	StreamAudioComp->bAllowSpatialization = false;
}

AGTAMusicRadioManager* AGTAMusicRadioManager::Get(const UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<AGTAMusicRadioManager> It(World); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

void AGTAMusicRadioManager::BeginPlay()
{
	Super::BeginPlay();

	DelayBufferL.Init(0.0f, DelayBufLen);
	DelayBufferR.Init(0.0f, DelayBufLen);
	DelayWriteIdx = 0;

	StreamSoundWave = NewObject<USoundWaveProcedural>(this);
	if (StreamSoundWave)
	{
		StreamSoundWave->SetSampleRate(SampleRate);
		StreamSoundWave->NumChannels = NumChannels;
		StreamSoundWave->Duration = INDEFINITELY_LOOPING_DURATION;
		StreamSoundWave->SoundGroup = SOUNDGROUP_Music;
		StreamSoundWave->bLooping = false;

		// Pre-buffer 0.35s of warm Brit-Rock audio before starting playback so there's zero startup stutter
		SynthesizeAndQueueChunk(static_cast<int32>(SampleRate * 0.35f));

		if (StreamAudioComp)
		{
			StreamAudioComp->SetSound(StreamSoundWave);
			StreamAudioComp->SetVolumeMultiplier(0.90f);
			StreamAudioComp->Play();
		}
	}
}

void AGTAMusicRadioManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!StreamSoundWave || !StreamAudioComp)
	{
		return;
	}

	// Sync active radio station & zone ducking from GameState
	if (const UWorld* World = GetWorld())
	{
		if (const AGTAGameState* GS = World->GetGameState<AGTAGameState>())
		{
			if (GS->RadioStationIndex != ActiveStation)
			{
				ActiveStation = GS->RadioStationIndex;
				SongTimeSec = 0.0;
			}
			const bool bRadioOff = (ActiveStation >= 3);
			const bool bInCavern = GS->CurrentZone.Equals(TEXT("CAVERN"), ESearchCase::IgnoreCase);
			TargetMusicGain = bRadioOff ? 0.0 : (bInCavern ? 0.36 : 0.64);
		}
	}

	// Keep ~0.35s–0.55s of stereo PCM queued ahead for silky glitch-free playback
	const int32 BytesPerFrame = NumChannels * static_cast<int32>(sizeof(int16));
	const int32 MinQueuedBytes = static_cast<int32>(SampleRate * 0.38f) * BytesPerFrame;
	const int32 ChunkFrames = static_cast<int32>(SampleRate * 0.14f);

	int32 SafetyChunks = 0;
	while (StreamSoundWave->GetAvailableAudioByteCount() < MinQueuedBytes && SafetyChunks < 3)
	{
		SynthesizeAndQueueChunk(ChunkFrames);
		++SafetyChunks;
	}

	if (!StreamAudioComp->IsPlaying())
	{
		StreamAudioComp->Play();
	}
}

void AGTAMusicRadioManager::PlayVWHorn()
{
	HornTimeSec = 0.0;
}

void AGTAMusicRadioManager::PlayPickupChime()
{
	ChimeTimeSec = 0.0;
}

void AGTAMusicRadioManager::PlayClueChime()
{
	ClueChimeTimeSec = 0.0;
}

float AGTAMusicRadioManager::NextWhiteNoise()
{
	NoiseState = NoiseState * 1664525u + 1013904223u;
	return (static_cast<float>(NoiseState >> 8) / 8388608.0f) - 1.0f;
}

float AGTAMusicRadioManager::MidiToFreq(int32 MidiNote)
{
	return 440.0f * FMath::Pow(2.0f, static_cast<float>(MidiNote - 69) / 12.0f);
}

float AGTAMusicRadioManager::SoftClip(float X)
{
	// Warm vintage Vox AC30 tube saturation curve (fast tanh approximation)
	const float Clamped = FMath::Clamp(X, -3.0f, 3.0f);
	const float X2 = Clamped * Clamped;
	return Clamped * (27.0f + X2) / (27.0f + 9.0f * X2);
}

void AGTAMusicRadioManager::SynthesizeAndQueueChunk(int32 NumFrames)
{
	if (!StreamSoundWave || NumFrames <= 0)
	{
		return;
	}

	PcmChunk.SetNumUninitialized(NumFrames * NumChannels);

	const double InvSR = 1.0 / static_cast<double>(SampleRate);
	const int32 Station = FMath::Clamp(ActiveStation, 0, 3);

	const double Bpm = (Station == 0) ? 136.0 : ((Station == 1) ? 116.0 : 124.0);
	const double BeatSec = 60.0 / Bpm;
	const double EighthSec = BeatSec * 0.5;
	const double BarSec = BeatSec * 4.0;
	const double SongLoopSec = BarSec * 16.0;

	const FChordDef* Chords = (Station == 0) ? GMerseybeatChords : ((Station == 1) ? GPepperChords : GFolkChords);
	const int32 (*LeadGrid)[8] = (Station == 0) ? GMerseybeatLead : ((Station == 1) ? GPepperLead : GFolkLead);

	// Abbey Road stereo tape slapback tap offsets (88ms Left, 114ms Right)
	constexpr int32 DelayTapL = 1940;
	constexpr int32 DelayTapR = 2514;

	for (int32 f = 0; f < NumFrames; ++f)
	{
		// Smooth gain ramping so station/mute changes never click
		CurrentMusicGain += (TargetMusicGain - CurrentMusicGain) * 0.0012;

		float DryL = 0.0f;
		float DryR = 0.0f;

		if (CurrentMusicGain > 0.0005 && Station < 3)
		{
			const double LoopT = FMath::Fmod(SongTimeSec, SongLoopSec);
			const int32 BarIdx = FMath::Clamp(static_cast<int32>(LoopT / BarSec), 0, 15);
			const double BarT = LoopT - static_cast<double>(BarIdx) * BarSec;
			const int32 EighthIdx = FMath::Clamp(static_cast<int32>(BarT / EighthSec), 0, 7);
			const double EighthT = BarT - static_cast<double>(EighthIdx) * EighthSec;
			const int32 BeatIdx = EighthIdx / 2;
			const double BeatT = BarT - static_cast<double>(BeatIdx) * BeatSec;

			const FChordDef& Chord = Chords[BarIdx];

			// -----------------------------------------------------------------
			// 1. JANGLY 12-STRING RICKENBACKER RHYTHM GUITAR / ABBEY ROAD TACK PIANO
			// -----------------------------------------------------------------
			// Authentic Merseybeat syncopated strum hits on eighth slots: 0, 2, 3, 5, 6, 7
			static const float StrumSlots[6] = { 0.0f, 2.0f, 3.0f, 5.0f, 6.0f, 7.0f };
			static const float StrumAccent[6] = { 1.0f, 0.78f, 0.62f, 0.85f, 0.72f, 0.58f };

			float RhythmSig = 0.0f;
			const float BrightDecay = (Station == 1) ? 5.5f : 7.5f; // Brighter crisp tack-piano on Station 1
			const float BodyDecay = (Station == 2) ? 4.2f : 5.2f;   // Ringing acoustic on Station 2
			const bool bTwelveString = (Station == 0);

			for (int32 s = 0; s < 6; ++s)
			{
				const float Dt = static_cast<float>(BarT - StrumSlots[s] * EighthSec);
				if (Dt >= 0.0f && Dt < 0.72f)
				{
					const bool bUpstroke = (s == 2 || s == 5);
					for (int32 n = 0; n < 4; ++n)
					{
						// 9ms pick-rake stagger across strings for realistic guitar strum!
						const int32 StringOrder = bUpstroke ? (3 - n) : n;
						const float StringT = Dt - static_cast<float>(StringOrder) * 0.009f;
						if (StringT >= 0.0f)
						{
							const float Freq = MidiToFreq(Chord.Notes[n]);
							RhythmSig += EvalPluckedString(Freq, StringT, BrightDecay, BodyDecay, bTwelveString) * (0.20f * StrumAccent[s]);
						}
					}
				}
			}
			// Subtle warm Vox tube grit on rhythm guitar
			RhythmSig = SoftClip(RhythmSig * 1.25f) * 0.42f;

			// -----------------------------------------------------------------
			// 2. BOUNCY PAUL-STYLE HOFNER VIOLIN WALKING BASS
			// -----------------------------------------------------------------
			const int32 BassNote = Chord.BassWalk[BeatIdx];
			const float BassFreq = MidiToFreq(BassNote);
			const float BT = static_cast<float>(BeatT);
			const float BassEnv = FMath::Min(1.0f, BT * 140.0f) * FMath::Exp(-BT * 4.4f);
			const float BassPh = TWO_PI * BassFreq * BT;
			// Woody warm hollow-body Hofner tone (strong fundamental + soft 2nd + tiny pluck transient)
			const float BassSig = (FMath::Sin(BassPh) * 0.76f
				+ FMath::Sin(BassPh * 2.0f) * 0.24f * FMath::Exp(-BT * 6.0f)
				+ FMath::Sin(BassPh * 3.0f) * 0.08f * FMath::Exp(-BT * 12.0f)) * BassEnv * 0.40f;

			// -----------------------------------------------------------------
			// 3. BRITISH-INVASION TWIN-HARMONY LEAD GUITAR / VOX ORGAN HOOK
			// -----------------------------------------------------------------
			// Resolve active melody note (supporting -1 hold across multiple eighth slots!)
			int32 ActiveMidi = LeadGrid[BarIdx][EighthIdx];
			double NoteAge = EighthT;
			int32 ScanIdx = EighthIdx;
			while (ActiveMidi == -1 && ScanIdx > 0)
			{
				--ScanIdx;
				NoteAge += EighthSec;
				ActiveMidi = LeadGrid[BarIdx][ScanIdx];
			}

			float LeadSig = 0.0f;
			if (ActiveMidi > 0)
			{
				const float LeadFreq = MidiToFreq(ActiveMidi);
				const float HarmFreq = MidiToFreq(ActiveMidi - 4); // Classic Beatlemania lower-3rd harmony!
				const float NT = static_cast<float>(NoteAge);
				const float Vibrato = 1.0f + 0.0045f * FMath::Sin(TWO_PI * 5.6f * static_cast<float>(SongTimeSec));
				const float Env = FMath::Min(1.0f, NT * 95.0f) * FMath::Exp(-NT * ((Station == 1) ? 2.6f : 3.4f));

				// Main singing Brit-Rock lead voice
				const float Ph1 = TWO_PI * (LeadFreq * Vibrato) * static_cast<float>(SongTimeSec);
				const float Voice1 = FMath::Sin(Ph1) * 0.62f
					+ FMath::Sin(Ph1 * 2.0f) * 0.24f
					+ FMath::Sin(Ph1 * 3.0f) * 0.10f * FMath::Exp(-NT * 5.0f);

				// Subtle warm twin-harmony voice (louder on Chorus bars 12-15!)
				const float HarmGain = (BarIdx >= 12) ? 0.38f : 0.18f;
				const float Ph2 = TWO_PI * (HarmFreq * Vibrato) * static_cast<float>(SongTimeSec);
				const float Voice2 = (FMath::Sin(Ph2) * 0.68f + FMath::Sin(Ph2 * 2.0f) * 0.22f) * HarmGain;

				LeadSig = SoftClip((Voice1 + Voice2) * Env * 1.15f) * 0.28f;
			}

			// -----------------------------------------------------------------
			// 4. RINGO-STYLE 1960s LUDWIG DRUM KIT & TAMBOURINE SHIMMER
			// -----------------------------------------------------------------
			const float Noise = NextWhiteNoise();
			float DrumSig = 0.0f;

			// Punchy Kick Drum on Beat 1 (slot 0), syncopated 2& (slot 3 on Station 0), and Beat 3 (slot 4)
			const bool bKickSlot = (EighthIdx == 0) || (EighthIdx == 4) || (Station == 0 && EighthIdx == 3);
			if (bKickSlot && EighthT < 0.16)
			{
				const float KT = static_cast<float>(EighthT);
				const float KickFreq = 50.0f + 92.0f * FMath::Exp(-KT * 38.0f);
				const float KickEnv = FMath::Exp(-KT * 22.0f);
				DrumSig += FMath::Sin(TWO_PI * KickFreq * KT) * KickEnv * 0.42f;
			}

			// Crisp Snare + Merseybeat Handclap backbeat on Beats 2 (slot 2) and 4 (slot 6)
			if ((EighthIdx == 2 || EighthIdx == 6) && EighthT < 0.14)
			{
				const float ST = static_cast<float>(EighthT);
				const float SnareBody = FMath::Sin(TWO_PI * 195.0f * ST) * FMath::Exp(-ST * 34.0f) * 0.22f;
				const float SnareSnap = Noise * FMath::Exp(-ST * 28.0f) * ((Station == 2) ? 0.16f : 0.28f);
				DrumSig += SnareBody + SnareSnap;
			}

			// Swinging Hi-Hat / Tambourine shimmer on every eighth note
			if (EighthT < 0.055)
			{
				const float HT = static_cast<float>(EighthT);
				const float HatAccent = (EighthIdx % 2 == 1) ? 0.11f : 0.065f;
				DrumSig += Noise * FMath::Exp(-HT * 65.0f) * HatAccent;
			}

			// Stereo panning (classic 1960s Abbey Road stereo spread: Rhythm left-warm, Lead right-warm, Bass/Drums center!)
			const float Gain = static_cast<float>(CurrentMusicGain);
			DryL = (RhythmSig * 0.78f + LeadSig * 0.48f + BassSig * 0.75f + DrumSig * 0.72f) * Gain;
			DryR = (RhythmSig * 0.52f + LeadSig * 0.82f + BassSig * 0.75f + DrumSig * 0.72f) * Gain;

			SongTimeSec += InvSR;
		}

		// -----------------------------------------------------------------
		// 5. ABBEY ROAD TAPE SLAPBACK ECHO (Warm stereo room feel)
		// -----------------------------------------------------------------
		const int32 ReadL = (DelayWriteIdx - DelayTapL + DelayBufLen) & (DelayBufLen - 1);
		const int32 ReadR = (DelayWriteIdx - DelayTapR + DelayBufLen) & (DelayBufLen - 1);
		const float EchoL = DelayBufferR[ReadR] * 0.17f;
		const float EchoR = DelayBufferL[ReadL] * 0.17f;
		DelayBufferL[DelayWriteIdx] = DryL + EchoL * 0.35f;
		DelayBufferR[DelayWriteIdx] = DryR + EchoR * 0.35f;
		DelayWriteIdx = (DelayWriteIdx + 1) & (DelayBufLen - 1);

		float OutL = DryL + EchoL;
		float OutR = DryR + EchoR;

		// -----------------------------------------------------------------
		// 6. VINTAGE ONE-SHOT SFX (VW Bosch Horn, Pickup Chime, Cavern Clue Chime)
		// -----------------------------------------------------------------
		if (HornTimeSec >= 0.0)
		{
			// Classic double-beep 1960s VW Beetle Bosch dual-tone horn (415 Hz + 523 Hz, "MEEP-MEEP!")
			const float HT = static_cast<float>(HornTimeSec);
			const bool bBeep1 = (HT >= 0.0f && HT < 0.15f);
			const bool bBeep2 = (HT >= 0.21f && HT < 0.44f);
			if (bBeep1 || bBeep2)
			{
				const float LocalT = bBeep1 ? HT : (HT - 0.21f);
				const float Dur = bBeep1 ? 0.15f : 0.23f;
				const float Env = FMath::Min(1.0f, LocalT * 80.0f) * FMath::Min(1.0f, (Dur - LocalT) * 50.0f);
				const float H1 = FMath::Sin(TWO_PI * 415.0f * HT) + 0.45f * FMath::Sin(TWO_PI * 830.0f * HT) + 0.25f * FMath::Sin(TWO_PI * 1245.0f * HT);
				const float H2 = FMath::Sin(TWO_PI * 523.0f * HT) + 0.45f * FMath::Sin(TWO_PI * 1046.0f * HT) + 0.25f * FMath::Sin(TWO_PI * 1569.0f * HT);
				const float HornSig = SoftClip((H1 + H2) * 0.38f) * Env * 0.42f;
				OutL += HornSig;
				OutR += HornSig;
			}
			HornTimeSec += InvSR;
			if (HornTimeSec > 0.48)
			{
				HornTimeSec = -1.0;
			}
		}

		if (ChimeTimeSec >= 0.0)
		{
			// Bright rising G-B-D-G antique treasure bell arpeggio!
			static const float ChimeFreqs[4] = { 784.0f, 987.77f, 1174.66f, 1567.98f };
			const float CT = static_cast<float>(ChimeTimeSec);
			float ChimeSig = 0.0f;
			for (int32 i = 0; i < 4; ++i)
			{
				const float T = CT - i * 0.065f;
				if (T >= 0.0f && T < 0.50f)
				{
					ChimeSig += FMath::Sin(TWO_PI * ChimeFreqs[i] * T) * FMath::Exp(-T * 7.5f) * 0.16f;
				}
			}
			OutL += ChimeSig;
			OutR += ChimeSig;
			ChimeTimeSec += InvSR;
			if (ChimeTimeSec > 0.72)
			{
				ChimeTimeSec = -1.0;
			}
		}

		if (ClueChimeTimeSec >= 0.0)
		{
			// Warm mystical fifth-chord shimmer for decoded ancient hieroglyphics
			static const float ClueFreqs[3] = { 440.0f, 659.25f, 880.0f };
			const float CT = static_cast<float>(ClueChimeTimeSec);
			float ClueSig = 0.0f;
			for (int32 i = 0; i < 3; ++i)
			{
				const float T = CT - i * 0.09f;
				if (T >= 0.0f && T < 0.90f)
				{
					ClueSig += FMath::Sin(TWO_PI * ClueFreqs[i] * T) * FMath::Exp(-T * 3.8f) * 0.14f;
				}
			}
			OutL += ClueSig;
			OutR += ClueSig;
			ClueChimeTimeSec += InvSR;
			if (ClueChimeTimeSec > 1.15)
			{
				ClueChimeTimeSec = -1.0;
			}
		}

		// Final gentle master limiter -> 16-bit signed PCM stereo
		const float FinalL = SoftClip(OutL * 0.92f);
		const float FinalR = SoftClip(OutR * 0.92f);
		PcmChunk[f * 2 + 0] = static_cast<int16>(FMath::Clamp(FinalL * 30000.0f, -32760.0f, 32760.0f));
		PcmChunk[f * 2 + 1] = static_cast<int16>(FMath::Clamp(FinalR * 30000.0f, -32760.0f, 32760.0f));
	}

	StreamSoundWave->QueueAudio(
		reinterpret_cast<const uint8*>(PcmChunk.GetData()),
		PcmChunk.Num() * static_cast<int32>(sizeof(int16)));
}
