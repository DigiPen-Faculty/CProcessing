//---------------------------------------------------------
// file:	rotate_around.c
//
// Example: turning with RotateAround(x, y, degrees).
//
// CP_Settings_RotateAround(x, y, degrees) turns everything drawn after it
// around the point (x, y), clockwise. Draw the shapes at the numbers they
// would have if nothing were turned: the point stays where it is, and the
// turn is added to the transform like Translate, Rotate and Scale, so it
// goes until CP_Settings_Restore (or ResetMatrix, or the next frame), and
// turns inside other turns.
//
// The pivot (x, y) is a yellow dot in every box. The orange line goes from
// it to what turns.
//
// Keys: Space stops and starts the turning. Left and Right turn back and
// forward. M changes how the button in the seventh box finds the mouse.
// Click in the third box to move the pin.
//
// Try this:
// - Put a shape's turn on its own key, and turn it back with the same call.
// - Take the Save and Restore out of a box, and see what else turns.
// - Make the moon in the orbit box turn on its own too, around itself.
// - Turn the sprite around its middle instead of its feet.
//
// See also: rotation.c, for turning with Translate and Rotate, which is what
// RotateAround does for you, and for the pivot being (0, 0) while you draw.
//
// To run it, copy all of this text and paste it in place of everything in
// the template's main.c, then save and run ("Running an example" in
// examples/README.md says why not to copy the file itself).
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DigiPen Institute of Technology and CProcessing contributors
//---------------------------------------------------------

#include "cprocessing.h"
#include <math.h>
#include <stdio.h>

#define COLUMNS    4
#define BOX_WIDTH  230.0f
#define BOX_HEIGHT 320.0f
#define MARGIN     18.0f

float turnTime = 0.0f;         // seconds of turning, forward or back
bool turningOnItsOwn = true;   // Space switches it
const float turnSpeed = 45.0f; // degrees per second

CP_Image slimeSheet; // 8 frames in a row, each 64x64
const float frameSize = 64.0f;

// The third box's pin, on the screen
float pinX = 0.0f;
float pinY = 0.0f;
bool pinPlaced = false;

// How the button in the seventh box finds out if the mouse is over it
bool askTheMatrix = false;

CP_Color shapeColor;
CP_Color pivotColor;
CP_Color offsetColor;

//---------------------------------------------------------
// What the boxes share

// The pivot: a yellow dot
void DrawPivot(float x, float y)
{
	CP_Settings_NoStroke();
	CP_Settings_Fill(pivotColor);
	CP_Graphics_DrawCircle(x, y, 10.0f);
}

// An orange line between two points
void DrawLink(float x1, float y1, float x2, float y2)
{
	CP_Settings_StrokeWeight(2.0f);
	CP_Settings_Stroke(offsetColor);
	CP_Graphics_DrawLine(x1, y1, x2, y2);
	CP_Settings_NoStroke();
}

// The box itself, its title and three lines of code at the bottom
void DrawBox(float left, float top, const char* title, const char* code1, const char* code2, const char* code3)
{
	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(40, 44, 60, 255));
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Graphics_DrawRect(left, top, BOX_WIDTH, BOX_HEIGHT);

	CP_Settings_Fill(CP_Color_Create(230, 230, 240, 255));
	CP_Settings_TextSize(20.0f);
	CP_Font_DrawText(title, left + 12.0f, top + 26.0f);

	CP_Settings_Fill(CP_Color_Create(150, 200, 255, 255));
	CP_Settings_TextSize(15.0f);
	CP_Font_DrawText(code1, left + 12.0f, top + BOX_HEIGHT - 52.0f);
	CP_Font_DrawText(code2, left + 12.0f, top + BOX_HEIGHT - 32.0f);
	CP_Font_DrawText(code3, left + 12.0f, top + BOX_HEIGHT - 12.0f);
}

// The middle of the picture in a box, between the title and the code
float PictureX(float left)
{
	return left + BOX_WIDTH / 2.0f;
}

float PictureY(float top)
{
	return top + 140.0f;
}

//---------------------------------------------------------
// The top row

const float rectWidth = 88.0f;
const float rectHeight = 56.0f;

