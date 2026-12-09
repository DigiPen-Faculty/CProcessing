//------------------------------------------------------------------------------
// file:	CP_Sound.c
// author:	Daniel Hamilton, Andrea Ellinger, Justin Chambers
// brief:	Load, play and manipulate sound files
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2019-2026 DigiPen Institute of Technology and CProcessing contributors
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
// Include Files:
//------------------------------------------------------------------------------

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cprocessing.h"
#include "Internal_Sound.h"
#include "Internal_File.h"
#include "Internal_System.h"
#include "Internal_SoundLogic.h"
#include "vect.h"

//------------------------------------------------------------------------------
// Defines and Internal Variables:
//------------------------------------------------------------------------------

#define CP_INITIAL_SOUND_CAPACITY 12

VECT_GENERATE_TYPE(CP_Sound)

static Soloud* _soloud_system = NULL;

static int result = 0;

static vect_CP_Sound* sound_vector = NULL;

static CP_VoiceGroup_Struct voice_groups[CP_SOUND_GROUP_MAX] = { 0 };

// CP_SOUND_GROUP_ALL: a volume and a pitch over every group, multiplied in
// last (a sound is heard at its own times its group's times this)
static float master_volume = 1.0f;
static float master_pitch = 1.0f;

// The own volume and pitch of each playing sound (see Internal_SoundLogic.h)
static CP_SVL_Table voice_table;

// The instances most recently stopped with CP_SoundInstance_Stop, so that Pause and
// Resume can say a stopped sound can't carry on (a pilot of the lessons
// found Resume after Stop silent, with nothing said). A sound that finished
// by itself says nothing: pausing every sound for a pause menu can reach
// some of those, and that isn't a mistake. A SoLoud handle has a count of
// plays in it, so it isn't used again for about a million plays, and a match
// is that same play of the sound.
#define CP_STOPPED_REMEMBERED 16
static CP_SoundInstance stopped_instances[CP_STOPPED_REMEMBERED];
static unsigned int stopped_next = 0;

//------------------------------------------------------------------------------
// SoLoud Helper Functions:
//------------------------------------------------------------------------------

static void SL_Sound_Release(CP_Sound sound)
{
	if (sound->type == SL_AUDIOSOURCE_STREAM)
	{
		WavStream_destroy((WavStream*)sound->sound);
	}
	else
	{
		Wav_destroy((Wav*)sound->sound);
	}
}

//------------------------------------------------------------------------------
// Internal Functions:
//------------------------------------------------------------------------------

static bool CP_VoiceIsAlive(void* user, unsigned int handle)
{
	(void)user;
	return Soloud_isValidVoiceHandle(_soloud_system, handle) != 0;
}

// Was this instance playing until CP_SoundInstance_Stop ended it?
static bool CP_WasStopped(CP_SoundInstance instance)
{
	if (Soloud_isValidVoiceHandle(_soloud_system, instance))
	{
		return false;
	}
	for (int i = 0; i < CP_STOPPED_REMEMBERED; ++i)
	{
		if (stopped_instances[i] == instance)
		{
			return true;
		}
	}
	return false;
}

// Give SoLoud a voice's own volume times its group's
static void CP_ApplyVoiceVolume(void* user, const CP_SVL_Voice* voice)
{
	(void)user;
	Soloud_setVolume(_soloud_system, voice->handle, CP_SVL_Combine(CP_SVL_Combine(voice->volume, voice_groups[voice->group].volume), master_volume));
}

// Give SoLoud a voice's own pitch times its group's
static void CP_ApplyVoicePitch(void* user, const CP_SVL_Voice* voice)
{
	(void)user;
	Soloud_setRelativePlaySpeed(_soloud_system, voice->handle, CP_SVL_Combine(CP_SVL_Combine(voice->pitch, voice_groups[voice->group].pitch), master_pitch));
}

static bool CP_IsValidSoundGroup(CP_SOUND_GROUP group)
{
	return group >= 0 && group < CP_SOUND_GROUP_MAX;
}

static CP_Sound CP_CheckIfSoundIsLoaded(const char* filepath, SL_AUDIOSOURCE_TYPE type)
{
	if (!sound_vector)
	{
		return NULL;
	}

	for (unsigned i = 0; i < sound_vector->size; ++i)
	{
		CP_Sound snd = vect_at_CP_Sound(sound_vector, i);
		// a sound loaded whole and the same file streamed are different sounds
		if (snd && snd->type == type && !strcmp(filepath, snd->filepath))
		{
			return snd;
		}
	}

	return NULL;
}

