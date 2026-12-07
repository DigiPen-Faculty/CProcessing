// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DigiPen Institute of Technology and CProcessing contributors

// Assertions against scalars tier2_capture.c already captured. See
// Scn_SystemEngineState in tier2_capture.c for why these have to be read
// during the engine run rather than after.
#include "unity.h"
#include "tier2_capture.h"

// The window's width: the canvas, unless the window system won't make a
// window that narrow (Windows at a high scaling, such as a laptop's own
// screen at 250%: see NarrowestWindowWidth in tier2_capture.c)
static int ExpectedWindowWidth(void)
{
	return tier2_scalars.windowNarrowestWidth > TIER2_CANVAS_SIZE ? tier2_scalars.windowNarrowestWidth : TIER2_CANVAS_SIZE;
}

void test_tier2_system_window_size_matches_what_was_set(void)
{
	TEST_ASSERT_EQUAL_INT(ExpectedWindowWidth(), tier2_scalars.windowWidthAfterSet);
	TEST_ASSERT_EQUAL_INT(TIER2_CANVAS_SIZE, tier2_scalars.windowHeightAfterSet);
}

// Scn_SystemFrameRateNoLimit set the frame rate to 0 and then -30, which
// mean no limit; every later scenario was still captured
void test_tier2_system_frame_rate_zero_means_no_limit(void)
{
	TEST_ASSERT_TRUE(tier2_scalars.frameRateNoLimitSet);
	TEST_ASSERT_EQUAL_INT(SCN_COUNT, tier2_scalars.scenariosCaptured);
}

// Scn_SystemWindowIcon gave CP_System_SetWindowIcon a picture, no picture, an
// empty name, a file that isn't there and a file that isn't a picture
void test_tier2_system_window_icon_survives_good_and_bad_files(void)
{
	TEST_ASSERT_TRUE(tier2_scalars.windowIconRan);
	TEST_ASSERT_EQUAL_INT(SCN_COUNT, tier2_scalars.scenariosCaptured);
}

// The icon can be chosen before CP_Engine_Run, like the title: it says
// nothing, and on Windows the window opens with it
void test_tier2_system_window_icon_before_run_is_used(void)
{
	TEST_ASSERT_EQUAL_STRING("", tier2_scalars.messageIconBeforeRun);
#ifdef _WIN32
	TEST_ASSERT_TRUE(tier2_scalars.windowIconBeforeRunChecked);
	TEST_ASSERT_TRUE(tier2_scalars.windowIconBeforeRunSet);
#else
	TEST_PASS_MESSAGE("only Windows can be asked for a window's icon");
#endif
}

// On Windows the window can say whether it has an icon
void test_tier2_system_window_icon_is_on_the_window(void)
{
#ifdef _WIN32
	TEST_ASSERT_TRUE(tier2_scalars.windowIconChecked);
	TEST_ASSERT_TRUE(tier2_scalars.windowIconSet);
#else
	TEST_PASS_MESSAGE("only Windows can be asked for a window's icon");
#endif
}

// A window size chosen in init applies before the first update. (Where the
// window system applies sizes later, as X11 and Wayland can, the first update
// may still see the old one.)
void test_tier2_system_window_size_chosen_in_init_is_there_for_the_first_update(void)
{
#ifdef _WIN32
	TEST_ASSERT_EQUAL_INT(ExpectedWindowWidth(), tier2_scalars.windowWidthInFirstUpdate);
#else
	TEST_PASS_MESSAGE("the window system may apply the size a moment later");
#endif
}

void test_tier2_system_frame_count_advances(void)
{
	TEST_ASSERT_GREATER_THAN_UINT(tier2_scalars.frameCountEarly, tier2_scalars.frameCountLater);
}

void test_tier2_system_timing_getters_are_sane(void)
{
	TEST_ASSERT_GREATER_OR_EQUAL_FLOAT(0.0f, tier2_scalars.dtSample);
	TEST_ASSERT_GREATER_OR_EQUAL_FLOAT(0.0f, tier2_scalars.millisSample);
	TEST_ASSERT_GREATER_OR_EQUAL_FLOAT(0.0f, tier2_scalars.secondsSample);
	TEST_ASSERT_GREATER_THAN_FLOAT(0.0f, tier2_scalars.frameRateSample);
}

void test_tier2_system_dt_is_capped_after_a_stall(void)
{
	// The frame after a 0.3 s stall: dt is at most 0.1 s, real time still passed
	TEST_ASSERT_GREATER_THAN_FLOAT(0.0f, tier2_scalars.dtAfterStall);
	TEST_ASSERT_LESS_OR_EQUAL_FLOAT(0.1f, tier2_scalars.dtAfterStall);
	TEST_ASSERT_GREATER_OR_EQUAL_FLOAT(0.3f, tier2_scalars.secondsAfterStall - tier2_scalars.secondsBeforeStall);
}

void test_tier2_system_window_focus_is_a_valid_bool(void)
{
	TEST_ASSERT_TRUE(tier2_scalars.windowFocusSample == true || tier2_scalars.windowFocusSample == false);
}