// Two rectangles, drawn at the same point, in the two modes. In CENTER mode
// the point is the middle, so it turns around its middle. In CORNER mode the
// point is the corner, so it turns around its corner.
void DrawAroundWhereYouDraw(float left, float top, float angle)
{
	DrawBox(left, top, "Where you draw", "RotateAround(x, y, angle);", "DrawRect(x, y, w, h);", "CENTER mode, then CORNER");

	const float y = PictureY(top);
	const float centerX = PictureX(left) - 55.0f;
	const float cornerX = PictureX(left) + 25.0f;
	CP_Settings_Fill(shapeColor);

	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Settings_Save();
	CP_Settings_RotateAround(centerX, y, angle);
	CP_Graphics_DrawRect(centerX, y, 60.0f, 40.0f);
	CP_Settings_Restore();
	DrawPivot(centerX, y);

	CP_Settings_Fill(shapeColor);
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Settings_Save();
	CP_Settings_RotateAround(cornerX, y, angle);
	CP_Graphics_DrawRect(cornerX, y, 60.0f, 40.0f);
	CP_Settings_Restore();
	DrawPivot(cornerX, y);
}

// A rectangle drawn from its corner, turned around its middle: the pivot is
// the corner plus half the size
void DrawCornerModeAroundCenter(float left, float top, float angle)
{
	DrawBox(left, top, "Corner mode, its middle", "cx = x + w/2, cy = y + h/2", "RotateAround(cx, cy, angle);", "DrawRect(x, y, w, h);");

	const float x = PictureX(left) - rectWidth / 2.0f;
	const float y = PictureY(top) - rectHeight / 2.0f;
	const float centerX = x + rectWidth / 2.0f;
	const float centerY = y + rectHeight / 2.0f;

	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Settings_Fill(shapeColor);
	CP_Settings_Save();
	CP_Settings_RotateAround(centerX, centerY, angle);
	CP_Graphics_DrawRect(x, y, rectWidth, rectHeight);
	CP_Settings_Restore();
	DrawPivot(centerX, centerY);
}

// The rectangle stays where it is, and the pin goes where you click
void DrawAroundAPin(float left, float top, float angle)
{
	DrawBox(left, top, "Around a pin", "RotateAround(pinX, pinY, angle);", "DrawRect(x, y, w, h);", "Click to move the pin");

	const float x = PictureX(left);
	const float y = PictureY(top);
	if (!pinPlaced)
	{
		pinX = x + 28.0f;
		pinY = y - 18.0f;
		pinPlaced = true;
	}
	const float mouseX = CP_Input_GetMouseX();
	const float mouseY = CP_Input_GetMouseY();
	if (CP_Input_MouseTriggered(CP_MOUSE_LEFT) && mouseX >= left && mouseX < left + BOX_WIDTH && mouseY >= top + 36.0f && mouseY < top + BOX_HEIGHT - 66.0f)
	{
		pinX = mouseX;
		pinY = mouseY;
	}

	// What swings far from the pin stays inside the box
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Settings_Clip(left, top, BOX_WIDTH, BOX_HEIGHT);
	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Settings_Fill(shapeColor);
	CP_Settings_Save();
	CP_Settings_RotateAround(pinX, pinY, angle);
	CP_Graphics_DrawRect(x, y, 64.0f, 40.0f);
	DrawLink(pinX, pinY, x, y);
	CP_Settings_Restore();
	DrawPivot(pinX, pinY);
	CP_Settings_NoClip();
}

// The planet doesn't turn. The moon is drawn 80 to its right, and turning
// around the planet carries it round.
void DrawOrbit(float left, float top, float angle)
{
	DrawBox(left, top, "Pivot outside: orbit", "RotateAround(px, py, angle);", "DrawCircle(px + 80, py, d);", "");

	const float x = PictureX(left);
	const float y = PictureY(top);
	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(90, 160, 255, 255));
	CP_Graphics_DrawCircle(x, y, 60.0f);

	CP_Settings_Fill(CP_Color_Create(220, 220, 230, 255));
	CP_Settings_Save();
	CP_Settings_RotateAround(x, y, angle * 2.0f);
	DrawLink(x, y, x + 80.0f, y);
	CP_Graphics_DrawCircle(x + 80.0f, y, 24.0f);
	CP_Settings_Restore();
	DrawPivot(x, y);
}

//---------------------------------------------------------
// The bottom row

