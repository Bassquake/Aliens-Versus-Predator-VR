#ifndef _avp_user_profile_h_
#define _avp_user_profile_h_ 1

#include "usr_io.h"
#include "avp_envinfo.h"
#include "game_statistics.h"
#include "detaillevels.h"
/* KJL 14:17:41 10/12/98 - User profile

	Structures that contains the information required by the single player game

	e.g. which levels have been played, which difficulty levels etc.

 */
#define MAX_NO_OF_USERS 4

#define MAX_SIZE_OF_USERS_NAME 15

enum AVP_DIFFICULTY_LEVEL_ID
{
	AVP_DIFFICULTY_LEVEL_NONE,
	/* the 'none' difficulty level setting can be used to indicate that
	a level has never been completed */
		
	AVP_DIFFICULTY_LEVEL_EASY,
	AVP_DIFFICULTY_LEVEL_MEDIUM,
	AVP_DIFFICULTY_LEVEL_HARD,
};

enum CHEATMODE_ID
{
	CHEATMODE_PIGSTICKING,
	CHEATMODE_SLUGTRAIL,
	CHEATMODE_SNIPERMUNCH,
	CHEATMODE_TERROR,
	CHEATMODE_SUPERGORE,
	CHEATMODE_GRENADE,
	CHEATMODE_MIRROR,
	CHEATMODE_PIPECLEANER,
	CHEATMODE_DISCOINFERNO,
	CHEATMODE_TRIPTASTIC,
	CHEATMODE_MOTIONBLUR,
	CHEATMODE_UNDERWATER,
	CHEATMODE_JOHNWOO,
	CHEATMODE_WARPSPEED,
	CHEATMODE_LANDOFTHEGIANTS,
	CHEATMODE_IMPOSSIBLEMISSION,
	CHEATMODE_RAINBOWBLOOD,
	CHEATMODE_TICKERTAPE,
	CHEATMODE_NAUSEA,
	CHEATMODE_FREEFALL,
	CHEATMODE_BALLSOFFIRE,
	
	MAX_NUMBER_OF_CHEATMODES,


	CHEATMODE_NONACTIVE// leave me at the end!


};

/* Putting this here to get the definition of the cheat enum. */
typedef struct {
	AvP_GameStats_Stored StatTargets;
	enum CHEATMODE_ID CheatModeToActivate;
} AvP_Level_Target_Desc;

