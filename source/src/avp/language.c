/*KJL***************************************
*    Language Internationalization Code    *
***************************************KJL*/
#include "3dc.h"
#include "inline.h"
#include "module.h"
#include "gamedef.h"


#include "langenum.h"
#include "language.h"
#include "huffman.hpp"

// DHM 12 Nov 97: hooks for C++ string handling code:
#include "strtab.hpp"

#define UseLocalAssert Yes
#include "ourasert.h"
#include "avp_menus.h"
#include "avp_version.h"
#include "relay_proto.h" /* RELAY_DEFAULT_SERVER, named in the Relay Server strings */
#include <SDL3/SDL.h>      /* SDL_Log for a short language.txt */


#ifdef AVP_DEBUG_VERSION
	#define USE_LANGUAGE_TXT 0
#else
	#define USE_LANGUAGE_TXT 1
#endif

static char EmptyString[]="";

static char *TextStringPtr[MAX_NO_OF_TEXTSTRINGS] = { EmptyString };
static char *TextBufferPtr;

void InitTextStrings(void)
{
	char *filename;
	char *textPtr;
	int i;

	/* language select here! */
	GLOBALASSERT(AvP.Language>=0);
	GLOBALASSERT(AvP.Language<I_MAX_NO_OF_LANGUAGES);
	
#if MARINE_DEMO
	filename = "menglish.txt";
#elif ALIEN_DEMO
	filename = "aenglish.txt";
#elif USE_LANGUAGE_TXT
	filename = "language.txt";
#else
	filename = LanguageFilename[AvP.Language];
#endif
	TextBufferPtr = LoadTextFile(filename);
		
	if (TextBufferPtr == NULL) {
		/* NOTE:
		   if this load fails, then most likely the game is not 
		   installed correctly. 
		   SBF
		  */ 
		fprintf(stderr, "ERROR: unable to load %s language text file\n",
			 filename);
		exit(1);
	}
	
	if (!strncmp (TextBufferPtr, "REBCRIF1", 8))
	{
		textPtr = (char*)HuffmanDecompress((HuffmanPackage*)(TextBufferPtr)); 		
		DeallocateMem(TextBufferPtr);
		TextBufferPtr=textPtr;
	}
	else
	{
		textPtr = TextBufferPtr;
	}

	AddToTable( EmptyString );

	for (i=1; i<MAX_NO_OF_TEXTSTRINGS; i++)
	{	
		/* scan for a quote mark */
		while (*textPtr++ != '"')  {
			if (*textPtr == '@') {
				/* '@' is EOF: this language.txt holds fewer strings than the game
				   expects (another edition or language). The remaining entries were
				   left NULL, and the first menu to read one crashed (a PCVR player's
				   profile screen, 2026-10-27). Fill them with "" so it shows blank. */
				SDL_Log("LANG: %s has only %d of %d strings; the rest show blank",
					filename, i - 1, MAX_NO_OF_TEXTSTRINGS - 1);
				for (; i<MAX_NO_OF_TEXTSTRINGS; i++)
					TextStringPtr[i] = EmptyString;
				return;
			}
		}

		/* now pointing to a text string after quote mark*/
		TextStringPtr[i] = textPtr;

		/* scan for a quote mark */
		while (*textPtr != '"')
		{	
			textPtr++;
		}

		/* change quote mark to zero terminator */
		*textPtr = 0;
		textPtr++;

		AddToTable( TextStringPtr[i] );
	}
}

void KillTextStrings(void)
{
	UnloadTextFile(LanguageFilename[AvP.Language],TextBufferPtr);

	UnloadTable();
}

