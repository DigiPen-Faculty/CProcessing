//---------------------------------------------------------
// file:	tile_map.c
//
// Example: a tile map: a level kept as a grid of tile types, drawn from one
// picture of tiles, and edited with the mouse.
//
// A tile game doesn't draw its level shape by shape. It keeps a grid with one
// number in each cell (grass, dirt, water...), and a loop draws the picture
// of each cell's tile. The same grid then answers questions: which tile is
// under the mouse, and is the tile in front of the player solid?
//
// Shows how to:
// - keep a level as a 2D array of tile numbers, built from a list of strings
// - draw it with two loops, one tile at a time from a sheet of tiles
//   (CP_Image_DrawSubImage)
// - turn a position into a cell, and a cell into a position
// - paint tiles with the mouse, and pick which with the number keys
// - stop a player at solid tiles by looking up the tiles its box touches
// - darken a whole scene for night with CP_Settings_Tint, and draw only the
//   torches without it (CP_Settings_NoTint) so they stay bright
//
// Keys: A and D walk, W or Space jumps. Left click puts the chosen tile where
// the mouse is, and right click clears it. 1 to 5 choose the tile (grass,
// dirt, stone, water, torch). N switches between day and night. R puts the
// level back.
//
// Try this:
// - Add a new kind of tile: draw its pixels in TilePixel, add it to the
//   enum and to the letters in the map.
// - Make water slow the player down: find the tile at the player's middle
//   and change the speed when it is TILE_WATER.
// - Let the player pick up torches by walking into them: look up the tile
//   at the player's middle and set it to TILE_EMPTY.
// - Make the map twice as wide, and scroll it with a camera
//   (CP_Settings_Translate, as in camera.c).
//
// See also: tile_seams.c, for the thin lines that can show between tiles and how to fix them; sprite_animation.c, for drawing from a sprite sheet; collision.c, for checks between shapes.
//
// To run it, copy all of this text and paste it in place of everything in
// the template's main.c, then save and run ("Running an example" in
// examples/README.md says why not to copy the file itself).
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2019-2026 DigiPen Institute of Technology and CProcessing contributors
//---------------------------------------------------------

#include "cprocessing.h"
#include <math.h>

#define WINDOW_WIDTH  960
#define WINDOW_HEIGHT 720

//---------------------------------------------------------
// The tiles: each is 8 by 8 pixels, made in code and drawn 48 by 48

#define TILE_PIXELS 8
#define TILE_SIZE   48.0f // 6 times the pixels, so the tiles stay sharp

typedef enum TileType
{
	TILE_EMPTY, // sky: nothing to draw
	TILE_GRASS,
	TILE_DIRT,
	TILE_STONE,
	TILE_WATER,
	TILE_TORCH,
	TILE_TYPES
} TileType;

// One tile's color at one of its pixels (a see-through pixel shows the sky)
CP_Color TilePixel(TileType type, int x, int y)
{
	const CP_Color clear = CP_Color_Create(0, 0, 0, 0);
	const bool speck = (x * 5 + y * 3) % 7 == 0;
	switch (type)
	{
	case TILE_GRASS:
		if (y < 2 || (y == 2 && x % 3 != 1))
		{
			return (x + y) % 3 == 0 ? CP_Color_Create(120, 210, 90, 255) : CP_Color_Create(80, 170, 60, 255);
		}
		return speck ? CP_Color_Create(110, 75, 45, 255) : CP_Color_Create(140, 95, 55, 255);
	case TILE_DIRT:
		return speck ? CP_Color_Create(110, 75, 45, 255) : CP_Color_Create(140, 95, 55, 255);
	case TILE_STONE:
		if (y == 3 || y == 7 || (y < 3 && x == 3) || (y > 3 && y < 7 && x == 7))
		{
			return CP_Color_Create(110, 112, 120, 255); // the lines between stones
		}
		return speck ? CP_Color_Create(150, 152, 160, 255) : CP_Color_Create(170, 172, 180, 255);
	case TILE_WATER:
		return (x + y * 2) % 5 == 0 ? CP_Color_Create(120, 190, 240, 255) : CP_Color_Create(60, 120, 200, 255);
	case TILE_TORCH:
		if (x >= 3 && x <= 4 && y >= 4)
		{
			return CP_Color_Create(120, 80, 40, 255); // the stick
		}
		if (x >= 2 && x <= 5 && y >= 1 && y <= 3)
		{
			return (x == 3 || x == 4) && y == 2 ? CP_Color_Create(255, 240, 150, 255) : CP_Color_Create(255, 150, 30, 255);
		}
		return clear;
	default:
		return clear;
	}
}

