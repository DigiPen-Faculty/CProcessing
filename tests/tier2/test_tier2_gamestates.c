// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DigiPen Institute of Technology and CProcessing contributors

// Assertions about changing game states, from Scn_GameStateChange and
// Scn_GameStateSnapshot in tier2_capture.c: the order inits and exits ran in,
// and what a new state starts with.
#include <string.h>
#include "unity.h"
#include "tier2_capture.h"

static void assertColorWithin(unsigned char tolerance, CP_Color expected, CP_Color actual)
{
	TEST_ASSERT_UINT8_WITHIN(tolerance, expected.r, actual.r);
	TEST_ASSERT_UINT8_WITHIN(tolerance, expected.g, actual.g);
	TEST_ASSERT_UINT8_WITHIN(tolerance, expected.b, actual.b);
}

void test_tier2_gamestate_a_change_runs_the_exit_then_the_init(void)
{
	// the harness asks for A, A asks for B, B goes back to the harness
	TEST_ASSERT_EQUAL_STRING("A.init A.exit B.init B.exit", tier2_scalars.stateLog);
}

void test_tier2_gamestate_a_new_state_starts_with_the_picture_and_settings_the_last_left(void)
{
	TEST_ASSERT_TRUE(tier2_scalars.stateStartsWithPicture);
	TEST_ASSERT_TRUE(tier2_scalars.stateStartsWithSettings);
}

void test_tier2_gamestate_a_state_has_its_own_clock(void)
{
	// the time since its init: one frame's dt in the first update (dt is at
	// most 0.1), more in the second, and zero again when another state starts
	TEST_ASSERT_GREATER_THAN_FLOAT(0.0f, tier2_scalars.stateTimeFirstUpdate);
	TEST_ASSERT_LESS_OR_EQUAL_FLOAT(0.1f, tier2_scalars.stateTimeFirstUpdate);
	TEST_ASSERT_GREATER_THAN_FLOAT(tier2_scalars.stateTimeFirstUpdate, tier2_scalars.stateTimeSecondUpdate);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, tier2_scalars.stateTimeInInit);
}

void test_tier2_gamestate_the_running_state_exits_when_the_program_ends(void)
{
	TEST_ASSERT_TRUE(tier2_scalars.shutdownExitRan);
}

void test_tier2_gamestate_a_screenshot_drawn_in_the_next_state_blends_over_it(void)
{
	TEST_ASSERT_TRUE(tier2_scalars.snapshotTaken);
	// D's green screenshot at half alpha over E's blue
	assertColorWithin(3, CP_Color_Create(0, 128, 127, 255), tier2_SamplePixel(SCN_GAMESTATE_SNAPSHOT, 100, 100));
	assertColorWithin(3, CP_Color_Create(0, 128, 127, 255), tier2_SamplePixel(SCN_GAMESTATE_SNAPSHOT, 10, 190));
}

void test_tier2_gamestate_a_screenshot_in_the_next_init_is_what_the_last_state_drew(void)
{
	// E's init sees D's green, left on the canvas
	assertColorWithin(2, CP_Color_Create(0, 255, 0, 255), tier2_scalars.snapshotInNextInitCenter);
	assertColorWithin(2, CP_Color_Create(0, 255, 0, 255), tier2_scalars.snapshotInNextInitCorner);
}

void test_tier2_image_drawing_into_an_image(void)
{
	TEST_ASSERT_TRUE(tier2_scalars.drawIntoCreated);
	// drawn at 4x, centered on (100, 100): the red corner is top left
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_SamplePixel(SCN_IMAGE_DRAW_INTO, 20, 20));
	// half-transparent blue over white
	assertColorWithin(4, CP_Color_Create(127, 127, 255, 255), tier2_SamplePixel(SCN_IMAGE_DRAW_INTO, 180, 180));
	// where nothing was drawn, the image is transparent: white shows
	assertColorWithin(2, CP_Color_Create(255, 255, 255, 255), tier2_SamplePixel(SCN_IMAGE_DRAW_INTO, 180, 20));
	TEST_ASSERT_TRUE(tier2_scalars.drawIntoSettingsBack);
}

void test_tier2_image_drawn_into_reads_back_top_row_first_with_plain_alpha(void)
{
	assertColorWithin(2, CP_Color_Create(255, 0, 0, 255), tier2_scalars.drawIntoTopLeft);
	TEST_ASSERT_UINT8_WITHIN(2, 255, tier2_scalars.drawIntoBottomRight.b);
	TEST_ASSERT_UINT8_WITHIN(2, 128, tier2_scalars.drawIntoBottomRight.a);
	assertColorWithin(2, CP_Color_Create(10, 200, 30, 255), tier2_scalars.drawIntoAfterUpdate);
	TEST_ASSERT_TRUE(tier2_scalars.drawIntoLoadedRefused);
	const char* message = tier2_scalars.messageDrawIntoLoaded;
	TEST_ASSERT_EQUAL_INT_MESSAGE(1, tier2_CountText(message, "CProcessing: CP_Image_BeginDrawing was ignored: only an image made with CP_Image_Create"), message);
	TEST_ASSERT_EQUAL_INT_MESSAGE(1, tier2_CountText(message, "CProcessing: "), message);
}
