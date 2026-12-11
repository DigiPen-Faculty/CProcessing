//---------------------------------------------------------
// file:	music_and_sounds.c
//
// Example: background music and sound effects.
//
// Shows how to:
// - stream music with CP_Sound_LoadStream, and load short sounds with
//   CP_Sound_Load
// - play music on a loop in the music group, and sound effects in the
//   effects group, so each group has its own volume
// - keep the instance that CP_Sound_PlayAdvanced returns, to pause, resume or
//   stop that one play of the sound (and to ask if it is still playing)
// - vary a sound effect's pitch so repeats don't sound the same
// - load sounds once, in init, and free them in exit
//
// Keys: 1, 2 and 3 play sound effects. M pauses and resumes the music, and S
// stops it or starts it again.
// Up and Down change the music volume, Left and Right the effects volume.
//
// Try this:
// - Play the coin sound when the player picks something up in one of the
//   other examples.
// - Slow the music down (CP_SoundGroup_SetPitch) while a key is held.
//
// See also: state_effects.c, for music that goes quiet under a pause and
// sound in slow motion; lesson 8.
//
// To run it, copy all of this text and paste it in place of everything in
// the template's main.c, then save and run ("Running an example" in
// examples/README.md says why not to copy the file itself). It needs
// Music.wav, Coin.wav, Jump.wav and Hit.wav in the assets folder, which the
// template includes.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DigiPen Institute of Technology and CProcessing contributors
//---------------------------------------------------------

#include "cprocessing.h"
#include <stdio.h>

CP_Sound music;
CP_Sound coinSound;
CP_Sound jumpSound;
CP_Sound hitSound;

// The music that is playing now. Each time you play a CP_Sound you get an
// instance: that one play, which you can pause, resume or stop on its own.
// (0 means "no instance".)
CP_SoundInstance musicInstance = 0;
bool musicPaused = false;
const char* lastEffect = "none yet";
float lastPitch = 1.0f;

// Play an effect at full volume, a random pitch between 0.9 and 1.1, not
// looping, in the effects group
void PlayEffect(CP_Sound sound, const char* name)
{
	lastPitch = CP_Random_RangeFloat(0.9f, 1.1f);
	lastEffect = name;
	CP_Sound_PlayAdvanced(sound, 1.0f, lastPitch, false, CP_SOUND_GROUP_SFX);
}

void game_init(void)
{
	CP_System_SetWindowSize(800, 600);
	CP_System_SetWindowTitle("Music and sounds");

	// Streaming reads the file a little at a time while it plays, which
	// suits long music. Short effects load all at once, so they start
	// instantly.
	music = CP_Sound_LoadStream("assets/Music.wav");
	coinSound = CP_Sound_Load("assets/Coin.wav");
	jumpSound = CP_Sound_Load("assets/Jump.wav");
	hitSound = CP_Sound_Load("assets/Hit.wav");

	// Start the music, looping, in the music group
	musicInstance = CP_Sound_PlayAdvanced(music, 1.0f, 1.0f, true, CP_SOUND_GROUP_MUSIC);
	CP_SoundGroup_SetVolume(CP_SOUND_GROUP_MUSIC, 0.6f);
}

