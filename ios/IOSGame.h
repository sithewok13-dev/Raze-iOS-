/* The touch controls' game side (IOSGame.cpp): what Raze's main loop and
   input call, and what each game's own file (source/games/<game>/src/
   ios_<game>.cpp) tells it about the player. Built with RAZE_TOUCH (the iOS
   app, and the Linux test rig). */
#pragma once

#include "IOSTouch.h"
#include "IOSIconLook.h"
#include <math.h>

// Each game's part: the player's weapons for the wheel; a weapon picked on
// the wheel (sent through the game's own weapon selection, gameInput);
// called every frame for picks that take two steps (a weapon's alternate);
// what the HUD struct needs (the secondary button); the cheat's ammo kept
// full
struct IOSGamePart
{
	void (*Weapons)(IOSTouchWeapons* pw);
	void (*Pick)(int iWeapon);
	void (*PickTick)();
	void (*State)(IOSTouchHud* pHud);
	void (*FillAmmo)();
	bool bUseOnce;   // the game takes USE as one press (Blood, Exhumed: it clears the open key)
	bool (*Alive)();     // the player is there and alive (a quick save needs that)
	bool (*GodOn)();     // the game's god mode is on
	void (*Reset)();     // a level was started, restarted or loaded: drop what was waiting (a two-step pick)
	// The pictures, from the game's own art (IOSGame.cpp makes icons of
	// them): weapon w's on the wheel, and CHEAT's; each a list of textures
	// to try in order (names, or "#<tile number>"), nullptr-ended (nullptr:
	// none: the wheel shows the name, CHEAT its drawn emblem)
	const char* const* (*Icon)(int iWeapon);
	const char* const* (*CheatIcon)();
	// the game's own line (a voice of its hero) as the cheat comes on
	void (*CheatSound)();
	// The item buttons: the usable items the player has, in the game's
	// order (IOSTouchItems), and each one's picture (by its useitem number,
	// as Icon: names to try in order, nullptr-ended)
	void (*Items)(IOSTouchItems* pItems);
	const char* const* (*ItemIcon)(int iUse);
	// Made pictures (IOSIconLook.cpp; nullptr: none): true when ItemIcon
	// names larger art (world pickups) to make the item buttons' pictures
	// of; and a round sign (names, as Icon) made into CHEAT's whole button,
	// CheatIcon where it isn't there or isn't such a sign; and the sign's
	// style (nullptr: Duke's radiation sign; with a style, CheatIcon's
	// picture is made into the button the same way where the sign isn't)
	bool (*ItemPictures)();
	const char* const* (*CheatSign)();
	const IOSIconSignStyle* (*CheatSignStyle)();
	// how much the item pictures are lifted (0: as Duke's, 1; PowerSlave's
	// art is already bright and saturated)
	float fItemEnhance;
	// Flying and swimming by the view (nullptr: none): the stick's forward
	// (-1..1) and the view's pitch made into up/down (-1..1, IOSGame_SoarBy),
	// while the player flies (Duke's jetpack, Shadow Warrior's cheat) or
	// swims under water: forward looking up rises, looking down sinks; 0
	// otherwise (on land the games read a down as a crouch, PowerSlave an up
	// as a jump)
	float (*Soar)(float fForward);
	// The cheat menu (CHEAT tapped: the game's own cheats as switches,
	// single player): its rows (names and what they do, static; the count,
	// at most IOSTOUCH_CHEAT_ROWS), whether row i's switch is on in the game
	// now, and row i switched: 1 on, 0 off, 2 kept on (every frame while it
	// is wanted and on: what wears off is topped up), 3 forgotten (a level
	// started or a save loaded: the game's state is the new level's or the
	// save's now, so only what is still waiting is dropped and what the game
	// keeps outside its levels and saves is turned off; the player's things
	// are left as they are; also what 0 left waiting as a save is loaded),
	// 4 ended (the level finished or left by a new game or the menus while
	// still on after 0: what 0 left waiting is ended now, in the level left,
	// so it isn't carried into the next; Shadow Warrior's flying; the other
	// parts take it as 3).
	// IOSGame.cpp keeps the wanted ones on and turns off only what a row
	// turned on: as the player switches it off, CHEAT is hidden, or the
	// level is left (IOSGame_LevelLeaving).
	int (*CheatRows)(const IOSTouchCheatRow** ppRows);
	bool (*CheatSwitchOn)(int iRow);
	void (*CheatSwitch)(int iRow, int iHow);
	// The rows (bit i: row i) whose state a save keeps and only a cheat
	// turns on (the full map, Duke's monsters hidden, Shadow Warrior's fly
	// and noclip...): on in a save just loaded, the row shows ON and is the
	// switch's, as if switched on (not the power-ups and drink the player
	// can have without the cheat, nor Duke's third-person view, which has
	// its own key)
	unsigned int uCheatSwitchesSaved;
	// Optional: the game shows a scene of its own inside a level and waits
	// for any key (PowerSlave's Ramses: his head talks, the level ends on a
	// key or when he is done): the touch controls are hidden meanwhile, so a
	// tap reaches the game as SDL's click, its "any key"
	bool (*InCutscene)();
	// Optional: the secondary button's MODE tapped (IOSTOUCH_SEC_MODE): the
	// weapon in hand's next mode, as its key pressed again does
	void (*NextMode)();
};

