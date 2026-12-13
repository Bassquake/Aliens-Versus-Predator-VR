#ifndef _included_AvP_Menus_h_
#define _included_AvP_Menus_h_

#ifndef MARINE_DEMO
#define MARINE_DEMO 0
#endif

#ifndef PREDATOR_DEMO
#define PREDATOR_DEMO 0
#endif

#ifndef ALIEN_DEMO
#define ALIEN_DEMO 0
#endif

#define DEATHMATCH_DEMO 0 // more multiplayer-only demo really


#ifdef AVP_DEBUG_VERSION
	#define CONSOLE_DEBUGGING_COMMANDS_ACTIVATED 1

	#define LOAD_SCREAMS_FROM_FASTFILES 0
	#define LOAD_USING_FASTFILES 0

#else //AVP_DEBUG_VERSION

	#ifdef AVP_DEBUG_FOR_FOX
		#define CONSOLE_DEBUGGING_COMMANDS_ACTIVATED 1
	#else
		#define CONSOLE_DEBUGGING_COMMANDS_ACTIVATED 0
	#endif

	#define LOAD_SCREAMS_FROM_FASTFILES 1
	#define LOAD_USING_FASTFILES 1
#endif //AVP_DEBUG_VERSION

#define PLAY_INTRO 1
#define ALLOW_SKIP_INTRO 1

#define SAVE_GAME_ON 1 

#include "avp_menugfx.hpp"
#include "language.h"

enum MENUSSTATE_ID
{
	MENUSSTATE_MAINMENUS,
	MENUSSTATE_INGAMEMENUS,
	MENUSSTATE_OUTSIDEMENUS,
	MENUSSTATE_STARTGAME,
};

enum AVPMENU_ID
{
	AVPMENU_MAIN,
	AVPMENU_MAIN_WITHCHEATS,
	AVPMENU_DEBUG_MAIN,
	AVPMENU_DEBUG_MAIN_WITHCHEATS,

	AVPMENU_EXITGAME,
	AVPMENU_SAVEPROGRESS,

	AVPMENU_USERPROFILESELECT,
	AVPMENU_USERPROFILEENTERNAME,
	AVPMENU_USERPROFILEDELETE,

	AVPMENU_SINGLEPLAYER,
	AVPMENU_MARINELEVELS,
	AVPMENU_ALIENLEVELS,
	AVPMENU_PREDATORLEVELS,
	
	AVPMENU_MULTIPLAYER,
	AVPMENU_MULTIPLAYER_LOBBIEDSERVER,
	AVPMENU_MULTIPLAYER_LOBBIEDCLIENT,
	AVPMENU_MULTIPLAYER_SKIRMISH,
	AVPMENU_MULTIPLAYERSTARTGAME,
	AVPMENU_MULTIPLAYERJOINGAME,
	AVPMENU_MULTIPLAYERSELECTSESSION,
	AVPMENU_MULTIPLAYERJOINGAME2,
	AVPMENU_MULTIPLAYEROPENADDRESS,
	AVPMENU_MULTIPLAYER_LOADIPADDRESS,
	AVPMENU_MULTIPLAYER_CONNECTION,
	AVPMENU_MULTIPLAYER_CONFIG,
	AVPMENU_MULTIPLAYER_CONFIG_JOIN,
	AVPMENU_SKIRMISH_CONFIG,
	AVPMENU_MULTIPLAYER_SPECIES_HOST,
	AVPMENU_MULTIPLAYER_SPECIES_JOIN,

	AVPMENU_MULTIPLAYER_SAVECONFIG,
	AVPMENU_MULTIPLAYER_LOADCONFIG,
	AVPMENU_MULTIPLAYER_DELETECONFIG,

	AVPMENU_MULTIPLAYER_JOINING,
	
	AVPMENU_CONTROLS,
	AVPMENU_JOYSTICKCONTROLS,

	AVPMENU_INGAMEAVOPTIONS,
	AVPMENU_MAINMENUAVOPTIONS,
	AVPMENU_VIDEOMODE,


	AVPMENU_INGAME,
	AVPMENU_INNETGAME,

