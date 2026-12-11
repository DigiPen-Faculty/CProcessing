# Lessons

A learn-by-building path for CProcessing, for self-study or alongside a class. Each lesson is **one page of prose plus one finished program**.

| Lesson | Page (a wiki page when released) | Program |
|---|---|---|
| 1. Your first window | [Lesson-01-Your-First-Window.md](Lesson-01-Your-First-Window.md) | [examples/lessons/01_first_window](../../examples/lessons/01_first_window/main.c) |
| 2. Shapes and the coordinate system | [Lesson-02-Shapes-and-Coordinates.md](Lesson-02-Shapes-and-Coordinates.md) | [examples/lessons/02_shapes](../../examples/lessons/02_shapes/main.c) |
| 3. Color | [Lesson-03-Color.md](Lesson-03-Color.md) | [examples/lessons/03_color](../../examples/lessons/03_color/main.c), and the color picker, [examples/color_picker.c](../../examples/color_picker.c) |
| 4. Input | [Lesson-04-Input.md](Lesson-04-Input.md) | [examples/lessons/04_input](../../examples/lessons/04_input/main.c) |
| 5. Moving with vectors and delta time | [Lesson-05-Moving-with-Vectors-and-Delta-Time.md](Lesson-05-Moving-with-Vectors-and-Delta-Time.md) | [examples/lessons/05_movement](../../examples/lessons/05_movement/main.c), and [examples/movement.c](../../examples/movement.c) |
| 6. Collision | [Lesson-06-Collision.md](Lesson-06-Collision.md) | [examples/lessons/06_collision](../../examples/lessons/06_collision/main.c), and [examples/collision.c](../../examples/collision.c) |
| 7. Images and animation | [Lesson-07-Images-and-Animation.md](Lesson-07-Images-and-Animation.md) | [examples/lessons/07_images](../../examples/lessons/07_images/main.c), and [examples/sprite_animation.c](../../examples/sprite_animation.c) |
| 8. Sound | [Lesson-08-Sound.md](Lesson-08-Sound.md) | [examples/lessons/08_sound](../../examples/lessons/08_sound/main.c), and [examples/music_and_sounds.c](../../examples/music_and_sounds.c) |
| 9. Game states | [Lesson-09-Game-States.md](Lesson-09-Game-States.md) | [examples/lessons/09_game_states](../../examples/lessons/09_game_states/main.c), and [examples/game_states.c](../../examples/game_states.c) |
| 10. Capstone: Slime Snacks | [Lesson-10-Capstone.md](Lesson-10-Capstone.md) | [examples/lessons/10_capstone](../../examples/lessons/10_capstone/main.c) |
| 11. Your own state manager (an extra) | [Lesson-11-Your-Own-State-Manager.md](Lesson-11-Your-Own-State-Manager.md) | [examples/lessons/11_state_manager](../../examples/lessons/11_state_manager/main.c) |

And six **projects**: shorter builds, each starting from the template alone, of things a first game needs early.

| Project | Page (a wiki page when released) | Program |
|---|---|---|
| 1. A splash screen | [Project-01-Splash-Screen.md](Project-01-Splash-Screen.md) | [examples/projects/01_splash_screen](../../examples/projects/01_splash_screen/main.c) |
| 2. Text and numbers | [Project-02-Text-and-Numbers.md](Project-02-Text-and-Numbers.md) | [examples/projects/02_text_and_numbers](../../examples/projects/02_text_and_numbers/main.c) |
| 3. Turning and rounding shapes | [Project-03-Turning-and-Rounding-Shapes.md](Project-03-Turning-and-Rounding-Shapes.md) | [examples/projects/03_turning_shapes](../../examples/projects/03_turning_shapes/main.c) |
| 4. Drawing with functions | [Project-04-Drawing-with-Functions.md](Project-04-Drawing-with-Functions.md) | [examples/projects/04_drawing_functions](../../examples/projects/04_drawing_functions/main.c) |
| 5. Buttons and restart | [Project-05-Buttons-and-Restart.md](Project-05-Buttons-and-Restart.md) | [examples/projects/05_buttons_and_restart](../../examples/projects/05_buttons_and_restart/main.c) |
| 6. A game in many files | [Project-06-A-Game-in-Many-Files.md](Project-06-A-Game-in-Many-Files.md) | [examples/projects/06_many_files](../../examples/projects/06_many_files) (nine files) |

Lessons 2 and 4 to 11, and the projects, were written before lessons 1 and 3 had been tried with students, and use the same format, so notes from the pilot may change all of them.

## Decisions