void CP_Sound_Init(void)
{
	// Allocate the initial vector size for loaded sounds
	sound_vector = vect_init_CP_Sound(CP_INITIAL_SOUND_CAPACITY);
	voice_table.count = 0;
	master_volume = 1.0f;
	master_pitch = 1.0f;

	// Default group settings (kept even if no audio device is available so the
	// group getters still report sensible values)
	for (unsigned index = 0; index < CP_SOUND_GROUP_MAX; ++index)
	{
		voice_groups[index].handle = 0;
		voice_groups[index].volume = 1.0f;
		voice_groups[index].pitch = 1.0f;
	}

	// Create the SoLoud system
	_soloud_system = Soloud_create();
	result = Soloud_init(_soloud_system);

	if (result != 0)
	{
		// No usable audio device (e.g. a headless machine or CI runner).
		// Sound becomes a silent no-op rather than taking the program down:
		// every CP_Sound function checks for a NULL system.
		CP_Warn("no sound device could be opened (%s), so sound is off for this run.", Soloud_getErrorString(_soloud_system, result));
		Soloud_destroy(_soloud_system);
		_soloud_system = NULL;
		return;
	}
	// Create the channel groups (for stopping/pausing and controlling pitch and volume on a per group basis)
	for (unsigned index = 0; index < CP_SOUND_GROUP_MAX; ++index)
	{
		unsigned int voicegroup_handle = Soloud_createVoiceGroup(_soloud_system);
		voice_groups[index].handle = voicegroup_handle;
		voice_groups[index].volume = 1.0f;
		voice_groups[index].pitch = 1.0f;
	}
}

void CP_Sound_ReportLoaded(CP_Report* report)
{
	if (!sound_vector) return;

	for (unsigned i = 0; i < sound_vector->size; ++i)
	{
		CP_Sound sound = vect_at_CP_Sound(sound_vector, i);
		if (sound)
		{
			CP_Report_AddAsset(report, sound->type == SL_AUDIOSOURCE_STREAM ? "music" : "sound", sound->filepath, sound->ref_count);
		}
	}
}

void CP_Sound_Shutdown(void)
{
	if (_soloud_system != NULL)
	{
		// Stop all current sounds
		CP_SoundGroup_Stop(CP_SOUND_GROUP_ALL);
	}

	if (sound_vector != NULL)
	{
		// Free sounds
		for (unsigned i = 0; i < sound_vector->size; ++i)
		{
			CP_Sound sound = vect_at_CP_Sound(sound_vector, i);
			// Release the sound from SoLoud
			SL_Sound_Release(sound);
			// Free the struct's memory
			free(sound);
		}

		// Free lists
		vect_free(sound_vector);
		sound_vector = NULL;
	}

	if (_soloud_system != NULL)
	{
		// Release system
		Soloud_deinit(_soloud_system);
		Soloud_destroy(_soloud_system);
		_soloud_system = NULL;
	}
}

// What CP_Sound_Load reads, for its messages
#define CP_SOUND_FORMATS "WAV, OGG, MP3 and FLAC files"

CP_Sound CP_Sound_LoadInternal(const char* filepath, bool streamFromDisc)
{
	const char* function = streamFromDisc ? "CP_Sound_LoadStream" : "CP_Sound_Load";
	if (!CP_Engine_IsStarted())
	{
		if (CP_Message_FirstTimeFor("before CP_Engine_Run", function))
		{
			CP_Warn("%s was called before CP_Engine_Run, so it loaded nothing. Load sounds in a game state's init function.", function);
		}
		return NULL;
	}
	// With no sound device, nothing loads (a message said so as the program started)
	if (!_soloud_system || !sound_vector)
	{
		return NULL;
	}
	if (!filepath || filepath[0] == '\0')
	{
		file_warnLoadFailed(function, filepath, "a sound", CP_SOUND_FORMATS);
		return NULL;
	}

	CP_Sound sound = NULL;

	// Check if the sound is already loaded: share it, and count the load so
	// one CP_Sound_Free doesn't free it for every other load of the file
	sound = CP_CheckIfSoundIsLoaded(filepath, streamFromDisc ? SL_AUDIOSOURCE_STREAM : SL_AUDIOSOURCE_WAV);
	if (sound)
	{
		if (sound->ref_count < INT_MAX)
		{
			++sound->ref_count;
		}
		file_warnLoadedOften(function, "CP_Sound_Free", filepath, sound->ref_count);
		return sound;
	}

	// Allocate memory for the struct
	sound = (CP_Sound)malloc(sizeof(CP_Sound_Struct));
	if (!sound)
	{
		// TODO handle error
		return NULL;
	}

	// Create the SoLoud sound, from the current folder or else next to the program
	char resolved[CP_PATH_MAX];
	const char* path = file_resolveAssetPath(filepath, resolved, sizeof(resolved));
	if (streamFromDisc)
	{
		// TODO: move error checking up here so we can release SL memory
		WavStream* wavstream = WavStream_create();
		result = WavStream_load(wavstream, path);
		sound->sound = (AudioSource*)wavstream;
		sound->type = SL_AUDIOSOURCE_STREAM;
	}
	else
	{
		// TODO: move error checking up here so we can release SL memory
		Wav* wav = Wav_create();
		result = Wav_load(wav, path);
		sound->sound = (AudioSource*)wav;
		sound->type = SL_AUDIOSOURCE_WAV;
	}
	if (result != 0)
	{
		// release the SoLoud object as well as our struct (file missing or unreadable)
		SL_Sound_Release(sound);
		free(sound);
		file_warnLoadFailed(function, filepath, "a sound", CP_SOUND_FORMATS);
		return NULL;
	}

	// Set filepath string for cache checking
	CP_StringCopy(sound->filepath, CP_PATH_MAX, filepath);
	sound->ref_count = 1;

	// Add it to the list
	vect_push_CP_Sound(sound_vector, sound);

	return sound;
}

