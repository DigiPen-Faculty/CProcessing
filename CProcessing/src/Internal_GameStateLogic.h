//------------------------------------------------------------------------------
// file:	Internal_GameStateLogic.h
// brief:	The rules of game states, used by CP_System.c.
//
//			One game state runs at a time. CP_Engine_SetNextGameState (or the
//			Forced version) asks for a new one; the request is kept and applied
//			at the start of the next frame: the running state's exit runs, then
//			the new state's init. Asking again before then replaces the request,
//			so the last one wins.
//
//			This file is only the bookkeeping: which state is running, what is
//			asked for, and in what order exit and init run. It calls back into
//			the engine (CP_GSL_Hooks) to actually run a state's init or exit,
//			so it has no globals, no window and no OpenGL, and the Tier 1 test
//			project tests it directly.
//
// Internal header: not part of the public API.
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2019-2026 DigiPen Institute of Technology and CProcessing contributors
//------------------------------------------------------------------------------

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "cprocessing_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CP_GSL_State
{
	CP_FunctionPtr init;
	CP_FunctionPtr update;
	CP_FunctionPtr exit;
} CP_GSL_State;

typedef enum CP_GSL_RequestKind
{
	CP_GSL_SET,       // CP_Engine_SetNextGameState: ignored if it is the state already running
	CP_GSL_SET_FORCED // CP_Engine_SetNextGameStateForced: always
} CP_GSL_RequestKind;

typedef struct CP_GSL_Request
{
	CP_GSL_RequestKind kind;
	CP_GSL_State state;
} CP_GSL_Request;

typedef enum CP_GSL_Result
{
	CP_GSL_DONE,
	CP_GSL_SAME_STATE, // a set for the state that is already running: nothing to do
	CP_GSL_NO_UPDATE   // a state without an update function: ignored
} CP_GSL_Result;

typedef struct CP_GSL_Machine
{
	CP_GSL_State current;
	bool running; // false until the first state starts, and after the last one ends
	CP_GSL_Request pending;
	bool hasPending;
} CP_GSL_Machine;

// How the rules run a state
//   enter: the state in machine->current was just put in place; run its init
//   leave: the state in machine->current is about to end; run its exit
typedef struct CP_GSL_Hooks
{
	void (*enter)(void* user);
	void (*leave)(void* user);
	void* user;
} CP_GSL_Hooks;

static inline bool CP_GSL_SameState(const CP_GSL_State* a, const CP_GSL_State* b)
{
	return a->init == b->init && a->update == b->update && a->exit == b->exit;
}

//------------------------------------------------------------------------------
// Requests: made at any time, applied at the start of the next frame.

static inline CP_GSL_Result CP_GSL_Ask(CP_GSL_Machine* machine, CP_GSL_RequestKind kind, CP_GSL_State state)
{
	if (state.update == NULL)
	{
		return CP_GSL_NO_UPDATE;
	}
	// whatever was asked before this in the same frame doesn't matter: the
	// last request wins
	machine->pending.kind = kind;
	machine->pending.state = state;
	machine->hasPending = true;
	return CP_GSL_DONE;
}

// Takes the request waiting for the next frame, if there is one, so a request
// made while it is applied (by an init or an exit) waits for the frame after
static inline bool CP_GSL_TakeRequest(CP_GSL_Machine* machine, CP_GSL_Request* out)
{
	if (!machine->hasPending)
	{
		return false;
	}
	*out = machine->pending;
	machine->hasPending = false;
	return true;
}

//------------------------------------------------------------------------------
// Applying a request

// Ends the running state, if there is one (also when the program is ending)
static inline void CP_GSL_End(CP_GSL_Machine* machine, const CP_GSL_Hooks* hooks)
{
	if (!machine->running)
	{
		return;
	}
	if (hooks && hooks->leave)
	{
		hooks->leave(hooks->user);
	}
	machine->running = false;
}

static inline CP_GSL_Result CP_GSL_Apply(CP_GSL_Machine* machine, const CP_GSL_Request* request, const CP_GSL_Hooks* hooks)
{
	// a set (not forced) to the state that is already running does nothing
	if (request->kind == CP_GSL_SET && machine->running && CP_GSL_SameState(&machine->current, &request->state))
	{
		return CP_GSL_SAME_STATE;
	}
	CP_GSL_End(machine, hooks);
	machine->current = request->state;
	machine->running = true;
	if (hooks && hooks->enter)
	{
		hooks->enter(hooks->user);
	}
	return CP_GSL_DONE;
}

#ifdef __cplusplus
}
#endif