typedef struct 
{
	char Name[MAX_SIZE_OF_USERS_NAME+1];

	// SBF: 32-bit time_t
	uint32_t FileTime;

	// SBF: used to be an incomplete SYSTEMTIME struct, TimeLastUpdated
	int unused[6];

	/* KJL 15:14:12 10/12/98 - array to hold level completion data
	3 species, pad out to 16 levels each */
	char LevelCompleted[3][16];

	unsigned char CheatMode[32];
	unsigned char GammaSetting;
	unsigned char AutoWeaponChangeDisabled : 1;
	unsigned char ShowCrosshairDisabled : 1;
	unsigned char ShowFrameRateDisabled : 1;
	unsigned char VRRefreshRateIndex : 2;
	unsigned char MSAASampleIndex : 2;
	unsigned char VRTurnMode : 1; //VR turning: 0=snap, 1=smooth (was SpareBits)
	/* Was the desktop FSR upscaling level, removed when FSR was replaced by MSAA
	   (MSAASampleIndex above now drives desktop and PCVR too). Kept as a reserved
	   byte rather than deleted: this struct is written to <gamedir>/user_profiles/
	   *.prf as a raw blob, so removing a field would shift everything after it and
	   silently corrupt every existing profile. Reuse it before adding a new byte. */
	unsigned char ReservedWasFSRQualityIndex;
	unsigned char VRSnapAngleIndex; //VR snap turn angle: 0=30,1=45,2=60,3=90
	unsigned char VRSmoothTurnSpeed; //VR smooth turn speed: 0..10
	unsigned char ReservedWasVRSmoothDeadzone; //Smooth Turn Deadzone, removed (replaced by the stick deadzones) - byte kept so the blob layout does not shift
	unsigned char VRVignetteOn; //VR comfort vignette: 0=off, 1=on
	unsigned char VRVignetteStrength; //VR comfort vignette strength: 0..10
	unsigned char GiveAllWeaponsCheat; //main menu Cheats: give all weapons at level start (single-player only). 0=off (was Padding)
	unsigned char GodModeCheat; //main menu Cheats: immortality in single-player. 0=off (was Padding)
	unsigned char EnemySpeedAlien;    //main menu Cheats: alien enemy speed, stored as (10-speed): 0=full speed..10=stopped (was Padding)
	unsigned char EnemySpeedMarine;   //main menu Cheats: marine enemy speed, stored as (10-speed): 0=full speed..10=stopped (was Padding)
	unsigned char EnemySpeedPredator; //main menu Cheats: predator enemy speed, stored as (10-speed): 0=full speed..10=stopped (was Padding)
	unsigned char HUDInsetLevel; //VR Comfort & Display: "Reduce Overall HUD Size" 0=default,1..4 pull HUD toward centre (was Padding)
	unsigned char ReservedWasManualReloadEnabled; //"Manual Reload" gesture toggle, removed (now the Reload binding) - byte kept so the blob layout does not shift
	/* AV Options texture filtering. All three are index 0 = the port's previous
	   behaviour, which is required rather than tidy: these come out of Padding,
	   so every profile written before they existed has zeroes here. See the
	   matching note in opengl.c for why the anisotropy list counts down. */
	unsigned char AnisotropicFilterIndex; //0=16x (default), 1=8x, 2=4x, 3=2x, 4=off (was Padding)
	unsigned char TextureFilterIndex;     //0=trilinear (default), 1=bilinear, 2=nearest (was Padding)
	unsigned char NPOTMipmapsEnabled;     //0=off (default), 1=on (was Padding)
	/* VR refresh rate as an actual RATE in Hz (72, 90, 120, 144, 240 ... all fit
	   a byte), NOT as an index into the menu list. The list is enumerated from
	   the headset now, so it differs per device — an index would silently select
	   a different rate on a headset with a different list, and would break again
	   every time Meta adds one. 0 = unset, which picks 72 Hz if offered. The old
	   2-bit VRRefreshRateIndex bitfield above is now unused; it is left in place
	   because this struct is written as a raw blob and removing it would shift
	   every field after it. */
	unsigned char VRRefreshRateHz;        //0 = unset (was Padding)
	/* AV Options "Desktop Mirror" (PCVR only, but stored on every target so the
	   blob layout stays identical). Index 0 = every frame, the behaviour before
	   the option existed, which a zeroed Padding byte has to decode to. */
	unsigned char DesktopMirrorIndex;     //0=every frame (default), 1=every 2nd, 2=every 3rd, 3=off (was Padding)
	/* "Use comfort view on Alien wall walking" (Controller Config). Stored
	   INVERTED, like ShowFrameRateDisabled and AutoWeaponChangeDisabled above,
	   because this byte comes out of Padding: every profile written before the
	   option existed has a zero here, and the option defaults to ON. Storing it
	   the natural way round would have every existing profile load as Off. */
	unsigned char VRClimbVignetteDisabled; //0=on (default), 1=off (was Padding)
	/* Strength 0..10 for the wall-walk vignette, stored PLUS ONE so that 0 keeps
	   its "never written" meaning. This byte also comes out of Padding, but unlike
	   the flags above the default is 5, not 0 — storing it directly would make every
	   pre-existing profile load at the weakest setting. 0 here means "written
	   before the option existed", and decodes to the default. */
	unsigned char VRClimbVignetteStrengthPlus1; //0=unset->5; else value+1 (was Padding)
	/* "Hide Marine Left Arm" (Controller Config). Stored INVERTED, like the flags
	   above, because this byte comes out of Padding: every profile written before the
	   option existed has a zero here and the option defaults to On. */
	unsigned char MarineLeftArmHidden; //0=On/shown (default), 1=Off/hidden (was Padding)
	/* Controller bindings, one VR_SOURCE per VR_ACTION, stored as source+1 so that a
	   zero - which is what every profile written before this existed has here - means
	   "not set" and falls back to the default binding rather than to VR_SRC_NONE,
	   which would silently leave the action unbound. Same reasoning as the other
	   fields taken out of Padding. VR_ACT_COUNT is 11; the array is sized larger so
	   adding an action does not move every field after it. */
	/* Sized by the literal 3, not VR_SPECIES_COUNT: this header is included in places
	   that do not pull in opengl.h, and the profile is an fwrite'n blob whose layout
	   must not depend on which headers happen to be visible. The static assert in
	   avp_userprofile.cpp keeps the two in step. */
	unsigned char VRBindingPlus1[3][12];
	/* Stored so that ZERO means "written before this option existed" and decodes to
	   the default, as with every other field taken out of Padding. */
	unsigned char ReservedWasVRRumbleOff;       //Rumble toggle, removed - byte kept so the blob layout does not shift
	unsigned char ReservedWasVRRumbleStrength;  //Rumble strength, removed - ditto
	unsigned char ReservedWasVRLeftHanded; //Left-Handed Mode, removed - byte kept so the blob layout does not shift
	unsigned char LeftStickDeadzonePlus1;    //0=unset->2
	unsigned char VRWorldScaleIndexPlus1; //0=unset->VR_WORLD_SCALE_DEFAULT_INDEX
	/* Flat-build game controller (padinput.h). Both stored +1 so that ZERO - which is
	   what every profile written before this existed has here - means "not set" and
	   decodes to the default, exactly as the VR fields above do.

	   Sized by the literal 11, not PAD_ACT_COUNT: this header is included where
	   padinput.h is not, and the profile is an fwrite'n blob whose layout must not
	   depend on which headers happen to be visible. The static assert in
	   avp_userprofile.cpp keeps the two in step.

	   The fields themselves are APPENDED AT THE END of this struct, not placed here -
	   see the block after PersonalBests. Putting them here was tried and is exactly
	   the mistake documented there: it shifts every field below, so a .prf written by
	   such a build reads back 48 bytes out of step and lands arbitrary ints in
	   ControlMethods. That is not merely wrong-looking, it crashed the Mouse
	   Configuration menu, because the sliders turn those ints into screen
	   coordinates. Padding[12] therefore stays exactly where it is. */
	/* AV Options "Timeout Of Messages": 0 = 5 s (default), 1 = 10 s, 2 = 20 s. Stored
	   plain, since the zero every older profile has here is the default. Taken from
	   the front of Padding, so nothing after it moves. */
	unsigned char MessageTimeoutIndex;        //(was Padding)
	/* AV Options "Environmental Reverb": 0 Normal (default), 1 Strong,
	   2 Very Strong, 3 Off. Stored plain, since the zero every older profile has
	   here is the default. Also taken from the front of Padding. */
	unsigned char EnvironmentalReverbIndex;   //(was Padding)
	/* VR Comfort & Display "Show Motion Tracker / Health And Armour / Ammo", as HIDE
	   bits: 1 = tracker, 2 = health and armour, 4 = ammo. All three default to On, so
	   the zero every older profile has here is the default. Also from Padding.
	   Bit 8 is "Silence Motion Tracker" (default No, also zero). */
	unsigned char VRHudHideBits;              //(was Padding)
	char Padding[9];

	int CDPlayerVolume;

	char MultiplayerCallsign[16];

	int SmackerSoundVolume;
	int EffectsSoundVolume;
	int MoviesAreActive;
	int IntroOutroMoviesAreActive;

	MENU_DETAIL_LEVEL_OPTIONS DetailLevelSettings;
		
	PLAYER_INPUT_CONFIGURATION MarineInputPrimaryConfig;
	PLAYER_INPUT_CONFIGURATION MarineInputSecondaryConfig;
	PLAYER_INPUT_CONFIGURATION AlienInputPrimaryConfig;
	PLAYER_INPUT_CONFIGURATION AlienInputSecondaryConfig;
	PLAYER_INPUT_CONFIGURATION PredatorInputPrimaryConfig;
	PLAYER_INPUT_CONFIGURATION PredatorInputSecondaryConfig;
	CONTROL_METHODS ControlMethods;
	JOYSTICK_CONTROL_METHODS JoystickControlMethods;

	/* This feels a bit bloaty. */
	AvP_GameStats_Stored PersonalBests[I_MaxDifficulties][AVP_ENVIRONMENT_END_OF_LIST];
	/* Yes, it contains impossible!  So sue me! */

	/* ---- Game controller (padinput.h). APPENDED AT THE END, deliberately. -----------
	 *
	 * Everything above this point is byte-for-byte what earlier versions wrote, so a
	 * profile saved before controller support is simply a SHORT version of this struct.
	 * LoadUserProfiles zeroes the buffer and accepts a short read, which leaves these
	 * fields zero - and every one is stored +1 so that zero means "never written" and
	 * decodes to its default. An upgraded player keeps their profile, their key
	 * bindings and their best times, and gets the shipped controller defaults.
	 *
	 * These were first put where Padding[12] is, which shifted every field after it and
	 * made old profiles unreadable. Do not do that: new fields go HERE, at the end.
	 * Padding[12] is still available for anything that must sit in the old region. */
	/* Per species, sized by the literals 3 and 12 with slack, like VRBindingPlus1.
	   NOTE: a retired "Use Controller" byte used to sit ahead of this and was DELETED
	   outright rather than kept as reserved, which shifted this block and invalidated
	   every .prf written before it. A deliberate one-off, safe only because the build
	   had not been released. Once it has been, retire a field IN PLACE (as
	   the ReservedWasVR* bytes above do) rather than removing it. */
	/* 16 slots for 13 actions: the spare is what lets an action be ADDED without
	   moving any field below, which is the whole point of keeping room here. Grown
	   from 12 when PAD_ACT_RELOAD arrived and took the count past it; the 12 bytes
	   came out of PadReserved, so sizeof(AVP_USER_PROFILE) did not change. */
	unsigned char PadBindingPlus1[3][16];
	unsigned char PadVertSensitivityPlus1;    //0=unset->10
	unsigned char PadHorizSensitivityPlus1;   //0=unset->10
	unsigned char PadInvertVerticalPlus1;     //0=unset->0 (off)
	/* "Swap Joysticks" - Controller Configuration (VR) and Joystick Configuration
	   (flat). ONE setting shared by both input paths, not a per-species or per-device
	   one. Stored plain rather than +1 because its default is 0 (No), so a zero here -
	   which is what every profile written before this existed has, whether from a short
	   read or from the zeroed buffer - already decodes to the default. Taken out of
	   PadReserved, so sizeof(AVP_USER_PROFILE) is unchanged and old .prf files still
	   load: that is the whole reason the reserved bytes are there. */
	unsigned char SwapJoysticksEnabled;       //0=No (default), 1=Yes (was PadReserved)
	/* "Right Joystick Deadzone", the partner of LeftStickDeadzonePlus1 above (which
	   lives in the old region because it predates this block). Taken out of
	   PadReserved for the same reason SwapJoysticksEnabled was. */
	unsigned char RightStickDeadzonePlus1;    //0=unset->2 (was PadReserved)
	/* AV Options "Enlarge Messages Text". Stored plain: the default is Off, so the
	   zero every older profile has here already decodes to it. */
	unsigned char EnlargeMessagesText;        //0=Off (default), 1=1.25x, 2=1.5x, 3=1.75x, 4=2.0x (was PadReserved)
	/* AV Options "Use Video Background For Menu". Stored INVERTED, like
	   ShowCrosshairDisabled: the option defaults to On, and the zero every older profile
	   has here has to decode to that. The last PadReserved byte: anything after this
	   has to be APPENDED, see above. */
	unsigned char MenuBackgroundVideoDisabled; //0=On (default), 1=Off (was PadReserved)

	/* ---- APPENDED after the controller block, the same way and for the same reason:
	   PadReserved ran out. A profile written before this is a prefix of the struct and
	   LoadUserProfiles leaves these bytes zero, so every field here must decode zero as
	   its default. ExtReserved is headroom so the next options need not grow the struct
	   again; take bytes out of it and shrink it to match. */
	/* VR Configuration "Auto Two-Handed Weapons". Stored INVERTED - it defaults to On. */
	unsigned char AutoTwoHandedDisabled;      //0=On (default), 1=Off
	/* Extra Cheats "Disable Jetpack". 0 = No (default), 1 = Yes. */
	unsigned char DisableJetpackCheat;
	/* VR Configuration "Hold Weapon with Left Grip if close to it". Stored INVERTED - it
	   defaults to Yes, and a zero byte must decode to the default. 0 = Yes, 1 = No. */
	unsigned char ReservedWasTwoHandProximityOff; //"Opposing Grip Works Only If Controllers Are Close", replaced 2026-10-12 - byte kept so the blob layout does not shift
	/* VR Configuration "Left Handed". 0 = No (default), 1 = Yes. */
	unsigned char LeftHanded;
	/* VR Controls / Joystick Configuration Y-axis deadzones. The X ones are the older
	   LeftStickDeadzonePlus1 / RightStickDeadzonePlus1, which predate the split and were
	   the whole-stick value. 0 = unset -> INHERIT that stick's X value, so a profile
	   written before the split keeps exactly the deadzone it had on both axes. */
	unsigned char LeftStickDeadzoneYPlus1;
	unsigned char RightStickDeadzoneYPlus1;
	/* The 13th VR action, VR_ACT_CLIMB, per species. VRBindingPlus1[3][12] is full, and
	   growing it would move every field after it. Stored +1 like the others: 0 = never
	   written -> the default (B for the Alien). */
	unsigned char VRClimbBindingPlus1[3];
	/* Alien Controller Configuration "Climb by keeping button pressed?". Stored plain:
	   the default is No, which is the zero every older profile has here. */
	unsigned char AlienClimbHoldToClimb;      //0=No (default), 1=Yes
	/* VR Controls "Grip Weapon With Opposing Grip Button". Stored INVERTED - it defaults
	   to Yes, and the zero every older profile has here must decode to that. A fresh byte
	   rather than reusing the proximity option's, whose No meant something else. */
	unsigned char OpposingGripOff;            //0=Yes (default), 1=No
	/* VR Comfort & Display "Eye Separation", index + 1 (VR_EyeSepFromIndex: 10% a step).
	   0 = unset -> VR_EYE_SEP_DEFAULT_INDEX (100%). */
	unsigned char VREyeSeparationIndexPlus1;
	/* VR Comfort & Display "Sitting Mode": 0 = off (default), 1 = on. */
	unsigned char SittingMode;
	/* VR Controls "Enable Physical Melee Attacks". Stored INVERTED - it defaults to Yes, and the zero
	   every older profile has here must decode to that. */
	unsigned char ManualAttacksOff;           //0=Yes (default), 1=No
	/* Was "Alien Wide-Angle Lens" (removed). Profiles saved while it existed hold a
	   value here, so the byte stays retired rather than going back to ExtReserved. */
	unsigned char ReservedWasAlienWideLens;
	/* VR Comfort & Display "Adjust HUD On X/Y Axis": low nibble X, high nibble Y, each a
	   4-bit two's-complement step offset -5..+5, so 0 (every older profile) is the
	   centred default. This was the LAST ExtReserved byte: the next option needs bytes
	   from somewhere else (Padding, now [11]) or the struct must grow. */
	unsigned char HUDOffsetXY;

} AVP_USER_PROFILE;