// The pivot is the middle of the bottom edge: the sprite rocks on its feet
void DrawSprite(float left, float top, float seconds)
{
	DrawBox(left, top, "A sprite on its feet", "RotateAround(footX, groundY, a);", "ImageMode CORNER", "DrawSubImage(x, y, w, h, ...);");

	const float size = frameSize * 2.0f;
	const float footX = PictureX(left);
	const float groundY = PictureY(top) + 60.0f;
	const float wobble = 25.0f * sinf(seconds * 3.0f);

	CP_Settings_StrokeWeight(2.0f);
	CP_Settings_Stroke(CP_Color_Create(90, 96, 120, 255));
	CP_Graphics_DrawLine(left + 20.0f, groundY, left + BOX_WIDTH - 20.0f, groundY);
	CP_Settings_NoStroke();

	int frame = (int)(seconds * 8.0f) % 8;
	if (frame < 0)
	{
		frame += 8;
	}
	const float frameLeft = (float)frame * frameSize;

	CP_Settings_ImageMode(CP_POSITION_CORNER);
	CP_Settings_Save();
	CP_Settings_RotateAround(footX, groundY, wobble);
	CP_Image_DrawSubImage(slimeSheet, footX - size / 2.0f, groundY - size, size, size, frameLeft, 0.0f, frameLeft + frameSize, frameSize, 255);
	CP_Settings_Restore();
	DrawPivot(footX, groundY);
}

// Several shapes and some text between one turn and its end: they turn together
void DrawShip(float left, float top, float angle)
{
	DrawBox(left, top, "A group turns together", "RotateAround(x, y, angle);", "triangles, a flame, text...", "Save ... Restore around them");

	const float x = PictureX(left);
	const float y = PictureY(top);
	const float flame = (CP_System_GetFrameCount() / 4) % 2 == 0 ? 30.0f : 44.0f;

	CP_Settings_NoStroke();
	CP_Settings_Save();
	CP_Settings_RotateAround(x, y, angle);
	CP_Settings_Fill(CP_Color_Create(255, 190, 60, 255));
	CP_Graphics_DrawTriangle(x - 28.0f, y - 10.0f, x - 28.0f, y + 10.0f, x - flame - 28.0f + 20.0f, y);
	CP_Settings_Fill(shapeColor);
	CP_Graphics_DrawTriangle(x + 45.0f, y, x - 30.0f, y - 28.0f, x - 30.0f, y + 28.0f);
	CP_Settings_Fill(CP_Color_Create(30, 30, 40, 255));
	CP_Settings_TextSize(22.0f);
	CP_Font_DrawText("GO", x - 20.0f, y + 7.0f);
	CP_Settings_Restore();
	DrawPivot(x, y);
}

// A button that turns, and highlights when the mouse is over it. Two ways to
// find out if the mouse is over it (M switches):
//  - the vector way: take the mouse from the pivot, turn that back by the
//    angle, and check it against the button as if it weren't turned
//  - the matrix way: ask CP_Math_ScreenToWorld for the mouse in the
//    coordinates the button is drawn in, while the turn is on
void DrawHoverButton(float left, float top, float angle)
{
	DrawBox(left, top, "Hover a turned button", askTheMatrix ? "ScreenToWorld test" : "Vector test", "M: the other test", "ScreenToWorld sees the turn");

	const float x = PictureX(left);
	const float y = PictureY(top);
	const float halfWidth = 65.0f;
	const float halfHeight = 26.0f;
	const float mouseX = CP_Input_GetMouseX();
	const float mouseY = CP_Input_GetMouseY();

	bool over = false;
	if (!askTheMatrix)
	{
		CP_Vector fromPivot = CP_Vector_Rotate(CP_Vector_Set(mouseX - x, mouseY - y), -angle);
		over = fabsf(fromPivot.x) <= halfWidth && fabsf(fromPivot.y) <= halfHeight;
	}

	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Settings_Save();
	CP_Settings_RotateAround(x, y, angle);
	if (askTheMatrix)
	{
		float localX = 0.0f;
		float localY = 0.0f;
		CP_Math_ScreenToWorld(mouseX, mouseY, &localX, &localY);
		over = fabsf(localX - x) <= halfWidth && fabsf(localY - y) <= halfHeight;
	}
	CP_Settings_NoStroke();
	CP_Settings_Fill(over ? CP_Color_Create(120, 220, 140, 255) : shapeColor);
	CP_Graphics_DrawRect(x, y, halfWidth * 2.0f, halfHeight * 2.0f);
	CP_Settings_Fill(CP_Color_Create(30, 30, 40, 255));
	CP_Settings_TextSize(22.0f);
	CP_Font_DrawText("Button", x - 31.0f, y + 7.0f);
	CP_Settings_Restore();
	DrawPivot(x, y);
}