char *GetTextString(enum TEXTSTRING_ID stringID)
{
	// Not good.
	// These strings do not exist in data.
	if (stringID > MIN_NEW_TEXTSTRINGS && stringID < MAX_NEW_TEXTSTRINGS) {
		switch (stringID) {
			case TEXTSTRING_MAINMENU_EXITGAME_HELP_NEW: return "Quit the game.";
			case TEXTSTRING_MAINMENU_CREDITS_NEW: return "Credits";
			case TEXTSTRING_MAINMENU_CREDITS_HELP_NEW: return "View the credits.";
			case TEXTSTRING_AVOPTIONS_CROSSHAIR: return "Show Crosshair";
			case TEXTSTRING_AVOPTIONS_CROSSHAIR_HELP: return "Crosshair helps with aiming.";
			case TEXTSTRING_AVOPTIONS_FRAMERATE: return "Show FPS";
			case TEXTSTRING_AVOPTIONS_FRAMERATE_HELP: return "Displays an FPS (Frames Per Second) counter at top left as 'gameplay fps/screen Hz'.";
			case TEXTSTRING_AVOPTIONS_VR_REFRESH_RATE: return "Refresh Rate";
			case TEXTSTRING_AVOPTIONS_VR_REFRESH_RATE_HELP: return "Sets the refresh rate of the headset.";
			case TEXTSTRING_VR_REFRESH_72:  return "72 Hz (Default)";
			case TEXTSTRING_VR_REFRESH_80:  return "80 Hz";
			case TEXTSTRING_VR_REFRESH_90:  return "90 Hz";
			case TEXTSTRING_VR_REFRESH_120: return "120 Hz";
			case TEXTSTRING_FPS_OFF: return "Off (Default)";
			case TEXTSTRING_FPS_ON:  return "On";
			case TEXTSTRING_AVOPTIONS_MSAA:     return "Anti-Aliasing (MSAA)";
			case TEXTSTRING_AVOPTIONS_MSAA_HELP: return "Adjust the multi-sample anti-aliasing to reduce jaggies. May get frame dips if set at highest.";
			case TEXTSTRING_AVOPTIONS_MSAA_OFF: return "Off";
			case TEXTSTRING_AVOPTIONS_MSAA_2X:  return "2x (Default)";
			case TEXTSTRING_AVOPTIONS_MSAA_4X:  return "4x";
			case TEXTSTRING_AVOPTIONS_ANISO:      return "Anisotropic Filtering";
			case TEXTSTRING_AVOPTIONS_ANISO_HELP: return "Sharpens textures viewed at a steep angle, such as floors and walls ahead of you.";
			case TEXTSTRING_AVOPTIONS_ANISO_16X:  return "16x (Default)";
			case TEXTSTRING_AVOPTIONS_ANISO_8X:   return "8x";
			case TEXTSTRING_AVOPTIONS_ANISO_4X:   return "4x";
			case TEXTSTRING_AVOPTIONS_ANISO_2X:   return "2x";
			case TEXTSTRING_AVOPTIONS_ANISO_OFF:  return "Off";
			case TEXTSTRING_AVOPTIONS_TEXFILTER:           return "Texture Filtering";
			case TEXTSTRING_AVOPTIONS_TEXFILTER_HELP:      return "Trilinear blends between mip levels. Nearest gives the unfiltered, pixelated original look.";
			case TEXTSTRING_AVOPTIONS_TEXFILTER_TRILINEAR: return "Trilinear (Default)";
			case TEXTSTRING_AVOPTIONS_TEXFILTER_BILINEAR:  return "Bilinear";
			case TEXTSTRING_AVOPTIONS_TEXFILTER_NEAREST:   return "Nearest";
			case TEXTSTRING_AVOPTIONS_NPOTMIPS:      return "NPOT Texture Mipmaps";
			case TEXTSTRING_AVOPTIONS_NPOTMIPS_HELP: return "Mipmaps textures that had to be padded to a power of two, reducing shimmer in the distance.";
			case TEXTSTRING_AVOPTIONS_NPOTMIPS_OFF:  return "Off (Default)";
			case TEXTSTRING_AVOPTIONS_NPOTMIPS_ON:   return "On";
			case TEXTSTRING_AVOPTIONS_MIRROR:        return "Desktop Mirror";
			case TEXTSTRING_AVOPTIONS_MIRROR_HELP:   return "Copies the headset view to the monitor. A lower rate, or Off, frees a little GPU time and desktop compositing.";
			case TEXTSTRING_AVOPTIONS_MIRROR_EVERY:  return "Every Frame (Default)";
			case TEXTSTRING_AVOPTIONS_MIRROR_HALF:   return "Every 2nd Frame";
			case TEXTSTRING_AVOPTIONS_MIRROR_THIRD:  return "Every 3rd Frame";
			case TEXTSTRING_AVOPTIONS_MIRROR_OFF:    return "Off";
			case TEXTSTRING_AVOPTIONS_FSR:              return "FSR Upscaling";
			case TEXTSTRING_AVOPTIONS_FSR_OFF:          return "Off";
			case TEXTSTRING_AVOPTIONS_FSR_ULTRAQUALITY: return "Ultra Quality";
			case TEXTSTRING_AVOPTIONS_FSR_QUALITY:      return "Quality";
			case TEXTSTRING_AVOPTIONS_FSR_BALANCED:     return "Balanced";
			case TEXTSTRING_AVOPTIONS_FSR_PERFORMANCE:  return "Performance";
			case TEXTSTRING_CONTROLLERCONFIG_TITLE: return "Controller Configuration";
			case TEXTSTRING_CONTROLLERCONFIG_HELP:  return "Configure your controllers for playing the game.";
			case TEXTSTRING_CONTROLLERCONFIG_BACK:  return "Back";
			case TEXTSTRING_VRTURN_MODE:        return "Turning Mode";
			case TEXTSTRING_VRTURN_MODE_HELP:   return "Snap rotates in fixed steps. Smooth rotates continuously.";
			case TEXTSTRING_VRTURN_SNAP:        return "Snap (Default)";
			case TEXTSTRING_VRTURN_SMOOTH:      return "Smooth";
			case TEXTSTRING_VRSNAP_ANGLE:       return "Snap Turn Angle";
			case TEXTSTRING_VRSNAP_ANGLE_HELP:  return "How far each snap turn rotates. Used in Snap mode.";
			case TEXTSTRING_VRSNAP_30:          return "30 Degrees";
			case TEXTSTRING_VRSNAP_45:          return "45 Degrees (Default)";
			case TEXTSTRING_VRSNAP_60:          return "60 Degrees";
			case TEXTSTRING_VRSNAP_90:          return "90 Degrees";
			case TEXTSTRING_VRSMOOTH_SPEED:     return "Smooth Turn Speed";
			case TEXTSTRING_VRSMOOTH_SPEED_HELP:return "How fast you rotate. Used in Smooth mode.";
			case TEXTSTRING_VRSMOOTH_DEADZONE:     return "Smooth Turn Deadzone";
			case TEXTSTRING_VRSMOOTH_DEADZONE_HELP:return "How far the stick must move before turning. Used in Smooth mode.";
			case TEXTSTRING_VRVIGNETTE:          return "Comfort Vignette";
			case TEXTSTRING_VRVIGNETTE_HELP:     return "Darkens your peripheral vision while smooth turning to reduce motion sickness.";
			case TEXTSTRING_VRVIGNETTE_OFF:      return "Off";
			case TEXTSTRING_VRVIGNETTE_ON:       return "On (Default)";
			case TEXTSTRING_VRVIGNETTE_STRENGTH: return "Vignette Strength";
			case TEXTSTRING_VRVIGNETTE_STRENGTH_HELP:return "How much the peripheral vision closes in while smooth turning.";
			case TEXTSTRING_VRCLIMBVIGNETTE:     return "Comfort Vignette On Alien Climbing";
			case TEXTSTRING_VRCLIMBVIGNETTE_HELP:return "Darkens your peripheral vision while the view swings onto a wall or ceiling. Clears once you are on the surface.";
			case TEXTSTRING_VRCLIMBVIGNETTE_OFF: return "Off";
			case TEXTSTRING_VRCLIMBVIGNETTE_ON:  return "On (Default)";
			case TEXTSTRING_VRCLIMBVIGNETTE_STRENGTH: return "Alien Climbing Vignette Strength";
			case TEXTSTRING_VRCLIMBVIGNETTE_STRENGTH_HELP:return "How much the peripheral vision closes in while the view swings onto a wall or ceiling.";
			case TEXTSTRING_MARINELEFTARM:      return "Show Marine Left Arm";
			case TEXTSTRING_MARINELEFTARM_HELP: return "Off hides the Marine's left arm on every weapon except the dual pistols, where it holds the second gun.";
			case TEXTSTRING_MARINELEFTARM_OFF:  return "Off";
			case TEXTSTRING_MARINELEFTARM_ON:   return "On (Default)";
			case TEXTSTRING_VERSION:            return "Version";
			case TEXTSTRING_VERSION_VALUE:      return AVP_VERSION_STRING;
			case TEXTSTRING_VRCONFIG_TITLE:     return "VR Controls";
			case TEXTSTRING_VRCONFIG_HELP:      return "Handedness, joysticks, deadzones, turning and its vignette, and the two-handed grip.";
			case TEXTSTRING_VRCONFIG2_TITLE:    return "VR Comfort and	 Display";
			case TEXTSTRING_VRCONFIG2_HELP:     return "HUD placement, message text size, the Alien climbing vignette, the Marine's left arm and world scale.";
			case TEXTSTRING_MARINECONTROLLERCONFIG_TITLE:   return "Marine Controller Configuration";
			case TEXTSTRING_PREDATORCONTROLLERCONFIG_TITLE: return "Predator Controller Configuration";
			case TEXTSTRING_ALIENCONTROLLERCONFIG_TITLE:    return "Alien Controller Configuration";

			/* "Primary Fire" to pair with "Secondary Fire" below. Shared by the three
			   VR binding screens and the three pad ones, so all six agree. */
			case TEXTSTRING_BIND_FIREPRIMARY:   return "Primary Fire";
			case TEXTSTRING_BIND_FIRESECONDARY: return "Secondary Fire";
			case TEXTSTRING_BIND_JUMP:          return "Jump";
			case TEXTSTRING_BIND_CLIMB:         return "Trigger Climb";
			case TEXTSTRING_CLIMBHOLD:          return "Stay On Walls If Hold Trigger Climb button?";
			case TEXTSTRING_CLIMBHOLD_HELP:     return "No: press Trigger Climb to grab a wall and press again to let go. Yes: you only stay on the wall while the Trigger Climb control is held, and letting go of it drops you off.";
			case TEXTSTRING_CLIMBHOLD_NO:       return "No (Default)";
			case TEXTSTRING_CLIMBHOLD_YES:      return "Yes";
			case TEXTSTRING_MULTIPLAYER_RELAYSERVER:      return "Relay Server:";
			case TEXTSTRING_MULTIPLAYER_RELAYSERVER_HELP: return "The internet relay server. " RELAY_DEFAULT_SERVER " is the built-in one. (LAN) plays on the local network only. Custom uses the address typed below. With a relay, hosting also opens an internet game; its code is shown in the game and on the scores.";
			case TEXTSTRING_MULTIPLAYER_RELAYMODE_DEFAULT: return RELAY_DEFAULT_SERVER;
			case TEXTSTRING_MULTIPLAYER_RELAYMODE_LAN:     return "Local Area Network (LAN)";
			case TEXTSTRING_MULTIPLAYER_RELAYMODE_CUSTOM:  return "Custom";
			case TEXTSTRING_MULTIPLAYER_RELAYCUSTOM:       return "Custom Address";
			case TEXTSTRING_MULTIPLAYER_RELAYCUSTOM_HELP:  return "Another relay server, as an address or name with an optional :port. Left blank, the Relay Server goes back to " RELAY_DEFAULT_SERVER ".";
			case TEXTSTRING_MULTIPLAYER_RELAYSTATUS:       return "Relay Status:";
			case TEXTSTRING_MULTIPLAYER_RELAYSTATUS_VALUE: { extern char *Relay_StatusText(void); return Relay_StatusText(); }
			case TEXTSTRING_MULTIPLAYER_JOINFAILED_HELP:  return "Could not join the internet game. Go back to try again.";
			case TEXTSTRING_BIND_CLIMB_HELP:    return "Grabs a wall or ceiling in front of you, and lets go again. No Long Press controls are offered.";
			case TEXTSTRING_BIND_CROUCH:        return "Crouch";
			/* "Operate" to match the keyboard config screens, which is where the
			   action is named for every species. Shared by the three VR binding
			   screens and the three pad ones, so all six agree. */
			case TEXTSTRING_BIND_OPERATE:       return "Operate";
			/* Only the Predator screens use this now - the Alien and Marine have their
			   own species wording above. The Predator steps through several modes, so
			   the plural is accurate for the one species that still sees it. */
			case TEXTSTRING_BIND_VISION:        return "Cycle Vision Modes";
			case TEXTSTRING_BIND_TAUNT:         return "Taunt";
			case TEXTSTRING_BIND_JETPACK:       return "Jetpack";
			case TEXTSTRING_BIND_RECALLDISC:    return "Recall Disc";
			case TEXTSTRING_BIND_FLARE:         return "Throw Flare";
			case TEXTSTRING_BIND_NEXTWEAPON:    return "Next Weapon";
			case TEXTSTRING_BIND_PREVWEAPON:    return "Previous Weapon";
			case TEXTSTRING_BIND_HELP:          return "Which control performs this action. A Long Press option fires after holding the control for half a second, so one control can do two things. X and the stick directions cannot be long pressed. A stick direction given an action stops moving or turning that way.";
			case TEXTSTRING_VRWORLDSCALE:       return "World Scale (Default: 1.30)";
			case TEXTSTRING_VRWORLDSCALE_HELP:  return "How large the world feels. Higher values make one real step cover more ground, so the world seems smaller.";
			case TEXTSTRING_VREYESEPARATION:      return "Eye Separation (Default: 100%)";
			case TEXTSTRING_VREYESEPARATION_HELP: return "Lower values make things look larger, higher values smaller, without changing your height. Combine with World Scale.";
			case TEXTSTRING_VRSITTINGMODE:        return "Sitting Mode";
			case TEXTSTRING_VRSITTINGMODE_HELP:   return "Play seated at full standing height, with the world at its normal size. Recentre the view while seated (hold the Meta button on Quest).";
			case TEXTSTRING_VRSITTINGMODE_OFF:    return "No (Default)";
			case TEXTSTRING_VRSITTINGMODE_ON:     return "Yes";
			case TEXTSTRING_VRHUDOFFSETX:         return "Adjust HUD On X Axis";
			case TEXTSTRING_VRHUDOFFSETX_HELP:    return "Moves the whole HUD left or right. The middle is the default.";
			case TEXTSTRING_VRHUDOFFSETY:         return "Adjust HUD On Y Axis";
			case TEXTSTRING_VRHUDOFFSETY_HELP:    return "Moves the whole HUD down or up. The middle is the default.";
			case TEXTSTRING_VRHUDSHOWTRACKER:     return "Show Motion Tracker";
			case TEXTSTRING_VRHUDSHOWTRACKER_HELP:return "Shows the Marine's motion tracker in the bottom left of the HUD.";
			case TEXTSTRING_VRHUDSHOWHEALTH:      return "Show Health And Armour";
			case TEXTSTRING_VRHUDSHOWHEALTH_HELP: return "Shows health and armour in the top right of the HUD. For the Predator, the health and energy bars.";
			case TEXTSTRING_VRHUDSHOWAMMO:        return "Show Ammo";
			case TEXTSTRING_VRHUDSHOWAMMO_HELP:   return "Shows the ammo count in the bottom right of the HUD. For the Predator, the speargun count.";
			case TEXTSTRING_VRHUDSHOW_ON:         return "On (Default)";
			case TEXTSTRING_VRHUDSHOW_OFF:        return "Off";
			case TEXTSTRING_VRHUDSILENCETRACKER:     return "Silence Motion Tracker";
			case TEXTSTRING_VRHUDSILENCETRACKER_HELP:return "Mutes the motion tracker's clicks and pings, and stops the controller pulsing when it picks something up.";
			case TEXTSTRING_VRHUDSILENCETRACKER_NO:  return "No (Default)";
			case TEXTSTRING_VRHUDSILENCETRACKER_YES: return "Yes";
			case TEXTSTRING_CHECKUPDATES:         return "Check For Updates";
			case TEXTSTRING_CHECKUPDATES_HELP:    return "At startup, ask GitHub whether a newer version has been released. If one has, the main menu says so.";
			case TEXTSTRING_CHECKUPDATES_ON:      return "On (Default)";
			case TEXTSTRING_CHECKUPDATES_OFF:     return "Off";
			case TEXTSTRING_INSTALLUPDATE_HELP:   return "Download the new version and open the installer, where you confirm the update. Game files, settings and profiles are kept. The first time, switch on Allow from this source, then select this again.";
			case TEXTSTRING_LEFTSTICKDEADZONE:     return "Left Joystick X Deadzone";
			case TEXTSTRING_LEFTSTICKDEADZONE_Y:   return "Left Joystick Y Deadzone";
			case TEXTSTRING_LEFTSTICKDEADZONE_Y_HELP:return "How far the left stick must be pushed forward or back before it registers. Applies to VR controllers and to a gamepad, and stays with the left stick if the sticks are swapped.";
			case TEXTSTRING_LEFTSTICKDEADZONE_HELP:return "How far the left stick must be pushed sideways before it registers. Applies to VR controllers and to a gamepad, and stays with the left stick if the sticks are swapped.";
			case TEXTSTRING_BIND_RESET:         return "Reset All To Default";
			case TEXTSTRING_BIND_RESET_HELP:    return "Put every control for this species back to its original mapping. Use These Settings still has to be chosen to keep it.";

			case TEXTSTRING_BINDSRC_NONE:       return "Unbound";
			case TEXTSTRING_BINDSRC_RTRIGGER:   return "Right Trigger";
			case TEXTSTRING_BINDSRC_RGRIP:      return "Right Grip";
			case TEXTSTRING_BINDSRC_A:          return "A";
			case TEXTSTRING_BINDSRC_B:          return "B";
			case TEXTSTRING_BINDSRC_LTRIGGER:   return "Left Trigger";
			case TEXTSTRING_BINDSRC_LGRIP:      return "Left Grip";
			case TEXTSTRING_BINDSRC_X:          return "X";
			case TEXTSTRING_BINDSRC_Y:          return "Y";
			case TEXTSTRING_BINDSRC_LSTICK:     return "Left Stick Click";
			case TEXTSTRING_BINDSRC_RSTICKUP:   return "Right Stick Up";
			case TEXTSTRING_BINDSRC_RSTICKDOWN: return "Right Stick Down";
			case TEXTSTRING_BINDSRC_RSTICKCLICK:return "Right Stick Click";
			case TEXTSTRING_BINDSRC_LSTICKUP:   return "Left Stick Up";
			case TEXTSTRING_BINDSRC_LSTICKDOWN: return "Left Stick Down";
			case TEXTSTRING_BINDSRC_LSTICKLEFT: return "Left Stick Left";
			case TEXTSTRING_BINDSRC_LSTICKRIGHT:return "Left Stick Right";
			case TEXTSTRING_BINDSRC_RSTICKLEFT: return "Right Stick Left";
			case TEXTSTRING_BINDSRC_RSTICKRIGHT:return "Right Stick Right";

			/* Flat-build game controller. Face buttons are named by POSITION as SDL
			   reports them (A = bottom, B = right, X = left, Y = top), which is what
			   an Xbox pad is labelled; a DualSense player reads A as cross, B as
			   circle and so on, in the same places. */
			case TEXTSTRING_PADBIND_HELP:       return "Choose which controller button performs this action. A Long Press option fires after holding the button for half a second, so one button can do two things. A stick direction given an action stops moving or looking that way.";
			case TEXTSTRING_PADSRC_NONE:        return "Unbound";
			case TEXTSTRING_PADSRC_A:           return "A / Cross";
			case TEXTSTRING_PADSRC_B:           return "B / Circle";
			case TEXTSTRING_PADSRC_X:           return "X / Square";
			case TEXTSTRING_PADSRC_Y:           return "Y / Triangle";
			case TEXTSTRING_PADSRC_LSHOULDER:   return "Left Shoulder";
			case TEXTSTRING_PADSRC_RSHOULDER:   return "Right Shoulder";
			case TEXTSTRING_PADSRC_LTRIGGER:    return "Left Trigger";
			case TEXTSTRING_PADSRC_RTRIGGER:    return "Right Trigger";
			case TEXTSTRING_PADSRC_LSTICK:      return "Left Stick Click";
			case TEXTSTRING_PADSRC_RSTICK:      return "Right Stick Click";
			case TEXTSTRING_PADSRC_DPADUP:      return "D-Pad Up";
			case TEXTSTRING_PADSRC_DPADDOWN:    return "D-Pad Down";
			case TEXTSTRING_PADSRC_DPADLEFT:    return "D-Pad Left";
			case TEXTSTRING_PADSRC_DPADRIGHT:   return "D-Pad Right";
			case TEXTSTRING_PADSRC_START:       return "Start";
			case TEXTSTRING_PADSRC_BACK:        return "Back / Select";
			case TEXTSTRING_PADSRC_LSTICKUP:    return "Left Stick Up";
			case TEXTSTRING_PADSRC_LSTICKDOWN:  return "Left Stick Down";
			case TEXTSTRING_PADSRC_LSTICKLEFT:  return "Left Stick Left";
			case TEXTSTRING_PADSRC_LSTICKRIGHT: return "Left Stick Right";
			case TEXTSTRING_PADSRC_RSTICKUP:    return "Right Stick Up";
			case TEXTSTRING_PADSRC_RSTICKDOWN:  return "Right Stick Down";
			case TEXTSTRING_PADSRC_RSTICKLEFT:  return "Right Stick Left";
			case TEXTSTRING_PADSRC_RSTICKRIGHT: return "Right Stick Right";
			case TEXTSTRING_PADSENSITIVITY:      return "Sensitivity";
			case TEXTSTRING_PADSENSITIVITY_HELP: return "How far the right stick turns or looks on this axis.";
			case TEXTSTRING_PADVERTSENSITIVITY:  return "Vertical Sensitivity";
			case TEXTSTRING_PADHORIZSENSITIVITY: return "Horizontal Sensitivity";
			case TEXTSTRING_PADCONFIG_HELP:      return "Choose which controller button performs each action for this species.";
			case TEXTSTRING_ALIENPADCONFIG_TITLE:    return "Alien Configuration";
			case TEXTSTRING_MARINEPADCONFIG_TITLE:   return "Marine Configuration";
			case TEXTSTRING_PREDATORPADCONFIG_TITLE: return "Predator Configuration";
			case TEXTSTRING_BIND_ZOOM:               return "Zoom (Always uses Cycle Vision Modes button)";
			case TEXTSTRING_BIND_ZOOM_HELP:          return "Long press the Cycle Vision Modes button to step the zoom. It has no button of its own, so it follows whatever that is bound to.";
			case TEXTSTRING_BIND_CLOAK:              return "Cloak";
			case TEXTSTRING_BIND_GRAPPLE:            return "Grappling Hook";
			case TEXTSTRING_BIND_RELOAD:             return "Reload";
			case TEXTSTRING_BIND_ALIEN_CLAW:         return "Claw";
			case TEXTSTRING_BIND_ALIEN_TAIL:         return "Tail";
			case TEXTSTRING_BIND_ALIEN_VISION:       return "Navigate/Hunt Toggle";
			case TEXTSTRING_BIND_MARINE_VISION:      return "Image Intensifier";
			case TEXTSTRING_CHEATS_RESET:      return "Reset To Defaults";
			case TEXTSTRING_CHEATS_RESET_HELP: return "Turn every cheat off and put all enemy speeds back to normal. Use These Settings still has to be chosen to keep it.";
			case TEXTSTRING_USERPROFILE_HELP_VR: return "Press X or A button to auto-select a name and again to Continue.";
			case TEXTSTRING_USERPROFILE_HELP_VR_CONTINUE: return "Press A to select a profile, or B to delete a profile.";
			case TEXTSTRING_USERPROFILE_HELP_VR_NEW: return "Create a New Profile.";
			case TEXTSTRING_SAVEPROGRESS_TITLE: return "Save Progress?";
			case TEXTSTRING_MAINMENU_CHEATS: return "Extra Cheats";
			case TEXTSTRING_MAINMENU_CHEATS_HELP: return "Cheat options for single-player (not Skirmish or Multiplayer).";
			case TEXTSTRING_CHEATS_GIVEALLWEAPONS: return "Give All Weapons";
			case TEXTSTRING_CHEATS_GIVEALLWEAPONS_HELP: return "Start each Single Player level with every weapon for your species.";
			case TEXTSTRING_CHEATS_GIVEALLWEAPONS_OFF: return "Off (Default)";
			case TEXTSTRING_CHEATS_GIVEALLWEAPONS_ON:  return "On";
			case TEXTSTRING_CHEATS_GODMODE: return "Invincibility";
			case TEXTSTRING_CHEATS_GODMODE_HELP: return "Become immortal in Single Player (not Skirmish or Multiplayer).";
			case TEXTSTRING_CHEATS_GODMODE_NO:  return "No (Default)";
			case TEXTSTRING_CHEATS_GODMODE_YES: return "Yes";
			case TEXTSTRING_CHEATS_DISABLEJETPACK: return "Disable Jetpack";
			case TEXTSTRING_CHEATS_DISABLEJETPACK_HELP: return "Start each Single Player level without the Marine's jetpack, even where the level or Give all weapons would provide one. Frees the left grip for two-handed weapons in VR.";
			case TEXTSTRING_CHEATS_DISABLEJETPACK_NO:  return "No (Default)";
			case TEXTSTRING_CHEATS_DISABLEJETPACK_YES: return "Yes";
			case TEXTSTRING_CHEATS_ENEMYSPEED_ALIEN:    return "Alien Speed";
			case TEXTSTRING_CHEATS_ENEMYSPEED_MARINE:   return "Marine Speed";
			case TEXTSTRING_CHEATS_ENEMYSPEED_PREDATOR: return "Predator Speed";
			case TEXTSTRING_CHEATS_ENEMYSPEED_HELP: return "Slow this enemy type down in Single Player. Full is normal speed, empty stops them (not Skirmish or Multiplayer).";
			case TEXTSTRING_HUDADJUST: return "Reduce Overall HUD Size";
			case TEXTSTRING_HUDADJUST_HELP: return "Shrinks the whole HUD toward the centre of view. 1 is full size, 5 is the smallest.";
			case TEXTSTRING_HUDADJUST_1: return "1 (Default)";
			case TEXTSTRING_HUDADJUST_2: return "2";
			case TEXTSTRING_HUDADJUST_3: return "3";
			case TEXTSTRING_HUDADJUST_4: return "4";
			case TEXTSTRING_HUDADJUST_5: return "5";
			case TEXTSTRING_MANUALRELOAD: return "Manual Reload";
			case TEXTSTRING_MANUALRELOAD_HELP: return "Manually reload weapons by almost touching the controllers together.";
			case TEXTSTRING_MANUALRELOAD_OFF: return "Off (Default)";
			case TEXTSTRING_MANUALRELOAD_ON:  return "On";
			/* Swaps the two thumbsticks/analogue sticks wholesale: whatever the left
			   one does moves to the right and vice versa. One shared setting covering
			   every species and the flat gamepad, so it lives on General VR
			   Configuration and on the flat Joystick Configuration screen - not on the
			   per-species Controller Configuration screens, where it would read as a
			   per-species binding. */
			case TEXTSTRING_SWAPJOYSTICKS:      return "Swap Joysticks";
			case TEXTSTRING_SWAPJOYSTICKS_NO:   return "No (Default)";
			case TEXTSTRING_SWAPJOYSTICKS_YES:  return "Yes";
			case TEXTSTRING_SWAPJOYSTICKS_HELP: return "Swap the left and right sticks: movement moves to the right stick and turning to the left. Applies to VR controllers and to a gamepad.";
			case TEXTSTRING_RIGHTSTICKDEADZONE:      return "Right Joystick X Deadzone";
			case TEXTSTRING_RIGHTSTICKDEADZONE_Y:    return "Right Joystick Y Deadzone";
			case TEXTSTRING_AVOPTIONS_ENLARGEMESSAGES:      return "Enlarge Messages Text";
			case TEXTSTRING_AVOPTIONS_ENLARGEMESSAGES_HELP: return "Draw the messages, logs and instructions that drop down from the top of the screen at a larger size.";
			case TEXTSTRING_AVOPTIONS_ENLARGEMESSAGES_OFF:  return "Off (Default)";
			case TEXTSTRING_AVOPTIONS_ENLARGEMESSAGES_125:  return "1.25x";
			case TEXTSTRING_AVOPTIONS_ENLARGEMESSAGES_150:  return "1.5x";
			case TEXTSTRING_AVOPTIONS_ENLARGEMESSAGES_175:  return "1.75x";
			case TEXTSTRING_AVOPTIONS_ENLARGEMESSAGES_200:  return "2.0x";
			case TEXTSTRING_AVOPTIONS_MESSAGETIMEOUT:      return "Timeout Of Messages";
			case TEXTSTRING_AVOPTIONS_MESSAGETIMEOUT_HELP: return "How long the messages, logs and instructions that drop down from the top of the screen stay there before scrolling away.";
			case TEXTSTRING_AVOPTIONS_MESSAGETIMEOUT_5:    return "5 Seconds (Default)";
			case TEXTSTRING_AVOPTIONS_MESSAGETIMEOUT_10:   return "10 Seconds";
			case TEXTSTRING_AVOPTIONS_MESSAGETIMEOUT_20:   return "20 Seconds";
			case TEXTSTRING_AVOPTIONS_REVERB:      return "Environmental Reverb";
			case TEXTSTRING_AVOPTIONS_REVERB_HELP: return "The echo of each area, from the level's original EAX settings: hangars ring, corridors and rooms sound different, and distant sounds carry more of the room.";
			case TEXTSTRING_AVOPTIONS_REVERB_NORMAL:     return "Normal (Default)";
			case TEXTSTRING_AVOPTIONS_REVERB_STRONG:     return "Strong";
			case TEXTSTRING_AVOPTIONS_REVERB_VERYSTRONG: return "Very Strong";
			case TEXTSTRING_AVOPTIONS_REVERB_OFF:        return "Off";
			case TEXTSTRING_AVOPTIONS_MENUVIDEO:      return "Use Video Background For Menu";
			case TEXTSTRING_AVOPTIONS_MENUVIDEO_HELP: return "Play the animated video behind the menus like Gold Edition instead of the still background from Classic 2000.";
			case TEXTSTRING_AUTOTWOHANDED:      return "Auto Two-Handed Weapons";
			case TEXTSTRING_AUTOTWOHANDED_HELP: return "Bring your left hand to the front of the Pulse Rifle, Smart Gun, Grenade Launcher, Flamethrower or Predator Rifle and it takes hold of the weapon. Move it away to let go.";
			case TEXTSTRING_AUTOTWOHANDED_OFF:  return "Off";
			case TEXTSTRING_AUTOTWOHANDED_ON:   return "On (Default)";
			case TEXTSTRING_TWOHANDPROXIMITY:      return "Grip Weapon With Opposing Grip Button";
			case TEXTSTRING_TWOHANDPROXIMITY_HELP: return "Yes: hold the grip on your other controller to hold a two-handed weapon with both hands; the weapon then aims along the line between your controllers. The Marine cannot bind that grip to anything but its Jetpack; the Alien and Predator can, and an action there takes priority over holding the weapon. No: that grip is an ordinary control you can bind to anything.";
			case TEXTSTRING_TWOHANDPROXIMITY_NO:   return "No";
			case TEXTSTRING_TWOHANDPROXIMITY_YES:  return "Yes (Default)";
			case TEXTSTRING_VRMANUALATTACKS:      return "Enable Physical Melee Attacks";
			case TEXTSTRING_VRMANUALATTACKS_HELP: return "Yes: as the Alien, swipe either hand to strike with its claws; as the Predator, punch with your weapon hand to strike with the wristblades. No: only the attack buttons attack.";
			case TEXTSTRING_VRMANUALATTACKS_NO:   return "No";
			case TEXTSTRING_VRMANUALATTACKS_YES:  return "Yes (Default)";
			case TEXTSTRING_LEFTHANDED:      return "Left-Handed Mode";
			case TEXTSTRING_LEFTHANDED_HELP: return "Hold the weapon in your left hand. The arms and weapon are mirrored, and the triggers and grips swap sides.";
			case TEXTSTRING_LEFTHANDED_NO:   return "No (Default)";
			case TEXTSTRING_LEFTHANDED_YES:  return "Yes";
			case TEXTSTRING_AVOPTIONS_MENUVIDEO_OFF:  return "Off";
			case TEXTSTRING_AVOPTIONS_MENUVIDEO_ON:   return "On (Default)";
			case TEXTSTRING_RIGHTSTICKDEADZONE_Y_HELP: return "How far the right stick must be pushed forward or back before it registers. Applies to VR controllers and to a gamepad, and stays with the right stick if the sticks are swapped.";
			case TEXTSTRING_RIGHTSTICKDEADZONE_HELP: return "How far the right stick must be pushed sideways before it registers. Applies to VR controllers and to a gamepad, and stays with the right stick if the sticks are swapped.";
			default: break;
		}
	}

	/* AVP_MENU_VR, not AVP_XR: the latter is true for the non-VR phone flavor too,
	   which should read the same as the flat desktop build. */
	if (stringID == TEXTSTRING_MAINMENU_SUBTITLE)
#ifdef AVP_MENU_VR
		return "Classic 2000 VR Edition";
#else
		return "Classic 2000";
#endif

	/* The join address field also takes an internet game's code, which the
	   original wording ("Open IP Address", "IP Address") hides: on Quest the code
	   entry went unnoticed and only Find Local Servers looked usable (2026-10-16). */
	switch (stringID)
	{
		case TEXTSTRING_MULTIPLAYER_OPENADDRESS:
			return "Enter Game Code or IP Address";
		case TEXTSTRING_MULTIPLAYER_OPENADDRESS_HELP:
			return "Join an internet game by its 5-character code, or any game by the host's IP address.";
		case TEXTSTRING_MULTIPLAYER_ADDRESS:
			return "Code or IP Address";
		case TEXTSTRING_MPHELP_IPADDRESS:
			return "Type the 5-character code of an internet game (needs a Relay Server, set on the Multiplayer page), or the host's IP address.";
		default:
			break;
	}

	LOCALASSERT(stringID<MAX_NO_OF_TEXTSTRINGS);
	if (stringID < MAX_NO_OF_TEXTSTRINGS && TextStringPtr[stringID]) {
		return TextStringPtr[stringID];
	}
	return EmptyString;
}