// The view's pitch (degrees, + down: the games' way round) and the stick's
// forward made into up/down: the sine of the pitch past 8 degrees either way
// (level flight stays level), doubled, clamped to -1..1
inline float IOSGame_SoarBy(float fForward, double fPitchDown)
{
	if (fForward == 0.f) return 0.f;
	double up = -fPitchDown;
	const double dead = 8;
	if (up <= dead && up >= -dead) return 0.f;
	up -= up > 0 ? dead : -dead;
	double v = fForward * sin(up * 3.14159265358979323846 / 180) * 2.0;
	return (float)(v < -1.0 ? -1.0 : v > 1.0 ? 1.0 : v);
}
extern const IOSGamePart iosDukePart, iosBloodPart, iosSWPart, iosExhumedPart;

// The main loop, once a frame before it draws
void IOSGame_Frame();
// GameTicker's ga_level: a level was started, restarted or loaded
void IOSGame_LevelStarted();
// GameTicker, before it acts on gameaction (iGameAction): a level being
// finished, left for another, a loaded save or the menus ends the cheat
// menu's switches while the level is still the one they changed
void IOSGame_LevelLeaving(int iGameAction);
// GameInput::getInput: the stick into joyAxes, and the buttons and the
// wheel's pick into the input bits (bTic: the read for a game tick; the
// others, made every frame for smooth turning, only take the stick and the
// look)
void IOSGame_Input(float* joyAxes, bool bTic);
// GameInput::processMovement: tilt aiming, in degrees (+ right, + down: the
// game's own way round): what IOSGame_Input took this read (taken every
// read, so what isn't used -- paused, a vehicle -- is dropped, not kept)
void IOSGame_TakeGyro(double* pYaw, double* pPitch);
// updatePauseStatus: the game holds still (the weapon wheel, the cheat's
// list of levels or the cheat menu is open)
bool IOSGame_HoldsGame();
// The status bar: where the HUD's screen edges are, in pixels of the 2D
// drawer (x0, y0, x1, y1): the screen less its rounded corners, the home
// indicator and a notch
void IOSGame_HudFrame(double w, double h, double* pFrame);

// The touch HUD (MENU's tray's HUD; IOSTouch_GetHudLayout) for the status
// bars' ZScript (Raze.IOSHud, statusbar2.cpp): 0 the style
// (IOSTOUCH_HUD_*), 1 the face on, then in the 2D drawer's pixels (w x h): 2
// a pill's height, 3 the pills' bottom, 4 and 5 SPLIT's outer edges, 6
// STRIP's widest half; 7 how strongly the HUD shows (0.2..1: OPACITY's HUD
// slider); 8 and 9 where the game's messages start (top, left: below the
// top row of buttons); 10 the classic bars' size (CLASSIC SPLIT / STRIP: 1
// the game's own, 0.75 small)
double IOSGame_HudValue(int which, double w, double h);
// CLASSIC SPLIT / STRIP: the status bar's top as drawn (a fraction of the
// screen's height), so FIRE and its arc keep above it
void IOSGame_SetBarTop(double frac);
// Where the game's messages start, in the units of a vw x vh virtual screen
// drawn scaled to the screen's height (FSMode_ScaleToHeight, kept in ratio:
// x = 0 at the screen's left edge, its pixels 1.2 times as tall as wide): x
// at NEXT WPN's left edge, y below the top row of buttons
void IOSGame_MessagePlace(double vw, double vh, double* pX, double* pY);