// All the tiles side by side in one picture: tile number t is the part from
// x = t * 8 to x = t * 8 + 8
CP_Image tiles;

void MakeTiles(void)
{
	CP_Color pixels[TILE_TYPES * TILE_PIXELS * TILE_PIXELS];
	const int sheetWidth = TILE_TYPES * TILE_PIXELS;
	for (int type = 0; type < TILE_TYPES; ++type)
	{
		for (int y = 0; y < TILE_PIXELS; ++y)
		{
			for (int x = 0; x < TILE_PIXELS; ++x)
			{
				pixels[y * sheetWidth + type * TILE_PIXELS + x] = TilePixel((TileType)type, x, y);
			}
		}
	}
	tiles = CP_Image_CreateFromData(sheetWidth, TILE_PIXELS, pixels);
}

// Draw one tile with its top left corner at x, y
void DrawTile(TileType type, float x, float y)
{
	const float left = (float)(type * TILE_PIXELS);
	CP_Image_DrawSubImage(tiles, x, y, TILE_SIZE, TILE_SIZE, left, 0.0f, left + TILE_PIXELS, (float)TILE_PIXELS, 255);
}

//---------------------------------------------------------
// The level: a grid with a tile number in each cell

#define MAP_COLUMNS 20
#define MAP_ROWS    13
#define MAP_HEIGHT  (MAP_ROWS * TILE_SIZE) // the palette is under this

// The starting level, one letter for each tile
const char* startingMap[MAP_ROWS] = {
	"....................",
	"....................",
	"....................",
	"...........ssss.....",
	"....................",
	"..sss...............",
	"....................",
	"..............ss....",
	"....................",
	"...T..........T.....",
	"ggggggggwwwwwggggggg",
	"ddddddddwwwwwddddddd",
	"ssssssssssssssssssss",
};

TileType map[MAP_ROWS][MAP_COLUMNS];

TileType TileFromLetter(char letter)
{
	switch (letter)
	{
	case 'g': return TILE_GRASS;
	case 'd': return TILE_DIRT;
	case 's': return TILE_STONE;
	case 'w': return TILE_WATER;
	case 'T': return TILE_TORCH;
	default:  return TILE_EMPTY;
	}
}

void ResetMap(void)
{
	for (int row = 0; row < MAP_ROWS; ++row)
	{
		for (int column = 0; column < MAP_COLUMNS; ++column)
		{
			map[row][column] = TileFromLetter(startingMap[row][column]);
		}
	}
}

bool InMap(int column, int row)
{
	return column >= 0 && column < MAP_COLUMNS && row >= 0 && row < MAP_ROWS;
}

// Grass, dirt and stone stop the player; sky, water and torches don't.
// Past the sides and the bottom of the map is a wall, so no one falls out.
bool IsSolid(int column, int row)
{
	if (row < 0)
	{
		return false;
	}
	if (!InMap(column, row))
	{
		return true;
	}
	TileType type = map[row][column];
	return type == TILE_GRASS || type == TILE_DIRT || type == TILE_STONE;
}

// A position in the window, and the cell it is in
int ColumnAt(float x) { return (int)floorf(x / TILE_SIZE); }
int RowAt(float y) { return (int)floorf(y / TILE_SIZE); }

//---------------------------------------------------------
// The player: a box that stops at solid tiles

#define PLAYER_WIDTH  30.0f
#define PLAYER_HEIGHT 42.0f
#define WALK_SPEED    230.0f
#define JUMP_SPEED    560.0f
#define GRAVITY       1400.0f
#define NUDGE         0.01f // keeps the box just outside a tile it stopped at

float playerX, playerY; // the box's top left corner
float velocityY;
bool onGround;

