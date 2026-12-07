// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DigiPen Institute of Technology and CProcessing contributors

// Tier 1 coverage for src/Internal_GameStateLogic.h: the rules of game
// states. The hooks write what happened into a log, so each test checks the
// order in which inits and exits run.
#include <stdio.h>
#include <string.h>
#include "unity.h"
#include "Internal_GameStateLogic.h"

// Two states, told apart by their function pointers
// (each does something different, so an optimizing linker can't fold them
// into one function with one address)
static volatile int gCalls[6];
static void MenuInit(void) { gCalls[0]++; }
static void MenuUpdate(void) { gCalls[1]++; }
static void MenuExit(void) { gCalls[2]++; }
static void GameInit(void) { gCalls[3]++; }
static void GameUpdate(void) { gCalls[4]++; }
static void GameExit(void) { gCalls[5]++; }

static const CP_GSL_State kMenu = { MenuInit, MenuUpdate, MenuExit };
static const CP_GSL_State kGame = { GameInit, GameUpdate, GameExit };

static char gLog[512];

static const char* Name(const CP_GSL_State* state)
{
	if (state->update == MenuUpdate) return "menu";
	if (state->update == GameUpdate) return "game";
	return "?";
}

static CP_GSL_Machine gMachine;

static void Log(const char* what)
{
	const size_t used = strlen(gLog);
	snprintf(gLog + used, sizeof(gLog) - used, "%s%s.%s", used ? " " : "", Name(&gMachine.current), what);
}

static void HookEnter(void* user)
{
	(void)user;
	Log("init");
}
static void HookLeave(void* user)
{
	(void)user;
	Log("exit");
}

static const CP_GSL_Hooks kHooks = { HookEnter, HookLeave, NULL };

static void Reset(void)
{
	memset(&gMachine, 0, sizeof(gMachine));
	gLog[0] = '\0';
}

// Apply what was asked for, as the engine does at the start of a frame
static void NextFrame(void)
{
	CP_GSL_Request request;
	if (CP_GSL_TakeRequest(&gMachine, &request))
	{
		CP_GSL_Apply(&gMachine, &request, &kHooks);
	}
}

static void StartIn(CP_GSL_State state)
{
	Reset();
	CP_GSL_Ask(&gMachine, CP_GSL_SET, state);
	NextFrame();
	gLog[0] = '\0';
}

void test_gamestate_first_set_runs_init(void)
{
	Reset();
	CP_GSL_Ask(&gMachine, CP_GSL_SET, kMenu);
	TEST_ASSERT_FALSE(gMachine.running); // nothing happens until the next frame
	NextFrame();
	TEST_ASSERT_TRUE(gMachine.running);
	TEST_ASSERT_EQUAL_STRING("menu.init", gLog);
}

void test_gamestate_set_exits_then_inits(void)
{
	StartIn(kMenu);
	CP_GSL_Ask(&gMachine, CP_GSL_SET, kGame);
	NextFrame();
	TEST_ASSERT_EQUAL_STRING("menu.exit game.init", gLog);
	TEST_ASSERT_TRUE(gMachine.running);
}

void test_gamestate_the_new_state_is_current_after_a_set(void)
{
	// the hooks look at machine->current: it has to be the old state during
	// its exit (the log above shows that) and the new one afterwards
	StartIn(kMenu);
	CP_GSL_Ask(&gMachine, CP_GSL_SET, kGame);
	NextFrame();
	TEST_ASSERT_EQUAL_PTR(GameUpdate, gMachine.current.update);
}

void test_gamestate_set_to_the_same_state_does_nothing(void)
{
	StartIn(kGame);
	TEST_ASSERT_EQUAL_INT(CP_GSL_DONE, CP_GSL_Ask(&gMachine, CP_GSL_SET, kGame));
	CP_GSL_Request request;
	TEST_ASSERT_TRUE(CP_GSL_TakeRequest(&gMachine, &request));
	TEST_ASSERT_EQUAL_INT(CP_GSL_SAME_STATE, CP_GSL_Apply(&gMachine, &request, &kHooks));
	TEST_ASSERT_EQUAL_STRING("", gLog);
}