void test_tier2_system_display_info_is_positive(void)
{
	TEST_ASSERT_GREATER_THAN_INT(0, tier2_scalars.displayWidth);
	TEST_ASSERT_GREATER_THAN_INT(0, tier2_scalars.displayHeight);
	// 0 means "unknown": virtual displays (Xvfb, some VMs/remote sessions)
	// don't report a refresh rate, and GLFW passes that through as 0.
	TEST_ASSERT_GREATER_OR_EQUAL_INT(0, tier2_scalars.displayRefreshRate);
	TEST_ASSERT_LESS_OR_EQUAL_INT(1000, tier2_scalars.displayRefreshRate);
}

void test_tier2_engine_pre_and_post_update_hooks_fire(void)
{
	TEST_ASSERT_GREATER_THAN_INT(0, tier2_scalars.preUpdateHookCount);
	TEST_ASSERT_GREATER_THAN_INT(0, tier2_scalars.postUpdateHookCount);
}

void test_tier2_system_window_queries_before_run_report_no_window(void)
{
	TEST_ASSERT_EQUAL_UINT(false, tier2_scalars.windowFocusBeforeRun);
	TEST_ASSERT_EQUAL_INT(0, tier2_scalars.displayRefreshRateBeforeRun);
}

void test_tier2_system_cursor_hidden_before_run_stays_hidden(void)
{
	TEST_ASSERT_EQUAL_UINT(false, tier2_scalars.cursorVisibleBeforeRun);
	TEST_ASSERT_EQUAL_UINT(false, tier2_scalars.cursorVisibleAtStart);
}

void test_tier2_system_cursor_getter_follows_showcursor(void)
{
	TEST_ASSERT_EQUAL_UINT(true, tier2_scalars.cursorVisibleAfterShow);
	TEST_ASSERT_EQUAL_UINT(false, tier2_scalars.cursorVisibleAfterHide);
}

void test_tier2_system_cursor_mode_getters_follow_setcursormode(void)
{
	// ShowCursor(false) before CP_Engine_Run is the hidden mode
	TEST_ASSERT_EQUAL_INT(CP_CURSOR_HIDDEN, tier2_scalars.cursorModeBeforeRun);
	TEST_ASSERT_EQUAL_INT(CP_CURSOR_DISABLED, tier2_scalars.cursorModeAfterDisable);
	TEST_ASSERT_EQUAL_UINT(false, tier2_scalars.cursorVisibleWhileDisabled);
	// reported as set on every platform, though macOS can't keep it in the window
	TEST_ASSERT_EQUAL_INT(CP_CURSOR_CAPTURED, tier2_scalars.cursorModeAfterCapture);
	TEST_ASSERT_EQUAL_UINT(true, tier2_scalars.cursorVisibleWhileCaptured);
	TEST_ASSERT_EQUAL_INT(CP_CURSOR_CAPTURED, tier2_scalars.cursorModeAfterInvalid);
	TEST_ASSERT_EQUAL_INT(CP_CURSOR_NORMAL, tier2_scalars.cursorModeAfterShow);
}

void test_tier2_system_console_hide_then_show_round_trips(void)
{
	TEST_ASSERT_TRUE(tier2_scalars.consoleVisibleBeforeRun == true || tier2_scalars.consoleVisibleBeforeRun == false);
	TEST_ASSERT_TRUE(tier2_scalars.consoleVisibleAfterHide == true || tier2_scalars.consoleVisibleAfterHide == false);
	TEST_ASSERT_EQUAL_UINT(tier2_scalars.consoleVisibleBeforeRun, tier2_scalars.consoleVisibleAfterReshow);
}

void test_tier2_system_console_printf_keeps_working(void)
{
	TEST_ASSERT_GREATER_OR_EQUAL_INT(0, tier2_scalars.printfAfterShowConsole);
	TEST_ASSERT_GREATER_OR_EQUAL_INT(0, tier2_scalars.printfAfterHideConsole);
}

// ---- System getters ----

void test_tier2_system_vsync_and_resizable_chosen_before_run_are_kept(void)
{
	TEST_ASSERT_TRUE(tier2_scalars.vsyncBeforeRun);
	TEST_ASSERT_TRUE(tier2_scalars.resizableBeforeRun);
	TEST_ASSERT_TRUE(tier2_scalars.vsyncInRun);
	TEST_ASSERT_TRUE(tier2_scalars.resizableInRun);
}

void test_tier2_system_vsync_and_resizable_getters_follow_the_setters(void)
{
	TEST_ASSERT_TRUE(tier2_scalars.vsyncSetOff);
	TEST_ASSERT_TRUE(tier2_scalars.resizableSetOff);
}

void test_tier2_system_is_fullscreen_is_false_in_a_window(void)
{
	TEST_ASSERT_FALSE(tier2_scalars.fullscreenBeforeRun);
	TEST_ASSERT_FALSE(tier2_scalars.fullscreenInRun);
}

void test_tier2_system_target_frame_rate_gives_the_limit_and_0_for_none(void)
{
	TEST_ASSERT_EQUAL_FLOAT(60.0f, tier2_scalars.targetFrameRateDefault);
	TEST_ASSERT_EQUAL_FLOAT(30.0f, tier2_scalars.targetFrameRateSet30);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, tier2_scalars.targetFrameRateSet0);
	TEST_ASSERT_EQUAL_FLOAT(0.0f, tier2_scalars.targetFrameRateSetNegative);
}
