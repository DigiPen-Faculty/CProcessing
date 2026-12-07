// SPDX-License-Identifier: MIT
// Copyright (c) 2026 DigiPen Institute of Technology and CProcessing contributors

// Tier 2 engine harness (06-test-suite-plan.md Phase D/E).
//
// CP_Engine_Run() can only be called once per process (CP_System.c:97-101
// guards against re-entry via a static _isInitialized that's never reset),
// so this executable cannot call it once per Unity test the way a normal
// test runner would. Instead, tier2_RunCaptureOnce() drives a single real
// engine run that scripts through every scenario below -- one real window,
// one real GL context, one frame per scenario -- and screenshots each
// scenario's rendered output into tier2_snapshots before the engine shuts
// down. All of that happens *before* UNITY_BEGIN(). The Unity test
// functions that follow never touch the engine: they just index into the
// already-captured pixel buffers and assert, which keeps Unity's
// setjmp/longjmp failure handling (TEST_ASSERT_* et al) safely outside the
// engine's own call stack.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "cprocessing.h"

#define TIER2_CANVAS_SIZE 200

typedef enum
{
	// Must stay first: it draws with the settings made before CP_Engine_Run,
	// so it runs before anything else changes them (and without the
	// baseline reset every other scenario gets)
	SCN_SETTINGS_BEFORE_RUN,
	SCN_SYSTEM_GETTERS,
	SCN_SETTINGS_GETTERS,
	SCN_CLEAR_BACKGROUND,
	SCN_DRAW_POINT,
	SCN_DRAW_LINE,
	SCN_DRAW_LINE_ROTATED,
	SCN_DRAW_RECT,
	SCN_DRAW_RECT_ROTATED,
	SCN_DRAW_ROUNDED_RECT,
	SCN_DRAW_CIRCLE,
	SCN_DRAW_ELLIPSE,
	SCN_DRAW_ELLIPSE_ROTATED,
	SCN_DRAW_ARC,
	SCN_DRAW_ARC_COUNTERCLOCKWISE,
	SCN_DRAW_PIE,
	SCN_DRAW_PIE_CORNER_MODE,
	SCN_DRAW_BEZIER,
	SCN_DRAW_TRIANGLE,
	SCN_DRAW_TRIANGLE_ROTATED,
	SCN_DRAW_QUAD,
	SCN_DRAW_QUAD_ROTATED,
	SCN_CUSTOM_SHAPE,
	SCN_SHAPE_OUTLINE_CLOSED,
	SCN_SHAPE_OUTLINE_OPEN,
	SCN_SHAPE_QUADRATIC,
	SCN_SHAPE_BEZIER,
	SCN_SHAPE_CURVE_FIRST,
	SCN_SHAPE_CURVE_OPEN,
	SCN_SHAPE_HOLE_EITHER_WAY,
	SCN_SHAPE_HOLE_FIRST,
	SCN_SHAPE_HOLES_OUTLINED,
	SCN_SHAPE_OUTLINE_AFTER_HOLE,
	SCN_SHAPE_HOLE_OUTSIDE,
	SCN_SHAPE_HOLES_OVERLAP,
	SCN_GRADIENT_LINEAR,
	SCN_GRADIENT_RADIAL,
	SCN_GRADIENT_TURNED,
	SCN_GRADIENT_FILL_SAVE_RESTORE,
	SCN_GRADIENT_TEXT_AND_STROKE,
	SCN_GRADIENT_FADE_TO_TRANSPARENT,
	SCN_IMAGE_FILL_TILES,
	SCN_IMAGE_FILL_SHAPES,
	SCN_IMAGE_FILL_TRANSFORMED,
	SCN_IMAGE_FILL_SETTINGS,
	// These two must stay consecutive: the first sets an image fill and frees
	// the image, and the second fills with it, a frame later, when the image
	// is really gone (ResetToBaseline isn't run before it)
	SCN_IMAGE_FILL_FREED,
	SCN_IMAGE_FILL_FREED_NEXT_FRAME,
	SCN_FILL_AFTER_IMAGE,
	SCN_CLIP_CORNER,
	SCN_CLIP_CENTER,
	SCN_CLIP_NEGATIVE_SIZE,
	SCN_CLIP_STAYS_PUT,
	SCN_CLIP_REPLACE_AND_NOCLIP,
	SCN_CLIP_SAVE_RESTORE,
	SCN_CLIP_TURNED,
	SCN_CLIP_TEXT_AND_IMAGE,
	SCN_CLIP_CLEAR_BACKGROUND,
	SCN_CLIP_IMAGE_DRAWING,
	// These two must stay consecutive: the first leaves a clip set, and the
	// second shows it's gone in the next frame
	SCN_CLIP_LEFT_SET,
	SCN_CLIP_GONE_NEXT_FRAME,
	SCN_SETTINGS_NOFILL,
	SCN_SETTINGS_STROKEWEIGHT,
	SCN_SETTINGS_RECTMODE_CORNER,
	SCN_SETTINGS_ELLIPSEMODE_CORNER,
	SCN_SETTINGS_TRANSLATE,
	SCN_SETTINGS_SCALE,
	SCN_SETTINGS_ROTATE,
	SCN_SETTINGS_RESETMATRIX,
	SCN_SETTINGS_APPLYMATRIX,
	SCN_SETTINGS_BLENDMODE_ADD,
	SCN_SETTINGS_BLEND_MODES,
	SCN_SETTINGS_TINT,
	SCN_SETTINGS_OVERLAY,
	SCN_IMAGE_FILTER_MODES,
	SCN_IMAGE_WRAP_MODES,
	// These two must stay in this order: one frame, then the next
	SCN_SETTINGS_LAST_FRAME_SETS_TEXT_SIZE,
	SCN_SETTINGS_CARRY_TO_NEXT_FRAME,
	SCN_SETTINGS_SAVE_RESTORE,
	SCN_IMAGE_LOAD_AND_DRAW,
	SCN_IMAGE_SUBIMAGE,
	SCN_IMAGE_DRAW_ROTATED,
	SCN_IMAGE_16_BIT,
	SCN_IMAGE_MANY,
	SCN_SHARED_ASSETS,
	SCN_FONT_DRAWTEXT,
	SCN_FONT_LOAD_FREE,
	SCN_FONT_GET_CURRENT,
	SCN_FONT_FREE_KEEPS_OTHERS,
	SCN_FONT_OPENTYPE,
	SCN_FONT_SIZE_SWEEP,
	SCN_FONT_SCALE_SWEEP,
	SCN_FONT_EM_SIZE,
	SCN_FONT_LARGE,
	SCN_FONT_MIRRORED,
	SCN_TEXT_BLUR,
	SCN_TEXT_BLUR_ROUNDS,
	SCN_TEXT_LETTER_SPACING,
	SCN_TEXT_LINE_SPACING,
	SCN_SYSTEM_ENGINE_STATE,
	SCN_SYSTEM_WINDOW_ICON,
	// Not last: the frames after it show the frame limiter didn't hang
	SCN_SYSTEM_FRAME_RATE_NO_LIMIT,
	SCN_SYSTEM_STALL,
	SCN_SYSTEM_DT_AFTER_STALL,
	SCN_SOUND_ROUNDTRIP,
	SCN_INPUT_QUIESCENT_DEFAULTS,
	// Pushes game states on top of the harness for a few frames (the harness
	// is frozen meanwhile), then they pop and the harness carries on
	SCN_GAMESTATE_STACK,
	// A screenshot of one state drawn in the next (see Scn_GameStateSnapshot)
	SCN_GAMESTATE_SNAPSHOT,
	// A state's clip doesn't reach the state drawn after it (see Scn_ClipNewState)
	SCN_CLIP_NEW_STATE,
	SCN_IMAGE_DRAW_INTO,
	SCN_IMAGE_SAVE,
	// Cross-platform work: these two must stay consecutive -- the second
	// one draws on top of the first one's frame without clearing.
	SCN_PERSIST_FIRST_FRAME,
	SCN_PERSIST_NEXT_FRAME,
	SCN_SCREENSHOT_SUBREGION,
	SCN_ERROR_PATHS,
	// these two must stay consecutive: the first leaves a Save open
	SCN_DRAWING_MESSAGES,
	SCN_DRAWING_MESSAGES_NEXT_FRAME,
	// and these: the first asks for the state already running
	SCN_INPUT_MESSAGES,
	SCN_INPUT_MESSAGES_NEXT_FRAME,
	SCN_SYSTEM_WINDOW_SETTINGS,
	SCN_ASSETS_NEXT_TO_PROGRAM,
	SCN_COUNT
} Tier2Scenario;