void test_gamestate_forced_set_restarts_the_same_state(void)
{
	StartIn(kGame);
	CP_GSL_Ask(&gMachine, CP_GSL_SET_FORCED, kGame);
	NextFrame();
	TEST_ASSERT_EQUAL_STRING("game.exit game.init", gLog);
}

void test_gamestate_nothing_is_applied_until_something_is_asked(void)
{
	StartIn(kGame);
	CP_GSL_Request request;
	TEST_ASSERT_FALSE(CP_GSL_TakeRequest(&gMachine, &request));
	NextFrame();
	TEST_ASSERT_EQUAL_STRING("", gLog);
}

void test_gamestate_the_last_request_wins(void)
{
	StartIn(kGame);
	CP_GSL_Ask(&gMachine, CP_GSL_SET, kMenu);
	CP_GSL_Ask(&gMachine, CP_GSL_SET, kGame); // back to the state it's in: nothing to do
	CP_GSL_Request request;
	TEST_ASSERT_TRUE(CP_GSL_TakeRequest(&gMachine, &request));
	TEST_ASSERT_EQUAL_INT(CP_GSL_SAME_STATE, CP_GSL_Apply(&gMachine, &request, &kHooks));
	TEST_ASSERT_EQUAL_STRING("", gLog);
	TEST_ASSERT_FALSE(CP_GSL_TakeRequest(&gMachine, &request)); // the menu request is gone
}

void test_gamestate_a_forced_request_replaces_an_earlier_set(void)
{
	StartIn(kGame);
	CP_GSL_Ask(&gMachine, CP_GSL_SET, kMenu);
	CP_GSL_Ask(&gMachine, CP_GSL_SET_FORCED, kGame);
	NextFrame();
	TEST_ASSERT_EQUAL_STRING("game.exit game.init", gLog);
}

void test_gamestate_requests_without_update_are_ignored(void)
{
	Reset();
	CP_GSL_State noUpdate = { MenuInit, NULL, MenuExit };
	TEST_ASSERT_EQUAL_INT(CP_GSL_NO_UPDATE, CP_GSL_Ask(&gMachine, CP_GSL_SET, noUpdate));
	TEST_ASSERT_EQUAL_INT(CP_GSL_NO_UPDATE, CP_GSL_Ask(&gMachine, CP_GSL_SET_FORCED, noUpdate));
	TEST_ASSERT_FALSE(gMachine.hasPending);
}

void test_gamestate_an_ignored_request_keeps_the_one_before_it(void)
{
	StartIn(kGame);
	CP_GSL_Ask(&gMachine, CP_GSL_SET, kMenu);
	CP_GSL_State noUpdate = { GameInit, NULL, GameExit };
	CP_GSL_Ask(&gMachine, CP_GSL_SET, noUpdate);
	NextFrame();
	TEST_ASSERT_EQUAL_STRING("game.exit menu.init", gLog);
}

void test_gamestate_a_request_made_while_applying_waits_for_the_next_frame(void)
{
	StartIn(kGame);
	CP_GSL_Ask(&gMachine, CP_GSL_SET, kMenu);
	CP_GSL_Request request;
	TEST_ASSERT_TRUE(CP_GSL_TakeRequest(&gMachine, &request));
	// as if the menu's init asked for something
	CP_GSL_Ask(&gMachine, CP_GSL_SET, kGame);
	CP_GSL_Apply(&gMachine, &request, &kHooks);
	TEST_ASSERT_EQUAL_PTR(MenuUpdate, gMachine.current.update);
	TEST_ASSERT_TRUE(gMachine.hasPending);
	NextFrame();
	TEST_ASSERT_EQUAL_STRING("game.exit menu.init menu.exit game.init", gLog);
}

void test_gamestate_end_runs_the_exit_once(void)
{
	StartIn(kGame);
	CP_GSL_End(&gMachine, &kHooks);
	TEST_ASSERT_EQUAL_STRING("game.exit", gLog);
	TEST_ASSERT_FALSE(gMachine.running);
	CP_GSL_End(&gMachine, &kHooks); // the program is ending: nothing left to end
	TEST_ASSERT_EQUAL_STRING("game.exit", gLog);
}

void test_gamestate_end_with_no_state_does_nothing(void)
{
	Reset();
	CP_GSL_End(&gMachine, &kHooks);
	TEST_ASSERT_EQUAL_STRING("", gLog);
}
