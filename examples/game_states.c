//---------------------------------------------------------
// file:	game_states.c
//
// Example: a game with a menu, play, pause and game over.
//
// Shows how to:
// - give each part of the game its own init, update and exit functions
// - switch between them with CP_Engine_SetNextGameState
// - restart the current state with CP_Engine_SetNextGameStateForced
// - pause with a state of its own, and come back to the game where it was
//   (the game's init function is left off when it comes back, so nothing
//   starts over)
// - keep values, such as the best score, across states
// - give every state the same key, once, with CP_Engine_SetPreUpdateFunction
//
// The game: dodge the falling blocks with the mouse for as long as you can.
// F11 switches between fullscreen and a window, in every state.
//
// Try this:
// - Add a "How to play" state, reached from the menu with H.
// - Make the blocks fall faster the longer you survive.
//
// See also: pause_menu.c, which goes further with a pause menu; lesson 9.
//
// To run it, copy all of this text and paste it in place of everything in
// the template's main.c, then save and run ("Running an example" in
// examples/README.md says why not to copy the file itself).
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DigiPen Institute of Technology and CProcessing contributors
//---------------------------------------------------------

#include "cprocessing.h"
#include <stdio.h>

// Each state is three functions. They're declared here so any state can
// switch to any other, whatever order they're written in below.
void menu_init(void);
void menu_update(void);
void menu_exit(void);
void play_init(void);
void play_update(void);
void play_exit(void);
void pause_init(void);
void pause_update(void);
void pause_exit(void);
void game_over_init(void);
void game_over_update(void);
void game_over_exit(void);

// Values every state can use. A state's own values are set again in its
// init function each time the state starts.
float lastTime = 0.0f; // how long the last game lasted, in seconds
float bestTime = 0.0f;

CP_Color background;
CP_Color white;

// Text in the middle of the window, at a height
void DrawCenteredText(const char* text, float y, float size)
{
	CP_Settings_TextSize(size);
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	CP_Settings_Fill(white);
	CP_Font_DrawText(text, CP_System_GetWindowWidth() / 2.0f, y);
}

//-------------------------
// MENU

void menu_init(void)
{
}

void menu_update(void)
{
	CP_Graphics_ClearBackground(background);
	DrawCenteredText("DODGE", 200.0f, 80.0f);
	DrawCenteredText("Move the mouse to dodge the falling blocks", 300.0f, 24.0f);
	DrawCenteredText("Click or press Enter to play", 380.0f, 24.0f);

	if (CP_Input_MouseTriggered(CP_MOUSE_LEFT) || CP_Input_KeyTriggered(CP_KEY_ENTER))
	{
		// The switch happens at the start of the next frame: menu_exit runs,
		// then play_init, then play_update every frame
		CP_Engine_SetNextGameState(play_init, play_update, play_exit);
	}
}

void menu_exit(void)
{
}

//-------------------------
// PLAY

#define BLOCK_COUNT 8

CP_Vector blocks[BLOCK_COUNT];
float blockSpeeds[BLOCK_COUNT]; // pixels per second
const float blockSize = 40.0f;
const float playerSize = 30.0f;
float survivedTime;

// Put a block back above the top of the window, somewhere across it
void ResetBlock(int i)
{
	blocks[i] = CP_Vector_Set(CP_Random_RangeFloat(20.0f, CP_System_GetWindowWidth() - 20.0f), CP_Random_RangeFloat(-600.0f, -blockSize));
	blockSpeeds[i] = CP_Random_RangeFloat(150.0f, 350.0f);
}

void play_init(void)
{
	// Everything starts fresh each time play starts, including a restart
	for (int i = 0; i < BLOCK_COUNT; ++i)
	{
		ResetBlock(i);
	}
	survivedTime = 0.0f;
}

void play_update(void)
{
	// P pauses: go to the pause state. play_exit runs, but it has nothing to
	// clean up, so the blocks and the time stay where they are. (A state
	// that did clean up in its exit would lose that when it paused.)
	if (CP_Input_KeyTriggered(CP_KEY_P))
	{
		CP_Engine_SetNextGameState(pause_init, pause_update, pause_exit);
	}

	// R starts over. The next state is the current one, so
	// CP_Engine_SetNextGameState would do nothing; the Forced version runs
	// play_exit and play_init anyway.
	if (CP_Input_KeyTriggered(CP_KEY_R))
	{
		CP_Engine_SetNextGameStateForced(play_init, play_update, play_exit);
	}

	CP_Vector player = CP_Vector_Set(CP_Input_GetMouseX(), CP_System_GetWindowHeight() - 60.0f);

	float dt = CP_System_GetDt();
	survivedTime += dt;
	for (int i = 0; i < BLOCK_COUNT; ++i)
	{
		blocks[i].y += blockSpeeds[i] * dt;
		if (blocks[i].y > CP_System_GetWindowHeight() + blockSize)
		{
			ResetBlock(i);
		}

		// Hit? The block and the player overlap across and down.
		float reach = (blockSize + playerSize) / 2.0f;
		float dx = blocks[i].x - player.x;
		float dy = blocks[i].y - player.y;
		if (dx < reach && dx > -reach && dy < reach && dy > -reach)
		{
			lastTime = survivedTime;
			CP_Engine_SetNextGameState(game_over_init, game_over_update, game_over_exit);
		}
	}

	CP_Graphics_ClearBackground(background);
	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(230, 80, 60, 255));
	for (int i = 0; i < BLOCK_COUNT; ++i)
	{
		CP_Graphics_DrawRect(blocks[i].x, blocks[i].y, blockSize, blockSize);
	}
	CP_Settings_Fill(CP_Color_Create(80, 200, 255, 255));
	CP_Graphics_DrawRect(player.x, player.y, playerSize, playerSize);

	char text[60];
	snprintf(text, sizeof(text), "%.1f seconds", survivedTime);
	DrawCenteredText(text, 30.0f, 24.0f);
}

