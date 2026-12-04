# Lesson 7: Images and animation

![A slime walks to the right, then an orb eases from the slime to each click, with a trail of ghosts showing the easing](images/lesson-07.gif)

**You will make:** a slime that walks around and hops while it walks, and an orb that glides from the slime to wherever you click, in a style you can change.

**You will learn:** how to load and draw a picture, how to draw just one frame out of a sprite sheet, how to animate by choosing a frame from the time, how to flip a picture, and how easing makes movement feel alive.

**Time:** about 60 minutes.

**You need:** [Lesson 4](Lesson-04-Input) and [Lesson 5](Lesson-05-Moving-with-Vectors-and-Delta-Time). The slime walks the way the player did in lesson 5.

The finished program is in your template, and on GitHub, as [examples/lessons/07_images/main.c](https://github.com/DigiPen-Faculty/CProcessing/blob/main/examples/lessons/07_images/main.c) ([how to run it](Examples#running-an-example)). The [sprite animation example](https://github.com/DigiPen-Faculty/CProcessing/blob/main/examples/sprite_animation.c) shows the animation part on its own. Run both. The slime and its sprite sheet, `SlimeSheet.png`, are in the `assets` folder of the project template.

**How to work: read along with the finished program,** and make the Try its in it. In order, it has: the sprite sheet's sizes and `framesPerSecond` near the top, then the easing functions and `tripTime`, then `game_init`, which loads the sheet. `game_update` walks the slime, moves the animation timer and the orb, and then draws, ending with the sheet in the corner. `game_exit` frees the sheet.

---

## Step 1: Load once, draw many times

So far you have drawn with shapes. A game can also draw a **picture** from a file. Loading is the slow part (the computer reads the file, and unpacks it), so it happens **once**, in `game_init`, and the picture is kept in a variable:

```C
CP_Image slimeSheet;

void game_init(void)
{
	slimeSheet = CP_Image_Load("assets/SlimeSheet.png");
}
```

The text in the quotes is a **path**: where the file is, starting from the folder your program runs in. The template puts pictures in `assets`, so the path starts with `assets/`. Loading never goes in `game_update`, because that would read the file again on every frame. When the game is done with the picture, you give it back in `game_exit`:

```C
void game_exit(void)
{
	CP_Image_Free(&slimeSheet);
}
```

The rule is the same for every file you load: **whoever loads it, frees it.**

> **Try it:** change the path to `assets/Nothing.png` and run. What happens? (Nothing is drawn. CProcessing also prints a message naming the file it couldn't find and the folder it looked in: run with F5 and look in Visual Studio's *Output* window, or see [Messages from CProcessing](Debugging#messages-from-cprocessing). Check the spelling and the folder before you check anything else.)

## Step 2: Drawing a picture

```C
CP_Image_Draw(slimeSheet, 400.0f, 300.0f, 512.0f, 64.0f, 255);
```

The numbers are the **x and y of the middle**, the **width and height** you want it drawn at (not the size of the file, so you can stretch or shrink it), and the **alpha**, from 0 (see-through) to 255 (solid), as in lesson 3. A picture is drawn from its middle by default, and `CP_Settings_ImageMode(CP_POSITION_CORNER)` changes it, like `RectMode` in lesson 2.

If you draw `SlimeSheet.png` whole, you get a long strip of eight slimes, which is what the program shows in the top corner. It is a **sprite sheet**.

> **Try it:** draw the whole sheet in the middle of the window at twice its size. Then at half the alpha.

## Step 3: A sprite sheet is a flipbook

A character with several poses could be eight separate files, but then you'd load and keep track of eight things. Games put all the frames in **one image**, side by side, and draw **one piece** of it at a time. `SlimeSheet.png` has 8 frames in a row, each 64 pixels across and 64 down, so it's 512 pixels wide.

`CP_Image_DrawSubImage` draws part of a picture. After the size of the drawing, it takes the part you want, as its **edges in the picture's own pixels**: `left`, `top`, `right` and `bottom`.

```C
const float frameLeft = currentFrame * frameSize;	// frame 0 starts at 0, frame 1 at 64, frame 2 at 128...
const float frameRight = frameLeft + frameSize;		// and it ends 64 later
CP_Image_DrawSubImage(slimeSheet, x, y, 128.0f, 128.0f, frameLeft, 0.0f, frameRight, frameSize, 255);
```

The frame is 64 pixels across but is **drawn** 128 across, so it's twice as big. Frames are counted from **0**, like array indexes (the first one is frame 0, and the last of eight is frame 7).

> **Try it:** draw only frame 4 in the middle. Then draw frame 7 next to it.

## Step 4: Animation is choosing the frame from the time

A flipbook seems to move because the pages change at a steady speed. So: **keep time, and move to the next frame when enough has passed.** Lesson 5's `dt` again:

```C
frameTimer += dt;
const float frameDuration = 1.0f / framesPerSecond;		// 12 frames a second: each shows for 1/12 of a second
while (frameTimer >= frameDuration)
{
	frameTimer -= frameDuration;
	currentFrame = (currentFrame + 1) % FRAME_COUNT;
}
```

Each frame, the time is added up. When a frame's worth has gone by, take it away and go on to the next frame. The `%` (remainder) makes `currentFrame` go from 7 back to 0, so it loops. (The `while` rather than an `if` is for a slow frame that takes longer than one animation frame: the animation catches up.) Because it uses time and not frames, the slime animates at the same speed on every computer, which is the same lesson as lesson 5.

The program only does this **while the slime is walking**. When it stops, it goes back to frame 0, the slime resting on the ground:

```C
else
{
	currentFrame = 0;
	frameTimer = 0.0f;
}
```

> **Try it:** change `framesPerSecond` to 4, then to 30. When does it look like walking, and when like a flicker?

## Step 5: Facing left

The slime should face the way it goes. You don't need a second set of frames: ask for the frame's edges **the other way round**, giving the right edge first and the left edge second, and the picture is drawn flipped:

```C
if (facingLeft)
{
	CP_Image_DrawSubImage(slimeSheet, x, y, 128.0f, 128.0f, frameRight, 0.0f, frameLeft, frameSize, 255);
}
```

`facingLeft` is a variable that remembers the last way the slime moved across. It's only changed when the slime is moving across, so going straight up doesn't turn it round. The slime's eyes look the way it faces, so watch them when it turns.

> **Try it:** make the slime face the mouse instead of the way it's walking.

## Step 6: Easing

Now the orb. Click, and it glides from the slime to the mouse. The simplest way to move something from `start` to `end` is **lerp**, from lesson 3: `CP_Vector_Lerp(start, end, t)` gives the point `t` of the way there, with `t` from 0 (at the start) to 1 (at the end). Make `t` the **progress of the trip** in time:

```C
orbTimer += dt;
float progress = CP_Math_ClampFloat(orbTimer / tripTime, 0.0f, 1.0f);		// 0 at the start, 1 at the end
CP_Vector orb = CP_Vector_Lerp(orbStart, orbEnd, progress);
```

That moves at a steady pace, **linear** movement, and it looks mechanical: nothing in the real world starts at full speed or stops at once. **Easing** fixes this by bending the progress before it is used. An easing function takes the progress (0 to 1) and gives back a number (also 0 to 1) that is **how far along the path to be**.

It's a function you write yourself, and it's only a line of math. Multiply the progress by itself: small numbers get smaller (0.5 times 0.5 is 0.25), so the orb starts slow and catches up at the end. Turn the progress round first (`1.0f - t`), do the same, and turn it back, and you get the opposite, fast at first and gentle at the end:

```C
float EaseInQuad(float t)
{
	return t * t;							// a quarter of the way at half the time
}

float EaseOutQuad(float t)
{
	return 1.0f - (1.0f - t) * (1.0f - t);	// three quarters of the way at half the time
}
```

Then put one between the time and the lerp:

```C
orb = CP_Vector_Lerp(orbStart, orbEnd, EaseOutQuad(progress));
```

The orb is in the same place at the start and at the end, and the trip takes the same time. It's only the **pace** in between that's different. Press 1 to 5 in the program, click, and look at the **ghosts**: each is where the orb is at a regular beat in time. Wide gaps are fast and close gaps are slow.

| Easing | How it moves | Use it for |
|---|---|---|
| none (linear) | steady | scrolling, a loading bar |
| `EaseInQuad`, `EaseInCubic` | starts slow, ends fast | something leaving, or speeding up |
| `EaseOutQuad`, `EaseOutCubic` | starts fast, ends slow | something arriving, a menu sliding in, the most natural default |
| `EaseInOutQuad`, `EaseInOutCubic` | slow, fast, slow | moving between two resting places |
| `EaseOutBounce` | arrives, and bounces to a stop | something dropped, or popping in |

Cubic is a stronger version of quad: the same shape, more extreme (`t * t * t`). The program writes out the cubic ones and the bounce; `examples/easing.c` draws twelve easings side by side, with the code of each to copy. Easing isn't only for position. Ease a size to make something pop in (the capstone does this to a coin), ease an alpha to fade, ease a color with `CP_Color_Lerp`.

> **Try it:** in the program, make the trip 4 seconds long and compare all five easings by their ghosts.

---

## Make it yours

Pick two or more.

1. **A follower.** Draw a second slime that follows the first, a little behind. (It needs its own frame timer, or it will walk in step.)
2. **Fade out.** Make the orb fade out as it arrives, by easing its alpha. You need a color with an alpha, from lesson 3.
3. **A scene.** Draw a picture of your own behind the slime. Put a `.png` in `assets`, load it in init and free it in exit.
4. **Jump** (a bigger one). When Space is pressed, make the slime hop up and come down over half a second, using `EaseOutQuad` for going up and `EaseInQuad` for coming down. You need a jump timer that starts at Space, and a height worked out from it each frame (eased up for the first quarter second, eased down for the second). Draw the slime that much higher, and don't start a jump while one is going.
5. **Flash.** Make the slime flash white for a fifth of a second when you press a key. Call `CP_Settings_Overlay` with white just before drawing the slime, and `CP_Settings_NoOverlay` just after, so nothing else flashes. Then fade the flash out, by lowering the overlay color's alpha as the time runs out.

## Check yourself

* Why is an image loaded in `game_init` and not in `game_update`?
* What is a sprite sheet, and why do games use them?
* In `CP_Image_DrawSubImage`, what are `left`, `top`, `right` and `bottom`, and in what units?
* How does the animation know when to go on to the next frame, and why does that not depend on the frame rate?
* How do you draw a frame flipped?
* What does an easing function change, and what does it leave the same?

## Common mistakes

* **Nothing is drawn.** The path is wrong, or the working folder isn't the one with `assets` in it. CProcessing's message says which file it couldn't find and where it looked ([Messages from CProcessing](Debugging#messages-from-cprocessing)). Test with the file the lesson uses.
* **The game runs slower and slower, or stutters.** `CP_Image_Load` is in `game_update`. (After a thousand loads of the same file, CProcessing prints a message saying so.)
* **The animation runs at a different speed on each computer.** It changes the frame every frame, instead of by time.
* **The slime shows two frames at once.** The corners are in the wrong units. They are pixels of the **sheet**, not of the window.
* **A frame is the wrong width.** `frameRight` is `frameLeft` plus the width of one frame. Check `frameSize`.
* **An easing does nothing.** It was given a number outside 0 to 1, or the progress was never divided by the trip's duration.

**Next:** [Lesson 8: Sound](Lesson-08-Sound).