#define SUPERGORE_MODE				(CheatMode_Active == CHEATMODE_SUPERGORE)
#define SLUGTRAIL_MODE				(CheatMode_Active == CHEATMODE_SLUGTRAIL)
#define TERROR_MODE					(CheatMode_Active == CHEATMODE_TERROR)
#define GRENADE_MODE				(CheatMode_Active == CHEATMODE_GRENADE)
#define PIGSTICKING_MODE			(CheatMode_Active == CHEATMODE_PIGSTICKING)
#define SNIPERMUNCH_MODE			(CheatMode_Active == CHEATMODE_SNIPERMUNCH)
#define MIRROR_CHEATMODE 			(CheatMode_Active == CHEATMODE_MIRROR)
#define PIPECLEANER_CHEATMODE 		(CheatMode_Active == CHEATMODE_PIPECLEANER)
#define DISCOINFERNO_CHEATMODE 		(CheatMode_Active == CHEATMODE_DISCOINFERNO)
#define TRIPTASTIC_CHEATMODE 		(CheatMode_Active == CHEATMODE_TRIPTASTIC)
#define MOTIONBLUR_CHEATMODE 		(CheatMode_Active == CHEATMODE_MOTIONBLUR)
#define UNDERWATER_CHEATMODE 		(CheatMode_Active == CHEATMODE_UNDERWATER)
#define JOHNWOO_CHEATMODE			(CheatMode_Active == CHEATMODE_JOHNWOO)
#define WARPSPEED_CHEATMODE			(CheatMode_Active == CHEATMODE_WARPSPEED)
#define LANDOFTHEGIANTS_CHEATMODE	(CheatMode_Active == CHEATMODE_LANDOFTHEGIANTS)	
#define IMPOSSIBLEMISSION_CHEATMODE	(CheatMode_Active == CHEATMODE_IMPOSSIBLEMISSION)	
#define RAINBOWBLOOD_CHEATMODE		(CheatMode_Active == CHEATMODE_RAINBOWBLOOD)
#define TICKERTAPE_CHEATMODE		(CheatMode_Active == CHEATMODE_TICKERTAPE)
#define NAUSEA_CHEATMODE			(CheatMode_Active == CHEATMODE_NAUSEA)
#define FREEFALL_CHEATMODE			(CheatMode_Active == CHEATMODE_FREEFALL)
#define BALLSOFFIRE_CHEATMODE		(CheatMode_Active == CHEATMODE_BALLSOFFIRE)


