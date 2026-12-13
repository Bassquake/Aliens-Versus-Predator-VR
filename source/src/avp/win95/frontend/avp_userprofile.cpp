/* KJL 15:17:31 10/12/98 - user profile stuff */
#include <stddef.h>   /* offsetof, for the short-profile check below */
#include "list_tem.hpp"
extern "C"
{
#include "3dc.h"
#include "inline.h"
#include "module.h"
#include "stratdef.h"

#include "avp_userprofile.h"
#include "padinput.h"
#include "language.h"
#include "gammacontrol.h"
#include <SDL3/SDL.h>
#include "opengl.h"   /* VR_ACTION / VR_SOURCE and the VRBinding table */

/* The profile is a raw blob, so its binding array is sized by a literal. Catch any
   drift between that and the enum at compile time rather than by silently writing
   past it. */
typedef char VRBindingProfileSizeCheck[
    (VR_SPECIES_COUNT <= 3 && VR_ACT_COUNT <= 13 && VR_ACT_CLIMB == 12) ? 1 : -1];
/* Actions 0..11 live in VRBindingPlus1[3][12]; action 12 (Climb) in VRClimbBindingPlus1.
   A 14th action needs bytes of its own - extend the assert when adding one. */
#include "psnd.h"
#include "cd_player.h"

#define UseLocalAssert Yes
#include "ourasert.h"

 // Edmond
#include "pldnet.h"
#include <time.h>

static int LoadUserProfiles(void);

static void EmptyUserProfilesList(void);
static void InsertProfileIntoList(AVP_USER_PROFILE *profilePtr);
static int ProfileIsMoreRecent(AVP_USER_PROFILE *profilePtr, AVP_USER_PROFILE *profileToTestAgainstPtr);
static void SetDefaultProfileOptions(AVP_USER_PROFILE *profilePtr);

extern int SmackerSoundVolume;
extern int EffectsSoundVolume;
extern int MoviesAreActive;
extern int IntroOutroMoviesAreActive;
extern int MenuBackgroundVideoEnabled;
extern char MP_PlayerName[];
extern int AutoWeaponChangeOn;
extern int ShowCrosshair;
extern int EnlargeMessagesText;
extern int MessageTimeoutIndex;
extern int EnvironmentalReverbIndex;
extern int ShowFrameRate;
extern int VRRefreshRateIndex;
extern int VRRefreshRateHz;
extern int VR_GetRefreshRateIndexForHz(float hz);
extern int VR_GetRefreshRateCount(void);
extern int MSAASampleIndex;
extern int AnisotropicFilterIndex;
extern int TextureFilterIndex;
extern int NPOTMipmapsEnabled;
extern int DesktopMirrorIndex;
extern int VRTurnMode;
extern int VRSnapAngleIndex;
extern int VRSmoothTurnSpeed;
extern int VRVignetteOn;
extern int VRClimbVignetteOn;
extern int VRClimbVignetteStrength;
extern int MarineLeftArmVisible;
extern int AutoTwoHandedWeapons;
extern int OpposingGripHoldsWeapon;
extern int VRManualAttacks;
extern int VRLeftHanded;
extern int AlienClimbHoldToClimb;
extern int VRBinding[VR_SPECIES_COUNT][VR_ACT_COUNT];
extern int LeftStickDeadzone;
extern int RightStickDeadzone;
extern int LeftStickDeadzoneY;
extern int RightStickDeadzoneY;
extern int VRWorldScaleIndex;
extern int VREyeSeparationIndex;
extern int VRSittingMode;
extern int VRHudOffsetX;
extern int VRHudOffsetY;
extern int VRHudHideTracker;
extern int VRHudHideHealth;
extern int VRHudHideAmmo;
extern int VRHudSilenceTracker;
extern int VRVignetteStrength;
extern int GiveAllWeaponsCheatEnabled;
extern int GodModeCheatEnabled;
extern int DisableJetpackCheatEnabled;
extern int EnemySpeedAlien;
extern int EnemySpeedMarine;
extern int EnemySpeedPredator;
extern int HUDInsetLevel;
extern int SwapJoysticksEnabled;


List<AVP_USER_PROFILE *> UserProfilesList;
static AVP_USER_PROFILE DefaultUserProfile = 
{
	"",
};
static AVP_USER_PROFILE *CurrentUserProfilePtr;

extern void ExamineSavedUserProfiles(void)
{
	// delete any existing profiles
	EmptyUserProfilesList();
	
	// load any available user profiles
	LoadUserProfiles();
	
	// make a fake entry to allow creating new user profiles
	AVP_USER_PROFILE *profilePtr = new AVP_USER_PROFILE;
	*profilePtr = DefaultUserProfile;

	profilePtr->FileTime = time(NULL);

	strncpy(profilePtr->Name,GetTextString(TEXTSTRING_USERPROFILE_NEW),MAX_SIZE_OF_USERS_NAME);
	profilePtr->Name[MAX_SIZE_OF_USERS_NAME]=0;
	{
		/* SetDefaultProfileOptions writes the LIVE globals as well as this placeholder
		   entry, and this runs every time the profile list is built - including on the
		   way into Choose Profile. The settings seeded from config.cfg exist precisely
		   to govern the screens shown before a profile is loaded (see the #MENUVIDEO /
		   #DESKTOPMIRROR / #INTROMOVIES notes in main.c), so the placeholder must not
		   reset them: "Use Video Background For Menu: Off" was showing the video on the
		   profile screen anyway, because this put it back to its default of On. */
		const int liveMenuVideo   = MenuBackgroundVideoEnabled;
		const int liveMirror      = DesktopMirrorIndex;
		const int liveIntroMovies = IntroOutroMoviesAreActive;

		SetDefaultProfileOptions(profilePtr);

		MenuBackgroundVideoEnabled = liveMenuVideo;
		DesktopMirrorIndex         = liveMirror;
		IntroOutroMoviesAreActive  = liveIntroMovies;
	}

	InsertProfileIntoList(profilePtr);
}

extern int NumberOfUserProfiles(void)
{
	int n = UserProfilesList.size();

	LOCALASSERT(n>0);

	return n-1;
}

extern AVP_USER_PROFILE *GetFirstUserProfile(void)
{
	CurrentUserProfilePtr=UserProfilesList.first_entry();
	return CurrentUserProfilePtr;
}

extern AVP_USER_PROFILE *GetNextUserProfile(void)
{
	if (CurrentUserProfilePtr == UserProfilesList.last_entry())
	{
		CurrentUserProfilePtr = UserProfilesList.first_entry();
	}
	else
	{
		CurrentUserProfilePtr = UserProfilesList.next_entry(CurrentUserProfilePtr);
	}
	return CurrentUserProfilePtr;
}

static void EmptyUserProfilesList(void)
{
	while (UserProfilesList.size())
	{
		delete UserProfilesList.first_entry();
		UserProfilesList.delete_first_entry();
	}
}

extern int SaveUserProfile(AVP_USER_PROFILE *profilePtr)
{
	char *filename = new char [strlen(USER_PROFILES_PATH)+strlen(profilePtr->Name)+strlen(USER_PROFILES_SUFFIX)+1];
	strcpy(filename,USER_PROFILES_PATH);
	strcat(filename,profilePtr->Name);
	strcat(filename,USER_PROFILES_SUFFIX);

	FILE* file=OpenGameFile(filename, FILEMODE_WRITEONLY, FILETYPE_CONFIG);
	delete [] filename;
	if (!file) return 0;
	
	SaveSettingsToUserProfile(profilePtr);

	fwrite(profilePtr,sizeof(AVP_USER_PROFILE),1,file);
	fclose(file);

	return 1;
}

extern void DeleteUserProfile(int number)
{
	AVP_USER_PROFILE *profilePtr = GetFirstUserProfile();

	for (int i=0; i<number; i++) profilePtr = GetNextUserProfile();

	char *filename = new char [strlen(USER_PROFILES_PATH)+strlen(profilePtr->Name)+strlen(USER_PROFILES_SUFFIX)+1];
	strcpy(filename,USER_PROFILES_PATH);
	strcat(filename,profilePtr->Name);
	strcat(filename,USER_PROFILES_SUFFIX);

	DeleteGameFile(filename);

	delete [] filename;
	{
		int i;
		filename = new char [100];

		for (i=0; i<NUMBER_OF_SAVE_SLOTS; i++)
		{
			sprintf(filename,"%s%s_%d.sav",USER_PROFILES_PATH,profilePtr->Name,i+1);
			DeleteGameFile(filename);
		}
		delete [] filename;
	}
}

static void InsertProfileIntoList(AVP_USER_PROFILE *profilePtr)
{
	if (UserProfilesList.size())
	{
		AVP_USER_PROFILE *profileInListPtr = GetFirstUserProfile();

		for (int i=0; i<UserProfilesList.size(); i++, profileInListPtr = GetNextUserProfile())
		{
			if (ProfileIsMoreRecent(profilePtr,profileInListPtr))
			{
				UserProfilesList.add_entry_before(profilePtr,profileInListPtr);
				return;
			}
		}
	}
	UserProfilesList.add_entry(profilePtr);
}

static int ProfileIsMoreRecent(AVP_USER_PROFILE *profilePtr, AVP_USER_PROFILE *profileToTestAgainstPtr)
{
	if (difftime(profilePtr->FileTime, profileToTestAgainstPtr->FileTime) > 0.0) {
		return 1; /* first file newer than file to test */
	} else {
		return 0;
	}
}

/* The original Windows game's profile header: char Name[16], then a Win32 SYSTEMTIME
   (8 WORDs, 16 bytes) and a FILETIME (8 bytes), so its level data starts at byte 40.
   This port (from the icculus Linux port) replaced those with a 32-bit time and six
   unused ints - 28 bytes - so its level data starts at byte 44, and a retail .prf read
   as-is is short by 4 bytes and has every field 4 bytes out of place. It used to be
   skipped silently: it fell below the minimum-size check.

   Recognised by its SYSTEMTIME, which a profile of this port cannot imitate: there those
   bytes are a time_t (whose high half is never a month) followed by zeros (never a day). */
#define RETAIL_PROFILE_HEADER 40
static int ProfileWasRetail = 0;
static int ProfileIsRetailFormat(const unsigned char *raw, size_t got)
{
	const unsigned char *st = raw + (MAX_SIZE_OF_USERS_NAME + 1);
	int year, month, day, hour, minute, second;
	ProfileWasRetail = 0;
	if (got <= RETAIL_PROFILE_HEADER) return 0;
	year   = st[0]  | (st[1]  << 8);
	month  = st[2]  | (st[3]  << 8);
	day    = st[6]  | (st[7]  << 8);
	hour   = st[8]  | (st[9]  << 8);
	minute = st[10] | (st[11] << 8);
	second = st[12] | (st[13] << 8);
	if (year < 1998 || year > 2100 || month < 1 || month > 12 || day < 1 || day > 31
	    || hour > 23 || minute > 59 || second > 59)
		return 0;
	ProfileWasRetail = 1;
	return 1;
}

static int LoadUserProfiles(void)
{
	void *gd;
	GameDirectoryFile *gdf;
	
	gd = OpenGameDirectory(USER_PROFILES_PATH, USER_PROFILES_WILDCARD_NAME, FILETYPE_CONFIG);
	if (gd == NULL) {
		CreateGameDirectory(USER_PROFILES_PATH); /* maybe it didn't exist.. */
		return 0;
	}

	int nPathLen = strlen(USER_PROFILES_PATH);
	
	while ((gdf = ScanGameDirectory(gd)) != NULL) {
		if ((gdf->attr & FILEATTR_DIRECTORY) != 0)
			continue;
		if ((gdf->attr & FILEATTR_READABLE) == 0)
			continue;
		
		char * pszFullPath = new char [nPathLen+strlen(gdf->filename)+1];
		strcpy(pszFullPath, USER_PROFILES_PATH);
		strcat(pszFullPath, gdf->filename);
			
		FILE *rif_file;
		rif_file = OpenGameFile(pszFullPath, FILEMODE_READONLY, FILETYPE_CONFIG);
		if(rif_file==NULL)
		{
			delete[] pszFullPath;
			continue;
		}

		AVP_USER_PROFILE *profilePtr = new AVP_USER_PROFILE;

		/* Accept a profile written by an EARLIER version.
		 *
		 * This used to demand an exact size match, so the moment the struct gained the
		 * controller fields every existing .prf stopped loading and simply vanished from
		 * the profile list, taking the player's settings, key bindings and best times
		 * with it.
		 *
		 * The controller block is appended at the END of the struct (see the note there),
		 * so an older file is a prefix of the current one: zero the buffer first, read
		 * whatever the file holds, and the fields it does not reach stay zero. Every one
		 * of them is stored +1 precisely so that zero reads as "never written" and
		 * decodes to its default.
		 *
		 * The floor is everything up to that block - a file shorter than that is from
		 * before some earlier field and cannot be interpreted, so it is still rejected.
		 * A LONGER file (written by a future version) is read up to our size and the
		 * remainder ignored, which is the same contract in the other direction. */
		memset(profilePtr, 0, sizeof(AVP_USER_PROFILE));
		{
			const size_t minimumSize = offsetof(AVP_USER_PROFILE, PadBindingPlus1);
			unsigned char *raw = new unsigned char[sizeof(AVP_USER_PROFILE)];
			size_t got = fread(raw, 1, sizeof(AVP_USER_PROFILE), rif_file);

			if (ProfileIsRetailFormat(raw, got))
			{
				/* A profile from the original Windows game (AvP Gold / Classic). Its
				   header is 4 bytes shorter than this port's - see
				   ProfileIsRetailFormat - so everything after it is shifted into place.
				   The rest of the layout is the same; the fields this port added since
				   live in what was zero padding, so they decode to their defaults. It
				   is saved in this port's layout from then on. */
				size_t body = got - RETAIL_PROFILE_HEADER;
				size_t room = sizeof(AVP_USER_PROFILE) - offsetof(AVP_USER_PROFILE, LevelCompleted);
				memcpy(profilePtr->Name, raw, MAX_SIZE_OF_USERS_NAME + 1);
				profilePtr->Name[MAX_SIZE_OF_USERS_NAME] = 0;
				memcpy((char *)profilePtr + offsetof(AVP_USER_PROFILE, LevelCompleted),
				       raw + RETAIL_PROFILE_HEADER, (body < room) ? body : room);
				SDL_Log("PROFILE: '%s' is from the original game - converted", pszFullPath);
				delete[] raw;
			}
			else
			{
				memcpy(profilePtr, raw, got);
				delete[] raw;
			}

			if (!ProfileWasRetail && got < minimumSize)
			{
				fclose(rif_file);
				delete[] pszFullPath;
				delete profilePtr;
				continue;
			}
			if (!ProfileWasRetail && got < sizeof(AVP_USER_PROFILE))
				SDL_Log("PROFILE: '%s' is from an older build (%u of %u bytes) - "
				        "loaded, newer settings defaulted",
				        pszFullPath, (unsigned)got, (unsigned)sizeof(AVP_USER_PROFILE));
		}

		profilePtr->FileTime = gdf->timestamp;
	
		InsertProfileIntoList(profilePtr);
		fclose(rif_file);
		delete[] pszFullPath;
	}
	
	CloseGameDirectory(gd);
	
	return 1;
}

static void SetDefaultProfileOptions(AVP_USER_PROFILE *profilePtr)
{
	// set Gamma
	RequestedGammaSetting = 128;
	
	// controls
	MarineInputPrimaryConfig = DefaultMarineInputPrimaryConfig;
	MarineInputSecondaryConfig = DefaultMarineInputSecondaryConfig;
	PredatorInputPrimaryConfig = DefaultPredatorInputPrimaryConfig;
	PredatorInputSecondaryConfig = DefaultPredatorInputSecondaryConfig;
	AlienInputPrimaryConfig = DefaultAlienInputPrimaryConfig;
	AlienInputSecondaryConfig = DefaultAlienInputSecondaryConfig;
	ControlMethods = DefaultControlMethods;
	JoystickControlMethods = DefaultJoystickControlMethods;
	
	SmackerSoundVolume = ONE_FIXED/512;
	EffectsSoundVolume = VOLUME_DEFAULT;
	CDPlayerVolume = CDDA_VOLUME_DEFAULT;
	MoviesAreActive = 1;
	IntroOutroMoviesAreActive = 1; 
	MenuBackgroundVideoEnabled = 1;
	AutoWeaponChangeOn = TRUE;
	ShowCrosshair = 1;
	EnlargeMessagesText = 0;
	MessageTimeoutIndex = 0;
	EnvironmentalReverbIndex = 0;
	ShowFrameRate = 0;
	VRRefreshRateIndex = 0;
	VRRefreshRateHz = 0;    /* unset; resolved against the headset's list at session start */
	MSAASampleIndex = 1; /* 2x by default */
	VRTurnMode = 0; /* snap turn by default */
	VRSnapAngleIndex = 1; /* 45 degrees by default */
	VRSmoothTurnSpeed = 5; /* mid speed by default (0..10) */
	VRVignetteOn = 1; /* comfort vignette on by default */
	VRClimbVignetteOn = 1; /* wall-walk transition vignette on by default */
	VRClimbVignetteStrength = 5;
	MarineLeftArmVisible = 1; /* Marine's left arm shown by default */
	AutoTwoHandedWeapons = 1; /* left hand takes the grip when brought to it */
	OpposingGripHoldsWeapon = 1; /* the left grip holds a two-handed weapon */
	VRManualAttacks = 1;      /* Alien swipes and Predator punches strike */
	VRLeftHanded = 0;         /* right-handed */
	AlienClimbHoldToClimb = 0; /* a Climb press grabs; no need to keep holding it */
	LeftStickDeadzone = 2;
	RightStickDeadzone = 2;
	LeftStickDeadzoneY = 2;
	RightStickDeadzoneY = 2;
	PadVertSensitivity = 10;
	PadHorizSensitivity = 10;
	PadInvertVertical = 0;
	Pad_ResetBindings();
	VRWorldScaleIndex = VR_WORLD_SCALE_DEFAULT_INDEX;
	VREyeSeparationIndex = VR_EYE_SEP_DEFAULT_INDEX;
	VRSittingMode = 0;
	VRHudOffsetX = VR_HUD_OFFSET_CENTRE;
	VRHudOffsetY = VR_HUD_OFFSET_CENTRE;
	VRHudHideTracker = 0;
	VRHudHideHealth = 0;
	VRHudHideAmmo = 0;
	VRHudSilenceTracker = 0;
	/* Bindings keep whatever main.c initialised them to: those ARE the defaults. */
	VRVignetteStrength = 5; /* mid strength by default (0..10) */
	GiveAllWeaponsCheatEnabled = 0; /* "give all weapons" cheat off by default */
	GodModeCheatEnabled = 0; /* "god mode" cheat off by default */
	DisableJetpackCheatEnabled = 0; /* jetpack available as normal */
	EnemySpeedAlien = 10;    /* enemy speed sliders default to full speed (10 = 1.0) */
	EnemySpeedMarine = 10;
	EnemySpeedPredator = 10;
	HUDInsetLevel = 0;       /* "Reduce Overall HUD Size" defaults to level 1 (current layout) */
	SwapJoysticksEnabled = 0; /* "Swap Joysticks" defaults to No */
	/* All three reproduce the filtering the port had before these were options. */
	AnisotropicFilterIndex = 0; /* 16x, matching the old always-maximum behaviour */
	TextureFilterIndex = 0;     /* trilinear, the old hardcoded min filter */
	NPOTMipmapsEnabled = 0;     /* NPOT textures were never mipped before */
	DesktopMirrorIndex = 0;     /* mirror every frame, as it did before the option */

	strcpy(MP_PlayerName, "Player");

	SetToDefaultDetailLevels();
	
	{
		int a,b;

		for (a=0; a<I_MaxDifficulties; a++) {
			for (b=0; b<AVP_ENVIRONMENT_END_OF_LIST; b++) {
				profilePtr->PersonalBests[a][b]=DefaultLevelGameStats;
			}
		}
	}

	SaveSettingsToUserProfile(profilePtr);
}
			
/* Replace a control setting that cannot have come from the menus with its default.
 *
 * A profile is an fwrite'n struct read straight back off disk with no version tag and
 * no checksum, so ANY file in user_profiles is trusted to fill these fields. A .prf
 * written by a build whose struct layout differed (or simply a truncated or corrupt
 * one) lands arbitrary ints in them, and they are not inert: the menu turns the mouse
 * sensitivities into a screen coordinate for the slider graphic, so a wild value used
 * to crash the game on opening Mouse Configuration rather than merely looking wrong.
 *
 * Checked against the same bounds the menu itself enforces - the sliders run 0..
 * DEFAULT_MOUSE?_SENSITIVITY*3 and the rest are yes/no text sliders - so anything this
 * rejects was unreachable through the UI and is corruption by definition. Per field
 * rather than all-or-nothing, since a single bad byte should not discard a whole
 * profile's settings. */
static void SanitiseControlMethods(CONTROL_METHODS *cm)
{
	if (cm->MouseXSensitivity > (unsigned int)(DEFAULT_MOUSEX_SENSITIVITY*3))
		cm->MouseXSensitivity = DefaultControlMethods.MouseXSensitivity;
	if (cm->MouseYSensitivity > (unsigned int)(DEFAULT_MOUSEY_SENSITIVITY*3))
		cm->MouseYSensitivity = DefaultControlMethods.MouseYSensitivity;

	if (cm->VAxisIsMovement      > 1) cm->VAxisIsMovement      = DefaultControlMethods.VAxisIsMovement;
	if (cm->HAxisIsTurning       > 1) cm->HAxisIsTurning       = DefaultControlMethods.HAxisIsTurning;
	if (cm->FlipVerticalAxis     > 1) cm->FlipVerticalAxis     = DefaultControlMethods.FlipVerticalAxis;
	if (cm->AutoCentreOnMovement > 1) cm->AutoCentreOnMovement = DefaultControlMethods.AutoCentreOnMovement;
}

/* The joystick equivalent. Every field here is a yes/no toggle except the two
   trackerball sensitivities, which the 1999 menus never exposed a range for. */
static void SanitiseJoystickControlMethods(JOYSTICK_CONTROL_METHODS *jm)
{
	unsigned int *flags[] = {
		&jm->JoystickEnabled,
		&jm->JoystickVAxisIsMovement,     &jm->JoystickHAxisIsTurning,
		&jm->JoystickFlipVerticalAxis,
		&jm->JoystickPOVVAxisIsMovement,  &jm->JoystickPOVHAxisIsTurning,
		&jm->JoystickPOVFlipVerticalAxis,
		&jm->JoystickRudderEnabled,       &jm->JoystickRudderAxisIsTurning,
		&jm->JoystickTrackerBallEnabled,  &jm->JoystickTrackerBallFlipVerticalAxis,
	};
	unsigned int i;

	for (i = 0; i < sizeof(flags)/sizeof(flags[0]); i++)
		if (*flags[i] > 1) *flags[i] = 0;

	if (jm->JoystickTrackerBallHorizontalSensitivity > 1000)
		jm->JoystickTrackerBallHorizontalSensitivity = DefaultJoystickControlMethods.JoystickTrackerBallHorizontalSensitivity;
	if (jm->JoystickTrackerBallVerticalSensitivity > 1000)
		jm->JoystickTrackerBallVerticalSensitivity = DefaultJoystickControlMethods.JoystickTrackerBallVerticalSensitivity;
}

extern void GetSettingsFromUserProfile(void)
{
	RequestedGammaSetting = UserProfilePtr->GammaSetting;

	MarineInputPrimaryConfig = 		UserProfilePtr->MarineInputPrimaryConfig;
	MarineInputSecondaryConfig = 	UserProfilePtr->MarineInputSecondaryConfig;
	PredatorInputPrimaryConfig = 	UserProfilePtr->PredatorInputPrimaryConfig;
	PredatorInputSecondaryConfig = 	UserProfilePtr->PredatorInputSecondaryConfig;
	AlienInputPrimaryConfig = 		UserProfilePtr->AlienInputPrimaryConfig;
	AlienInputSecondaryConfig = 	UserProfilePtr->AlienInputSecondaryConfig;
	ControlMethods = 				UserProfilePtr->ControlMethods;
	JoystickControlMethods = 		UserProfilePtr->JoystickControlMethods;
	SanitiseControlMethods(&ControlMethods);
	SanitiseJoystickControlMethods(&JoystickControlMethods);
	MenuDetailLevelOptions = 		UserProfilePtr->DetailLevelSettings;
	SmackerSoundVolume =			UserProfilePtr->SmackerSoundVolume;
	EffectsSoundVolume =			UserProfilePtr->EffectsSoundVolume;
	CDPlayerVolume = 				UserProfilePtr->CDPlayerVolume;
	MoviesAreActive =				UserProfilePtr->MoviesAreActive;
	IntroOutroMoviesAreActive =		UserProfilePtr->IntroOutroMoviesAreActive;
	MenuBackgroundVideoEnabled =		!UserProfilePtr->MenuBackgroundVideoDisabled;
	AutoWeaponChangeOn = 			!UserProfilePtr->AutoWeaponChangeDisabled;
	ShowCrosshair =				!UserProfilePtr->ShowCrosshairDisabled;
	EnlargeMessagesText =			(UserProfilePtr->EnlargeMessagesText <= 4) ? UserProfilePtr->EnlargeMessagesText : 0;
	MessageTimeoutIndex =			(UserProfilePtr->MessageTimeoutIndex <= 2) ? UserProfilePtr->MessageTimeoutIndex : 0;
	EnvironmentalReverbIndex =		(UserProfilePtr->EnvironmentalReverbIndex <= 3) ? UserProfilePtr->EnvironmentalReverbIndex : 0;
	ShowFrameRate =				!UserProfilePtr->ShowFrameRateDisabled;
	/* The RATE is the stored value; the slider index is derived from it against
	   whatever list this headset reports. Do NOT round-trip the index through
	   the legacy VRRefreshRateIndex field: it is a 2-bit bitfield, so any index
	   above 3 wraps to 0 on save and the setting silently reverts to the lowest
	   rate (120 Hz is index 4 on a Quest 2, which reports 60/72/80/90/120).
	   VR_GetRefreshRateIndexForHz returns 0 before enumeration has run, and the
	   session-ready path recomputes it once the list is known. */
	VRRefreshRateHz =			UserProfilePtr->VRRefreshRateHz;
	/* Derived unconditionally: VR_GetRefreshRateIndexForHz now resolves against the
	   applier's fallback table when the headset list is empty, so this no longer
	   collapses a saved rate to index 0 the way it did before enumeration had run.
	   If enumeration succeeds later, the session-ready path recomputes the index
	   from VRRefreshRateHz, which is the value actually stored. */
	VRRefreshRateIndex =			VR_GetRefreshRateIndexForHz((float)VRRefreshRateHz);
	MSAASampleIndex =			UserProfilePtr->MSAASampleIndex;
	AnisotropicFilterIndex =		UserProfilePtr->AnisotropicFilterIndex;
	TextureFilterIndex =			UserProfilePtr->TextureFilterIndex;
	NPOTMipmapsEnabled =			UserProfilePtr->NPOTMipmapsEnabled;
	DesktopMirrorIndex =			UserProfilePtr->DesktopMirrorIndex;
	VRTurnMode =				UserProfilePtr->VRTurnMode;
	VRSnapAngleIndex =			UserProfilePtr->VRSnapAngleIndex;
	VRSmoothTurnSpeed =			UserProfilePtr->VRSmoothTurnSpeed;
	VRVignetteOn =				UserProfilePtr->VRVignetteOn;
	/* Stored inverted so a zeroed Padding byte in an older profile reads as On. */
	VRClimbVignetteOn =			!UserProfilePtr->VRClimbVignetteDisabled;
	/* 0 means the byte predates the option; anything else is the value plus one. */
	VRClimbVignetteStrength =		UserProfilePtr->VRClimbVignetteStrengthPlus1
						? UserProfilePtr->VRClimbVignetteStrengthPlus1 - 1
						: 5;
	/* Stored inverted so a zeroed Padding byte in an older profile reads as On. */
	MarineLeftArmVisible =			!UserProfilePtr->MarineLeftArmHidden;
	AutoTwoHandedWeapons =			!UserProfilePtr->AutoTwoHandedDisabled;
	OpposingGripHoldsWeapon =		UserProfilePtr->OpposingGripOff ? 0 : 1;
	VRManualAttacks =				UserProfilePtr->ManualAttacksOff ? 0 : 1;
	VRLeftHanded =					UserProfilePtr->LeftHanded ? 1 : 0;
	AlienClimbHoldToClimb =			UserProfilePtr->AlienClimbHoldToClimb ? 1 : 0;
	LeftStickDeadzone =			UserProfilePtr->LeftStickDeadzonePlus1
					? UserProfilePtr->LeftStickDeadzonePlus1 - 1 : 2;
	RightStickDeadzone =			UserProfilePtr->RightStickDeadzonePlus1
					? UserProfilePtr->RightStickDeadzonePlus1 - 1 : 2;
	/* Unset Y inherits the stick's X: before the split one value covered both axes. */
	LeftStickDeadzoneY =			UserProfilePtr->LeftStickDeadzoneYPlus1
					? UserProfilePtr->LeftStickDeadzoneYPlus1 - 1 : LeftStickDeadzone;
	RightStickDeadzoneY =			UserProfilePtr->RightStickDeadzoneYPlus1
					? UserProfilePtr->RightStickDeadzoneYPlus1 - 1 : RightStickDeadzone;
	VRWorldScaleIndex =			UserProfilePtr->VRWorldScaleIndexPlus1
					? UserProfilePtr->VRWorldScaleIndexPlus1 - 1
					: VR_WORLD_SCALE_DEFAULT_INDEX;
	if (VRWorldScaleIndex < 0 || VRWorldScaleIndex > VR_WORLD_SCALE_MAX_INDEX)
		VRWorldScaleIndex = VR_WORLD_SCALE_DEFAULT_INDEX;
	VREyeSeparationIndex =		UserProfilePtr->VREyeSeparationIndexPlus1
					? UserProfilePtr->VREyeSeparationIndexPlus1 - 1 : VR_EYE_SEP_DEFAULT_INDEX;
	if (VREyeSeparationIndex > VR_EYE_SEP_MAX_INDEX) VREyeSeparationIndex = VR_EYE_SEP_DEFAULT_INDEX;   /* untrusted blob */
	/* The menu row is hidden, so a saved value could never be changed back: hold 100%
	   while it stays hidden. Remove this line along with un-hiding the row. */
	VREyeSeparationIndex = VR_EYE_SEP_DEFAULT_INDEX;
	VRSittingMode =			UserProfilePtr->SittingMode ? 1 : 0;
	{
		/* Two signed nibbles, 0 = centred; out of range -> centred (untrusted blob). */
		int ox = UserProfilePtr->HUDOffsetXY & 0x0f;
		int oy = (UserProfilePtr->HUDOffsetXY >> 4) & 0x0f;
		if (ox >= 8) ox -= 16;
		if (oy >= 8) oy -= 16;
		if (ox < -VR_HUD_OFFSET_CENTRE || ox > VR_HUD_OFFSET_MAX - VR_HUD_OFFSET_CENTRE) ox = 0;
		if (oy < -VR_HUD_OFFSET_CENTRE || oy > VR_HUD_OFFSET_MAX - VR_HUD_OFFSET_CENTRE) oy = 0;
		VRHudOffsetX = VR_HUD_OFFSET_CENTRE + ox;
		VRHudOffsetY = VR_HUD_OFFSET_CENTRE + oy;
	}
	VRHudHideTracker =		(UserProfilePtr->VRHudHideBits & 1) ? 1 : 0;
	VRHudHideHealth =		(UserProfilePtr->VRHudHideBits & 2) ? 1 : 0;
	VRHudHideAmmo =			(UserProfilePtr->VRHudHideBits & 4) ? 1 : 0;
	VRHudSilenceTracker =	(UserProfilePtr->VRHudHideBits & 8) ? 1 : 0;
	{
		/* Stored as source+1; 0 means the profile predates the bindings, so that
		   action keeps its default rather than becoming unbound. */
		/* Load, then VALIDATE - a stored set is only used if the whole species'
		   row is sane. The binding block's layout has already changed shape more
		   than once (a flat [16] became [3][12], neighbouring fields came and
		   went), and a profile written by an older build decodes those bytes as
		   something else entirely: an action can come back bound to a control that
		   is held most of the time, which reads in-game as a button firing itself.
		   Rejecting the row wholesale and keeping the defaults is recoverable;
		   half-applying a garbled set is not. */
		int sp, i;
		for (sp = 0; sp < VR_SPECIES_COUNT; sp++)
		{
			int candidate[VR_ACT_COUNT];
			int ok = 1;

			for (i = 0; i < VR_ACT_COUNT; i++)
			{
				int stored = (i < 12) ? UserProfilePtr->VRBindingPlus1[sp][i]
				           : (i == VR_ACT_CLIMB) ? UserProfilePtr->VRClimbBindingPlus1[sp] : 0;
				/* 0 = never written; keep this action's default. */
				candidate[i] = stored ? stored - 1 : VRBinding[sp][i];
				/* ...except Climb, which before it existed WAS the Jump control. Taking
				   the fixed default (B) instead would change behaviour for anyone who
				   moved Jump, and could collide with whatever they put on B - which
				   fails the duplicate check below and resets their whole layout.
				   Jump (index 2) is already decoded by the time Climb (12) is. */
				if (i == VR_ACT_CLIMB && !stored && sp == I_Alien)
					candidate[i] = candidate[VR_ACT_JUMP];
				/* A source, optionally flagged Hold (VR_BIND_HOLD) where it can apply. */
				if (!VR_BINDING_VALID(candidate[i])) ok = 0;
			}
			/* No control may drive two actions - Unbound excepted. */
			for (i = 0; ok && i < VR_ACT_COUNT; i++)
			{
				int j;
				if (candidate[i] == VR_SRC_NONE) continue;
				for (j = i + 1; j < VR_ACT_COUNT; j++)
					if (candidate[j] == candidate[i] && !VR_ACTIONS_MAY_SHARE(i, j)) { ok = 0; break; }
			}

			if (ok)
				for (i = 0; i < VR_ACT_COUNT; i++) VRBinding[sp][i] = candidate[i];
			else
				SDL_Log("PROFILE: controller bindings for species %d were not usable "
				        "(older or corrupt profile) - defaults kept", sp);
		}
		/* AlienClimbHoldToClimb is read above, so the hold-mode rule can apply now. */
		VR_ClimbBindingDropHold();
		/* Likewise OpposingGripHoldsWeapon: with it on, Left Grip is the weapon grip. */
		VR_DropLeftGripBindings();
	}
	/* Game controller. Same all-or-nothing validation as the VR bindings above: an
	   out-of-range or duplicated set is rejected wholesale rather than half-applied,
	   because a partly-garbled map is worse than the defaults. */
	PadVertSensitivity  = UserProfilePtr->PadVertSensitivityPlus1
	                    ? UserProfilePtr->PadVertSensitivityPlus1 - 1 : PAD_VERT_SENSITIVITY_DEFAULT;
	PadHorizSensitivity = UserProfilePtr->PadHorizSensitivityPlus1
	                    ? UserProfilePtr->PadHorizSensitivityPlus1 - 1 : PAD_HORIZ_SENSITIVITY_DEFAULT;
	PadInvertVertical   = UserProfilePtr->PadInvertVerticalPlus1
	                    ? UserProfilePtr->PadInvertVerticalPlus1 - 1 : PAD_INVERT_VERTICAL_DEFAULT;
	if (PadVertSensitivity  < 0 || PadVertSensitivity  > 20) PadVertSensitivity  = 10;
	if (PadHorizSensitivity < 0 || PadHorizSensitivity > 20) PadHorizSensitivity = 10;
	if (PadInvertVertical   < 0 || PadInvertVertical   > 1)  PadInvertVertical   = 0;
	for (int psp = 0; psp < PAD_SPECIES_COUNT; psp++)
	{
		int candidate[PAD_ACT_COUNT];
		int ok = 1, i;

		for (i = 0; i < PAD_ACT_COUNT; i++)
		{
			int stored = (i < 16) ? UserProfilePtr->PadBindingPlus1[psp][i] : 0;
			candidate[i] = stored ? stored - 1 : PadBinding[psp][i];
			/* A source, optionally flagged Hold (PAD_BIND_HOLD) - never on Unbound. */
			if (candidate[i] < 0
			    || (candidate[i] & ~(PAD_BIND_HOLD | 0x3F)) != 0
			    || PAD_BIND_SRC(candidate[i]) >= PAD_SRC_COUNT
			    || (PAD_BIND_IS_HOLD(candidate[i]) && !PAD_SOURCE_CAN_HOLD(PAD_BIND_SRC(candidate[i]))))
				ok = 0;
		}
		/* Duplicates are UNBOUND rather than rejected, which is the difference from the
		   VR set above.
		   The menu no longer creates them - Pad_CycleBinding skips a source already in
		   use, exactly as the VR side does - so a clash in a file comes from a profile
		   written before that existed. Rejecting the whole set, as the VR path does,
		   would throw away the player's entire map over one bad row; leaving it alone
		   would let one button keep firing two actions. Clearing the later row is the
		   middle course: everything else survives, the clash is gone, and the cleared
		   row shows as Unbound so it is visible rather than silent.

		   FIRST occurrence wins, and the action order is not arbitrary - fire, jump and
		   crouch come before the situational abilities, so a clash is resolved in favour
		   of the more fundamental control. Unbound is exempt: any number of actions may
		   sit on nothing. */
		if (ok)
		{
			for (i = 0; i < PAD_ACT_COUNT; i++)
			{
				int j;
				/* Start and Back are reserved by the frontend and no longer offered,
				   so a binding on one can only come from an older profile. Start in
				   particular would fire its action every time the in-game menu was
				   opened. */
				if (candidate[i] != PAD_SRC_NONE
				    && !PAD_SOURCE_BINDABLE(PAD_BIND_SRC(candidate[i])))
				{
					SDL_Log("PROFILE: species %d action %d was bound to a reserved "
					        "control (older profile) - unbound", psp, i);
					candidate[i] = PAD_SRC_NONE;
				}
				if (candidate[i] == PAD_SRC_NONE) continue;
				for (j = 0; j < i; j++)
				{
					if (candidate[j] == candidate[i])
					{
						SDL_Log("PROFILE: species %d actions %d and %d shared one "
						        "control (older profile) - action %d unbound",
						        psp, j, i, i);
						candidate[i] = PAD_SRC_NONE;
						break;
					}
				}
			}
			for (i = 0; i < PAD_ACT_COUNT; i++) PadBinding[psp][i] = candidate[i];
		}
		else
			SDL_Log("PROFILE: controller button bindings for species %d were not usable "
			        "(older or corrupt profile) - defaults kept", psp);
	}
	VRVignetteStrength =			UserProfilePtr->VRVignetteStrength;
	GiveAllWeaponsCheatEnabled =		UserProfilePtr->GiveAllWeaponsCheat;
	GodModeCheatEnabled =			UserProfilePtr->GodModeCheat;
	/* The Disable Jetpack row was removed from Extra Cheats, so a profile that saved it
	   on must not strand the player without a jetpack and no way to turn it back. */
	DisableJetpackCheatEnabled =	0;
	/* Stored as (10 - speed) so a fresh/old profile (0) loads as full speed (10). */
	EnemySpeedAlien =			10 - UserProfilePtr->EnemySpeedAlien;
	EnemySpeedMarine =			10 - UserProfilePtr->EnemySpeedMarine;
	EnemySpeedPredator =			10 - UserProfilePtr->EnemySpeedPredator;
	HUDInsetLevel =				UserProfilePtr->HUDInsetLevel;
	if (HUDInsetLevel > 4) HUDInsetLevel = 0;   /* untrusted blob: out of range -> default */
	SwapJoysticksEnabled =			UserProfilePtr->SwapJoysticksEnabled;
   	strncpy(MP_PlayerName,UserProfilePtr->MultiplayerCallsign,15);

	SetDetailLevelsFromMenu();
}

extern void SaveSettingsToUserProfile(AVP_USER_PROFILE *profilePtr)
{
	profilePtr->GammaSetting = RequestedGammaSetting;

	profilePtr->MarineInputPrimaryConfig =		MarineInputPrimaryConfig;
	profilePtr->MarineInputSecondaryConfig =	MarineInputSecondaryConfig;
	profilePtr->PredatorInputPrimaryConfig =	PredatorInputPrimaryConfig;
	profilePtr->PredatorInputSecondaryConfig =	PredatorInputSecondaryConfig;
	profilePtr->AlienInputPrimaryConfig =		AlienInputPrimaryConfig;
	profilePtr->AlienInputSecondaryConfig =		AlienInputSecondaryConfig;
	profilePtr->ControlMethods =				ControlMethods;
	profilePtr->JoystickControlMethods =		JoystickControlMethods;
	profilePtr->DetailLevelSettings =			MenuDetailLevelOptions;
	profilePtr->SmackerSoundVolume =			SmackerSoundVolume;	
	profilePtr->EffectsSoundVolume =			EffectsSoundVolume;
	profilePtr->CDPlayerVolume = 				CDPlayerVolume;
	profilePtr->MoviesAreActive =				MoviesAreActive;
	profilePtr->IntroOutroMoviesAreActive =		IntroOutroMoviesAreActive;
	profilePtr->MenuBackgroundVideoDisabled =	(unsigned char)(MenuBackgroundVideoEnabled ? 0 : 1);
	profilePtr->AutoWeaponChangeDisabled =	!AutoWeaponChangeOn;
	profilePtr->ShowCrosshairDisabled =	!ShowCrosshair;
	profilePtr->EnlargeMessagesText =	(unsigned char)EnlargeMessagesText;
	profilePtr->MessageTimeoutIndex =	(unsigned char)MessageTimeoutIndex;
	profilePtr->EnvironmentalReverbIndex =	(unsigned char)EnvironmentalReverbIndex;
	profilePtr->ShowFrameRateDisabled =	!ShowFrameRate;
	/* Only the rate is stored. The legacy 2-bit index field is left at 0 — see
	   the note in GetSettingsFromUserProfile. */
	profilePtr->VRRefreshRateIndex =	0;
	profilePtr->VRRefreshRateHz =	(unsigned char)(VRRefreshRateHz > 255 ? 255 : VRRefreshRateHz);
	profilePtr->MSAASampleIndex =		MSAASampleIndex;
	profilePtr->AnisotropicFilterIndex =	AnisotropicFilterIndex;
	profilePtr->TextureFilterIndex =	TextureFilterIndex;
	profilePtr->NPOTMipmapsEnabled =	NPOTMipmapsEnabled;
	profilePtr->DesktopMirrorIndex =	DesktopMirrorIndex;
	profilePtr->VRTurnMode =		VRTurnMode;
	profilePtr->VRSnapAngleIndex =		VRSnapAngleIndex;
	profilePtr->VRSmoothTurnSpeed =		VRSmoothTurnSpeed;
	profilePtr->ReservedWasVRSmoothDeadzone = 0;
	profilePtr->VRVignetteOn =		VRVignetteOn;
	profilePtr->VRClimbVignetteDisabled =	!VRClimbVignetteOn;
	profilePtr->VRClimbVignetteStrengthPlus1 = (unsigned char)(VRClimbVignetteStrength + 1);
	profilePtr->MarineLeftArmHidden =	!MarineLeftArmVisible;
	profilePtr->AutoTwoHandedDisabled =	(unsigned char)(AutoTwoHandedWeapons ? 0 : 1);
	profilePtr->ReservedWasTwoHandProximityOff = 0;
	profilePtr->OpposingGripOff =		(unsigned char)(OpposingGripHoldsWeapon ? 0 : 1);
	profilePtr->ManualAttacksOff =		(unsigned char)(VRManualAttacks ? 0 : 1);
	profilePtr->LeftHanded =		(unsigned char)(VRLeftHanded ? 1 : 0);
	profilePtr->AlienClimbHoldToClimb =	(unsigned char)(AlienClimbHoldToClimb ? 1 : 0);
	profilePtr->LeftStickDeadzonePlus1 =	(unsigned char)(LeftStickDeadzone + 1);
	profilePtr->RightStickDeadzonePlus1 =	(unsigned char)(RightStickDeadzone + 1);
	profilePtr->LeftStickDeadzoneYPlus1 =	(unsigned char)(LeftStickDeadzoneY + 1);
	profilePtr->RightStickDeadzoneYPlus1 =	(unsigned char)(RightStickDeadzoneY + 1);
	profilePtr->VRWorldScaleIndexPlus1 =	(unsigned char)(VRWorldScaleIndex + 1);
	profilePtr->VREyeSeparationIndexPlus1 =	(unsigned char)(VREyeSeparationIndex + 1);
	profilePtr->SittingMode =		(unsigned char)(VRSittingMode ? 1 : 0);
	profilePtr->HUDOffsetXY =		(unsigned char)(((VRHudOffsetX - VR_HUD_OFFSET_CENTRE) & 0x0f)
	                                              | (((VRHudOffsetY - VR_HUD_OFFSET_CENTRE) & 0x0f) << 4));
	profilePtr->VRHudHideBits =		(unsigned char)((VRHudHideTracker ? 1 : 0)
	                                              | (VRHudHideHealth  ? 2 : 0)
	                                              | (VRHudHideAmmo    ? 4 : 0)
	                                              | (VRHudSilenceTracker ? 8 : 0));
	{
		int sp, i;
		for (sp = 0; sp < VR_SPECIES_COUNT; sp++)
			for (i = 0; i < VR_ACT_COUNT && i < 12; i++)
				profilePtr->VRBindingPlus1[sp][i] = (unsigned char)(VRBinding[sp][i] + 1);
		for (sp = 0; sp < VR_SPECIES_COUNT; sp++)
			profilePtr->VRClimbBindingPlus1[sp] = (unsigned char)(VRBinding[sp][VR_ACT_CLIMB] + 1);
	}
	profilePtr->PadVertSensitivityPlus1 =	(unsigned char)(PadVertSensitivity + 1);
	profilePtr->PadHorizSensitivityPlus1 =	(unsigned char)(PadHorizSensitivity + 1);
	profilePtr->PadInvertVerticalPlus1 =	(unsigned char)(PadInvertVertical + 1);
	{
		int sp, i;
		for (sp = 0; sp < PAD_SPECIES_COUNT; sp++)
			for (i = 0; i < PAD_ACT_COUNT && i < 16; i++)
				profilePtr->PadBindingPlus1[sp][i] = (unsigned char)(PadBinding[sp][i] + 1);
	}
	profilePtr->VRVignetteStrength =	VRVignetteStrength;
	profilePtr->GiveAllWeaponsCheat =	GiveAllWeaponsCheatEnabled;
	profilePtr->GodModeCheat =		GodModeCheatEnabled;
	profilePtr->DisableJetpackCheat =	(unsigned char)(DisableJetpackCheatEnabled ? 1 : 0);
	/* Stored as (10 - speed) so full speed (10) writes 0, matching a fresh profile. */
	profilePtr->EnemySpeedAlien =		10 - EnemySpeedAlien;
	profilePtr->EnemySpeedMarine =		10 - EnemySpeedMarine;
	profilePtr->EnemySpeedPredator =	10 - EnemySpeedPredator;
	profilePtr->HUDInsetLevel =		HUDInsetLevel;
	profilePtr->ReservedWasManualReloadEnabled = 0;
	profilePtr->SwapJoysticksEnabled =	SwapJoysticksEnabled;
   	strncpy(profilePtr->MultiplayerCallsign,MP_PlayerName,15);
}

extern void FixCheatModesInUserProfile(AVP_USER_PROFILE *profilePtr)
{
	int a;

	for (a=0; a<MAX_NUMBER_OF_CHEATMODES; a++) {
		if (profilePtr->CheatMode[a]==2) {
			profilePtr->CheatMode[a]=1;
		}
	}

}

}; // extern "C"