// An arm: the forearm turns by its own angle, inside the upper arm's turn
void DrawArm(float left, float top, float seconds)
{
	DrawBox(left, top, "Joints", "RotateAround(shoulder...);", "  RotateAround(elbow...);", "turns nest inside each other");

	const float shoulderX = left + 60.0f;
	const float shoulderY = PictureY(top) - 30.0f;
	const float shoulderAngle = -20.0f + 35.0f * sinf(seconds * 1.3f);
	const float elbowAngle = 60.0f + 45.0f * sinf(seconds * 2.1f);
	float elbowOnScreenX = 0.0f;
	float elbowOnScreenY = 0.0f;

	// The body the arm hangs from, not turned
	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(110, 120, 150, 255));
	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Graphics_DrawRect(shoulderX - 22.0f, shoulderY + 50.0f, 40.0f, 130.0f);

	CP_Settings_RectMode(CP_POSITION_CORNER);
	// The arm is drawn flat, at its own numbers. The elbow is 70 along the
	// upper arm, and its turn is inside the shoulder's.
	CP_Settings_Save();
	CP_Settings_RotateAround(shoulderX, shoulderY, shoulderAngle);
	CP_Settings_Fill(shapeColor);
	CP_Graphics_DrawRect(shoulderX - 10.0f, shoulderY - 10.0f, 90.0f, 20.0f);
	CP_Math_WorldToScreen(shoulderX + 70.0f, shoulderY, &elbowOnScreenX, &elbowOnScreenY);

	CP_Settings_Save();
	CP_Settings_RotateAround(shoulderX + 70.0f, shoulderY, elbowAngle);
	CP_Settings_Fill(CP_Color_Create(255, 150, 110, 255));
	CP_Graphics_DrawRect(shoulderX + 62.0f, shoulderY - 8.0f, 78.0f, 16.0f);
	CP_Settings_Fill(CP_Color_Create(255, 200, 160, 255));
	CP_Graphics_DrawCircle(shoulderX + 140.0f, shoulderY, 22.0f);
	CP_Settings_Restore();
	CP_Settings_Restore();
	DrawPivot(shoulderX, shoulderY);
	DrawPivot(elbowOnScreenX, elbowOnScreenY);
}

//---------------------------------------------------------

void game_init(void)
{
	CP_System_SetWindowSize((int)(COLUMNS * (BOX_WIDTH + MARGIN) + MARGIN), 720);
	CP_System_SetWindowTitle("CP_Settings_RotateAround");
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_BASELINE);
	slimeSheet = CP_Image_Load("assets/SlimeSheet.png");

	shapeColor = CP_Color_Create(255, 120, 90, 255);
	pivotColor = CP_Color_Create(255, 220, 80, 255);
	offsetColor = CP_Color_Create(255, 170, 60, 255);
}

void game_update(void)
{
	if (CP_Input_KeyTriggered(CP_KEY_SPACE))
	{
		turningOnItsOwn = !turningOnItsOwn;
	}
	if (CP_Input_KeyTriggered(CP_KEY_M))
	{
		askTheMatrix = !askTheMatrix;
	}
	if (CP_Input_KeyDown(CP_KEY_LEFT))
	{
		turnTime -= CP_System_GetDt();
	}
	else if (CP_Input_KeyDown(CP_KEY_RIGHT) || turningOnItsOwn)
	{
		turnTime += CP_System_GetDt();
	}
	const float angle = turnTime * turnSpeed;

	CP_Graphics_ClearBackground(CP_Color_Create(24, 26, 36, 255));

	const float column[COLUMNS] = { MARGIN, MARGIN + (BOX_WIDTH + MARGIN), MARGIN + 2.0f * (BOX_WIDTH + MARGIN), MARGIN + 3.0f * (BOX_WIDTH + MARGIN) };
	const float topRow = MARGIN;
	const float bottomRow = MARGIN * 2.0f + BOX_HEIGHT;

	DrawAroundWhereYouDraw(column[0], topRow, angle);
	DrawCornerModeAroundCenter(column[1], topRow, angle);
	DrawAroundAPin(column[2], topRow, angle);
	DrawOrbit(column[3], topRow, angle);

	DrawSprite(column[0], bottomRow, turnTime);
	DrawShip(column[1], bottomRow, angle);
	DrawHoverButton(column[2], bottomRow, angle);
	DrawArm(column[3], bottomRow, turnTime);

	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(170, 170, 190, 255));
	CP_Settings_TextSize(20.0f);
	CP_Font_DrawText("Space: stop or start    Left/Right: turn back/forward    M: hover test    Click box 3: move the pin", MARGIN, 705.0f);
}

void game_exit(void)
{
	CP_Image_Free(&slimeSheet);
}

int main(void)
{
	CP_Engine_SetNextGameState(game_init, game_update, game_exit);
	CP_Engine_Run();
	return 0;
}
