//---------------------------------------------------------
// file:	main.c
//
// Lesson 2: Shapes and the coordinate system.
// https://github.com/DigiPen-Faculty/CProcessing/wiki/Lesson-02-Shapes-and-Coordinates
//
// The lesson's steps build a street of your own. This is the program for
// its "Explore the lesson program" section: a sheet of every shape, drawn
// over the window's coordinates, with a red dot at the x and y each shape
// was given. Each part of game_update shows the idea of one step:
//   the grid            where everything is (step 1)
//   every shape         what each one's numbers mean (step 2)
//   two modes           the same x and y, measured from the middle or the corner (step 3)
//   fill and stroke     the inside, the outline, and what covers what (step 4)
//   one point           a house measured from one point, a fence from a loop (step 5)
//
//   hold the left mouse button   move the house
//
// To run it, copy all of this text and paste it in place of everything in
// the template's main.c, then save and run ("Running an example" in
// examples/README.md says why not to copy the file itself).
//
// Try this:
// - Give the house a chimney. Which shape, measured from where?
// - Make the fence's pickets alternate between tall and short.
// - Put the modes' anchor point at the mouse instead of (100, 300).
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DigiPen Institute of Technology and CProcessing contributors
//---------------------------------------------------------

#include "cprocessing.h"

// Where the house is: the top left corner of its walls. Every part of the
// house is measured from here, so changing these two numbers moves it all.
float houseLeft = 60.0f;
float houseTop = 500.0f;

void game_init(void)
{
	CP_System_SetWindowSize(800, 600);
	CP_System_SetWindowTitle("Lesson 2: Shapes and the coordinate system");
	CP_Settings_TextSize(16.0f);
}

