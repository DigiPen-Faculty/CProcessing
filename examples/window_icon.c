//---------------------------------------------------------
// file:	window_icon.c
//
// Example: the window's icon, and changing it while the program runs. The
// icon here shows your score, so you can see it in the taskbar while the
// window is minimized.
//
// Shows how to:
// - give the window an icon from a PNG file (CP_System_SetWindowIcon), here in
//   main before CP_Engine_Run, like the title (inside game_init works too)
// - draw an icon in code: draw into an image (CP_Image_BeginDrawing), save it
//   as a PNG (CP_Image_Save) and give that file to CP_System_SetWindowIcon
// - go back to the first icon, by giving the file's name again
//
// Keys: Space or a click scores a point, and the icon shows the score. R
// starts over, with the icon from the file again. Minimize the window, and
// look at the taskbar (Windows or Linux) or the Dock (macOS).
//
// The icon of the program's file in Explorer is a different thing: it is
// set when the program is built, from a resource file. "Giving your game an
// icon" in the documentation shows how.
//
// Try this:
// - Make the badge turn red for 5 points and more, then gold for 10 or more.
// - Show a "!" when the game is waiting for you to do something, as a chat
//   program does.
// - Draw a different shape, such as a heart or a star (CP_Graphics_BeginShape).
//
// See also: painting.c, for drawing into an image and saving it;
// window_options.c, for the rest of the window's settings.
//
// To run it, copy all of this text and paste it in place of everything in
// the template's main.c, then save and run ("Running an example" in
// examples/README.md says why not to copy the file itself). It needs
// icon.png in the assets folder, which the template includes.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DigiPen Institute of Technology and CProcessing contributors
//---------------------------------------------------------

#include "cprocessing.h"
#include <stdio.h>

// The icon made in code is saved here, in the folder the program runs from.
// The window keeps its own copy of an icon, but macOS reads the file when it
// needs it, so it stays until the program ends.
#define BADGE_FILE "score_icon.png"

int score;
CP_Color white;

// Draws a round badge with a number in it, saves it as a PNG, and gives the
// file to the window as its icon
void ShowScoreInIcon(int number)
{
	// An icon is square. 64 pixels is plenty for the taskbar and the title bar
	CP_Image badge = CP_Image_Create(64, 64);

	CP_Image_BeginDrawing(badge);
	// (0, 0) is the image's top left corner, and one unit is one pixel
	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(220, 50, 70, 255));
	CP_Graphics_DrawCircle(32.0f, 32.0f, 62.0f);

	char text[16];
	snprintf(text, sizeof(text), "%d", number);
	CP_Settings_Fill(white);
	CP_Settings_TextSize(number < 100 ? 40.0f : 28.0f);
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	CP_Font_DrawText(text, 32.0f, 34.0f);
	CP_Image_EndDrawing();

	CP_Image_Save(badge, BADGE_FILE);
	CP_Image_Free(&badge);
	CP_System_SetWindowIcon(BADGE_FILE);
}

void game_init(void)
{
	CP_System_SetWindowSize(800, 600);
	CP_System_SetWindowTitle("Window icon");

	score = 0;
}

void game_update(void)
{
	if (CP_Input_KeyTriggered(CP_KEY_SPACE) || CP_Input_MouseTriggered(CP_MOUSE_LEFT))
	{
		++score;
		ShowScoreInIcon(score);
	}
	if (CP_Input_KeyTriggered(CP_KEY_R))
	{
		score = 0;
		CP_System_SetWindowIcon("assets/icon.png");
	}

	CP_Graphics_ClearBackground(CP_Color_Create(30, 30, 50, 255));

	char text[32];
	snprintf(text, sizeof(text), "Score %d", score);
	CP_Settings_Fill(white);
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
	CP_Settings_TextSize(96.0f);
	CP_Font_DrawText(text, 400.0f, 240.0f);
	CP_Settings_TextSize(26.0f);
	CP_Font_DrawText("Space or click: score a point    R: start over", 400.0f, 380.0f);
	CP_Font_DrawText("Minimize the window and look at its icon", 400.0f, 420.0f);
}

void game_exit(void)
{
	remove(BADGE_FILE);
}

int main(void)
{
	white = CP_Color_Create(255, 255, 255, 255);

	// The icon can be chosen before the window exists: it is used when the
	// window opens
	CP_System_SetWindowIcon("assets/icon.png");
	CP_Engine_SetNextGameState(game_init, game_update, game_exit);
	CP_Engine_Run();
	return 0;
}