// Does the box at x, y overlap any solid tile? It can touch up to four, so
// look at every cell from the left edge to the right edge and the top to the
// bottom.
bool BoxHitsSolid(float x, float y)
{
	const int left = ColumnAt(x);
	const int right = ColumnAt(x + PLAYER_WIDTH);
	const int top = RowAt(y);
	const int bottom = RowAt(y + PLAYER_HEIGHT);
	for (int row = top; row <= bottom; ++row)
	{
		for (int column = left; column <= right; ++column)
		{
			if (IsSolid(column, row))
			{
				return true;
			}
		}
	}
	return false;
}

bool PlayerOverlapsCell(int column, int row)
{
	return column >= ColumnAt(playerX) && column <= ColumnAt(playerX + PLAYER_WIDTH) && row >= RowAt(playerY) && row <= RowAt(playerY + PLAYER_HEIGHT);
}

void ResetPlayer(void)
{
	playerX = 1.0f * TILE_SIZE + 9.0f;
	playerY = 9.0f * TILE_SIZE + 6.0f;
	velocityY = 0.0f;
	onGround = false;
}

// Move sideways and then up or down, one at a time. If the new spot is inside
// a solid tile, put the box against that tile's edge instead.
void UpdatePlayer(float dt)
{
	float walk = 0.0f;
	if (CP_Input_KeyDown(CP_KEY_A))
	{
		walk -= WALK_SPEED;
	}
	if (CP_Input_KeyDown(CP_KEY_D))
	{
		walk += WALK_SPEED;
	}
	if (onGround && (CP_Input_KeyTriggered(CP_KEY_W) || CP_Input_KeyTriggered(CP_KEY_SPACE)))
	{
		velocityY = -JUMP_SPEED;
	}
	velocityY += GRAVITY * dt;

	playerX += walk * dt;
	if (BoxHitsSolid(playerX, playerY))
	{
		if (walk > 0.0f)
		{
			playerX = (float)ColumnAt(playerX + PLAYER_WIDTH) * TILE_SIZE - PLAYER_WIDTH - NUDGE;
		}
		else
		{
			playerX = (float)(ColumnAt(playerX) + 1) * TILE_SIZE + NUDGE;
		}
	}

	playerY += velocityY * dt;
	onGround = false;
	if (BoxHitsSolid(playerX, playerY))
	{
		if (velocityY > 0.0f)
		{
			playerY = (float)RowAt(playerY + PLAYER_HEIGHT) * TILE_SIZE - PLAYER_HEIGHT - NUDGE;
			onGround = true;
		}
		else
		{
			playerY = (float)(RowAt(playerY) + 1) * TILE_SIZE + NUDGE;
		}
		velocityY = 0.0f;
	}
}

//---------------------------------------------------------
// Drawing

bool night = false;
TileType chosen = TILE_GRASS;

// Every tile in the grid: a row at a time, a column at a time. At night
// everything is drawn through a dark blue tint, except the torches.
void DrawMap(void)
{
	for (int row = 0; row < MAP_ROWS; ++row)
	{
		for (int column = 0; column < MAP_COLUMNS; ++column)
		{
			TileType type = map[row][column];
			if (type == TILE_EMPTY)
			{
				continue;
			}
			if (night && type != TILE_TORCH)
			{
				CP_Settings_Tint(CP_Color_Create(70, 90, 160, 255));
			}
			else
			{
				CP_Settings_NoTint();
			}
			DrawTile(type, (float)column * TILE_SIZE, (float)row * TILE_SIZE);
		}
	}
	CP_Settings_NoTint();
}

