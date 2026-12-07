//---------------------------------------------------------
// file:	pause_menu.c
//
// Example: a game with a pause menu (Resume, Restart, Quit) that leaves the
// game exactly as it was.
//
// Shows how to:
// - pause with a state of its own, and come back without starting over:
//   the game's exit function does nothing, and the way back is
//   CP_Engine_SetNextGameState(NULL, game_update, game_exit), with NULL where
//   the game's init would go
// - use the canvas, which keeps the last picture of the game when the pause
//   begins: a screenshot in the pause's init is the frozen game
// - draw a menu over that picture: the picture, a dark cover, then the menu
//   again every frame, so the highlight can follow the mouse and the keys
// - choose with the mouse (hover and click) or the keyboard (Up, Down, Enter)
// - quit with CP_Engine_Terminate
//
// The game: collect the glowing dots with the arrow keys or WASD. Escape or P
// pauses.
//
// Try this:
// - Add a fourth choice, "Options", that opens a state of its own and comes
//   back to the pause.
// - Count the seconds played, and show that the clock stops during the pause.
// - Another way to build the same thing: one "master" state that runs the
//   game and the pause itself, as functions it calls, with a variable saying
//   which one is on (lesson 11 builds a state manager like that).
//
// See also: game_states.c, for a game with a menu and a game over;
// state_effects.c, for a pause that blurs the game and turns the music down.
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

void game_init(void);
void game_update(void);
void game_exit(void);
void pause_init(void);
void pause_update(void);
void pause_exit(void);

#define DOT_COUNT  6
#define ITEM_COUNT 3

CP_Color white;

// The game's values. They are globals, so they are still there after a
// pause: nothing in the game's exit clears them.
CP_Vector player;
CP_Vector dots[DOT_COUNT];
int score;

// The pause menu
const char* items[ITEM_COUNT] = { "Resume", "Restart", "Quit" };
int selected;
CP_Image frozen; // the game's last picture

void PlaceDot(int i)
{
	dots[i] = CP_Vector_Set(CP_Random_RangeFloat(40.0f, 760.0f), CP_Random_RangeFloat(60.0f, 560.0f));
}

void DrawGame(void)
{
	CP_Graphics_ClearBackground(CP_Color_Create(25, 35, 55, 255));
	CP_Settings_NoStroke();
	for (int i = 0; i < DOT_COUNT; ++i)
	{
		CP_Settings_Fill(CP_Color_Create(255, 210, 60, 70));
		CP_Graphics_DrawCircle(dots[i].x, dots[i].y, 44.0f);
		CP_Settings_Fill(CP_Color_Create(255, 210, 60, 255));
		CP_Graphics_DrawCircle(dots[i].x, dots[i].y, 20.0f);
	}
	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Settings_Fill(white);
	CP_Graphics_DrawRect(player.x, player.y, 26.0f, 26.0f);

	char text[40];
	snprintf(text, sizeof(text), "Dots %d", score);
	CP_Settings_Fill(white);
	CP_Settings_TextSize(24.0f);
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_TOP);
	CP_Font_DrawText(text, 12.0f, 10.0f);
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_RIGHT, CP_TEXT_ALIGN_V_TOP);
	CP_Font_DrawText("Esc or P: pause", CP_System_GetWindowWidth() - 12.0f, 10.0f);
}

//---------------------------------------------------------
// THE GAME
//---------------------------------------------------------
void game_init(void)
{
	// Runs when a new game begins: on the way in, and on Restart. It does not
	// run when the pause hands the game back, so this is the only place the
	// values are reset.
	player = CP_Vector_Set(400.0f, 300.0f);
	for (int i = 0; i < DOT_COUNT; ++i)
	{
		PlaceDot(i);
	}
	score = 0;
}

void game_update(void)
{
	const float dt = CP_System_GetDt();

	if (CP_Input_KeyTriggered(CP_KEY_ESCAPE) || CP_Input_KeyTriggered(CP_KEY_P))
	{
		CP_Engine_SetNextGameState(pause_init, pause_update, pause_exit);
		return; // the last picture drawn stays on the canvas
	}

	CP_Vector move = CP_Vector_Zero();
	if (CP_Input_KeyDown(CP_KEY_LEFT) || CP_Input_KeyDown(CP_KEY_A)) move.x -= 1.0f;
	if (CP_Input_KeyDown(CP_KEY_RIGHT) || CP_Input_KeyDown(CP_KEY_D)) move.x += 1.0f;
	if (CP_Input_KeyDown(CP_KEY_UP) || CP_Input_KeyDown(CP_KEY_W)) move.y -= 1.0f;
	if (CP_Input_KeyDown(CP_KEY_DOWN) || CP_Input_KeyDown(CP_KEY_S)) move.y += 1.0f;
	if (move.x != 0.0f || move.y != 0.0f)
	{
		player = CP_Vector_Add(player, CP_Vector_Scale(CP_Vector_Normalize(move), 260.0f * dt));
	}

	for (int i = 0; i < DOT_COUNT; ++i)
	{
		if (CP_Vector_Distance(dots[i], player) < 30.0f)
		{
			++score;
			PlaceDot(i);
		}
	}

	DrawGame();
}

