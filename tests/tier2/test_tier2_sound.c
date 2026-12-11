// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DigiPen Institute of Technology and CProcessing contributors

// CP_Sound: no reliable way to assert "it sounds correct" automatically
// (06-test-suite-plan.md), so this covers load/free/play/pause/stop/resume
// not crashing (if Scn_SoundRoundTrip had crashed, this whole test binary
// would never have reached UNITY_BEGIN()) plus group volume/pitch
// round-tripping what was set.
#include "unity.h"
#include "tier2_capture.h"

void test_tier2_sound_group_volume_roundtrips(void)
{
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.3f, tier2_scalars.volumeAfterSet);
}

void test_tier2_sound_group_pitch_roundtrips(void)
{
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.5f, tier2_scalars.pitchAfterSet);
}

void test_tier2_sound_play_returns_an_instance_that_stops_one_sound(void)
{
	// See Scn_SoundRoundTrip (needs an audio device, or SoLoud's silent
	// fallback, to have loaded the sound at all)
	if (!tier2_scalars.soundLoaded)
	{
		TEST_IGNORE_MESSAGE("no sound loaded on this machine");
	}
	TEST_ASSERT_TRUE(tier2_scalars.instanceGiven);
	TEST_ASSERT_TRUE(tier2_scalars.playingAfterPlay);
	TEST_ASSERT_TRUE(tier2_scalars.playingAfterPauseResume);
	TEST_ASSERT_FALSE(tier2_scalars.playingAfterStop);
	TEST_ASSERT_TRUE(tier2_scalars.otherPlayingAfterStop);
}

void test_tier2_sound_all_is_a_master_over_every_group(void)
{
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.4f, tier2_scalars.masterVolumeAfterSet);
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.8f, tier2_scalars.masterPitchAfterSet);
	// the SFX group was set to 0.3 just before: the master didn't touch it
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.3f, tier2_scalars.groupVolumeUnderMaster);
}

void test_tier2_sound_instance_reads_back_its_own_volume_and_pitch(void)
{
	if (!tier2_scalars.soundLoaded)
	{
		TEST_IGNORE_MESSAGE("no sound loaded on this machine");
	}
	// its own value, not times its group's (SFX was 0.3 and 1.5)
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.7f, tier2_scalars.instanceVolumeAfterSet);
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.25f, tier2_scalars.instancePitchAfterSet);
}

void test_tier2_sound_instance_that_is_not_playing_reads_as_normal(void)
{
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, tier2_scalars.instanceVolumeAfterStop);
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, tier2_scalars.noInstanceVolume);
}

void test_tier2_sound_play_in_group_all_plays_in_sfx_and_says_so_once(void)
{
	const char* messages = tier2_scalars.messageGroupAll;
	const int sound = tier2_scalars.soundLoaded ? 1 : 0;
	TEST_ASSERT_EQUAL_INT_MESSAGE(sound, tier2_scalars.playedInAllGroup ? 1 : 0, messages);
	TEST_ASSERT_EQUAL_INT_MESSAGE(sound, tier2_CountText(messages, "CProcessing: CP_Sound_PlayAdvanced was given CP_SOUND_GROUP_ALL"), messages);
	TEST_ASSERT_EQUAL_INT_MESSAGE(sound, tier2_CountText(messages, "CProcessing: "), messages);
}

void test_tier2_sound_no_instance_is_not_playing_and_is_safe(void)
{
	TEST_ASSERT_TRUE(tier2_scalars.noInstanceIsNotPlaying);
}

// Pause and Resume of a sound that CP_SoundInstance_Stop ended: each says so, once,
// and a sound that ended another way says nothing (see Scn_SoundRoundTrip)
void test_tier2_sound_pause_or_resume_after_stop_says_so_once(void)
{
	const char* messages = tier2_scalars.messageStoppedSound;
	const int sound = tier2_scalars.soundLoaded ? 1 : 0;
	TEST_ASSERT_EQUAL_INT_MESSAGE(sound, tier2_CountText(messages, "CProcessing: CP_SoundInstance_Resume was given a sound that CP_SoundInstance_Stop had stopped"), messages);
	TEST_ASSERT_EQUAL_INT_MESSAGE(sound, tier2_CountText(messages, "CProcessing: CP_SoundInstance_Pause was given a sound that CP_SoundInstance_Stop had stopped"), messages);
	TEST_ASSERT_EQUAL_INT_MESSAGE(2 * sound, tier2_CountText(messages, "CProcessing: "), messages);
}