/* e.g. to access a cheat mode

	if (UserProfilePtr->CheatMode[CHEATMODE_PIGSTICKING]&CHEATMODE_IS_ACTIVE)
	{
		...
	}
*/




/* Lowercase on purpose: this directory is created inside the game data folder, which
   is all-lowercase by rule, and on a case-sensitive filesystem the mixed-case form was
   unstable — OpenGameFile and CreateGameDirectory both retry with a force-lowercased
   path when the exact-case attempt fails, so you got "User_Profiles" or "user_profiles"
   depending on which happened to exist first. */
#define USER_PROFILES_PATH "user_profiles/"
#define USER_PROFILES_WILDCARD_NAME "*.prf"
#define USER_PROFILES_SUFFIX ".prf"


#ifdef __cplusplus
extern "C"
{
#endif

extern void ExamineSavedUserProfiles(void);
extern int NumberOfUserProfiles(void);
extern AVP_USER_PROFILE *GetFirstUserProfile(void);
extern AVP_USER_PROFILE *GetNextUserProfile(void);
extern int SaveUserProfile(AVP_USER_PROFILE *profilePtr);
extern void DeleteUserProfile(int number);

extern void FixCheatModesInUserProfile(AVP_USER_PROFILE *profilePtr);

extern void GetSettingsFromUserProfile(void);
extern void SaveSettingsToUserProfile(AVP_USER_PROFILE *profilePtr);

extern AVP_USER_PROFILE *UserProfilePtr;

extern int CheatMode_Active;
extern int CheatMode_Species;
extern int CheatMode_Environment;


#ifdef __cplusplus									 
}; // extern "C"
#endif

#endif