	AVPMENU_MARINEKEYCONFIG,
	AVPMENU_PREDATORKEYCONFIG,
	AVPMENU_ALIENKEYCONFIG,
	AVPMENU_OPTIONS,

	AVPMENU_LEVELBRIEFING_BASIC,
	AVPMENU_LEVELBRIEFING_BONUS,

	AVPMENU_CHEATOPTIONS,
	AVPMENU_DETAILLEVELS,

	AVPMENU_LOADGAME,
	AVPMENU_SAVEGAME,

	AVPMENU_CHEATS,

	/* Appended, not inserted: AvPMenus[] below is indexed BY THIS ENUM, so a new id
	   has to be added at the same position in both or every menu after it opens the
	   wrong one. The end is the one place that cannot go wrong. */
	AVPMENU_VRCONFIG,
	AVPMENU_MARINECONTROLLERCONFIG,
	AVPMENU_PREDATORCONTROLLERCONFIG,
	AVPMENU_ALIENCONTROLLERCONFIG,

	/* Game controller button maps, one screen per species (padinput.h). Appended, and
	   AvPMenusData[] is indexed BY THIS ENUM, so new entries must be added to the end of
	   both together. */
	AVPMENU_ALIENPADCONFIG,
	AVPMENU_MARINEPADCONFIG,
	AVPMENU_PREDATORPADCONFIG,

	/* Page 2 of VR Configuration. Appended for the same reason as everything above. */
	AVPMENU_VRCONFIG2,

};

enum AVPMENU_FONT_ID
{
	AVPMENU_FONT_SMALL,
	AVPMENU_FONT_BIG,
};
/* menu elements */
enum AVPMENU_ELEMENT_ID
{
	AVPMENU_ELEMENT_GOTOMENU,
	AVPMENU_ELEMENT_GOTOMENU_GFX,

	AVPMENU_ELEMENT_TOGGLE,
	AVPMENU_ELEMENT_SLIDER,

	AVPMENU_ELEMENT_USERPROFILE,
	AVPMENU_ELEMENT_ALIENEPISODE,
	AVPMENU_ELEMENT_MARINEEPISODE,
	AVPMENU_ELEMENT_PREDATOREPISODE,
	AVPMENU_ELEMENT_STARTMPGAME,
	AVPMENU_ELEMENT_JOINMPGAME,
	AVPMENU_ELEMENT_JOINLOBBIED,

	AVPMENU_ELEMENT_QUITGAME,

	AVPMENU_ELEMENT_TEXTFIELD,
	AVPMENU_ELEMENT_DUMMYTEXTFIELD,
	AVPMENU_ELEMENT_TEXTFIELD_SMALLWRAPPED,
	AVPMENU_ELEMENT_TEXTSLIDER,
	AVPMENU_ELEMENT_DUMMYTEXTSLIDER,
	AVPMENU_ELEMENT_SPECIES_TEXTSLIDER,
	
	AVPMENU_ELEMENT_TEXTSLIDER_POINTER, // text slider with a char** rather than a string index
	AVPMENU_ELEMENT_DUMMYTEXTSLIDER_POINTER, // text slider with a char** rather than a string index
				
	AVPMENU_ELEMENT_CHEATMODE_TEXTSLIDER,
	AVPMENU_ELEMENT_CHEATMODE_SPECIES_TEXTSLIDER,
	AVPMENU_ELEMENT_CHEATMODE_ENVIRONMENT_TEXTSLIDER,

	AVPMENU_ELEMENT_NUMBERFIELD,
	AVPMENU_ELEMENT_DUMMYNUMBERFIELD,

	AVPMENU_ELEMENT_LISTCHOICE,

	AVPMENU_ELEMENT_CONNECTIONCHOICE,

	AVPMENU_ELEMENT_VIDEOMODE,
	AVPMENU_ELEMENT_VIDEOMODEOK,

	AVPMENU_ELEMENT_KEYCONFIG,
	AVPMENU_ELEMENT_KEYCONFIGOK,
	AVPMENU_ELEMENT_RESETKEYCONFIG,

	AVPMENU_ELEMENT_ENDOFMENU,

	AVPMENU_ELEMENT_RESUMEGAME,
	AVPMENU_ELEMENT_RESTARTGAME,

