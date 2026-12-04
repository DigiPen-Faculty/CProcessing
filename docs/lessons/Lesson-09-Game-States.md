# Lesson 9: Game states

![Pop!, a game of clicking bubbles before they burst, with a score and lives](images/lesson-09.png)

**You will make:** a complete game with four screens: a menu, the game, a pause and a game over. The game is **Pop!**: bubbles grow, and you click them before they burst.

**You will learn:** what a game state is, how to switch between them, why each has three functions, how states share values, how to put a pause on top of the game, and how to restart without bugs.

**Time:** about 60 minutes.

**You need:** [Lesson 4](Lesson-04-Input) and [Lesson 6](Lesson-06-Collision) (a point inside a circle). Lesson 7's easing is used for a fade.

The finished program is in your template, and on GitHub, as [examples/lessons/09_game_states/main.c](https://github.com/DigiPen-Faculty/CProcessing/blob/main/examples/lessons/09_game_states/main.c) ([how to run it](Examples#running-an-example)). The [game states example](https://github.com/DigiPen-Faculty/CProcessing/blob/main/examples/game_states.c) is a different game with the same structure. Play both.

**How to work: read along with the finished program,** and make the Try its in it. A game ends after three missed bubbles, so to try the pause, press P straight after Enter.

---

## Step 1: A game is several programs

Every game you've played is a few different **modes**: a menu, the game, a pause, a game over screen. Each one draws different things and listens for different keys. The menu waits for Enter. The game moves bubbles. If they were all in one `game_update`, it would be a mess of `if` statements, and you could never tell which part of the code ran when.

A **game state** is one of those modes, with its own code. CProcessing has been using one all along: your `game_init`, `game_update` and `game_exit`. This lesson has four of them.

## Step 2: Three functions

Each state is three functions, and they run at different times:

* **init** runs **once**, when the state starts. Set things up: load files, reset values.
* **update** runs **every frame** while the state is on. Read input, change things, draw.
* **exit** runs **once**, when the state ends. Free what init loaded.

The program has `menu_init`, `menu_update` and `menu_exit`, and the same three for `play`, `pause` and `over`. They are listed together at the top of the file, called **declarations**, so any state can switch to any other, whatever order they are written in:

```C
void menu_init(void);
void menu_update(void);
void menu_exit(void);
...
```

The program starts at the menu:

```C
CP_Engine_SetNextGameState(menu_init, menu_update, menu_exit);
CP_Engine_Run();
```

## Step 3: Switching

To move to another state, ask for it. The menu does when Enter is pressed:

```C
if (CP_Input_KeyTriggered(CP_KEY_ENTER))
{
	CP_Engine_SetNextGameState(play_init, play_update, play_exit);
}
```

The switch doesn't happen on the spot. At the **start of the next frame**, CProcessing runs `menu_exit`, then `play_init`, and from then on `play_update` every frame. So your current `update` finishes first, and a state can't end half way through its own function.

Because it waits, **the last request in a frame wins**, if two are made. That matters in the next steps.

> **Try it:** add a `printf` to each init, update and exit, and play through: menu, play, pause. What order do they come in? (Add `#include <stdio.h>`, and uncomment `CP_System_ShowConsole(true);` in `main` or add it. Print in each update only once, or the console floods: give each state a counter, set it to 0 in its init, and write `if (frames++ == 0) printf("play_update\n");`.) [Game states](Game-states#what-runs-when) has a table of what runs for each kind of switch, to check against.

## Step 4: Values that every state shares

A variable declared **outside** every function is a **global**. It lives as long as the program does, so it is how one state hands something to another. `score` is set in `play_update`, and shown in `over_update`. `bestScore` is kept across games:

```C
int score = 0;
int bestScore = 0;
```

A variable that only one state needs is a good thing to keep next to that state's code, like the bubbles. But **its value is only reset if init does it.** This is the most important sentence in this lesson. The program doesn't reset the bubbles when the program starts. It does so in `play_init`:

```C
void play_init(void)
{
	for (int i = 0; i < BUBBLE_COUNT; i++)
	{
		bubbles[i].active = false;
	}
	score = 0;
	lives = 3;
	...
}
```

That's why "play again" always starts a fresh game: **every value the game changes is set in init**. If you forget one, the last game's value leaks into the next, and the bug shows only the second time you play.

## Step 5: The play state

The game is a handful of bubbles, in a struct, each with a position and a radius. Each frame the radius grows by a **speed times `dt`** (lesson 5), and a click inside one (the distance from the mouse to the middle is no more than the radius, lesson 6) pops it for points, **more for a bigger bubble**. A bubble that reaches `burstRadius` costs a life. When `lives` reaches 0, the game asks for the game over state:

```C
if (lives <= 0)
{
	CP_Engine_SetNextGameState(over_init, over_update, over_exit);
}
```

New bubbles come faster as the score goes up, which is the whole difficulty curve.

## Step 6: Pause is a card on top

Think of game states as **cards on a table**. `CP_Engine_SetNextGameState` clears the table and puts down a new card. That's right for a new part of the game: from the menu to the game, or from the game to game over. The old card is finished with, so its exit runs.

A pause is different. The game isn't over, it's waiting, and when the pause ends it should carry on exactly where it was. So the pause is **put on top** of the game, like a card on top of another:

```C
// in play_update
if (CP_Input_KeyTriggered(CP_KEY_P))
{
	CP_Engine_PushGameState(pause_init, pause_update, pause_exit);
}
```

At the start of the next frame `pause_init` runs, and then `pause_update` every frame. Play is still on the table, underneath: **`play_exit` doesn't run**, `play_update` stops running, so nothing moves, and play's last picture **stays visible** behind the pause. Only the state on top gets input, so the keys you press in the pause don't reach the game.

The pause draws on a clear sheet of its own over the game, so it only draws what goes on top. Clearing its sheet to a see-through black every frame makes a dark cover over the frozen game:

```C
void pause_update(void)
{
	CP_Graphics_ClearBackground(CP_Color_Create(0, 0, 0, 150));
	DrawCenteredText("PAUSED", 230.0f, 80.0f);
	...
	if (CP_Input_KeyTriggered(CP_KEY_P))
	{
		CP_Engine_PopGameState();
	}
}
```

**`CP_Engine_PopGameState` takes the card off**: `pause_exit` runs, and play carries on where it was. **`play_init` doesn't run again**, so the bubbles and the score are as you left them.

R and M in the pause are new parts of the game, so they use `SetNextGameState`, which clears the table: both `pause_exit` and `play_exit` run, then `play_init` (a new game) or `menu_init`.

So: **SetNextGameState for a new part of the game, PushGameState when the game stays where it is but something comes up** (a pause, a dialog box, a "level up!" message), and PopGameState to take it off.

> **Try it:** change the push to `CP_Engine_SetNextGameState(pause_init, pause_update, pause_exit)`, and the pop to `CP_Engine_SetNextGameState(play_init, play_update, play_exit)`. Pause in the middle of a game, and unpause. What happened to the bubbles and the score, and why? (Which functions ran?) Then put it back.

**Another way: a flag.** Before CProcessing had `PushGameState`, games often paused with a variable: `paused`, a true or false that `play_update` checks, so that it still draws the game but skips moving it. That works too, and you will see it in other code. A pushed state keeps the pause's code out of the game's, and is easier when the pause becomes a whole screen of its own, with buttons and an options menu.

## Step 7: Restart

R in the game starts over. You'd think this would work:

```C
CP_Engine_SetNextGameState(play_init, play_update, play_exit);
```

but the state we want is the one **we're already in**, so CProcessing sees that nothing is changing and does nothing (and prints a message pointing to the Forced version). The **Forced** version does it anyway, running `play_exit` and `play_init`:

```C
CP_Engine_SetNextGameStateForced(play_init, play_update, play_exit);
```

Use it when you want to restart the same state. That's the only difference.

## Step 8: A soft switch

Switching is sudden, and a sudden change is a little jarring. The menu, play and game over set `stateTime` to 0 in their init, and add `dt` to it in their update, so it's the seconds since the state started. (The pause doesn't touch it: `stateTime` belongs to play, which carries on with it after the pause. The pause fades its cover in with `CP_Engine_GetGameStateTime()`, a clock the engine keeps for each state.) `DrawFadeIn` uses it to draw a black cover over everything that fades away over half a second, using `EaseOutQuad`, the easing function from lesson 7 (the program has its own copy):

```C
const float progress = CP_Math_ClampFloat(stateTime / 0.5f, 0.0f, 1.0f);
```

It is a small thing, but it makes the switches feel like they were meant.

---

## Make it yours

Pick two or more.

1. **How to play.** Add a state reached from the menu with H. It needs three functions, a declaration at the top, and a way back. Should it be a new card, or a card on top of the menu? (A card on top is drawn over the menu, so give it a background that covers what's under it, or its words land on the menu's.)
2. **Faster over time.** Make the bubbles grow faster the longer the game lasts. (Keep a timer in `play_init`, and add to it with `dt`.)
3. **Bubble types.** Make some bubbles gold: rarer, small, worth ten times as much.
4. **Pick a mode.** Put two buttons on the menu, "Easy" and "Hard" (lesson 6's point in a box, and its `CP_Input_MouseClicked()`), that change `growSpeed` and the lives.
5. **A countdown.** After the menu, the game starts with 3, 2, 1. Is it a new state, or part of play? What would each cost?

## Check yourself

* What are the three functions of a state, and when does each run?
* When does a switch to another state happen?
* How does a state hand a value to the next one?
* What goes wrong if play's init forgets to reset a value?
* Why does the pause use `PushGameState`, and not `SetNextGameState`?
* Which functions run when the pause is taken off with `PopGameState`?
* When do you need `SetNextGameStateForced`?

## Common mistakes

* **The second game starts where the first ended.** Something isn't reset in init.
* **A state never changes.** `SetNextGameState` was asked to switch to the state it's in. Use the Forced version.
* **The program won't build: "undeclared" or "implicit declaration".** A state's functions are used before they're written, and aren't declared at the top.
* **Pausing starts a new game.** The pause was started, or ended, with `SetNextGameState`, so `play_exit` and `play_init` ran. Push the pause, and pop it.
* **The pause cover turns solid black.** A see-through rectangle drawn every frame without clearing builds up on the pause's sheet. Clear it with a see-through color instead.
* **Things load again and again, or never free.** Loading in `update`, or an init without an exit to match it. Each state frees what it loads.
* **Two requests in one frame.** The last one wins. Use `return` after the one that matters.

**Next:** [Lesson 10: Capstone](Lesson-10-Capstone).