void DrawPalette(void)
{
	CP_Settings_Fill(CP_Color_Create(30, 30, 40, 255));
	CP_Settings_NoStroke();
	CP_Graphics_DrawRect(0.0f, MAP_HEIGHT, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT - MAP_HEIGHT);

	for (int type = TILE_GRASS; type < TILE_TYPES; ++type)
	{
		const float x = 20.0f + (float)(type - 1) * 70.0f;
		const float y = MAP_HEIGHT + 24.0f;
		CP_Settings_Fill(CP_Color_Create(135, 206, 235, 255)); // sky behind the torch
		CP_Graphics_DrawRect(x, y, TILE_SIZE, TILE_SIZE);
		DrawTile((TileType)type, x, y);

		CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
		char number[2] = { (char)('0' + type), '\0' };
		CP_Font_DrawText(number, x + 4.0f, y - 6.0f);
		if (type == (int)chosen)
		{
			CP_Settings_NoFill();
			CP_Settings_Stroke(CP_Color_Create(255, 220, 60, 255));
			CP_Settings_StrokeWeight(3.0f);
			CP_Graphics_DrawRect(x - 3.0f, y - 3.0f, TILE_SIZE + 6.0f, TILE_SIZE + 6.0f);
			CP_Settings_NoStroke();
		}
	}

	CP_Settings_Fill(CP_Color_Create(200, 200, 210, 255));
	CP_Font_DrawText("A D walk, W jump    Left click: paint    Right click: clear", 400.0f, MAP_HEIGHT + 36.0f);
	CP_Font_DrawText(night ? "N: day    R: reset" : "N: night    R: reset", 400.0f, MAP_HEIGHT + 62.0f);
}

//---------------------------------------------------------

void game_init(void)
{
	CP_System_SetWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
	CP_System_SetWindowTitle("A tile map");
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Settings_ImageMode(CP_POSITION_CORNER);            // x and y are the top left corner of a tile
	CP_Settings_ImageFilterMode(CP_IMAGE_FILTER_NEAREST); // sharp pixels, not blurred
	CP_Settings_TextSize(18.0f);
	MakeTiles();
	ResetMap();
	ResetPlayer();
}

void game_update(void)
{
	if (CP_Input_KeyTriggered(CP_KEY_N))
	{
		night = !night;
	}
	if (CP_Input_KeyTriggered(CP_KEY_R))
	{
		ResetMap();
		ResetPlayer();
	}
	for (int type = TILE_GRASS; type < TILE_TYPES; ++type)
	{
		if (CP_Input_KeyTriggered((CP_KEY)(CP_KEY_1 + type - 1)))
		{
			chosen = (TileType)type;
		}
	}

	// The mouse is over a cell: turn its position into a column and a row
	const int mouseColumn = ColumnAt(CP_Input_GetMouseX());
	const int mouseRow = RowAt(CP_Input_GetMouseY());
	const bool overMap = InMap(mouseColumn, mouseRow);
	if (overMap)
	{
		if (CP_Input_MouseDown(CP_MOUSE_LEFT))
		{
			// A solid tile can't be put where the player stands
			const bool solid = chosen == TILE_GRASS || chosen == TILE_DIRT || chosen == TILE_STONE;
			if (!(solid && PlayerOverlapsCell(mouseColumn, mouseRow)))
			{
				map[mouseRow][mouseColumn] = chosen;
			}
		}
		if (CP_Input_MouseDown(CP_MOUSE_RIGHT))
		{
			map[mouseRow][mouseColumn] = TILE_EMPTY;
		}
	}

	UpdatePlayer(CP_System_GetDt());

	// The sky gets dark at night; the tiles are drawn over it
	CP_Graphics_ClearBackground(night ? CP_Color_Create(15, 20, 50, 255) : CP_Color_Create(135, 206, 235, 255));
	DrawMap();

	// The player, lit by its own lantern: not tinted
	CP_Settings_Fill(CP_Color_Create(230, 80, 90, 255));
	CP_Settings_Stroke(CP_Color_Create(60, 20, 30, 255));
	CP_Settings_StrokeWeight(2.0f);
	CP_Graphics_DrawRect(playerX, playerY, PLAYER_WIDTH, PLAYER_HEIGHT);
	CP_Settings_NoStroke();

	// The cell under the mouse
	if (overMap)
	{
		CP_Settings_NoFill();
		CP_Settings_Stroke(CP_Color_Create(255, 255, 255, 200));
		CP_Settings_StrokeWeight(2.0f);
		CP_Graphics_DrawRect((float)mouseColumn * TILE_SIZE, (float)mouseRow * TILE_SIZE, TILE_SIZE, TILE_SIZE);
		CP_Settings_NoStroke();
	}

	DrawPalette();
}

void game_exit(void)
{
	CP_Image_Free(&tiles);
}

int main(void)
{
	CP_Engine_SetNextGameState(game_init, game_update, game_exit);
	CP_Engine_Run();
	return 0;
}
