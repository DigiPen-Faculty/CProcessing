# Lesson 2: Shapes and the coordinate system

![Every shape over a grid of coordinates, with red dots at the numbers each one was given, and a little house](images/lesson-02.png)

**You will make:** a sheet of every shape CProcessing draws, over a grid of the window's coordinates, with a red dot at each number you gave it. Then a picture of your own.

**You will learn:** where every shape goes, what the position modes do, how fill and stroke work, how to let arithmetic and loops do the placing, and why a drawing stays on the screen.

**Time:** about 45 minutes.

**You need:** [Lesson 1](Lesson-01-Your-First-Window), or any program that draws a circle.

The finished program is in your template, and on GitHub, as [examples/lessons/02_shapes/main.c](https://github.com/DigiPen-Faculty/CProcessing/blob/main/examples/lessons/02_shapes/main.c) ([how to run it](Examples#running-an-example)). Each part of its `game_update` is one step below.

**How to work: read along with the finished program.** Run it, then read each step: it explains one part of the program's `game_update`, with its code. Make the Try its in the finished program, or in a `main.c` of your own when one draws something new.

---

## Step 1: Where is everything?

Every position is a pair of numbers, **x** and **y**, in pixels:

![The window's coordinates: (0, 0) at the top left, x to the right, y down](images/coordinates.png)

* (0, 0) is the **top left** corner.
* **x** grows to the right.
* **y** grows **down**. A bigger y is lower in the window. (It's the other way from a graph in math class.)
* The bottom right corner is (width, height), which you can ask for with `CP_System_GetWindowWidth()` and `CP_System_GetWindowHeight()`.

The lesson program draws a faint line every 50 pixels and numbers every 100, so you can read off where anything is. A loop draws the lines:

```C
for (int i = 50; i < 800; i += 50)
{
	CP_Graphics_DrawLine((float)i, 0.0f, (float)i, windowHeight);	// up and down, at x = i
	CP_Graphics_DrawLine(0.0f, (float)i, windowWidth, (float)i);	// across, at y = i
}
```

> **Try it:** draw a circle at (0, 0) and another at the bottom right corner of your window. Why are they cut off? (Only the part of a shape inside the window is shown.)

## Step 2: The shapes

Here is everything CProcessing draws. Every shape takes its numbers as `float`s, so write `100.0f`.

```C
CP_Graphics_DrawPoint(x, y);                          // one dot
CP_Graphics_DrawLine(x1, y1, x2, y2);                 // a line between two points
CP_Graphics_DrawRect(x, y, width, height);            // a rectangle
CP_Graphics_DrawCircle(x, y, diameter);               // a circle
CP_Graphics_DrawEllipse(x, y, width, height);         // an oval
CP_Graphics_DrawTriangle(x1, y1, x2, y2, x3, y3);     // three corners
CP_Graphics_DrawQuad(x1, y1, x2, y2, x3, y3, x4, y4); // four corners, in order around the shape
CP_Graphics_DrawArc(x, y, diameter, startDegrees, sweepDegrees); // part of a circle's outline
CP_Graphics_DrawPie(x, y, diameter, startDegrees, sweepDegrees); // a slice of a circle
```

**The third number of a circle is how wide it is (the diameter), not the radius.** A circle of radius 50 is `DrawCircle(x, y, 100.0f)`. This is the most common surprise here.

The lesson program draws one of each, and then a small red dot at every x and y it gave them. For a rectangle or a circle there's one dot, in the middle. For a line, a triangle or a quad, there's a dot at each corner, because those numbers *are* the corners:

```C
CP_Graphics_DrawRect(234.0f, 95.0f, 60.0f, 40.0f);
CP_Graphics_DrawTriangle(450.0f, 120.0f, 480.0f, 65.0f, 510.0f, 120.0f);

// The red dots: the numbers each shape was given
CP_Settings_Fill(CP_Color_Create(255, 70, 70, 255));
CP_Graphics_DrawCircle(234.0f, 95.0f, 7.0f);
CP_Graphics_DrawCircle(450.0f, 120.0f, 7.0f);
CP_Graphics_DrawCircle(480.0f, 65.0f, 7.0f);
CP_Graphics_DrawCircle(510.0f, 120.0f, 7.0f);
```

An arc and a pie start at an angle and go clockwise by the sweep. **0 degrees points right and 90 points down** (because y goes down). So the program's pie, from 0 with a sweep of 90, is the slice between right and down, and its arc, from 180 with a sweep of 180, is the top half of a circle:

```C
CP_Graphics_DrawArc(644.0f, 105.0f, 60.0f, 180.0f, 180.0f);
CP_Graphics_DrawPie(726.0f, 80.0f, 70.0f, 0.0f, 90.0f);
```

> **Try it:** draw one of each shape in a row across the window. Which one was hardest to place? Try a pie with a sweep of 270, then of -90. (A negative sweep goes the other way.)

## Step 3: Where does the shape go?

You gave `DrawRect` an x and a y. Is that the rectangle's middle, or its corner? **It depends on the position mode:**

![The same rectangle drawn at the same point in the two modes](images/position-modes.png)

* `CP_POSITION_CENTER` (the **default**) puts the middle of the shape at your x and y.
* `CP_POSITION_CORNER` puts the top left corner there.

You choose one for rectangles and one for ellipses and circles. The lesson program draws the same rectangle and the same circle, at the same red dot, in each mode:

```C
CP_Settings_RectMode(CP_POSITION_CENTER);
CP_Graphics_DrawRect(110.0f, 300.0f, 120.0f, 70.0f);	// its middle is on the dot

CP_Settings_RectMode(CP_POSITION_CORNER);
CP_Graphics_DrawRect(110.0f, 300.0f, 120.0f, 70.0f);	// its top left corner is on the dot
```

Lines, triangles, quads and points don't have a mode: their numbers are the points themselves.

Which mode is better? It depends on what you're drawing. Walls and a ground that must line up at an edge are easy in `CORNER`: "a rectangle 800 wide whose top left is (0, 580)". A window that is centered on a spot is easy in `CENTER`. **A mode stays set until you change it**, so set the one you need before each part. The house at the bottom of the lesson program uses both: the corner for its walls and door, the middle for its window.

> **Try it:** draw a rectangle at (0, 0) in each mode. Where does each one go? Then draw a circle at the window's middle in each mode. [Coordinates and position modes](Coordinates-and-position-modes) has more.

## Step 4: Fill and stroke

A shape has two looks: its **fill** (the inside) and its **stroke** (the outline). You choose them before drawing:

```C
CP_Settings_Fill(CP_Color_Create(70, 110, 220, 255));       // the inside color
CP_Settings_Stroke(CP_Color_Create(240, 240, 255, 255));    // the outline color
CP_Settings_StrokeWeight(6.0f);                             // how thick the outline is
```

Or turn one off: `CP_Settings_NoStroke()` and `CP_Settings_NoFill()`. Until you set them, shapes have a light grey fill and a black outline 3 pixels thick (that's the dark edge the stars in lesson 1 had). In the lesson program, the box has a fill and a thick stroke, the circle has `NoFill`, so only its outline shows, and the triangle has `NoStroke`, which looks softer.

A line has no inside: it is *only* a stroke. So `NoStroke` makes lines invisible. And with `NoStroke` and `NoFill` together, nothing at all appears.

**Shapes drawn later cover shapes drawn earlier**, like layers of paper. That's why the grid is drawn first, so everything covers it, and why the triangle, drawn after the circle, hides part of it: back to front.

> **Try it:** swap the order of the circle and the triangle and see what changes. Then make the triangle `NoFill` too, and give it a stroke so you can see it.

## Step 5: Let the computer do the arithmetic

Look at the house at the bottom of the lesson program. Every number in it is `houseLeft` or `houseTop` plus something:

```C
float houseLeft = 60.0f;	// outside the functions: the top left corner of the walls
float houseTop = 500.0f;

CP_Settings_RectMode(CP_POSITION_CORNER);
CP_Graphics_DrawRect(houseLeft, houseTop, 120.0f, 80.0f);	// the walls
CP_Graphics_DrawTriangle(houseLeft - 10.0f, houseTop, houseLeft + 60.0f, houseTop - 50.0f, houseLeft + 130.0f, houseTop);	// the roof
CP_Graphics_DrawRect(houseLeft + 49.0f, houseTop + 40.0f, 22.0f, 40.0f);	// the door
```

The house is drawn *from its top left corner* (the red dot), with every part measured from it. To move the whole house, you change two numbers. The program sets them to the mouse's position while the left button is held, and the whole house follows. (In [Project 4](Project-04-Drawing-with-Functions), two numbers like these become what you give a function, `DrawFace(x, y, ...)`, so you can draw as many faces as you like.)

This idea, **measuring from one point**, saves a lot of work. So does measuring from the window's size, so a program keeps working at any size:

```C
// The ground: 20 tall, along the bottom, as wide as the window
CP_Graphics_DrawRect(0.0f, windowHeight - 20.0f, windowWidth, 20.0f);

// The sun, 60 pixels in from the right edge
CP_Graphics_DrawCircle(windowWidth - 60.0f, 500.0f, 50.0f);
```

And when you need many of the same shape, **a loop does the repeating and arithmetic does the spacing**. The fence is 14 pickets, each 26 pixels further right:

```C
for (int i = 0; i < 14; i++)
{
	CP_Graphics_DrawRect(300.0f + i * 26.0f, 530.0f, 14.0f, 50.0f);
}
```

`i` goes 0, 1, 2, ... 13, so the pickets are at 300, 326, 352, and so on. Change `14` to `20` and the fence grows.

> **Try it:** give the house a chimney, measured from `houseLeft` and `houseTop`. Draw it before the roof, so the roof covers its bottom, then after it: what changes? Then make the fence's pickets alternate between tall and short. (Hint: `i % 2` is 0 for even `i` and 1 for odd `i`.)

## Step 6: The drawing stays

In lesson 1, you deleted `ClearBackground` and the moon left a trail. That's not only a mistake: **the window keeps its picture** from one frame to the next until something paints over it. Without the clear, whatever you draw builds up.

> **Try it:** comment out the `ClearBackground` line at the top of `game_update`, and add a circle at the mouse while the left button is held:
>
> ```C
> if (CP_Input_MouseDown(CP_MOUSE_LEFT))
> {
> 	CP_Graphics_DrawCircle(CP_Input_GetMouseX(), CP_Input_GetMouseY(), 20.0f);
> }
> ```
>
> You've made a paint program. Why does the house leave copies of itself when you drag it? Move the mouse fast: why are there gaps between the circles? Put the clear back afterwards.

So there are two ways to make a program, and both are good:

* **Clear every frame and draw everything again** (lesson 1, and this lesson's program). Simple, and right for anything that moves.
* **Draw once and keep it.** Right for paintings, trails and drawings that build up. [examples/painting.c](https://github.com/DigiPen-Faculty/CProcessing/blob/main/examples/painting.c) is a whole paint program. It keeps the strokes in a picture of their own (an image it paints into), so the window can still be cleared every frame and the buttons drawn on top, and it fills the gaps with a line from where the mouse was last frame to where it is now.

---

## Make it yours

Pick two or more.

1. **A scene.** Draw a picture of your own from shapes: a house with a tree and a fence, a street, a castle, a city at night. Give each thing its own two position variables, like `houseLeft` and `houseTop`, so you can move it by changing two numbers.
2. **Night.** Draw your scene at night: a dark sky, a moon, stars in a loop, and yellow windows.
3. **A brick wall.** Draw rows of bricks, each row shifted half a brick. (A loop inside a loop: one for the rows, one for the bricks.)
4. **A checkerboard.** Eight rows of eight squares, alternating two colors. (`(row + column) % 2` is 0 or 1.)
5. **A face.** Build a face or a robot from shapes. Draw the eyes in a loop with a small change between them.

## Check yourself

* Where is (0, 0)? Does y grow up or down?
* `CP_Graphics_DrawCircle(100.0f, 100.0f, 50.0f)`: is 50 the radius or the diameter?
* What does `CP_POSITION_CORNER` change? Which shapes does it affect?
* Why does the triangle hide part of the circle, and not the other way round?
* What does `CP_Settings_NoStroke()` do to a line?
* How would you draw eight circles in a row, 60 pixels apart?
* Why does changing `houseLeft` move the roof and the door too?
* Without `ClearBackground`, why does a drawing stay on the screen?

## Common mistakes

* **A circle is twice as big as you wanted.** The third number is the diameter.
* **A rectangle is half its size off from where you expected.** Check the rect mode. And remember that a mode, like a color, **stays set**: if one part of your code sets `CORNER` and the next one assumes `CENTER`, set it again.
* **A shape doesn't show.** Is its fill the same color as the background? Are `NoFill` and `NoStroke` both on? Did a later shape cover it?
* **A line doesn't show.** A line is only a stroke: it needs a stroke color, and `NoStroke` turns it off.
* **Positions that come out as 0.** `i / 2` with whole numbers rounds down. Use `i / 2.0f` when you need the fraction.
* **One part of a drawing doesn't move with the rest.** One of its numbers is written out (`120.0f`) instead of measured from the point (`houseLeft + 60.0f`).

**Next:** [Lesson 3: Color](Lesson-03-Color), or [Lesson 4: Input](Lesson-04-Input).