//------------------------------------------------------------------------------
// Library Functions:
//------------------------------------------------------------------------------

CP_API CP_Sound CP_Sound_Load(const char* filepath)
{
	return CP_Sound_LoadInternal(filepath, false);
}

CP_API CP_Sound CP_Sound_LoadStream(const char* filepath)
{
	return CP_Sound_LoadInternal(filepath, true);
}

CP_API void CP_Sound_Free(CP_Sound* sound)
{
	if (sound == NULL || *sound == NULL || sound_vector == NULL)
	{
		return;
	}

	// Find the sound in the list
	for (unsigned i = 0; i < sound_vector->size; ++i)
	{
		// Check if this pointer is the same as the one we're looking for
		if (vect_at_CP_Sound(sound_vector, i) == *sound)
		{
			// another load of the same file still uses it
			if (--(*sound)->ref_count > 0)
			{
				*sound = NULL;
				return;
			}

			// Remove the sound from the list
			vect_rem_CP_Sound(sound_vector, i);
			// Release the sound from SoLoud
			SL_Sound_Release((*sound));
			// Free the struct's memory
			free(*sound);
			*sound = NULL;
			return;
		}
	}

	// TODO: handle error - we reached the end of the list without finding the sound
}

// A NULL sound is ignored, with a message once per function (DESIGN.md,
// "Messages"): usually a load that failed, which printed why. Without a sound
// device every load gives NULL, and that was said as the program started.
CP_API CP_SoundInstance CP_Sound_Play(CP_Sound sound)
{
	if (sound == NULL)
	{
		if (_soloud_system)
		{
			CP_WARN_ONCE("CP_Sound_Play was given no sound (NULL). Was it loaded? If its load failed, a message above says why.");
		}
		return 0;
	}

	if (sound->type == SL_AUDIOSOURCE_STREAM)
	{
		return CP_Sound_PlayAdvanced(sound, 1.0f, 1.0f, true, CP_SOUND_GROUP_MUSIC);
	}
	return CP_Sound_PlayAdvanced(sound, 1.0f, 1.0f, false, CP_SOUND_GROUP_SFX);
}