void game_update(void)
{
	if (CP_Input_KeyTriggered(CP_KEY_1))
	{
		PlayEffect(coinSound, "coin");
	}
	if (CP_Input_KeyTriggered(CP_KEY_2))
	{
		PlayEffect(jumpSound, "jump");
	}
	if (CP_Input_KeyTriggered(CP_KEY_3))
	{
		PlayEffect(hitSound, "hit");
	}

	// M pauses or resumes the music, only while it's playing
	if (CP_Input_KeyTriggered(CP_KEY_M) && CP_SoundInstance_IsPlaying(musicInstance))
	{
		if (musicPaused)
		{
			CP_SoundInstance_Resume(musicInstance);
		}
		else
		{
			CP_SoundInstance_Pause(musicInstance);
		}
		musicPaused = !musicPaused;
	}

	// S stops the music, or starts it again from the beginning
	if (CP_Input_KeyTriggered(CP_KEY_S))
	{
		if (CP_SoundInstance_IsPlaying(musicInstance))
		{
			CP_SoundInstance_Stop(musicInstance);
		}
		else
		{
			musicInstance = CP_Sound_PlayAdvanced(music, 1.0f, 1.0f, true, CP_SOUND_GROUP_MUSIC);
		}
		musicPaused = false;
	}

	// Each group's volume, from 0 (silent) to 1 (full), in steps of 0.1
	float musicVolume = CP_SoundGroup_GetVolume(CP_SOUND_GROUP_MUSIC);
	float effectsVolume = CP_SoundGroup_GetVolume(CP_SOUND_GROUP_SFX);
	if (CP_Input_KeyTriggered(CP_KEY_UP))
	{
		musicVolume += 0.1f;
	}
	if (CP_Input_KeyTriggered(CP_KEY_DOWN))
	{
		musicVolume -= 0.1f;
	}
	if (CP_Input_KeyTriggered(CP_KEY_RIGHT))
	{
		effectsVolume += 0.1f;
	}
	if (CP_Input_KeyTriggered(CP_KEY_LEFT))
	{
		effectsVolume -= 0.1f;
	}
	CP_SoundGroup_SetVolume(CP_SOUND_GROUP_MUSIC, CP_Math_ClampFloat(musicVolume, 0.0f, 1.0f));
	CP_SoundGroup_SetVolume(CP_SOUND_GROUP_SFX, CP_Math_ClampFloat(effectsVolume, 0.0f, 1.0f));

	// Show what's going on, with a bar for each volume
	CP_Graphics_ClearBackground(CP_Color_Create(30, 30, 50, 255));
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Settings_NoStroke();
	CP_Settings_TextSize(24.0f);

	char text[100];
	const char* musicState = !CP_SoundInstance_IsPlaying(musicInstance) ? "stopped" : (musicPaused ? "paused" : "playing");
	snprintf(text, sizeof(text), "Music: %s, volume %.1f", musicState, CP_SoundGroup_GetVolume(CP_SOUND_GROUP_MUSIC));
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
	CP_Font_DrawText(text, 60.0f, 120.0f);
	CP_Settings_Fill(CP_Color_Create(80, 200, 255, 255));
	CP_Graphics_DrawRect(60.0f, 140.0f, 400.0f * CP_SoundGroup_GetVolume(CP_SOUND_GROUP_MUSIC), 20.0f);

	snprintf(text, sizeof(text), "Effects: volume %.1f    Last played: %s, pitch %.2f", CP_SoundGroup_GetVolume(CP_SOUND_GROUP_SFX), lastEffect, lastPitch);
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
	CP_Font_DrawText(text, 60.0f, 240.0f);
	CP_Settings_Fill(CP_Color_Create(255, 200, 60, 255));
	CP_Graphics_DrawRect(60.0f, 260.0f, 400.0f * CP_SoundGroup_GetVolume(CP_SOUND_GROUP_SFX), 20.0f);

	CP_Settings_Fill(CP_Color_Create(200, 200, 200, 255));
	CP_Font_DrawText("1, 2, 3: coin, jump, hit", 60.0f, 380.0f);
	CP_Font_DrawText("M: pause or resume the music    S: stop or start it", 60.0f, 420.0f);
	CP_Font_DrawText("Up and Down: music volume", 60.0f, 460.0f);
	CP_Font_DrawText("Left and Right: effects volume", 60.0f, 500.0f);
}

void game_exit(void)
{
	// Stop everything, then free each sound that init loaded
	CP_SoundGroup_Stop(CP_SOUND_GROUP_ALL);
	CP_Sound_Free(&music);
	CP_Sound_Free(&coinSound);
	CP_Sound_Free(&jumpSound);
	CP_Sound_Free(&hitSound);
}

int main(void)
{
	CP_Engine_SetNextGameState(game_init, game_update, game_exit);
	CP_Engine_Run();
	return 0;
}