* **Where the prose lives.** The wiki is what students read, and it must match the release students are using (see [Releases and the live wiki](#releases-and-the-live-wiki)). So the lessons are written here, reviewed in pull requests like code, and copied to the wiki with the release that has the features they use. The images are in `images/`.
* **Where the code lives.** `examples/lessons/NN_name/main.c`: one complete program per lesson, run by pasting its text in place of the template's `main.c`, like the other examples (the text, not the file: a copied file keeps its old date, and Visual Studio can run the last build without building it; see [Running an example](../../examples/README.md#running-an-example)). CMake builds each one as `Lesson_NN_name` with warnings as errors, so CI checks them on every platform. They ship in the `examples` folder of every release package.
* **Solutions.** The "make it yours" challenges have no single right answer (they're about choices), so there are no solution files. The finished lesson program is public. If a course wants graded exercises with solutions, those belong with the course.
* **Numbering.** Lessons keep their final numbers (1 and 3 first), so links don't change when the others arrive. Lesson 3 doesn't need lesson 2: it uses circles and rectangles, which lesson 1 introduces.
* **Pause in lesson 9 is a flag** (2026-12-08). `paused` is a variable in the game state: `play_update` draws the game and a cover, and returns before anything moves. Nothing is cleaned up or reset, so there is nothing to get wrong, and `play_init` sets it to false like every other value the game changes. The lesson still teaches states as cards on a table (`SetNextGameState` clears the table for a new part of the game), and says why a pause isn't one. The earlier version made the pause a state of its own, with an empty game exit and `SetNextGameState(NULL, play_update, play_exit)` on the way back. That works, but it depends on `NULL` meaning "skip the init" and on an exit that does nothing, which is easy to break and not a design to teach first. It stays in the lesson as a short "another way" for a pause that grows into a whole screen. The capstone (lesson 10) and `game_states.c` pause with the flag too. `pause_menu.c` and `state_effects.c` keep a pause that is a state of its own, since they are a pause that is a whole screen.
* **Lesson 11 is an extra, after the capstone.** It builds a stack of screens from arrays and structs, on the single-state API (`SetNextGameState` once, and a manager that hands each frame to a stack of screens). It teaches what a push is, why a change is asked for and made at the start of the next frame, and why only the top state gets input. It shows the cost of not having the engine's layers: the screens have a separate draw function, called every frame, since their pictures aren't kept. It uses no assets, so it runs from the template as it is. The sound-ownership, per-state time scale and input-claiming ideas on the roadmap are left to the "Make it yours" list.
* **GIFs, not stills, where the movement is what's taught** (2026-12-02): lessons 1, 5, 6, 7 and 10, and projects 1, 3 and 6. The others stay still pictures, because a still says it all (lessons 2 to 4, projects 2, 4 and 5) or the point is sound (lesson 8). Each GIF is captured from the finished program, with its input scripted (keys, clicks, the mouse path), about 480 pixels wide, a 3 to 7 second loop at 10 frames a second, and under 400 KB. Its first frame should work as a still, since the offline PDF prints only that frame: project 1's loop starts with the logo fully shown, for example. The capture tools (`multishot.c`, `script.h`, a wrapper per program, `build_gifs.py`) are in the maintainers' planning notes; any way of recording a short, small loop of the program will do.
* **The assets in the later lessons.** Lessons 7 to 10 use only the template's `assets` (`SlimeSheet.png`, `Music.wav`, `Coin.wav`, `Jump.wav`, `Hit.wav`). In the capstone each state frees what it loads (the play state owns the sprite sheet and the sounds), because the engine runs the exit of the running state when the program ends, and a state can't tell a switch from a shutdown. That keeps the "whoever loads it frees it" rule from lesson 7 without a global load step.
* **Projects next to the lessons.** The lessons are one path that ends in a capstone; each builds on the one before. A project is a smaller build that needs only the template (and, for 4 to 6, the projects before it), for the things students want early, often for their first assignments: a splash screen, a score on the screen, a shape that turns, a drawing in a function, a button, and a game split into files. A project uses the same format, the same methods and the same helpers as the lessons and examples, and links to the ones that go further. Its finished program is in `examples/projects/NN_name/`, built by CMake as `Project_NN_name` from every `.c` file in the folder, so a project can be several files (project 6 is nine). Projects go wrong on purpose more than lessons do: each wrong turn shows the real message from the compiler or the screen, so students learn to read it.
* **The simple button is `Button`.** Projects 5 and 6 build a button positioned by its middle that acts when the mouse button is let go over it (`Button`, with `MouseIsInside`). The mouse example's `DoButton` is stricter (the press and the release must both be on it) and positioned by its corner. They have different names because they are different code: a helper repeated in several programs keeps one name for one piece of code ([DESIGN.md](../../DESIGN.md)).
* **Two kinds of page, and where the lessons are going** (2026-12-03). Lesson 1 and the projects are **build-alongs**: each step gives the code and says where it goes, and the reader ends with the program. Their finished programs are 51 to 111 lines. Lessons 2 to 11 **read along** with a finished program of 187 to 562 lines, too long to type along to, so each step explains a part of it and the Try its change it. Both kinds are useful (worked examples first, then reading and changing code, then "Make it yours"), but one build-along is too little before the reading starts, and a Try it rarely asks the reader to predict before running. The plan: each lesson becomes **build it small, then explore the finished program**. First a build-along of 60 to 120 lines from the template, with "Run it. You should see..." after each step and the whole program at one or two checkpoints. Then the finished program, with Try its that ask what will happen before it's run, and name where to look. Lessons 2 and 3 first, since they're the on-ramp; then lesson 5 as a trial, whose "make a ball" Try its are half a build-along already, before the others. Lesson 11 stays read-along: it's an extra, for readers ready to read code. The finished programs stay as they are. **Lesson 2 was the first** (2026-12-03): its steps build a street over graph paper (about 100 lines, the whole program shown at the end of step 5), and its finished program, the sheet of every shape, is now the program of an "Explore the lesson program" section after step 6. Each Try it there asks for a guess before the change. Every code line on the page comes from a checkpoint program that was built at `/W4 /WX` and run, and every Try it that changes code was run. Its fragments are marked `<!-- no-compile -->`; the whole program isn't, so the wiki audit compiles it.
* **Format of a lesson.** What you'll make (a picture, or a short GIF where movement is the point), what you'll learn, time and prerequisites; small steps, each with a "Try it"; for a lesson that builds it small, "Explore the lesson program" after the steps; make-it-yours challenges; check-yourself questions; common mistakes. Reference pages are linked, not repeated.
* **Rules from the first pilot** (2026-11-30, below):
  * The top of each page says how to work, starting with its kind: **build it yourself** (lessons 1 and 2, and the projects) or **read along with the finished program** (lessons 3 to 11; lesson 3 reads along with the color picker). Lesson 2 says **build it yourself, then explore**. Until 2026-12-03 lessons 2 and 3 said "type along" but were written to read along (see the note of that date).
  * A Try it that changes the finished program names the function to change.
  * A Try it says what to expect when it isn't obvious, above all when the answer is "nothing changes" or a message.
  * A challenge much bigger than the others says so: "(a bigger one)".
  * Help with build errors is linked ([When it won't build](Debugging#when-it-wont-build)), not repeated.
  * The finished program can be built from the steps: no helpers, input or C that the lesson hasn't taught yet (lesson 2's house scene broke this).
  * **Run every Try it that changes code, in the Visual Studio template, before it's merged.** CI builds only the finished programs, so a Try it nobody ran can't build (project 1's second `timer` stopped at C4459) or show nothing (lesson 11's Save and Restore).

## Trying the pilot with students

All 11 lessons are written, but only as drafts: run them with a class, a TA or a few students, starting with lessons 1 and 3, and watch rather than help. Before a release, give them the template package (`tools\build_release_package.bat -r all -c -z`, from a Developer Command Prompt) and an offline build of the draft wiki plus these pages (`docs/offline/build.ps1 -WikiSource` on a copy of the wiki's draft branch with the lessons added). Notes to collect for each lesson:

* **Time:** how long did each lesson take against the estimate?
* **Where people got stuck:** which step, and what did they try?
* **Errors:** every compiler error, warning and crash, with the exact text, and how they got past it.
* **Silent failures:** times nothing happened and nothing said why (a blank window, a picture or sound that didn't appear). These are candidates for CProcessing's own warnings.
* **The "Try it" prompts:** which were skipped, which were loved, which confused?
* **Check-yourself questions:** could students answer them without scrolling back?
* **Challenges:** which did they pick? Were any too big or too small?
* **Words:** terms that needed more explanation (delta time, handle, `NULL`, `snprintf`, degrees and radians).
* **"I wanted to..." moments:** things they tried that the lesson or the library didn't cover.
* **Verdict:** keep, tweak or rework, and the one change that would help most.

And once for the whole pilot:

* **Setup:** from download to the first window, what went wrong and how long did it take?
* **Getting around:** which other pages and examples did they open, and were the links from lessons to examples used?
* **Reading:** did they read the explanations or skim to the code? Did they type the code or paste it?
* **The color picker:** did it help with lesson 3, or did people play with it and skip the text?
* **Tone and level:** right for high school? For first-semester college?
* **From a TA or another expert:** their own snags, and where they expect a first-semester student would get stuck.

Put what you learn here, under a heading with the date and the group, so the later lessons can use it.

### 2026-11-30: an agent pilot of every lesson and project

**Who and how.** An AI agent worked through all 11 lessons and 6 projects from the pilot kit (the template package and the offline docs), on Windows with Visual Studio 2026, driving Visual Studio and the programs with UI automation. It saved every version of `main.c` it built, the build logs, and a review of each page, outside the repository. Its timings mean nothing (automation, interruptions), and its "a beginner would..." points are its opinion; what it built and saw is solid. Each finding was checked against the pages and programs before anything changed.

**What it found, and what changed:**

* **"Copy this file over `main.c`" ran the old program.** A file copied in File Explorer keeps its old date, older than the last build, so Visual Studio skipped building it and ran the previous program, without a word. Every page and example now says to paste the text in place of the code in `main.c` ([Running an example](../../examples/README.md#running-an-example)). Visual Studio's "run the last successful build?" prompt does the same after a failed build: the wiki's Debugging page and Your first program say to answer No once and for all.
* **CI didn't build what students build.** The CMake build defines `_CRT_SECURE_NO_WARNINGS` and the Visual Studio template didn't, so `fscanf` in lesson 10's high-score challenge stopped at C4996 for students only. The template defines it now.
* **Mistakes in the pages:** lesson 3 named `CP_Math_Sin` and `CP_Math_Cos`, which don't exist; project 3 said `sinf` doesn't take an angle; lesson 11 said "about sixty lines" (it's 120) and "almost no new C". Fixed.
* **Try its that couldn't work:** project 1's second `timer` couldn't build; lesson 11's removed Save and Restore changed nothing visible; lesson 3's "try both" lerps had no HSL lerp to try. Rewritten, and each one run.
* **Program bugs:** project 6 took a click and drew a negative time on the frame its time ran out; project 4's `DrawFace` left its colors set, against its own advice; lesson 6 counted a hit on every frame a ball sat on the start. The first two are fixed. The third stays, as a Try it that shows it, and lesson 10's moment of safety is the answer to it.
* **Lesson 2 didn't match its steps.** Its finished program was a house scene of helper functions with parameters (project 4's topic) and a paint program (lesson 4's input). It's now a sheet of every shape over the coordinates, built from the steps; the scene is the student's own picture in "Make it yours".
* **A silent failure:** resuming a sound stopped with `CP_SoundInstance_Stop` did nothing and said nothing. CProcessing now prints a message.
* **Smaller:** which function to change for each Try it, expected results, hints for the bigger challenges, and the lesson 4 gamepad panel moved up from the window's bottom edge.

**What it suggested that didn't change, and why:** the time estimates (an automated run is no measure of a student); a keyboard stand-in for the gamepad dead zone (a keyboard has no dead zone); a local path beside every GitHub link (the link text already is the path in the template, so one sentence per page says so); full error texts on every page (one Debugging section instead); new slime art to make its flip visible (its eyes already show which way it faces).

**Still to learn from people:** how long each lesson takes a student, which words need explaining, and whether students read or skim. Those need a class or a student pilot.

### 2026-12-03: Justin, lessons 2 and 10 and project 6 from the release package

**What he found.** Lesson 2 said "type along in your own `main.c`, as in lesson 1, one step at a time", so he expected to be told what to type and where. The page didn't do that: each step explains a part of the finished program and shows a piece of its code, without saying where it goes (the grid loop, `windowWidth`, `houseLeft`). It worked as a companion to the program, to read when stuck, not as a walkthrough. Lessons 4 to 11 say so at the top; lessons 2 and 3 didn't. The wiki's Start here and Home also promised more than the lessons do: that both paths "have you type code", and that the lessons "build one game a lesson at a time" (each lesson is its own program).

**What changed.** Every page's "How to work" now starts with its kind, build it yourself or read along with the finished program, and lessons 3, 8, 10, 11 and the projects have one for the first time. Start here and Home describe the two kinds. The plan for the lessons is under [Decisions](#decisions), "Two kinds of page".

## Releases and the live wiki

Students use a release for a whole course, and the wiki has to match it. Lessons use things the current release doesn't have (the examples folder, the new template and its assets, the color picker), so they wait for the release that has them. Until then, nothing here is on the live wiki.