CP_API CP_SoundInstance CP_Sound_PlayAdvanced(CP_Sound sound, float volume, float pitch, bool looping, CP_SOUND_GROUP group)
{
	if (sound == NULL)
	{
		if (_soloud_system)
		{
			CP_WARN_ONCE("CP_Sound_PlayAdvanced was given no sound (NULL). Was it loaded? If its load failed, a message above says why.");
		}
		return 0;
	}
	if (group == CP_SOUND_GROUP_ALL)
	{
		// ALL is for CP_SoundGroup_ functions: a sound plays in one group
		CP_WARN_ONCE("CP_Sound_PlayAdvanced was given CP_SOUND_GROUP_ALL, but a sound plays in one group, so it played in CP_SOUND_GROUP_SFX. CP_SOUND_GROUP_ALL is for the CP_SoundGroup_ functions, like CP_SoundGroup_Pause.");
		group = CP_SOUND_GROUP_SFX;
	}
	if (!CP_IsValidSoundGroup(group) || _soloud_system == NULL)
	{
		return 0;
	}

	// Tell the sound to loop
	if (sound->type == SL_AUDIOSOURCE_STREAM)
	{
		WavStream_setLooping(sound->sound, looping);
	}
	else
	{
		Wav_setLooping(sound->sound, looping);
	}

	// A negative volume would mean "SoLoud's default" to SoLoud
	if (volume < 0.0f)
		volume = 0.0f;

	// Start the sound paused so we can set parameters on it
	unsigned int voice = Soloud_playEx(_soloud_system, sound->sound, CP_SVL_Combine(CP_SVL_Combine(volume, voice_groups[group].volume), master_volume), 0, true, 0);
	Soloud_addVoiceToGroup(_soloud_system, voice_groups[group].handle, voice);

	// The voice plays at its own pitch times its group's pitch
	// (0.5 is half pitch, 2.0 is double pitch). Joining a group doesn't give
	// a voice the group's pitch (a SoLoud voice group is only a list of
	// voices), so it's set here even when the sound's own pitch is 1.0.
	// New voices start at 1.0, so only a different speed needs setting.
	if (pitch < 0.0f)
		pitch = 0.0f;
	const float speed = CP_SVL_Combine(CP_SVL_Combine(pitch, voice_groups[group].pitch), master_pitch);
	if (speed != 1.0f)
	{
		result = Soloud_setRelativePlaySpeed(_soloud_system, voice, speed);
	}

	// Remember its own volume and pitch, to combine with its group's again
	// whenever either changes
	CP_SVL_Add(&voice_table, voice, (int)group, volume, pitch, CP_VoiceIsAlive, NULL);

	// Resume playing the sound
	Soloud_setPause(_soloud_system, voice, false);
	// TODO: handle error

	return voice;
}

CP_API bool CP_SoundInstance_IsPlaying(CP_SoundInstance instance)
{
	// An instance stops being valid when its sound finishes or is stopped.
	// A paused instance is still valid, so it still counts as playing.
	if (_soloud_system == NULL || instance == 0)
	{
		return false;
	}
	return Soloud_isValidVoiceHandle(_soloud_system, instance);
}

CP_API void CP_SoundInstance_Stop(CP_SoundInstance instance)
{
	if (_soloud_system && instance != 0)
	{
		if (Soloud_isValidVoiceHandle(_soloud_system, instance))
		{
			stopped_instances[stopped_next % CP_STOPPED_REMEMBERED] = instance;
			++stopped_next;
		}
		Soloud_stop(_soloud_system, instance);
		CP_SVL_Remove(&voice_table, instance);
	}
}

CP_API void CP_SoundInstance_Pause(CP_SoundInstance instance)
{
	if (_soloud_system && instance != 0)
	{
		if (CP_WasStopped(instance))
		{
			CP_WARN_ONCE("CP_SoundInstance_Pause was given a sound that CP_SoundInstance_Stop had stopped, so nothing happened. A stopped sound is over: there's nothing to pause. To pause and carry on later, use CP_SoundInstance_Pause instead of CP_SoundInstance_Stop.");
		}
		Soloud_setPause(_soloud_system, instance, true);
	}
}

CP_API void CP_SoundInstance_Resume(CP_SoundInstance instance)
{
	if (_soloud_system && instance != 0)
	{
		if (CP_WasStopped(instance))
		{
			CP_WARN_ONCE("CP_SoundInstance_Resume was given a sound that CP_SoundInstance_Stop had stopped, so nothing happened. A stopped sound is over and can't carry on: play it again, or pause it with CP_SoundInstance_Pause instead of stopping it.");
		}
		Soloud_setPause(_soloud_system, instance, false);
	}
}

CP_API void CP_SoundInstance_SetVolume(CP_SoundInstance instance, float volume)
{
	if (_soloud_system && instance != 0)
	{
		if (volume < 0.0f)
		{
			volume = 0.0f;
		}
		// Its own volume: what is heard is this times its group's
		CP_SVL_Voice* voice = CP_SVL_Find(&voice_table, instance);
		if (voice)
		{
			voice->volume = volume;
			CP_ApplyVoiceVolume(NULL, voice);
		}
	}
}

CP_API float CP_SoundInstance_GetVolume(CP_SoundInstance instance)
{
	// Its own volume, as last set: not multiplied by its group's. An instance
	// that has finished, or was never playing (0), reads as the normal 1.
	CP_SVL_Voice* voice = _soloud_system ? CP_SVL_Find(&voice_table, instance) : NULL;
	if (voice && CP_VoiceIsAlive(NULL, instance))
	{
		return voice->volume;
	}
	return 1.0f;
}

CP_API float CP_SoundInstance_GetPitch(CP_SoundInstance instance)
{
	CP_SVL_Voice* voice = _soloud_system ? CP_SVL_Find(&voice_table, instance) : NULL;
	if (voice && CP_VoiceIsAlive(NULL, instance))
	{
		return voice->pitch;
	}
	return 1.0f;
}