void play_exit(void)
{
}

//-------------------------
// PAUSE: a state of its own, with the game left as it was
//
// Going back to the game is the trick: the pause asks for the play state
// with NULL where play_init goes, so play_init doesn't run, and the blocks
// and the time are still in their variables. (It's a different state from
// the one with play_init, so the switch isn't ignored.)
//
// The window isn't cleared between frames, so the game's last picture is
// still there when the pause starts. The pause darkens it once and writes
// on it, and the game stays frozen behind the text.

void pause_init(void)
{
	float width = (float)CP_System_GetWindowWidth();
	float height = (float)CP_System_GetWindowHeight();
	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(0, 0, 0, 150));
	CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, width, height);

	DrawCenteredText("PAUSED", 250.0f, 60.0f);
	DrawCenteredText("P to keep playing, R to start over", 320.0f, 24.0f);
}

void pause_update(void)
{
	if (CP_Input_KeyTriggered(CP_KEY_P))
	{
		CP_Engine_SetNextGameState(NULL, play_update, play_exit);
	}
	if (CP_Input_KeyTriggered(CP_KEY_R))
	{
		// A new game: this time play_init does run
		CP_Engine_SetNextGameState(play_init, play_update, play_exit);
	}
}

void pause_exit(void)
{
}

//-------------------------
// GAME OVER

bool newBest;

void game_over_init(void)
{
	newBest = lastTime > bestTime;
	if (newBest)
	{
		bestTime = lastTime;
	}
}

void game_over_update(void)
{
	CP_Graphics_ClearBackground(background);

	char text[60];
	DrawCenteredText("GAME OVER", 200.0f, 70.0f);
	snprintf(text, sizeof(text), "You lasted %.1f seconds", lastTime);
	DrawCenteredText(text, 290.0f, 28.0f);
	if (newBest)
	{
		DrawCenteredText("A new best!", 330.0f, 24.0f);
	}
	else
	{
		snprintf(text, sizeof(text), "Best: %.1f seconds", bestTime);
		DrawCenteredText(text, 330.0f, 24.0f);
	}
	DrawCenteredText("Enter to play again, M for the menu", 420.0f, 24.0f);

	if (CP_Input_KeyTriggered(CP_KEY_ENTER))
	{
		CP_Engine_SetNextGameState(play_init, play_update, play_exit);
	}
	if (CP_Input_KeyTriggered(CP_KEY_M))
	{
		CP_Engine_SetNextGameState(menu_init, menu_update, menu_exit);
	}
}

void game_over_exit(void)
{
}

//-------------------------
// EVERY STATE

// CP_Engine_SetPreUpdateFunction runs a function every frame before the
// state's update, whichever state it is. Keys that work everywhere go here
// once, instead of in every state. It's for input like this, not drawing:
// the state's update clears the window after it.
// (CP_Engine_SetPostUpdateFunction runs one after the state's update, and
// that one can draw over everything: see state_effects.c. Draw only over
// states that clear the window every frame, which the pause here doesn't.)
void EveryState(void)
{
	if (CP_Input_KeyTriggered(CP_KEY_F11))
	{
		if (CP_System_IsFullscreen())
		{
			CP_System_SetWindowSize(800, 600);
		}
		else
		{
			CP_System_Fullscreen();
		}
	}
}

//-------------------------

int main(void)
{
	CP_System_SetWindowSize(800, 600);
	CP_System_SetWindowTitle("Game states");
	background = CP_Color_Create(30, 30, 50, 255);
	white = CP_Color_Create(255, 255, 255, 255);

	CP_Engine_SetPreUpdateFunction(EveryState);

	// The game starts at the menu
	CP_Engine_SetNextGameState(menu_init, menu_update, menu_exit);
	CP_Engine_Run();
	return 0;
}