void game_exit(void)
{
	// Empty on purpose. This runs when the game goes to the pause, and the
	// pause needs everything as it is. (A game that loads images or sounds
	// would free them here, and skip that when it is only pausing: see
	// state_effects.c.)
}

//---------------------------------------------------------
// THE PAUSE MENU
//---------------------------------------------------------
void pause_init(void)
{
	// The canvas still holds the game's last picture, so this screenshot is
	// the frozen game. The menu is redrawn every frame, so the picture has
	// to be put back under it each time.
	frozen = CP_Image_Screenshot(0, 0, CP_System_GetWindowWidth(), CP_System_GetWindowHeight());
	selected = 0;
}

// The middle of choice `i`, going down the window
float ItemY(int i)
{
	return 300.0f + i * 60.0f;
}

void pause_update(void)
{
	const float width = (float)CP_System_GetWindowWidth();
	const float height = (float)CP_System_GetWindowHeight();
	const float mouseX = CP_Input_GetMouseX();
	const float mouseY = CP_Input_GetMouseY();

	// The keyboard moves the highlight, and so does the mouse, when it
	// moves over a choice
	if (CP_Input_KeyTriggered(CP_KEY_DOWN) || CP_Input_KeyTriggered(CP_KEY_S))
	{
		selected = (selected + 1) % ITEM_COUNT;
	}
	if (CP_Input_KeyTriggered(CP_KEY_UP) || CP_Input_KeyTriggered(CP_KEY_W))
	{
		selected = (selected + ITEM_COUNT - 1) % ITEM_COUNT;
	}
	bool clicked = false;
	for (int i = 0; i < ITEM_COUNT; ++i)
	{
		const bool over = mouseX > width / 2.0f - 140.0f && mouseX < width / 2.0f + 140.0f &&
						  mouseY > ItemY(i) - 25.0f && mouseY < ItemY(i) + 25.0f;
		if (over)
		{
			selected = i;
			clicked = CP_Input_MouseTriggered(CP_MOUSE_LEFT);
		}
	}

	// Escape or P also closes the pause
	int chosen = -1;
	if (clicked || CP_Input_KeyTriggered(CP_KEY_ENTER))
	{
		chosen = selected;
	}
	if (CP_Input_KeyTriggered(CP_KEY_ESCAPE) || CP_Input_KeyTriggered(CP_KEY_P))
	{
		chosen = 0;
	}

	if (chosen == 0)
	{
		// Resume: NULL where the game's init would go, so the game carries
		// on with the values it has. (The game's update and exit differ
		// from the pause's, so the change happens.)
		CP_Engine_SetNextGameState(NULL, game_update, game_exit);
		return;
	}
	if (chosen == 1)
	{
		// Restart: this time the game's init is given, so it runs
		CP_Engine_SetNextGameState(game_init, game_update, game_exit);
		return;
	}
	if (chosen == 2)
	{
		CP_Engine_Terminate();
		return;
	}

	// Draw: the frozen game, a dark cover, and the menu
	CP_Settings_ImageMode(CP_POSITION_CORNER);
	CP_Image_Draw(frozen, 0.0f, 0.0f, width, height, 255);
	CP_Settings_NoStroke();
	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Settings_Fill(CP_Color_Create(0, 0, 0, 150));
	CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, width, height);

	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	CP_Settings_Fill(white);
	CP_Settings_TextSize(72.0f);
	CP_Font_DrawText("PAUSED", width / 2.0f, 190.0f);

	CP_Settings_TextSize(32.0f);
	for (int i = 0; i < ITEM_COUNT; ++i)
	{
		if (i == selected)
		{
			CP_Settings_Fill(CP_Color_Create(255, 210, 60, 255));
			CP_Graphics_DrawRect(width / 2.0f, ItemY(i), 280.0f, 50.0f);
			CP_Settings_Fill(CP_Color_Create(25, 35, 55, 255));
		}
		else
		{
			CP_Settings_Fill(white);
		}
		CP_Font_DrawText(items[i], width / 2.0f, ItemY(i));
	}
}

void pause_exit(void)
{
	CP_Image_Free(&frozen);
}

int main(void)
{
	CP_System_SetWindowSize(800, 600);
	CP_System_SetWindowTitle("Pause menu");
	white = CP_Color_Create(255, 255, 255, 255);

	CP_Engine_SetNextGameState(game_init, game_update, game_exit);
	CP_Engine_Run();
	return 0;
}