CP_API void CP_SoundInstance_SetPitch(CP_SoundInstance instance, float pitch)
{
	if (_soloud_system && instance != 0)
	{
		if (pitch < 0.0f)
		{
			pitch = 0.0f;
		}
		// Its own pitch: what is heard is this times its group's
		CP_SVL_Voice* voice = CP_SVL_Find(&voice_table, instance);
		if (voice)
		{
			voice->pitch = pitch;
			CP_ApplyVoicePitch(NULL, voice);
		}
	}
}

// The CP_SoundGroup_ functions take one group, or CP_SOUND_GROUP_ALL for every
// sound (and, for volume and pitch, a master over every group)
CP_API void CP_SoundGroup_Pause(CP_SOUND_GROUP group)
{
	if (!_soloud_system)
	{
		return;
	}
	if (group == CP_SOUND_GROUP_ALL)
	{
		Soloud_setPauseAll(_soloud_system, true);
	}
	else if (CP_IsValidSoundGroup(group))
	{
		Soloud_setPause(_soloud_system, voice_groups[group].handle, true);
	}
}

CP_API void CP_SoundGroup_Resume(CP_SOUND_GROUP group)
{
	if (!_soloud_system)
	{
		return;
	}
	if (group == CP_SOUND_GROUP_ALL)
	{
		Soloud_setPauseAll(_soloud_system, false);
	}
	else if (CP_IsValidSoundGroup(group))
	{
		Soloud_setPause(_soloud_system, voice_groups[group].handle, false);
	}
}

CP_API void CP_SoundGroup_Stop(CP_SOUND_GROUP group)
{
	if (!_soloud_system)
	{
		return;
	}
	if (group == CP_SOUND_GROUP_ALL)
	{
		Soloud_stopAll(_soloud_system);
	}
	else if (CP_IsValidSoundGroup(group))
	{
		Soloud_stop(_soloud_system, voice_groups[group].handle);
	}
}

CP_API void CP_SoundGroup_SetVolume(CP_SOUND_GROUP group, float volume)
{
	if (volume < 0)
	{
		volume = 0;
	}
	if (group == CP_SOUND_GROUP_ALL)
	{
		master_volume = volume;
		if (_soloud_system)
		{
			// Every sound: its own times its group's times the new master
			for (int each = 0; each < CP_SOUND_GROUP_MAX; ++each)
			{
				CP_SVL_ApplyToGroup(&voice_table, each, CP_VoiceIsAlive, NULL, CP_ApplyVoiceVolume, NULL);
			}
		}
	}
	else if (CP_IsValidSoundGroup(group))
	{
		voice_groups[group].volume = volume;
		if (_soloud_system)
		{
			// Every sound in the group: its own volume times the new group volume
			CP_SVL_ApplyToGroup(&voice_table, (int)group, CP_VoiceIsAlive, NULL, CP_ApplyVoiceVolume, NULL);
		}
	}
}

CP_API float CP_SoundGroup_GetVolume(CP_SOUND_GROUP group)
{
	if (group == CP_SOUND_GROUP_ALL)
	{
		return master_volume;
	}
	if (CP_IsValidSoundGroup(group))
	{
		return voice_groups[group].volume;
	}
	return 1.0f;
}

CP_API void CP_SoundGroup_SetPitch(CP_SOUND_GROUP group, float pitch)
{
	if (pitch < 0)
	{
		pitch = 0;
	}
	if (group == CP_SOUND_GROUP_ALL)
	{
		master_pitch = pitch;
		if (_soloud_system)
		{
			// Every sound: its own times its group's times the new master
			for (int each = 0; each < CP_SOUND_GROUP_MAX; ++each)
			{
				CP_SVL_ApplyToGroup(&voice_table, each, CP_VoiceIsAlive, NULL, CP_ApplyVoicePitch, NULL);
			}
		}
	}
	else if (CP_IsValidSoundGroup(group))
	{
		voice_groups[group].pitch = pitch;
		if (_soloud_system)
		{
			// Every sound in the group: its own pitch times the new group pitch
			CP_SVL_ApplyToGroup(&voice_table, (int)group, CP_VoiceIsAlive, NULL, CP_ApplyVoicePitch, NULL);
		}
	}
}

CP_API float CP_SoundGroup_GetPitch(CP_SOUND_GROUP group)
{
	if (group == CP_SOUND_GROUP_ALL)
	{
		return master_pitch;
	}
	if (CP_IsValidSoundGroup(group))
	{
		return voice_groups[group].pitch;
	}
	return 1.0f;
}