void game_update(void)
{
	const float windowWidth = (float)CP_System_GetWindowWidth();
	const float windowHeight = (float)CP_System_GetWindowHeight();

	CP_Graphics_ClearBackground(CP_Color_Create(30, 34, 48, 255));

	//-----------------------------------------------------
	// Step 1: the grid. (0, 0) is the top left corner, x grows to the right
	// and y grows DOWN. A faint line every 50 pixels, a brighter one every
	// 100, with its number. A loop draws them: i goes 0, 50, 100, ...
	CP_Settings_StrokeWeight(1.0f);
	for (int i = 50; i < 800; i += 50)
	{
		if (i % 100 == 0)
		{
			CP_Settings_Stroke(CP_Color_Create(80, 90, 115, 255));
		}
		else
		{
			CP_Settings_Stroke(CP_Color_Create(48, 54, 72, 255));
		}
		CP_Graphics_DrawLine((float)i, 0.0f, (float)i, windowHeight); // up and down, at x = i
		CP_Graphics_DrawLine(0.0f, (float)i, windowWidth, (float)i);  // across, at y = i
	}

	CP_Settings_Fill(CP_Color_Create(120, 130, 160, 255));
	CP_Font_DrawText("(0, 0)", 4.0f, 14.0f);
	CP_Font_DrawText("100", 103.0f, 14.0f); // x along the top
	CP_Font_DrawText("200", 203.0f, 14.0f);
	CP_Font_DrawText("300", 303.0f, 14.0f);
	CP_Font_DrawText("400", 403.0f, 14.0f);
	CP_Font_DrawText("500", 503.0f, 14.0f);
	CP_Font_DrawText("600", 603.0f, 14.0f);
	CP_Font_DrawText("700", 703.0f, 14.0f);
	CP_Font_DrawText("100", 4.0f, 114.0f); // y down the left
	CP_Font_DrawText("200", 4.0f, 214.0f);
	CP_Font_DrawText("300", 4.0f, 314.0f);
	CP_Font_DrawText("400", 4.0f, 414.0f);
	CP_Font_DrawText("500", 4.0f, 514.0f);

	//-----------------------------------------------------
	// Step 2: every shape, with a near-white fill and the default outline
	// (black, 3 pixels), and rectangles and circles placed by their middle,
	// the default. The red dots, drawn after, are the x and y it was given.
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
	CP_Font_DrawText("Every shape: the red dots are the numbers it was given", 40.0f, 38.0f);

	CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
	CP_Settings_StrokeWeight(3.0f);
	CP_Settings_Fill(CP_Color_Create(235, 235, 240, 255));

	// A point is drawn with the stroke: big and white here, so it shows
	CP_Settings_Stroke(CP_Color_Create(255, 255, 255, 255));
	CP_Settings_StrokeWeight(16.0f);
	CP_Graphics_DrawPoint(70.0f, 95.0f); // one dot
	CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
	CP_Settings_StrokeWeight(3.0f);
	CP_Graphics_DrawLine(122.0f, 70.0f, 182.0f, 120.0f);                                // between two points
	CP_Graphics_DrawRect(234.0f, 95.0f, 60.0f, 40.0f);                                  // middle, width, height
	CP_Graphics_DrawCircle(316.0f, 95.0f, 60.0f);                                       // middle, diameter
	CP_Graphics_DrawEllipse(398.0f, 95.0f, 70.0f, 40.0f);                               // middle, width, height
	CP_Graphics_DrawTriangle(450.0f, 120.0f, 480.0f, 65.0f, 510.0f, 120.0f);            // three corners
	CP_Graphics_DrawQuad(535.0f, 70.0f, 590.0f, 75.0f, 585.0f, 120.0f, 540.0f, 110.0f); // four, in order
	CP_Graphics_DrawArc(644.0f, 105.0f, 60.0f, 180.0f, 180.0f);                         // the top half of a circle
	CP_Graphics_DrawPie(726.0f, 80.0f, 70.0f, 0.0f, 90.0f);                             // from 0 (right) to 90 (down)

	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(255, 70, 70, 255));
	CP_Graphics_DrawCircle(70.0f, 95.0f, 7.0f);
	CP_Graphics_DrawCircle(122.0f, 70.0f, 7.0f);
	CP_Graphics_DrawCircle(182.0f, 120.0f, 7.0f);
	CP_Graphics_DrawCircle(234.0f, 95.0f, 7.0f);
	CP_Graphics_DrawCircle(316.0f, 95.0f, 7.0f);
	CP_Graphics_DrawCircle(398.0f, 95.0f, 7.0f);
	CP_Graphics_DrawCircle(450.0f, 120.0f, 7.0f);
	CP_Graphics_DrawCircle(480.0f, 65.0f, 7.0f);
	CP_Graphics_DrawCircle(510.0f, 120.0f, 7.0f);
	CP_Graphics_DrawCircle(535.0f, 70.0f, 7.0f);
	CP_Graphics_DrawCircle(590.0f, 75.0f, 7.0f);
	CP_Graphics_DrawCircle(585.0f, 120.0f, 7.0f);
	CP_Graphics_DrawCircle(540.0f, 110.0f, 7.0f);
	CP_Graphics_DrawCircle(644.0f, 105.0f, 7.0f);
	CP_Graphics_DrawCircle(726.0f, 80.0f, 7.0f);

	CP_Settings_Fill(CP_Color_Create(200, 205, 220, 255));
	CP_Font_DrawText("point", 52.0f, 160.0f);
	CP_Font_DrawText("line", 138.0f, 160.0f);
	CP_Font_DrawText("rect", 220.0f, 160.0f);
	CP_Font_DrawText("circle", 296.0f, 160.0f);
	CP_Font_DrawText("ellipse", 374.0f, 160.0f);
	CP_Font_DrawText("triangle", 450.0f, 160.0f);
	CP_Font_DrawText("quad", 545.0f, 160.0f);
	CP_Font_DrawText("arc", 632.0f, 160.0f);
	CP_Font_DrawText("pie", 714.0f, 160.0f);

	//-----------------------------------------------------
	// Step 3: two modes. The same rectangle and the same circle, at the same
	// x and y (the red dots), drawn by their middle (CENTER, the default) and
	// by their top left corner (CORNER). A mode stays set until you change
	// it, so each part sets the one it needs.
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
	CP_Font_DrawText("The same x and y, in two modes", 40.0f, 228.0f);

	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(80, 200, 220, 200));
	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Graphics_DrawRect(110.0f, 300.0f, 120.0f, 70.0f);
	CP_Settings_EllipseMode(CP_POSITION_CENTER);
	CP_Graphics_DrawCircle(310.0f, 300.0f, 90.0f);

	CP_Settings_Fill(CP_Color_Create(250, 160, 60, 200));
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Graphics_DrawRect(110.0f, 300.0f, 120.0f, 70.0f);
	CP_Settings_EllipseMode(CP_POSITION_CORNER);
	CP_Graphics_DrawCircle(310.0f, 300.0f, 90.0f);

	// Back to the defaults, for the parts after this one
	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Settings_EllipseMode(CP_POSITION_CENTER);

	CP_Settings_Fill(CP_Color_Create(255, 70, 70, 255));
	CP_Graphics_DrawCircle(110.0f, 300.0f, 7.0f);
	CP_Graphics_DrawCircle(310.0f, 300.0f, 7.0f);

	CP_Settings_Fill(CP_Color_Create(80, 200, 220, 255));
	CP_Font_DrawText("CENTER", 40.0f, 400.0f);
	CP_Settings_Fill(CP_Color_Create(250, 160, 60, 255));
	CP_Font_DrawText("CORNER", 120.0f, 400.0f);

	//-----------------------------------------------------
	// Step 4: fill and stroke. Drawn in this order: a box with a fill and a
	// thick outline, a circle with no fill (only its outline), and a
	// triangle with no outline. Later shapes cover earlier ones.
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
	CP_Font_DrawText("Fill, stroke, and what covers what", 440.0f, 228.0f);

	CP_Settings_Fill(CP_Color_Create(70, 110, 220, 255));
	CP_Settings_Stroke(CP_Color_Create(240, 240, 255, 255));
	CP_Settings_StrokeWeight(6.0f);
	CP_Graphics_DrawRect(520.0f, 310.0f, 110.0f, 80.0f);

	CP_Settings_NoFill();
	CP_Settings_Stroke(CP_Color_Create(250, 220, 80, 255));
	CP_Settings_StrokeWeight(4.0f);
	CP_Graphics_DrawCircle(610.0f, 300.0f, 110.0f);

	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(230, 90, 150, 255));
	CP_Graphics_DrawTriangle(630.0f, 370.0f, 700.0f, 255.0f, 770.0f, 370.0f);

	CP_Settings_Fill(CP_Color_Create(200, 205, 220, 255));
	CP_Font_DrawText("1. fill and stroke   2. NoFill   3. NoStroke", 440.0f, 400.0f);

	//-----------------------------------------------------
	// Step 5: measured from one point. Every part of the house is
	// houseLeft or houseTop plus a number, so changing those two moves the
	// whole house. While the left button is held, they follow the mouse.
	if (CP_Input_MouseDown(CP_MOUSE_LEFT))
	{
		houseLeft = CP_Input_GetMouseX();
		houseTop = CP_Input_GetMouseY();
	}

	CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
	CP_Font_DrawText("Measured from one point: hold the mouse button to move the house", 240.0f, 450.0f);

	// The ground, measured from the window's size: 20 tall, along the bottom
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(70, 140, 80, 255));
	CP_Graphics_DrawRect(0.0f, windowHeight - 20.0f, windowWidth, 20.0f);

	// The sun, 60 pixels in from the right edge
	CP_Settings_Fill(CP_Color_Create(255, 210, 80, 255));
	CP_Graphics_DrawCircle(windowWidth - 60.0f, 500.0f, 50.0f);

	// The fence: the same rectangle 14 times, each 26 pixels further along
	CP_Settings_Stroke(CP_Color_Create(90, 70, 50, 255));
	CP_Settings_StrokeWeight(2.0f);
	CP_Settings_Fill(CP_Color_Create(245, 240, 225, 255));
	for (int i = 0; i < 14; i++)
	{
		CP_Graphics_DrawRect(300.0f + i * 26.0f, 530.0f, 14.0f, 50.0f);
	}

	// The house: walls, roof, door and window, all from houseLeft and houseTop
	CP_Settings_Stroke(CP_Color_Create(70, 40, 30, 255));
	CP_Settings_StrokeWeight(3.0f);
	CP_Settings_Fill(CP_Color_Create(235, 205, 150, 255));
	CP_Graphics_DrawRect(houseLeft, houseTop, 120.0f, 80.0f);
	CP_Settings_Fill(CP_Color_Create(190, 60, 55, 255));
	CP_Graphics_DrawTriangle(houseLeft - 10.0f, houseTop, houseLeft + 60.0f, houseTop - 50.0f, houseLeft + 130.0f, houseTop);
	CP_Settings_Fill(CP_Color_Create(120, 75, 40, 255));
	CP_Graphics_DrawRect(houseLeft + 49.0f, houseTop + 40.0f, 22.0f, 40.0f);
	CP_Settings_RectMode(CP_POSITION_CENTER); // the window is easier to place by its middle
	CP_Settings_Fill(CP_Color_Create(170, 220, 245, 255));
	CP_Graphics_DrawRect(houseLeft + 95.0f, houseTop + 30.0f, 24.0f, 24.0f);

	// The one point everything is measured from
	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(255, 70, 70, 255));
	CP_Graphics_DrawCircle(houseLeft, houseTop, 7.0f);
}

void game_exit(void)
{
	// This program loaded nothing to free.
}

int main(void)
{
	CP_Engine_SetNextGameState(game_init, game_update, game_exit);
	CP_Engine_Run();
	return 0;
}