	AVPMENU_ELEMENT_STARTMARINEDEMO,
	AVPMENU_ELEMENT_STARTPREDATORDEMO,
	AVPMENU_ELEMENT_STARTALIENDEMO,
	AVPMENU_ELEMENT_STARTLEVELWITHCHEAT,

	AVPMENU_ELEMENT_BUTTONSETTING,
	AVPMENU_ELEMENT_LOADMPCONFIG,
	AVPMENU_ELEMENT_SAVEMPCONFIG,
	AVPMENU_ELEMENT_DELETEMPCONFIG,
	AVPMENU_ELEMENT_RESETMPCONFIG,

	AVPMENU_ELEMENT_DIFFICULTYLEVEL,

	AVPMENU_ELEMENT_LOADIPADDRESS,

	AVPMENU_ELEMENT_USERPROFILE_DELETE,
		

	AVPMENU_ELEMENT_SAVESETTINGS,
	AVPMENU_ELEMENT_RESETVRBINDINGS,
	AVPMENU_ELEMENT_RESETPADBINDINGS,
	AVPMENU_ELEMENT_RESETCHEATS,
	AVPMENU_ELEMENT_INSTALLUPDATE, /* main menu, Android, only with an update (updatecheck.c) */

	AVPMENU_ELEMENT_SAVEGAME,
	AVPMENU_ELEMENT_LOADGAME,

	AVPMENU_ELEMENT_SAVEPROGRESS_YES,
};


enum AVPMENU_ELEMENT_INTERACTION_ID
{
	AVPMENU_ELEMENT_INTERACTION_SELECT,
	AVPMENU_ELEMENT_INTERACTION_DECREASE,
	AVPMENU_ELEMENT_INTERACTION_INCREASE,
};

typedef struct
{
	enum AVPMENU_ELEMENT_ID ElementID;

	union
	{
		enum TEXTSTRING_ID TextDescription;
		enum AVPMENUGFX_ID GfxID;
	} a;

	union
	{
		enum AVPMENU_ID MenuToGoTo;
		int MaxSliderValue;
		int MaxTextLength;
		int MaxValue; //for number fields
	} b;

	union
	{
		int *ToggleValuePtr;				  
		int *SliderValuePtr;
		char *TextPtr;
		int *NumberPtr;
		int Value;
	} c;

	union
	{
		enum TEXTSTRING_ID FirstTextSliderString;
		enum TEXTSTRING_ID NumberFieldUnitsString; 
		char** TextSliderStringPointer;
	} d;
	
	enum TEXTSTRING_ID HelpString;
	
	enum TEXTSTRING_ID NumberFieldZeroString; //special string for 0

	int Brightness;
} AVPMENU_ELEMENT;

typedef struct
{
	enum AVPMENU_FONT_ID FontToUse;
	enum TEXTSTRING_ID	MenuTitle;

	AVPMENU_ELEMENT		*MenuElements;
	enum AVPMENU_ID		ParentMenu;
	int					DefaultElement;
} AVPMENU;


typedef struct
{
	enum MENUSSTATE_ID	MenusState;

	
	enum AVPMENU_ID		CurrentMenu;
	AVPMENU_ELEMENT		*MenuElements;
	int32_t					NumberOfElementsInMenu;
    int32_t					CurrentlySelectedElement;
    int32_t					MenuHeight;

	enum AVPMENU_FONT_ID FontToUse;

    int32_t					PositionInTextField;

    int32_t 				WidthLeftForText; //thing for checking whether user input will fit on screen

	uint32_t		UserEnteringText :1;
    uint32_t		UserEnteringNumber :1;
    uint32_t		UserChangingKeyConfig :1;
    uint32_t		ChangingPrimaryConfig :1;
} AVP_MENUS;


#define BRIGHTNESS_OF_HIGHLIGHTED_ELEMENT (ONE_FIXED)
#define BRIGHTNESS_OF_DARKENED_ELEMENT (ONE_FIXED/4)
/* Greyed-out rows: settings that do not apply to the current mode. Clearly dimmer
   than an ordinary unselected row, which is already only a quarter brightness. */