extern CP_Color tier2_snapshots[SCN_COUNT][TIER2_CANVAS_SIZE * TIER2_CANVAS_SIZE];

// Results of one animated-text sweep (see Scn_FontSizeSweep)
typedef struct
{
	int frames;
	int badFrames;     // the text didn't match an immediate redraw
	int blankFrames;   // the redraw had no text on the canvas at all
	int firstBadFrame; // -1 when there were none
	int worstPixels;   // most pixels that differed in any one frame
} Tier2TextSweep;

// Non-pixel results: CP_Image round-trips, CP_System/CP_Engine state, and
// CP_Sound round-trips that don't fit the screenshot model. Populated
// during the same single scripted engine run as tier2_snapshots, for the
// same reason (see the file banner above) -- most of these touch GLFW
// handles that are torn down once CP_Engine_Run() returns, so they have to
// be read *during* the run, not after.
typedef struct
{
	// CP_Image
	int quadImageWidth;
	int quadImageHeight;
	CP_Color createFromDataReadback[4];
	CP_Color updatePixelDataReadback[4];
	int manyImagesCreated; // see Scn_ImageMany
	int manyImagesFreed;   // handles set to NULL by CP_Image_Free
	int manyImagesFileWidth;
	int image16BitWidth; // see Scn_Image16Bit

	// CP_System / CP_Engine
	int windowWidthInFirstUpdate; // the size chosen in init, already
	int windowWidthAfterSet;
	int windowHeightAfterSet;
	int windowNarrowestWidth; // the narrowest the window system allows: see NarrowestWindowWidth
	unsigned frameCountEarly;
	unsigned frameCountLater;
	float dtSample;
	float millisSample;
	float secondsSample;
	float frameRateSample;
	// Loading one file twice shares it; freeing one load keeps it for the
	// other (Scn_SharedAssets). "Reload" is a load after that first free.
	bool sharedImageSame;
	bool sharedImageFirstCleared;
	bool sharedImageReloadSame;
	bool emptyPathLoadIsNull;
	bool sharedFontSame;
	bool sharedFontReloadSame;
	bool soundAvailable;
	bool soundAndStreamDiffer;
	bool sharedSoundReloadSame;
	bool frameRateNoLimitSet; // SetFrameRate(0) and (-30) ran
	bool windowIconRan;       // SetWindowIcon with a picture, no picture and bad paths ran
	bool windowIconChecked;   // the window could be asked for its icon (Windows only)
	bool windowIconSet;       // and it had one after a good picture was given
	float secondsBeforeStall; // CP_System_GetSeconds as the 0.3 s stall began
	float secondsAfterStall;  // and in the frame after it
	float dtAfterStall;       // CP_System_GetDt in the frame after the stall

	// System getters (see Scn_SystemGetters)
	bool vsyncBeforeRun; // set to true before CP_Engine_Run
	bool resizableBeforeRun;
	bool fullscreenBeforeRun;
	bool vsyncInRun; // still true once the window is open
	bool resizableInRun;
	bool fullscreenInRun;
	bool vsyncSetOff; // the getters follow the setters while running
	bool resizableSetOff;
	float targetFrameRateDefault; // the baseline's 60
	float targetFrameRateSet30;
	float targetFrameRateSet0;
	float targetFrameRateSetNegative;

	// Settings getters (see Scn_SettingsGetters)
	CP_Color fillBeforeRun; // the fill set before CP_Engine_Run
	bool fillGetsWhatWasSet;
	bool fillKeptAfterNoFill;
	bool strokeGetsWhatWasSet;
	bool strokeKeptAfterNoStroke;
	bool strokeWeightGetsWhatWasSet;
	bool textSizeGetsWhatWasSet;
	bool settingsBackAfterRestore;

	// CP_Font_GetCurrent (see Scn_FontGetCurrent)
	bool fontStartsAsDefault;
	bool fontSetIsCurrent;
	bool fontBackAfterRestore;
	bool freedFontFallsBackToDefault;
	bool windowFocusSample;
	int displayWidth;
	int displayHeight;
	int displayRefreshRate;
	int preUpdateHookCount;
	int postUpdateHookCount;

	// CP_Sound
	float volumeAfterSet;
	float pitchAfterSet;
	// One playing sound (see Scn_SoundRoundTrip)
	bool soundLoaded;   // false with no audio device
	bool instanceGiven; // PlayAdvanced returned an instance
	bool playingAfterPlay;
	bool playingAfterPauseResume;
	bool playingAfterStop;
	bool otherPlayingAfterStop;  // stopping one sound leaves another playing
	bool noInstanceIsNotPlaying; // instance 0, and calls with it don't crash

	// CP_Input (quiescent-state defaults only -- see Scn_InputQuiescentDefaults)
	bool gamepadConnected;
	bool gamepad0ConnectedAdvanced;
	bool gamepadIndexesHaveNoGaps;
	bool gamepadPastLastConnected; // index CP_MAX_GAMEPADS
	float mouseWheel;
	bool mouseDoubleClicked;
	bool keyADown;
	CP_KEY keyTriggered; // CP_Input_GetKeyTriggered
	bool keyNoneEverOn;  // KeyDown, KeyTriggered or KeyReleased said yes for CP_KEY_NONE
	bool mouseLeftDown;
	bool typedTextIsEmpty; // non-NULL and "" when nothing was typed

	// CP_Settings_GetFill after a gradient (see Scn_GradientTextAndStroke)
	bool gradientGetFillIsFirstColor;

	// CP_Image_Save (see Scn_ImageSave)
	bool saveReturnedTrue;        // saving an image made from data
	bool saveFileIsPNG;           // the file starts with PNG's signature
	bool saveRoundTrip;           // loaded back, every pixel the same, alpha too
	bool saveDrawnRoundTrip;      // the same for an image drawn into
	bool saveDrawnTopRowFirst;    // ...with its top row at the top of the file
	bool saveScreenshotRoundTrip; // and for a screenshot
	bool saveCapitalPNG;          // "...PNG" is saved too
	int saveRefusals;             // of 5 saves that must fail, how many did
	bool saveRefusedLeftNoFile;   // the refused .jpg and missing folder made no file
	bool imageFillGetFillKept;    // GetFill after FillImage: the color from before

	// CP_System_GetWindowHandle
	bool windowHandleIsNull;

	// Freeing a font (see Scn_FontFreeKeepsOthers)
	int fontFreeLoaded;      // fonts loaded, of 3
	int fontFreeInkBefore;   // ink pixels before freeing the first
	int fontFreeMismatched;  // pixels that changed after freeing it
	bool openTypeFontLoaded; // see Scn_FontOpenType

	// Measuring text (see Scn_FontEmSize)
	float textWidthH;         // "H" at size 100
	float textWidthHH;        // "HH"
	float textWidthHSpace;    // "H " (a space at the end)
	float textWidthH200;      // "H" at size 200
	CP_Vector textSizeH;      // CP_Font_GetTextSize("H") at size 100
	CP_Vector textSizeLong;   // a longer string, same size
	CP_Vector textBoxOneLine; // a short text in a wide box
	CP_Vector textBoxWrapped; // a long text in a narrow box
	float textWidthNull;      // NULL text

	// Letter and line spacing (see Scn_TextLetterSpacing, Scn_TextLineSpacing)
	float letterWidthPlain;         // "HHHH" at size 40
	float letterWidthSpaced;        // with a letter spacing of 10
	float letterSizeSpaced;         // CP_Font_GetTextSize's width, spaced
	float letterWidthTight;         // with a letter spacing of -5
	CP_Vector lineBoxPlain;         // three lines in a text box, size 30
	CP_Vector lineBoxSpaced;        // with a line spacing of 20
	CP_Vector lineBoxOneLinePlain;  // one line in a text box
	CP_Vector lineBoxOneLineSpaced; // with a line spacing of 20
	float lineTextHeightPlain;      // CP_Font_GetTextSize("I").y
	float lineTextHeightSpaced;     // with a line spacing of 20

	// Text animated by size and by scale (see Scn_FontSizeSweep)
	Tier2TextSweep textSizeSweep;
	Tier2TextSweep textScaleSweep;

	// CP_Image_Screenshot of sub-regions (see Scn_ScreenshotSubregion)
	int subTopRightWidth;
	int subTopRightHeight;
	CP_Color subTopRightCenter;   // region (100,0) 100x100 -> green quadrant
	CP_Color subBottomLeftCenter; // region (0,100) 100x100 -> blue quadrant
	CP_Color straddleCorners[4];  // region (75,75) 50x50: TL, TR, BL, BR samples

	// Error paths (see Scn_ErrorPaths)
	bool missingImageIsNull;
	bool missingFontIsNull;
	bool missingSoundIsNull;
	bool survivedNullCalls;

	// Window settings and queries before CP_Engine_Run, and the cursor and
	// console during it (see tier2_RunCaptureOnce and Scn_SystemWindowSettings)
	bool cursorVisibleBeforeRun;
	bool cursorVisibleAtStart;
	bool cursorVisibleAfterShow;
	bool cursorVisibleAfterHide;
	CP_CURSOR_MODE cursorModeBeforeRun;
	CP_CURSOR_MODE cursorModeAfterDisable;
	bool cursorVisibleWhileDisabled;
	CP_CURSOR_MODE cursorModeAfterCapture;
	bool cursorVisibleWhileCaptured;
	CP_CURSOR_MODE cursorModeAfterInvalid;
	CP_CURSOR_MODE cursorModeAfterShow;
	bool windowFocusBeforeRun;
	int displayRefreshRateBeforeRun;
	bool consoleVisibleBeforeRun;
	bool consoleVisibleAfterHide;
	bool consoleVisibleAfterReshow;
	int printfAfterShowConsole; // printf's return value: negative on failure
	int printfAfterHideConsole;

	// Loading assets from another folder (see Scn_AssetsNextToProgram)
	bool assetFolderEntered;
	bool assetImageLoaded;
	bool assetFontLoaded;
	bool assetSoundAvailable; // sound loads at all (not with no audio device)
	bool assetSoundLoaded;

	// The game state stack (see Scn_GameStateStack)
	char stackLog[256];         // the states' inits and exits, in order
	int stackDepthInPushedInit; // 2: the harness and the pushed state
	bool stackPushedIsTop;
	float stackPushedTime;          // CP_Engine_GetGameStateTime in its first update
	bool stackPushInheritsSettings; // a pushed state starts with the settings in use
	bool stackRunningStateIsTop;
	int stackUpdatesWhileRunningBelow; // the state under one letting CP_PASSTHROUGH_ALL through kept running
	bool stackRunningBelowIsNotTop;
	bool stackRunningBelowKeyMuted;     // keys and buttons read as up while it runs below
	float stackRunningBelowMouseX;      // the mouse it sees: where it was when covered
	float stackMouseXWhenCovered;       // the mouse when it was last covered (by B, then by F)
	bool stackRunningBelowMouseMoved;   // it saw another mouse x while covered, in any frame
	float stackWorldMouseXWhenCovered;  // with its camera moved 37 to the right, when B covered it
	float stackMouseXWhenBCovered;      // the screen mouse then
	float stackRunningBelowWorldMouseX; // the world mouse it sees under B
	bool stackSettingsBackAfterPop;     // its own fill, not the popped state's
	bool stackHarnessSettingsBack;      // the harness's fill, after the stack popped
	int stackHarnessDepthAfter;         // 1
	int stackUpdatesOfFirstPushed;      // 4: not while frozen under the hidden one
	bool stackShutdownExitRan;          // a state still pushed when the program ends exits

	// A screenshot drawn in the next state (see Scn_GameStateSnapshot)
	bool snapshotTaken;
	CP_Color snapshotInPushedInitCenter; // a screenshot in E's init: the picture below, D's green
	CP_Color snapshotInPushedInitCorner;
	int snapshotHarnessDepthAfter; // 1

	// A clip and game states (see Scn_ClipNewState)
	bool clipStateBelowRanFirst; // the state below set its clip in the same frame

	// Drawing into an image (see Scn_ImageDrawInto)
	bool drawIntoCreated;
	CP_Color drawIntoTopLeft;     // GetPixelData of the image: red, top row first
	CP_Color drawIntoBottomRight; // blue at alpha 128, given with plain alpha
	bool drawIntoSettingsBack;    // the fill set inside is undone by EndDrawing
	bool drawIntoLoadedRefused;   // a loaded image can't be drawn into
	CP_Color drawIntoAfterUpdate; // UpdatePixelData then GetPixelData round trip

	// How many scenarios were captured: SCN_COUNT unless the engine couldn't
	// start (no window or OpenGL context) or stopped early
	int scenariosCaptured;

	// What CProcessing printed on stderr while shutting down: the assets
	// still loaded (see LeaveAssetsLoadedForTheExitReport)
	char exitReport[4096];

	// What CProcessing printed on stderr while calls that should print a
	// message ran (BeginMessages and EndMessages in tier2_capture.c)
	char messagePopLast[512];        // CP_Engine_PopGameState twice, with one state
	char messageDrawIntoLoaded[512]; // CP_Image_BeginDrawing on a loaded image
	char messageSaveRefusals[2048];  // the 5 saves that must fail
	char messageEmptyPath[512];      // CP_Image_Load("")
	char messageLoadBeforeRun[1024]; // loads in tier2_RunCaptureOnce, before CP_Engine_Run
	char messageErrorPaths[4096];    // Scn_ErrorPaths: missing and unreadable files, NULL handles
	char messageLoadedOften[1024];   // Scn_ErrorPaths: one image loaded 1001 times
	char messageStoppedSound[1024];  // Scn_SoundRoundTrip: Pause and Resume after Stop
	bool loadsBeforeRunAreNull;
	char messageDrawBeforeRun[2048]; // draws and a transform in tier2_RunCaptureOnce
	char messageDrawing[4096];       // Scn_DrawingMessages
	char messageSaveOpen[1024];      // the end of Scn_DrawingMessages's frame
	bool drawingZeroSizeImageIsNull;
	float drawingStrokeWeightKept;
	char messageInput[2048];          // Scn_InputMessages: keys and buttons that aren't
	char messageGamepadPastLast[512]; // GamepadConnectedAdvanced(CP_MAX_GAMEPADS)
	char messageSameState[512];       // the harness asking for its own state
	bool inputMistakesAllFalse;
	bool sameStateAsked;
	bool unreadableFilesAreNull;
	bool errorPathsSoundAvailable;
} Tier2Scalars;

extern Tier2Scalars tier2_scalars;

// How many times part appears in text
int tier2_CountText(const char* text, const char* part);

// What a state letting CP_PASSTHROUGH_NONE through shows (see Scn_GameStateStack)
extern CP_Color tier2_stackHiddenPixels[TIER2_CANVAS_SIZE * TIER2_CANVAS_SIZE];

// Runs the one and only CP_Engine_Run() call for this process, scripting
// through every scenario in Tier2Scenario and filling tier2_snapshots.
// Must be called exactly once, before any RUN_TEST.
void tier2_RunCaptureOnce(void);

static inline CP_Color tier2_SamplePixel(Tier2Scenario scenario, int x, int y)
{
	return tier2_snapshots[scenario][(y * TIER2_CANVAS_SIZE) + x];
}
