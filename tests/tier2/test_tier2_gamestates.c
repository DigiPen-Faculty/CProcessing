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

void test_tier2_gamestate_the_running_state_exits_when_the_program_ends(void)
{
	TEST_ASSERT_TRUE(tier2_scalars.shutdownExitRan);
}

// Scn_GameStateRequests: P runs frames 0 and 1, restarts, runs 2 and 3, goes to
// Q (which asks for P in its init), runs frame 4, then P runs frame 5 and the
// program goes back to the harness. The log is the whole story; each test
// below checks the part of it its name is about.
#define REQUESTS_LOG tier2_scalars.stateRequestLog

void test_tier2_gamestate_a_request_for_the_running_state_does_nothing_and_forced_restarts_it(void)
{
	// P asked for itself in frame 0: no exit or init between u0 and u1.
	// Forced in frame 1: exit then init, then u2
	TEST_ASSERT_NOT_NULL(strstr(REQUESTS_LOG, "P.init P.u0 P.u1 P.exit P.init P.u2"));
}

void test_tier2_gamestate_the_last_request_in_a_frame_wins(void)
{
	// frame 2 asked for Q, then for P (running): nothing, so u3 follows u2
	TEST_ASSERT_NOT_NULL(strstr(REQUESTS_LOG, "P.u2 P.u3 P.exit Q.init"));
}

void test_tier2_gamestate_a_request_made_in_an_init_waits_for_the_next_frame(void)
{
	// Q's init asked for P: Q still runs a frame (u4) before the change
	TEST_ASSERT_NOT_NULL(strstr(REQUESTS_LOG, "Q.init Q.u4 Q.exit P.init P.u5"));
	TEST_ASSERT_EQUAL_STRING("P.init P.u0 P.u1 P.exit P.init P.u2 P.u3 P.exit Q.init Q.u4 Q.exit P.init P.u5 P.exit", REQUESTS_LOG);
}

void test_tier2_gamestate_a_state_with_no_update_function_is_ignored_and_said_once(void)
{
	// frame 0 asked for one with no update after asking for P: P stayed (the
	// log has no Q before frame 3), and the message came once for two requests
	const char* messages = tier2_scalars.messageStateRequests;
	TEST_ASSERT_EQUAL_INT_MESSAGE(1, tier2_CountText(messages, "CProcessing: a game state needs an update function; this one was ignored."), messages);
	TEST_ASSERT_EQUAL_INT_MESSAGE(1, tier2_CountText(messages, "CProcessing: "), messages);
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