#define BRIGHTNESS_OF_DISABLED_ELEMENT (ONE_FIXED/12)
/* Read-only labels (the version row): non-interactive like a disabled row, but meant
   to be READ, so they sit at the ordinary unselected brightness rather than the
   greyed-out one - at ONE_FIXED/12 the version was three times fainter than the text
   around it and barely legible in the headset. */
#define BRIGHTNESS_OF_READONLY_ELEMENT (ONE_FIXED/4)
#define BRIGHTNESS_CHANGE_SPEED (RealFrameTime*2)

#define MENU_TOPY		(150)
#define MENU_CENTREY	(280)
#define MENU_HEIGHT		(255)
#define MENU_CENTREX	(ScreenDescriptorBlock.SDB_Width/2)

#define MENU_ELEMENT_SPACING	(9)
#define MENU_FONT_HEIGHT		(21)
#define MENU_LEFTXEDGE			(30)
#define MENU_RIGHTXEDGE			(ScreenDescriptorBlock.SDB_Width-30)
#define MENU_BOTTOMYEDGE		(390)
#define MENU_TOPYEDGE			(130)
#define MENU_WIDTH (MENU_RIGHTXEDGE-MENU_LEFTXEDGE)


/*
Defines for numbers of levels transferred to AvP_EnvInfo.h
-Richard.
*/

							 

/* KJL 18:05:51 05/07/98 - multiplayer stuff */
typedef struct
{
	char Name[40];
	char levelIndex;//local level index
//	GUID Guid;
	int Guid;
	
	BOOL AllowedToJoin;
} SESSION_DESC;
#define MAX_NO_OF_SESSIONS 10
extern SESSION_DESC SessionData[];
extern int NumberOfSessionsFound;

extern char IP_Address_Name[];



typedef struct
{
	unsigned char	SlotUsed;
	unsigned char	SavesLeft;
	unsigned char	Species;
	unsigned char	Episode;
	unsigned char	ElapsedTime_Hours;
	unsigned char	ElapsedTime_Minutes;
	unsigned char	ElapsedTime_Seconds;
	unsigned char	Difficulty;

	time_t TimeStamp;
} SAVE_SLOT_HEADER;

#define NUMBER_OF_SAVE_SLOTS 8


void KeyboardEntryQueue_Add(char c);

int AvP_MainMenus(void);

int AvP_InGameMenus(void);

int InGameMenusAreRunning(void);
int AnyMenusAreRunning(void);

void RenderBriefingText(int centreY, int brightness);
void GetFilenameForSaveSlot(int i, unsigned char *filenamePtr);
void ScanSaveSlots(void);

/* "This build actually drives a headset."
 *
 * AVP_XR is defined for EVERY Android build, including the non-VR `android`
 * (phone/tablet) flavor, which additionally sets AVP_DISABLE_XR to compile
 * OpenXR init out. So AVP_XR alone means "Quest OR phone OR PCVR", which is the
 * wrong question for anything controller- or headset-shaped in the frontend:
 * gating on it hands the phone VR-only UI it can neither use nor dismiss.
 *
 * Use this for menu rows that only make sense in a headset, for the
 * controller-driven on-screen keyboard, and for VR-worded help strings. Use its
 * inverse for anything needing a mouse/keyboard/gamepad. Note the *system*
 * on-screen keyboard (Platform_SetTextInputActive) is NOT one of these — a phone
 * needs that just as much as a Quest, so it stays on AVP_XR. */
#if defined(AVP_XR) && !defined(AVP_DISABLE_XR)
#define AVP_MENU_VR 1
#endif

/* The controller-driven letter grid for menu text fields: PCVR ONLY. On Quest the
 * system keyboard appears over the game instead (the manifest's
 * oculus.software.overlay_keyboard, user-verified 2026-10-16), so the grid was
 * redundant there. On PCVR, SteamVR's own keyboard replaces it when SteamVR is the
 * runtime (steamvr_keyboard.c); the grid remains for every other PC runtime. */
#if defined(AVP_MENU_VR) && !defined(__ANDROID__)
#define AVP_MENU_OSK_GRID 1
#endif

#endif
