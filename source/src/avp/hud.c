/*KJL****************************************************************************************
*                                         	hud.c                                           *
****************************************************************************************KJL*/


/*
	functions for drawing the HUD, processing sounds and
	Marine Hud contains the information for drawing stuff to the
	HUD. MarineWeaponHud contains he various information needed
	to copy Weapon data into the HUD
*/
#include <SDL3/SDL.h>   /* SDL_Log for the level-exit trace below */

#include "3dc.h"
#include "module.h"
#include "inline.h"


#include "stratdef.h"
#include "gamedef.h"
#include "bh_types.h"
#include "comp_shp.h"
#include "huddefs.h"
#include "dynblock.h"
#include "weapons.h"

#include "psnd.h"
#include "psndplat.h"
#include "dynamics.h"

#include "particle.h"
#include "gadget.h"
#include "lighting.h"
#include "d3d_hud.h"
#include "frustum.h"
#include "pldghost.h"

#include "d3d_render.h"
#include "kshape.h"
#include "opengl.h"
#include "bh_ais.h"
#include "bh_alien.h"

#define UseLocalAssert Yes
#include "ourasert.h"

#include "vision.h"
#include "bonusabilities.h"
#include "avp_menus.h"
#include "showcmds.h"
#include "game_statistics.h"
#include "pldnet.h"

extern int vr_eye_index; /* defined in avpview.c; 0=first eye, 1=second */
#include "avp_userprofile.h"
#include "hud.h"
#include "chnkload.h"

extern int ScanDrawMode;

#define DO_PREDATOR_OVERLAY No
#define DO_ALIEN_OVERLAY No

#define DRAW_HUD Yes
/*KJL****************************************************************************************
*  										G L O B A L S 	            					    *
****************************************************************************************KJL*/


extern DISPLAYBLOCK* Player;

extern int NumActiveBlocks;
extern DISPLAYBLOCK *ActiveBlockList[];
extern int NumOnScreenBlocks;
extern DISPLAYBLOCK *OnScreenBlockList[];
extern int NumActiveStBlocks;
extern STRATEGYBLOCK *ActiveStBlockList[maxstblocks];

extern SCREENDESCRIPTORBLOCK ScreenDescriptorBlock;
extern int NormalFrameTime;

extern VIEWDESCRIPTORBLOCK *Global_VDB_Ptr;
extern signed int RequestFadeToBlackLevel;
extern ACTIVESOUNDSAMPLE ActiveSounds[];

extern int SmartTargetSightX, SmartTargetSightY;
/* main.c / avpview.c; declared here because the flat Linux build saw only an implicit
   declaration at its first use below (a warning on GCC, an error on clang). */
extern int VR_IsIn3DMode(void);
extern char CurrentlySmartTargetingObject;
extern DISPLAYBLOCK *SmartTarget_Object;
extern DISPLAYBLOCK *Old_SmartTarget_Object;

/* In 16.16 for smoothness. On-screen coords for the smart targeting system's sight */

int GunMuzzleSightX, GunMuzzleSightY;
/* In 16.16 for smoothness. On-screen coords indicating to where the gun's muzzle is pointing */

int ShowCrosshair = 1; /* 1 = draw crosshair, 0 = hide; toggled from AV options menu */
int EnlargeMessagesText = 0; /* drop-down message box size: 0=normal, 1=1.25x, 2=1.5x, 3=1.75x, 4=2.0x (trepgadg.cpp); AV options menu */
int MessageTimeoutIndex = 0; /* drop-down message box timeout: 0=5s, 1=10s, 2=20s (trepgadg.cpp); AV options menu */
int ShowFrameRate = 0; /* 1 = draw FPS counter, 0 = hide; toggled from AV options menu */

/* In-game FPS counter for the FLAT render path, drawn top-left to match the
   frontend's ShowMenuFrameRate (avp_menus.c) — same figure, same corner, same
   format, so the reading does not change when you leave the menus.

   The VR eye pass draws its own counter inside AvpShowViewsVR, which is why
   "Show FPS" appeared to work in menus but never in gameplay: nothing on the
   flat path ever drew one. main.c calls this alongside MaintainHUD, in the
   branch the VR 3D pass deliberately skips, so the two cannot double up. */
void ShowGameFrameRate(void)
{
	extern int GetSmoothedFrameRate(void);
	extern float VR_GetTargetHz(void);
	extern float Platform_GetDisplayRefreshHz(void);
	char buffer[24];
	int fps;
	float target_hz;

	if (!ShowFrameRate) return;

	fps = GetSmoothedFrameRate();
	/* Headset rate when a session is presenting, otherwise the monitor's. */
	target_hz = VR_GetTargetHz();
	if (target_hz <= 0.0f) target_hz = Platform_GetDisplayRefreshHz();

	if (target_hz > 0.0f)
		SDL_snprintf(buffer, sizeof(buffer), "%d fps/%.0f Hz", fps, target_hz);
	else
		SDL_snprintf(buffer, sizeof(buffer), "%d fps", fps);

	RenderString(buffer, 20, 20, 0xFFFFFFFF);
}

/* motion tracker info */
static int MTScanLineSize=MOTIONTRACKER_SMALLESTSCANLINESIZE;
static int PreviousMTScanLineSize=MOTIONTRACKER_SMALLESTSCANLINESIZE;
static int MTDelayBetweenScans=0;
static BLIP_TYPE MotionTrackerBlips[MOTIONTRACKER_MAXBLIPS];
static int NoOfMTBlips=0;
static int MTSoundHandle=SOUND_NOACTIVEINDEX;
int predHUDSoundHandle=SOUND_NOACTIVEINDEX;

static int HUD_PrimaryRounds;
static int HUD_SecondaryRounds;
/* numerics buffer - the marine has more digits on his HUD than the other species */
char ValueOfHUDDigit[MAX_NO_OF_MARINE_HUD_DIGITS];


#define PREDATOR_LOCK_ON_TIME (ONE_FIXED*5/3)
#define PREDATOR_LOCK_ON_SPEED (3)
static int PredSight_LockOnTime;
static int PredSight_Angle;

int AlienTeethOffset;
int AlienTongueOffset;

int DrawCompanyLogos;
int LogosAlphaLevel;
int PlayerDamagedOverlayIntensity;

int FadingGameInAfterLoading;

int MotionTrackerSpeed = ONE_FIXED;
int MotionTrackerVolume = ONE_FIXED;
#define MOTIONTRACKERVOLUME (MUL_FIXED(VOLUME_MAX,MotionTrackerVolume))

int CameraZoomLevel;
extern float CameraZoomScale;
static int DrawScanlineOverlay;
static float ScanlineLevel;


/*KJL****************************************************************************************
*                                    P R O T O T Y P E S	                                *
****************************************************************************************KJL*/
//extern void SmartTarget(int speed);
extern void SmartTarget(int speed,int projectile_speed);

extern void PlatformSpecificKillMarineHUD(void);
extern void PlatformSpecificKillAlienHUD(void);
extern void PlatformSpecificKillPredatorHUD(void);
extern void DrawScanlinesOverlay(float level);
extern void RenderThisDisplayblock(DISPLAYBLOCK *dbPtr);
void DisplayPredatorHealthAndEnergy(void);

void InitHUD();
static void InitMarineHUD();
static void InitAlienHUD();
//static void CalcCoordsAndBLTWeapon(WEAPON_DATA* wptr);


static void DisplayHealthAndArmour(void);
static void DisplayMarinesAmmo(void);


static void DoMotionTracker(void);
static int DoMotionTrackerBlips(void);

static void HandleMarineWeapon(void);
static void AimGunSight(int aimingSpeed, TEMPLATE_WEAPON_DATA *twPtr);
static void DrawMarineSights(void);
static void DrawPredatorSights(void);
void DrawWristDisplay(void);
static void DrawAlienTeeth(void);

void CentreGunSight(void);


static void InitPredatorHUD();
//static int FindPredatorThreats(void);
#if DO_PREDATOR_OVERLAY
static void UpdatePredatorStatusValues(void);
#endif
static void HandlePredatorWeapon(void);

static void HandleAlienWeapon(void);
#if DO_ALIEN_OVERLAY
static void UpdateAlienStatusValues(void);
#endif

int Fast2dMagnitude(int dx, int dy);


/*KJL****************************************************************************************
*                                     F U N C T I O N S	                                    *
****************************************************************************************KJL*/
void InitHUD(void)						 
{
	switch(AvP.PlayerType)
	{
		case I_Marine:
  	 		InitMarineHUD();
			break;
       	case I_Predator:
			InitPredatorHUD();
			break;
		case I_Alien:
			InitAlienHUD();
			break;

		default:
			LOCALASSERT(1==0);
			break;
	}
	
	// This should be set elsewhere as well, but just to be sure!!
	RequestFadeToBlackLevel = 0;
}

void KillHUD(void)
{
	switch(AvP.PlayerType)
	{
		case I_Marine:
			PlatformSpecificKillMarineHUD();
			break;
       	case I_Predator:
			PlatformSpecificKillPredatorHUD();
			break;
		case I_Alien:
			PlatformSpecificKillAlienHUD();
			break;

		default:
			LOCALASSERT(1==0);
			break;
	}
}
void InitMarineHUD(void)
{
	/*KJL****************************************************************************************
	* Okay. From now on everyone will call the fn below which loads and initialises ALL the gfx *
	* required for a marine, eg. weapons, motion tracker stuff, gun sights, et al.              *
	****************************************************************************************KJL*/
	PlatformSpecificInitMarineHUD();
	
	SmartTarget_Object=NULL;
	Old_SmartTarget_Object=NULL;

	{
		int i;
		for (i=0; i<sizeof(ValueOfHUDDigit)/sizeof(ValueOfHUDDigit[0]); i++)
			ValueOfHUDDigit[i]=0;
	}
	
	/* Start the gun sight at the centre of the screen */
	/* SmartTargetSight in 16.16 coords, hence the shift up by 15 */
	SmartTargetSightX = (ScreenDescriptorBlock.SDB_Width<<15);
	SmartTargetSightY = (ScreenDescriptorBlock.SDB_Height<<15);

	GunMuzzleSightX = (ScreenDescriptorBlock.SDB_Width<<15);
	GunMuzzleSightY = (ScreenDescriptorBlock.SDB_Height<<15);

	HUD_PrimaryRounds = 0;
	HUD_SecondaryRounds = 0;
	
}


static void InitAlienHUD(void)
{
	PlatformSpecificInitAlienHUD();
	AlienTeethOffset = 0;
	AlienTongueOffset = 0;

	SmartTarget_Object=NULL;
	Old_SmartTarget_Object=NULL;

}

void ReInitHUD(void)
{
	/* KJL 14:21:33 17/11/98 - Alien */
	AlienTeethOffset = 0;
	AlienTongueOffset = 0;


	/* KJL 14:21:48 17/11/98 - Marine */
	/* Start the gun sight at the centre of the screen */
	/* SmartTargetSight in 16.16 coords, hence the shift up by 15 */
	SmartTargetSightX = (ScreenDescriptorBlock.SDB_Width<<15);
	SmartTargetSightY = (ScreenDescriptorBlock.SDB_Height<<15);

	GunMuzzleSightX = (ScreenDescriptorBlock.SDB_Width<<15);
	GunMuzzleSightY = (ScreenDescriptorBlock.SDB_Height<<15);

	HUD_PrimaryRounds = 0;
	HUD_SecondaryRounds = 0;
	
	/* KJL 14:21:54 17/11/98 - Predator */
	InitialiseGrapplingHook();
}

/* KJL 16:27:39 09/20/96 - routine which handles all HUD activity */
void MaintainHUD(void)
{
	PLAYER_STATUS *playerStatusPtr= (PLAYER_STATUS *) (Player->ObStrategyBlock->SBdataptr);
	GLOBALASSERT(playerStatusPtr);

	/* HUD scale, recomputed here per frame rather than latched at HUD init.
	 *
	 * It used to be assigned in exactly ONE place - D3D_InitialiseMarineHUD (d3d_hud.cpp)
	 * - and PlatformSpecificInitAlienHUD (ddplat.cpp) only calls that in its MULTIPLAYER
	 * branch. So a single-player Alien game ran the whole level with HUDScaleFactor at
	 * ZERO, collapsing every element sized by MUL_FIXED(x, HUDScaleFactor). Measured on
	 * Quest: "HUDScale=0" for an entire Alien session.
	 *
	 * Computing it here rather than patching the init call is the fix that matches the
	 * rest of the HUD: the OTHER TWO scale sites - MotionTrackerScale (game.c) and
	 * DisplayPredatorHealthAndEnergy (hud.c) - already derive SDB_Height/540 inline every
	 * frame. This one being cached at init was the odd one out, so all three now agree by
	 * construction (see "There are THREE HUD scale sites" in CLAUDE.md), and a resolution
	 * change no longer leaves it stale.
	 *
	 * The SDB is correct at this point on every target: in VR the eye pass has already
	 * swapped in the HUD's virtual block (640x680) and does not restore it until after
	 * MaintainHUD returns, and on flat it is simply the screen. */
	{
		extern int HUDScaleFactor;
		HUDScaleFactor = DIV_FIXED(ScreenDescriptorBlock.SDB_Height,540);
	}

//	RenderSmokeTest();
	PlatformSpecificEnteringHUD();
	
	if (ScanDrawMode != ScanDrawDirectDraw)
	{
#ifdef AVP_XR
		/* In VR 3D mode, HandleParticleSystem is called per-eye inside
		   AvpShowViewsVR — skip here to avoid a third physics/render pass. */
		if (!VR_IsIn3DMode())
#endif
		HandleParticleSystem();
	}
#ifdef AVP_XR
	/* The cable is WORLD-SPACE geometry (D3D_DrawCable strings it from the hand to the
	 * hook in world coordinates) but it is drawn from MaintainHUD, which runs with the
	 * HUD's own projection state. TWO separate corrections are needed, and they fix two
	 * different symptoms:
	 *
	 * 1. The off-axis frustum shift, cleared by the eye pass for the screen-space HUD.
	 *    Without it the cable is projected about the image centre while the world around
	 *    it is projected about the eye's real optical axis - ~12% of the half-width out,
	 *    in OPPOSITE directions per eye, which reads as double vision.
	 *
	 * 2. The SCREEN DESCRIPTOR BLOCK. By this point the eye pass has swapped in the HUD's
	 *    virtual SDB (640x680, CentreX/Y = 320/340) while VDB_ProjX/Y are still sized for
	 *    the eye FBO - those are not restored until after MaintainHUD returns. The output
	 *    projection is X*ProjX/(Z*SDB_CentreX), so with ProjX at ~821 against a CentreX of
	 *    320 the cable overshoots by (eye_fbo_w/2)/320 - nearly 3x. Dead ahead that is
	 *    invisible, but it multiplies the cable's angle off the view axis, so the rope
	 *    SWINGS across the view as the head turns. Restoring the 3D SDB for this draw
	 *    makes the projection identical to the one the world was drawn with.
	 *
	 * RenderPredatorTargetingSegment hits the same SDB mismatch and cancels it by scaling
	 * its centre offset by SDB_Width/eye_fbo_w (see the note there). That works because it
	 * places a single reticle centre; the cable is 46 world-space points, so putting the
	 * real projection back is both simpler and exact. */
	SCREENDESCRIPTORBLOCK vr_saved_hud_sdb;
	int vr_cable_sdb_swapped = 0;
	if (VR_IsIn3DMode())
	{
		/* Declared locally, as the other user of these in this file does - hud.c has no
		   avpview.h include, and clang rejects the implicit declaration outright. */
		extern int VR_GetEyeFBOWidth(void);
		extern int VR_GetEyeFBOHeight(void);
		int ew = VR_GetEyeFBOWidth();
		int eh = VR_GetEyeFBOHeight();
		if (ew > 0 && eh > 0)
		{
			vr_saved_hud_sdb = ScreenDescriptorBlock;
			ScreenDescriptorBlock.SDB_Width     = ew;
			ScreenDescriptorBlock.SDB_Height    = eh;
			ScreenDescriptorBlock.SDB_CentreX   = ew / 2;
			ScreenDescriptorBlock.SDB_CentreY   = eh / 2;
			ScreenDescriptorBlock.SDB_ClipLeft  = 0;
			ScreenDescriptorBlock.SDB_ClipRight = ew;
			ScreenDescriptorBlock.SDB_ClipUp    = 0;
			ScreenDescriptorBlock.SDB_ClipDown  = eh;
			vr_cable_sdb_swapped = 1;
		}
		OGL_SetClipOffset(vr_eye_clip_off_x, vr_eye_clip_off_y);
	}
#endif
	RenderGrapplingHook();
#ifdef AVP_XR
	if (VR_IsIn3DMode())
	{
		/* Clip offset first: it flushes the batch, and the cable's vertices must be drawn
		 * while the shift is still on. The SDB only affects vertices as they are EMITTED
		 * (opengl.c computes NDC there), so restoring it afterwards is safe either way. */
		OGL_SetClipOffset(0.0f, 0.0f);
		if (vr_cable_sdb_swapped)
			ScreenDescriptorBlock = vr_saved_hud_sdb;
	}
#endif
	
	SecondFlushD3DZBuffer();

	//DrawFontTest();
	if (Observer)
	{
		switch(AvP.PlayerType)
		{
			case I_Marine:
			{
		  		HandleMarineOVision();
				break;
			}
	       	case I_Predator:
			{
  				HandlePredOVision();
				break;
			}
			case I_Alien:
			{
				HandleAlienOVision();
				break;
			}
			default:
				break;
		}
		CheckWireFrameMode(0);
		#if 1||!PREDATOR_DEMO
		GADGET_Render();
		#endif
		return;
	}
	
//	GlobalAmbience=16384;

	/* KJL 18:46:04 03/10/97 - for now I've completely turned off the HUD if you die; this
	can easily be changed */    	
	#if DRAW_HUD
	if (playerStatusPtr->MyFaceHugger!=NULL)
	{
		/* YUCK! */
		extern void PlotFaceHugger(STRATEGYBLOCK *sbPtr);
		PlotFaceHugger(playerStatusPtr->MyFaceHugger);
		
	}
	else if (playerStatusPtr->IsAlive)
	{
		/* switch on player type */
		switch(AvP.PlayerType)
		{
			case I_Marine:
			{
				/* In VR the 3D weapon model is rendered per-eye by KRenderItems;
				   the 2D screen-space overlay from HandleMarineWeapon would double
				   up on the weapon causing distortion, so skip it in VR. */
				if (!VR_IsIn3DMode()) HandleMarineWeapon();
				#ifdef AVP_XR
				else
				{
					/* HandleMarineWeapon is skipped in VR, but it also drove the
					 * smartgun's auto-targeting (SmartTarget). Run it here: eye 0
					 * advances the lock-on once per frame; then project the locked
					 * target's centre-of-mass onto THIS eye so the smart-target box
					 * tracks the enemy per-eye. Same projection fix as the predator
					 * reticle - VDB_ProjX is eye-FBO sized while the HUD SDB centre is
					 * 320, so the off-centre offset is rescaled by SDB_Width/eye_fbo_w. */
					PLAYER_WEAPON_DATA *vrWeaponPtr = &(playerStatusPtr->WeaponSlot[playerStatusPtr->SelectedWeaponSlot]);
					if (TemplateWeapon[vrWeaponPtr->WeaponIDNumber].IsSmartTarget)
					{
						extern void SmartTarget_GetCofM(DISPLAYBLOCK *target, VECTORCH *viewSpaceOutput);
						extern int VR_GetEyeFBOWidth(void);
						extern int VR_GetEyeFBOHeight(void);
						if (vr_eye_index == 0)
							SmartTarget(TemplateWeapon[vrWeaponPtr->WeaponIDNumber].SmartTargetSpeed, 0);
						if (SmartTarget_Object && CurrentlySmartTargetingObject)
						{
							VECTORCH cofm;
							SmartTarget_GetCofM(SmartTarget_Object, &cofm);
							if (cofm.vz > 0)
							{
								/* The box is drawn through the HUD sprite path, which shrinks
								 * by vr_hud_clip_scale (0.5) and shifts by the per-eye
								 * convergence offset - so a raw screen position only reaches
								 * half-way to the enemy. Map the target direction to a HUD
								 * pixel exactly like the crosshair (GunMuzzleSightX/Y) does,
								 * inverting that HUD mapping, so the box lands on the enemy. */
								extern float vr_hud_clip_scale, vr_hud_offset_x, vr_hud_offset_y;
								int ew = VR_GetEyeFBOWidth();
								int eh = VR_GetEyeFBOHeight();
								int cx = ScreenDescriptorBlock.SDB_CentreX;
								int cy = ScreenDescriptorBlock.SDB_CentreY;
								if (ew > 0 && eh > 0 && vr_hud_clip_scale != 0.0f)
								{
									float clipx =  (float)cofm.vx / (float)cofm.vz * (float)Global_VDB_Ptr->VDB_ProjX / (ew * 0.5f);
									float clipy = -(float)cofm.vy / (float)cofm.vz * (float)Global_VDB_Ptr->VDB_ProjY / (eh * 0.5f);
									int hud_x = cx + (int)((float)cx * (clipx - vr_hud_offset_x) / vr_hud_clip_scale);
									int hud_y = cy - (int)((float)cy * (clipy - vr_hud_offset_y) / vr_hud_clip_scale);
									SmartTargetSightX = hud_x << 16;
									SmartTargetSightY = hud_y << 16;
								}
							}
						}
					}
				}
				#endif

	  	 	 	if (CurrentVisionMode==VISION_MODE_NORMAL) DoMotionTracker();

				CheckWireFrameMode(0);
				//flash health if invulnerable
				if((playerStatusPtr->invulnerabilityTimer/12000 %2)==0 && !VR_HudElementHidden(VRHudHideHealth))
				{
					DisplayHealthAndArmour();
				}
				/* Still CALLED when hidden: it also steps the HUD_PrimaryRounds count-up,
				   which would otherwise jump when the ammo is switched back on. */
				DisplayMarinesAmmo();
		  		if (ShowCrosshair) DrawMarineSights();
				
				/* Paranoia check. */
		  		if(predHUDSoundHandle != SOUND_NOACTIVEINDEX) {
		       		Sound_Stop(predHUDSoundHandle);
				}
				break;
			}
	       	case I_Predator:
			{
				if (!VR_IsIn3DMode()) HandlePredatorWeapon();
				CheckWireFrameMode(0);
				//DrawPredatorEnergyBar();						
	  			//DisplayHealthAndArmour();
#ifdef AVP_XR
				/* The wrist amulet's charge bar is WORLD-SPACE 3D drawn during the HUD
				 * phase, so it needs the same two corrections the grappling cable does
				 * (see the note at RenderGrapplingHook above) - it had neither, which is
				 * why it sat off the amulet in VR.
				 *
				 * 1. The per-eye CLIP OFFSET. The HUD phase runs with the shift cleared
				 *    because the HUD is screen-space, but this quad is real geometry: drawn
				 *    about the image centre while the arm it belongs to was drawn about the
				 *    eye's optical axis, it lands ~12% of the half-width out, in OPPOSITE
				 *    directions per eye.
				 * 2. The SDB. By now the eye pass has swapped in the HUD's virtual
				 *    640x680 block while VDB_ProjX/Y are still sized for the eye FBO, and
				 *    the output projection is X*ProjX/(Z*SDB_CentreX) - so an off-axis
				 *    point overshoots by nearly 3x and swings as the head turns.
				 *
				 * RenderPredatorTargetingSegment cancels the SDB mismatch by scaling its
				 * centre offset instead; that works for one reticle centre, but this is a
				 * quad on a tracked limb, so restoring the real projection is exact. */
				SCREENDESCRIPTORBLOCK vr_saved_wrist_sdb;
				int vr_wrist_sdb_swapped = 0;
				if (VR_IsIn3DMode())
				{
					/* Declared locally, as the file's other users of these do - hud.c has
					   no avpview.h include and clang rejects the implicit declaration. */
					extern int VR_GetEyeFBOWidth(void);
					extern int VR_GetEyeFBOHeight(void);
					int ew = VR_GetEyeFBOWidth();
					int eh = VR_GetEyeFBOHeight();
					if (ew > 0 && eh > 0)
					{
						vr_saved_wrist_sdb = ScreenDescriptorBlock;
						ScreenDescriptorBlock.SDB_Width     = ew;
						ScreenDescriptorBlock.SDB_Height    = eh;
						ScreenDescriptorBlock.SDB_CentreX   = ew / 2;
						ScreenDescriptorBlock.SDB_CentreY   = eh / 2;
						ScreenDescriptorBlock.SDB_ClipLeft  = 0;
						ScreenDescriptorBlock.SDB_ClipRight = ew;
						ScreenDescriptorBlock.SDB_ClipUp    = 0;
						ScreenDescriptorBlock.SDB_ClipDown  = eh;
						vr_wrist_sdb_swapped = 1;
					}
					OGL_SetClipOffset(vr_eye_clip_off_x, vr_eye_clip_off_y);
				}
#endif
			   	DrawWristDisplay();
#ifdef AVP_XR
				if (VR_IsIn3DMode())
				{
					/* Clip offset first: it flushes the batch, so the bar's vertices are
					 * drawn while the shift is still on. The SDB only affects vertices as
					 * they are EMITTED, so restoring it after is safe either way. */
					OGL_SetClipOffset(0.0f, 0.0f);
					if (vr_wrist_sdb_swapped)
						ScreenDescriptorBlock = vr_saved_wrist_sdb;
				}
#endif
  				
  				HandlePredOVision();
				if (DrawScanlineOverlay) DrawScanlinesOverlay(ScanlineLevel);

			   	DrawPredatorSights();
				//flash health if invulnerable
				if((playerStatusPtr->invulnerabilityTimer/12000 %2)==0)
				{
	  				DisplayPredatorHealthAndEnergy();   /* VR show/hide is inside */
				}
				
				break;
			}
			case I_Alien:
			{
				DrawAlienTeeth();
				if (AlienTongueOffset)
				{
					RenderInsideAlienTongue(AlienTongueOffset);
					if (!VR_IsIn3DMode() || vr_eye_index == 0) {
						AlienTongueOffset-=NormalFrameTime;
						if (AlienTongueOffset<0)
							AlienTongueOffset = 0;
					}
				}
				/* Drop to the normal lens for the weapon/overlay. WIDE once Hor+
				   outgrows NORMAL's 45 degree half-angle (see prototyp.h). */
				SetFrustrumType(AVP_NORMAL_LENS_NEEDS_WIDE_FRUSTUM(
				                    Global_VDB_Ptr->VDB_ClipRight - Global_VDB_Ptr->VDB_ClipLeft,
				                    Global_VDB_Ptr->VDB_ClipDown  - Global_VDB_Ptr->VDB_ClipUp)
				                ? FRUSTRUM_TYPE_WIDE : FRUSTRUM_TYPE_NORMAL);
				Global_VDB_Ptr->VDB_ProjX = AVP_PROJX_NORMAL(Global_VDB_Ptr->VDB_ClipRight - Global_VDB_Ptr->VDB_ClipLeft, Global_VDB_Ptr->VDB_ClipDown - Global_VDB_Ptr->VDB_ClipUp);
				Global_VDB_Ptr->VDB_ProjY = (Global_VDB_Ptr->VDB_ClipDown - Global_VDB_Ptr->VDB_ClipUp)/2;

				if (!VR_IsIn3DMode()) HandleAlienWeapon();
				HandleAlienOVision();

				SetFrustrumType(FRUSTRUM_TYPE_WIDE);
				Global_VDB_Ptr->VDB_ProjX = AVP_PROJX_WIDE(Global_VDB_Ptr->VDB_ClipRight - Global_VDB_Ptr->VDB_ClipLeft, Global_VDB_Ptr->VDB_ClipDown - Global_VDB_Ptr->VDB_ClipUp);
				Global_VDB_Ptr->VDB_ProjY = (Global_VDB_Ptr->VDB_ClipDown - Global_VDB_Ptr->VDB_ClipUp)/4;
							
				CheckWireFrameMode(0);

				//flash health if invulnerable
				if((playerStatusPtr->invulnerabilityTimer/12000 %2)==0 && !VR_HudElementHidden(VRHudHideHealth))
				{
					DisplayHealthAndArmour();
				}
				/* Paranoia check. */
		  		if(predHUDSoundHandle != SOUND_NOACTIVEINDEX) {
		       		Sound_Stop(predHUDSoundHandle);
				}
				break;
			}
			default:
				LOCALASSERT(1==0);
				break;
		}
	}
	else // player is dead!
	{
		switch(AvP.PlayerType)
		{
			case I_Marine:
			{
				break;
			}
	       	case I_Predator:
			{
  				HandlePredOVision();
				break;
			}
			case I_Alien:
			{
				HandleAlienOVision();
				break;
			}
			default:
				break;
		}
	}

	#endif

	CheckWireFrameMode(0);

	{
		extern int HeadUpDisplayZOffset;
		HeadUpDisplayZOffset = 0;

		#if 1||!PREDATOR_DEMO
		GADGET_Render();
		#endif
		
		switch(AvP.PlayerType)
		{
			case I_Marine:
			{
		  		HandleMarineOVision();
				break;
			}
	       	case I_Predator:
			{
  	//			HandlePredOVision();
				break;
			}
			default:
				break;
		}

	}
	{
		extern int AlienBiteAttackInProgress;
		if (AlienBiteAttackInProgress)
		{
			extern void D3D_FadeDownScreen(int brightness, int colour);
			int b;
			if (CameraZoomScale!=0.25f)
			{
				f2i(b,CameraZoomScale*65536.0f);
				if (b<32768) b=32768;
				D3D_FadeDownScreen(b,0xff0000);
			}
		}
	}
	// burn baby burn?
	if (Player->ObStrategyBlock->SBDamageBlock.IsOnFire)
	{
		D3D_PlayerOnFireOverlay();
	}
	else
	{
		
		extern int PlayerDamagedOverlayIntensity;
		int intensity = PlayerDamagedOverlayIntensity>>12;
//		if (intensity>255) intensity = 255;
		if (intensity>128) intensity = 128;
		
		if (intensity)
		{
			D3D_PlayerDamagedOverlay(intensity);
		}

		PlayerDamagedOverlayIntensity -= NormalFrameTime<<5;
		if (PlayerDamagedOverlayIntensity<0) PlayerDamagedOverlayIntensity=0;
	}
	{
		#if 0
		if(DrawCompanyLogos && LogosAlphaLevel)
		{
			extern void D3D_DrawRebellionLogo(unsigned int alpha);
			
			if (LogosAlphaLevel<ONE_FIXED)
			{
				D3D_DrawRebellionLogo(LogosAlphaLevel);
			}
			else
			{
				D3D_DrawRebellionLogo(0xff00);
			}
			
			LogosAlphaLevel-=NormalFrameTime;
			if (LogosAlphaLevel<0) LogosAlphaLevel=0;
		}
		#endif
		if(FadingGameInAfterLoading)
		{
			extern void D3D_FadeDownScreen(int brightness, int colour);
			extern int RealFrameTime;
			D3D_FadeDownScreen(ONE_FIXED-FadingGameInAfterLoading, 0);
			
			RenderBriefingText(ScreenDescriptorBlock.SDB_Height/2,FadingGameInAfterLoading);

			FadingGameInAfterLoading-=RealFrameTime/2;
			if (FadingGameInAfterLoading<0) FadingGameInAfterLoading = 0;
		}
	}
	if(!playerStatusPtr->IsAlive)
	{
		if (AvP.Network==I_No_Network)
		{
			DoFailedLevelStatisticsScreen();
		}
		else
		{
			// place multiplayer stuff here - e.g. full scores/frags et al
		}
	}
    if(AvP.Network != I_No_Network)
	{
		DoMultiplayerSpecificHud();
	}
}	

void DoCompletedLevelStatisticsScreen(void)
{
	extern int DebouncedGotAnyKey;
	extern unsigned char DebouncedKeyboardInput[];
	if (DebouncedKeyboardInput[KEY_ESCAPE])
	{
		AvP.RestartLevel = 1;
	}
	else if (DebouncedGotAnyKey)
	{
		SDL_Log("EXIT: completed-level stats screen took a key - leaving the level");
		AvP.MainLoopRunning = 0;
	}
	D3D_FadeDownScreen(0,0);
	DoStatisticsScreen(1);
	RenderStringCentred(GetTextString(TEXTSTRING_COMPLETEDLEVEL_PRESSAKEY),ScreenDescriptorBlock.SDB_Width/2,ScreenDescriptorBlock.SDB_Height-20,0xffffffff);
}


/*   This function scans through the active block list looking for dynamic objects
   which are detectable	by the Motion Tracker.
*/
static void DoMotionTracker(void)
{
 	static char distanceNotLocked=1;
	static int distance=0;
	/* "Show Motion Tracker" Off hides the drawing only. The scan, its sound and the
	   controller pulse carry on, so the tracker still warns without taking up the HUD. */
	const int mtHidden = VR_HudElementHidden(VRHudHideTracker);
	/* "Silence Motion Tracker": mutes the click and pings AND the controller pulse. */
	const int mtSilent = VR_HudElementHidden(VRHudSilenceTracker);
	
	/* draw static motion tracker background, and the moving scanline */
	if (!mtHidden) BLTMotionTrackerToHUD(MTScanLineSize);
  	
	if(distanceNotLocked) /* if MT hasn't found any contacts this scan */
	{
		int nearestDistance=DoMotionTrackerBlips();
		
   		if (nearestDistance<MOTIONTRACKER_RANGE) /* if picked up some blips */
		{
			distance=nearestDistance;
			distanceNotLocked=0;

			if (MTSoundHandle==SOUND_NOACTIVEINDEX)
			{
				int panicFactor = MUL_FIXED(nearestDistance,MOTIONTRACKER_SCALE);
				#ifdef AVP_XR
				if (!mtSilent)
				{
					extern void XR_Haptic_Left(float amplitude, float duration_ms);
					float hapticAmp;
					if (panicFactor < 21845)        hapticAmp = 0.9f;
					else if (panicFactor < 21845*2) hapticAmp = 0.6f;
					else                            hapticAmp = 0.3f;
					XR_Haptic_Left(hapticAmp, 120.0f);
				}
				#endif
				if (mtSilent)
				{
				}
				else if (panicFactor < 21845)
				{
					Sound_Play(SID_TRACKER_WHEEP_HIGH,"ev",&MTSoundHandle,MOTIONTRACKERVOLUME);
				}
				else if (panicFactor < 21845*2)
				{
					Sound_Play(SID_TRACKER_WHEEP,"ev",&MTSoundHandle,MOTIONTRACKERVOLUME);
				}
				else
				{
					Sound_Play(SID_TRACKER_WHEEP_LOW,"ev",&MTSoundHandle,MOTIONTRACKERVOLUME);
				}
			}

			// Do motion tracker pitch change?

			#if 0 // no - it sounds fucking awful
			if (MTSoundHandle!=SOUND_NOACTIVEINDEX)			
			{
				int panicFactor = 65536 - MUL_FIXED(nearestDistance,MOTIONTRACKER_SCALE);
				LOCALASSERT(panicFactor>=0);
				panicFactor>>=8;              // Scale to 0-256
				 
				PlatChangeSoundPitch(MTSoundHandle,panicFactor);

			}
			#endif
				
		}
		else if (NoOfMTBlips==0) /* if the MT is blank, cycle the distance digits */
		{
			distance= MUL_FIXED(MTScanLineSize,MOTIONTRACKER_RANGE);
 		}
	}
	else DoMotionTrackerBlips();
	
	/* evaluate the distance digits */
	{
    	int value=distance/10;
        ValueOfHUDDigit[MARINE_HUD_MOTIONTRACKER_UNITS]=value%10;
		
		value/=10;						  
        ValueOfHUDDigit[MARINE_HUD_MOTIONTRACKER_TENS]=value%10;
        
        value/=10;
		ValueOfHUDDigit[MARINE_HUD_MOTIONTRACKER_HUNDREDS]=value%10;
		
		value/=10;
      	ValueOfHUDDigit[MARINE_HUD_MOTIONTRACKER_THOUSANDS]=value%10;
	}
   
	/* The Quest renders the HUD (and so runs this tracker update) once per eye, so
	   its sweep + scan cadence advances twice a frame; desktop runs it once. Double
	   the tracker's time step on desktop so its sweep speed matches the Quest. */
	int mtFrameTime = NormalFrameTime;
#ifndef AVP_XR
	mtFrameTime *= 2;
#endif

	if (MTDelayBetweenScans)
	{
		MTDelayBetweenScans-=mtFrameTime;
		if (MTDelayBetweenScans<0) 
		{
			MTDelayBetweenScans=0;
		
			if (!mtSilent) Sound_Play(SID_TRACKER_CLICK,"v",MOTIONTRACKERVOLUME);

			PreviousMTScanLineSize =MTScanLineSize=MOTIONTRACKER_SMALLESTSCANLINESIZE;
			distanceNotLocked=1; /* allow MT to look for a new nearest contact distance */
		}
	}
	else
	{
		/* expand scanline or wrap it around */
		PreviousMTScanLineSize=MTScanLineSize;
		
		if (MTScanLineSize>=65536)
		{	 		
			MTDelayBetweenScans=65536;
			MTScanLineSize=0;
		}
		else if (MTScanLineSize>32768) 
		{
			MTScanLineSize+= MUL_FIXED(MOTIONTRACKER_SPEED*2,mtFrameTime);
		}
		else
		{
			MTScanLineSize+= MUL_FIXED(MOTIONTRACKER_SPEED,mtFrameTime);
		}	
		
		if (MTScanLineSize>65536)
		{
			MTScanLineSize=65536;
		}
	}
	
	/* draw blips to HUD */
	{
		DYNAMICSBLOCK *playerDynPtr = Player->ObStrategyBlock->DynPtr;
		int phi = playerDynPtr->OrientEuler.EulerY;
		#ifdef AVP_XR
		/* In VR the body doesn't turn with the head, so the radar would never rotate
		 * to match where the player is looking. Use the actual view yaw (head + snap
		 * turn) instead of the body yaw. The view's world-forward is VDB_Mat column 3
		 * (mat13,_,mat33); ArcTan(x,z) returns the yaw in the same convention as EulerY. */
		if (VR_IsIn3DMode())
			phi = ArcTan(Global_VDB_Ptr->VDB_Mat.mat13, Global_VDB_Ptr->VDB_Mat.mat33);
		#endif
		int cosPhi = MUL_FIXED(GetCos(phi),MOTIONTRACKER_SCALE);
		int sinPhi = MUL_FIXED(GetSin(phi),MOTIONTRACKER_SCALE);
    	int i;
    	/* made more awkward because we want to draw the brightest last */
		i=0;

		while(i<NoOfMTBlips)
		{
			int y = MotionTrackerBlips[i].Y-playerDynPtr->Position.vz;
		  	int x = MotionTrackerBlips[i].X-playerDynPtr->Position.vx;
			int y2 = MUL_FIXED(x,sinPhi) + MUL_FIXED(y,cosPhi);
			
			if (y2>=0)
			{
				x = MUL_FIXED(x,cosPhi) - MUL_FIXED(y,sinPhi);

				if(!mtHidden && Fast2dMagnitude(x,y2)<ONE_FIXED)
				{				
					BLTMotionTrackerBlipToHUD
					(
						x,
				   		y2,
						MotionTrackerBlips[i].Brightness
					);
				}
			}
            i++;
		}
        
		/* now fade or kill blips */
		i = NoOfMTBlips;
		while(i--) /* scan through all blips, starting with the last in the list */
		{
			/* decrease blip's brightness */
			MotionTrackerBlips[i].Brightness-=MUL_FIXED(MOTIONTRACKER_SPEED/3,NormalFrameTime);
			if (MotionTrackerBlips[i].Brightness<0)	/* then kill blip */
			{
				/* Kill ith blip by copying the last blip in the list over the ith
				   and decreasing the number of blips */
				NoOfMTBlips--;
				MotionTrackerBlips[i] = MotionTrackerBlips[NoOfMTBlips];
			} 
		}
	}

	return;
}

/*KJL*********************************************************
* DoMotionTrackerBlips() looks a bit messy but works well.   *
*********************************************************KJL*/
int ObjectShouldAppearOnMotionTracker(STRATEGYBLOCK *sbPtr)
{
	DYNAMICSBLOCK *objectDynPtr = sbPtr->DynPtr;

	/* KJL 12:45:54 21/08/98 - objects which will never appear on the MT */
	if((sbPtr->I_SBtype == I_BehaviourInanimateObject)
		||(sbPtr->I_SBtype == I_BehaviourRubberDuck)) {
		return 0;
	}

	if (sbPtr->SBflags.not_on_motiontracker) {
		return(0);
	}

	/* KJL 12:46:28 21/08/98 - objects which need more checks */
	if (sbPtr->I_SBtype == I_BehaviourNetGhost)
	{
		NETGHOSTDATABLOCK *ghostData;

		ghostData = (NETGHOSTDATABLOCK *)sbPtr->SBdataptr;
		LOCALASSERT(ghostData);
		
		if((ghostData->type == I_BehaviourAlienPlayer)
		 &&(objectDynPtr->Position.vx == objectDynPtr->PrevPosition.vx)
		 &&(objectDynPtr->Position.vy == objectDynPtr->PrevPosition.vy)
		 &&(objectDynPtr->Position.vz == objectDynPtr->PrevPosition.vz))
			return 0;
	}
	else if (sbPtr->I_SBtype == I_BehaviourAlien)
	{
		ALIEN_STATUS_BLOCK * statusPtr = (ALIEN_STATUS_BLOCK *)sbPtr->SBdataptr;

   		if(statusPtr->BehaviourState == ABS_Dormant)
			return 0;
	}
	else if (sbPtr->I_SBtype == I_BehaviourPlatform)
	{
		if((objectDynPtr->Position.vx == objectDynPtr->PrevPosition.vx)
		 &&(objectDynPtr->Position.vy == objectDynPtr->PrevPosition.vy)
		 &&(objectDynPtr->Position.vz == objectDynPtr->PrevPosition.vz))
			return 0;
	}
	else if (sbPtr->I_SBtype == I_BehaviourProximityDoor)
	{
		PROXDOOR_BEHAV_BLOCK *doorbhv;					  
		doorbhv = (PROXDOOR_BEHAV_BLOCK*)sbPtr->SBdataptr;
		if (doorbhv->door_state == I_door_open || doorbhv->door_state == I_door_closed)
		{
			return 0;
		}
	}

	return 1;
}
static int DoMotionTrackerBlips(void)
{
	DYNAMICSBLOCK *playerDynPtr = Player->ObStrategyBlock->DynPtr;
	int numberOfObjects = NumActiveStBlocks;
	int cosPhi, sinPhi;
	int nearestDistance=MOTIONTRACKER_RANGE;
	{
		int phi = playerDynPtr->OrientEuler.EulerY;
		cosPhi = MUL_FIXED(GetCos(phi),MOTIONTRACKER_SCALE);
		sinPhi = MUL_FIXED(GetSin(phi),MOTIONTRACKER_SCALE);
	}
	
	while (numberOfObjects--)
	{
		STRATEGYBLOCK *objectPtr = ActiveStBlockList[numberOfObjects];
		DYNAMICSBLOCK *objectDynPtr = objectPtr->DynPtr;
		
		if (NoOfMTBlips==MOTIONTRACKER_MAXBLIPS) break;
  		
  		if ((objectDynPtr)&&(!objectDynPtr->IsStatic || objectDynPtr->IsNetGhost)
			&&(ObjectShouldAppearOnMotionTracker(objectPtr)))
		{
		    /* 2d vector from player to object */
			int dx = objectDynPtr->Position.vx-playerDynPtr->Position.vx;
			int dz = objectDynPtr->Position.vz-playerDynPtr->Position.vz;
			
			{
				int absdx=dx;
				int absdz=dz;
				if (absdx<0) absdx=-absdx;
				if (absdz<0) absdz=-absdz;
				
				/* ignore objects past MT's detection distance */
				/* do quick box check */
				if (absdx>MOTIONTRACKER_RANGE || absdz>MOTIONTRACKER_RANGE)	continue;
			}
					
			{
				int y = MUL_FIXED(dx,sinPhi) + MUL_FIXED(dz,cosPhi);
				
				/* ignore objects 'behind' MT */
				if (y>=0)
				{
//				  	int x = MUL_FIXED(dx,cosPhi) - MUL_FIXED(dz,sinPhi);
					int dist = Fast2dMagnitude(dx,dz);
					int radius = MUL_FIXED(dist,MOTIONTRACKER_SCALE);
					
					if (radius<=MTScanLineSize)
					{
						int prevRadius;
					 	{
							int dx = objectDynPtr->PrevPosition.vx-playerDynPtr->PrevPosition.vx;
							int dz = objectDynPtr->PrevPosition.vz-playerDynPtr->PrevPosition.vz;
							prevRadius = MUL_FIXED(Fast2dMagnitude(dx,dz),MOTIONTRACKER_SCALE);
						}
						
						if ((radius>PreviousMTScanLineSize)
					 	  ||(radius<PreviousMTScanLineSize && prevRadius>PreviousMTScanLineSize))
						{						
							/* remember distance for possible display on HUD */
							if (nearestDistance>dist) nearestDistance=dist;

							/* create new blip */
				//			MotionTrackerBlips[NoOfMTBlips].X = x;
				//			MotionTrackerBlips[NoOfMTBlips].Y = y;
							MotionTrackerBlips[NoOfMTBlips].X = objectDynPtr->Position.vx;
							MotionTrackerBlips[NoOfMTBlips].Y = objectDynPtr->Position.vz;
							MotionTrackerBlips[NoOfMTBlips].Brightness = 65536;
						 	NoOfMTBlips++;
						 }
					}  		   		
				}
			}
		}
	}
	return nearestDistance;
}

static void DisplayHealthAndArmour(void)
{
	int health,armour;
    /* access the extra data hanging off the strategy block */
	PLAYER_STATUS *playerStatusPtr= (PLAYER_STATUS *) (Player->ObStrategyBlock->SBdataptr);
	NPC_DATA *NpcData = NULL;
	
	switch (AvP.PlayerType)
	{
		case I_Marine:
			switch (AvP.Difficulty) {
				case I_Easy:
					NpcData=GetThisNpcData(I_PC_Marine_Easy);
					break;
				default:
				case I_Medium:
					NpcData=GetThisNpcData(I_PC_Marine_Medium);
					break;
				case I_Hard:
					NpcData=GetThisNpcData(I_PC_Marine_Hard);
					break;
				case I_Impossible:
					NpcData=GetThisNpcData(I_PC_Marine_Impossible);
					break;
			}
			break;
		case I_Alien:
			switch (AvP.Difficulty) {
				case I_Easy:
					NpcData=GetThisNpcData(I_PC_Alien_Easy);
					break;
				default:
				case I_Medium:
					NpcData=GetThisNpcData(I_PC_Alien_Medium);
					break;
				case I_Hard:
					NpcData=GetThisNpcData(I_PC_Alien_Hard);
					break;
				case I_Impossible:
					NpcData=GetThisNpcData(I_PC_Alien_Impossible);
					break;
			}
			break;
		default:
			LOCALASSERT(0);
	}
    GLOBALASSERT(playerStatusPtr);
    	
	health=(PlayerStatusPtr->Health*100)/NpcData->StartingStats.Health;
	armour=(PlayerStatusPtr->Armour*100)/NpcData->StartingStats.Armour;

	health = (health+65535)>>16;
	armour = (armour+65535)>>16;

	if(PlayerStatusPtr->Health<(NpcData->StartingStats.Health<<16))
	{
		//make sure health isn't displayed as 100 , if it is even slightly below.
		//(ie round down 99.5 , even though health is rounded up normally)
		health = min_no_const(health,99);
	}
	if(PlayerStatusPtr->Armour<(NpcData->StartingStats.Armour<<16))
	{
		//similarly for armour
		armour = min_no_const(armour,99);
	}
	
	Render_HealthAndArmour(health,armour);

}

static void DisplayMarinesAmmo(void)
{
	PLAYER_STATUS *playerStatusPtr= (PLAYER_STATUS *) (Player->ObStrategyBlock->SBdataptr);
	PLAYER_WEAPON_DATA *weaponPtr;
	TEMPLATE_WEAPON_DATA *twPtr;
	int primaryRounds, secondaryRounds;
		        
    /* init a pointer to the weapon's data */
    weaponPtr = &(playerStatusPtr->WeaponSlot[playerStatusPtr->SelectedWeaponSlot]);
    twPtr = &TemplateWeapon[weaponPtr->WeaponIDNumber];

	primaryRounds=weaponPtr->PrimaryRoundsRemaining>>16;
    if ( (weaponPtr->PrimaryRoundsRemaining&0xffff) ) primaryRounds+=1;
	secondaryRounds=weaponPtr->SecondaryRoundsRemaining>>16;
    if ( (weaponPtr->SecondaryRoundsRemaining&0xffff) ) secondaryRounds+=1;

	if (primaryRounds>HUD_PrimaryRounds)
	{
		HUD_PrimaryRounds += NormalFrameTime/512;
	}
	if (primaryRounds<HUD_PrimaryRounds)
	{
		HUD_PrimaryRounds = primaryRounds;
	}
	if (secondaryRounds>HUD_SecondaryRounds)
	{
		HUD_SecondaryRounds += NormalFrameTime/512;
	}
	if (secondaryRounds<HUD_SecondaryRounds)
	{
		HUD_SecondaryRounds = secondaryRounds;
	}

    
	/* VR "Show Ammo" Off: the count-up above still runs, only the drawing stops. */
	if (VR_HudElementHidden(VRHudHideAmmo)) return;

	{
		enum AMMO_ID ammo;

		if (weaponPtr->WeaponIDNumber == WEAPON_GRENADELAUNCHER)
		{
			ammo = GrenadeLauncherData.SelectedAmmo;
		}
		else
		{
			ammo = twPtr->PrimaryAmmoID;
		}
	    Render_MarineAmmo
	    (
	    	TemplateAmmo[ammo].ShortName,
	    	TEXTSTRING_MAGAZINES,
	    	weaponPtr->PrimaryMagazinesRemaining,
	    	TEXTSTRING_ROUNDS,
	    	HUD_PrimaryRounds,
			1
	    );
	}
	if (weaponPtr->WeaponIDNumber == WEAPON_PULSERIFLE)
	{
        Render_MarineAmmo
        (
        	TemplateAmmo[twPtr->SecondaryAmmoID].ShortName,
        	TEXTSTRING_MAGAZINES,
        	weaponPtr->SecondaryMagazinesRemaining,
        	TEXTSTRING_ROUNDS,
        	HUD_SecondaryRounds,
			0
        );
	}

	if (weaponPtr->WeaponIDNumber == WEAPON_TWO_PISTOLS)
	{
        Render_MarineAmmo
        (
        	TemplateAmmo[twPtr->SecondaryAmmoID].ShortName,
        	TEXTSTRING_MAGAZINES,
        	weaponPtr->SecondaryMagazinesRemaining,
        	TEXTSTRING_ROUNDS,
        	HUD_SecondaryRounds,
			0
        );
	}

}				   

static void HandleMarineWeapon(void)
{
	PLAYER_WEAPON_DATA *weaponPtr;
	TEMPLATE_WEAPON_DATA *twPtr;
    
	    /* access the extra data hanging off the strategy block */
	PLAYER_STATUS *playerStatusPtr= (PLAYER_STATUS *) (Player->ObStrategyBlock->SBdataptr);
    GLOBALASSERT(playerStatusPtr);
    	
	{
		/* player's current weapon */
    	GLOBALASSERT(playerStatusPtr->SelectedWeaponSlot<MAX_NO_OF_WEAPON_SLOTS);
        
        /* init a pointer to the weapon's data */
        weaponPtr = &(playerStatusPtr->WeaponSlot[playerStatusPtr->SelectedWeaponSlot]);
        twPtr = &TemplateWeapon[weaponPtr->WeaponIDNumber];
    }
	
	/* draw 3d weapon */
	PositionPlayersWeapon();
	

	/* if there is no shape name then return */
	if (twPtr->WeaponShapeName == NULL) return;
	RenderThisDisplayblock(&PlayersWeapon);

	if ((twPtr->MuzzleFlashShapeName != NULL)
	  &&(!twPtr->PrimaryIsMeleeWeapon)
	  &&( (weaponPtr->CurrentState == WEAPONSTATE_FIRING_PRIMARY) 
	   	||( (weaponPtr->WeaponIDNumber==WEAPON_MARINE_PISTOL)&&(weaponPtr->CurrentState == WEAPONSTATE_FIRING_SECONDARY) )
	   	||( (weaponPtr->WeaponIDNumber==WEAPON_TWO_PISTOLS)&&(weaponPtr->CurrentState == WEAPONSTATE_FIRING_SECONDARY) ) ) )
		PositionPlayersWeaponMuzzleFlash();

	{
		

		if ((twPtr->MuzzleFlashShapeName != NULL)
		  	   &&(!twPtr->PrimaryIsMeleeWeapon)
		  	   &&((weaponPtr->CurrentState == WEAPONSTATE_FIRING_PRIMARY) 
		  	   	||((weaponPtr->WeaponIDNumber==WEAPON_MARINE_PISTOL)&&(weaponPtr->CurrentState == WEAPONSTATE_FIRING_SECONDARY))
		  	   	||((weaponPtr->WeaponIDNumber==WEAPON_TWO_PISTOLS)&&(weaponPtr->CurrentState == WEAPONSTATE_FIRING_SECONDARY) )))
		{
			static int onThisFrame=1;
			if(onThisFrame || !twPtr->PrimaryIsRapidFire)
			{
				VECTORCH direction;

				direction.vx = PlayersWeaponMuzzleFlash.ObMat.mat31;
				direction.vy = PlayersWeaponMuzzleFlash.ObMat.mat32;
				direction.vz = PlayersWeaponMuzzleFlash.ObMat.mat33;
				
				if (weaponPtr->WeaponIDNumber==WEAPON_SMARTGUN)
				{
					DrawMuzzleFlash(&PlayersWeaponMuzzleFlash.ObWorld,&direction,MUZZLE_FLASH_SMARTGUN);
				}
				else if (weaponPtr->WeaponIDNumber==WEAPON_FRISBEE_LAUNCHER)
				{
					DrawMuzzleFlash(&PlayersWeaponMuzzleFlash.ObWorld,&direction,MUZZLE_FLASH_SKEETER);
				}
				else
				{
					DrawMuzzleFlash(&PlayersWeaponMuzzleFlash.ObWorld,&direction,MUZZLE_FLASH_AMORPHOUS);
					#if 0
					{
						int i = 5;
						VECTORCH velocity = direction;
						velocity.vx >>= 9;
						velocity.vy >>= 9;
						velocity.vz >>= 9;
						do
						{
							VECTORCH position = PlayersWeaponMuzzleFlash.ObWorld;
							position.vx += (FastRandom()&15)-8;
							position.vy += (FastRandom()&15)-8;
							position.vz += (FastRandom()&15)-8;
							MakeParticle(&position,&velocity,PARTICLE_GUNMUZZLE_SMOKE);
						}
						while(--i);
					}
					#endif
				}
			}
			onThisFrame=!onThisFrame;
		//	RenderThisDisplayblock(&PlayersWeaponMuzzleFlash);
		}
		
	}

	/* handle smart targeting */
    SmartTarget(twPtr->SmartTargetSpeed,0);

	/* aim gun sight */ 
    {
    	int aimingSpeed=twPtr->GunCrosshairSpeed * NormalFrameTime;
        AimGunSight(aimingSpeed,twPtr);
	}
}

static void DrawMarineSights(void)
{
	/* draw standard crosshairs */
	if (MIRROR_CHEATMODE)
	{
 		BLTGunSightToScreen(ScreenDescriptorBlock.SDB_Width - (GunMuzzleSightX>>16), GunMuzzleSightY>>16, GUNSIGHT_CROSSHAIR);
	}
	else
	{
	 	BLTGunSightToScreen(GunMuzzleSightX>>16, GunMuzzleSightY>>16, GUNSIGHT_CROSSHAIR);
	}

	#ifdef AVP_XR
	/* Second crosshair for the LEFT pistol. The dual pistols fire as two independent
	   guns in VR, each aimed by its own controller, so one crosshair cannot serve
	   both. vr_left_sight_valid is only set while that weapon is held. */
	{
		extern int vr_left_sight_x, vr_left_sight_y, vr_left_sight_valid;
		/* Cyan, so the two sights can be told apart at a glance. With both pistols
		   aimed independently there are two white crosshairs of identical art on
		   screen at once, and nothing says which hand owns which. */
		#define VR_LEFT_SIGHT_R 0
		#define VR_LEFT_SIGHT_G 255
		#define VR_LEFT_SIGHT_B 255
		if (vr_left_sight_valid)
		{
			if (MIRROR_CHEATMODE)
			{
				BLTGunSightToScreen_Coloured(ScreenDescriptorBlock.SDB_Width - (vr_left_sight_x>>16),
				                    vr_left_sight_y>>16, GUNSIGHT_CROSSHAIR,
				                    VR_LEFT_SIGHT_R, VR_LEFT_SIGHT_G, VR_LEFT_SIGHT_B);
			}
			else
			{
				BLTGunSightToScreen_Coloured(vr_left_sight_x>>16, vr_left_sight_y>>16,
				                    GUNSIGHT_CROSSHAIR,
				                    VR_LEFT_SIGHT_R, VR_LEFT_SIGHT_G, VR_LEFT_SIGHT_B);
			}
		}
	}
	#endif

	/* draw smart target sights if required */
	{
	    /* access the extra data hanging off the strategy block */
		PLAYER_STATUS *playerStatusPtr = (PLAYER_STATUS *) (Player->ObStrategyBlock->SBdataptr);
		PLAYER_WEAPON_DATA *weaponPtr = &(playerStatusPtr->WeaponSlot[playerStatusPtr->SelectedWeaponSlot]);

	    if (TemplateWeapon[weaponPtr->WeaponIDNumber].IsSmartTarget)
	    {
			if (MIRROR_CHEATMODE)
			{
		     	if (CurrentlySmartTargetingObject)	/* tracking target so use the red box */
		     	{
		     		BLTGunSightToScreen(ScreenDescriptorBlock.SDB_Width - (SmartTargetSightX>>16),SmartTargetSightY>>16,GUNSIGHT_REDBOX);
				}
				else /* not tracking anything, use green box */
				{
				   	BLTGunSightToScreen(ScreenDescriptorBlock.SDB_Width - (SmartTargetSightX>>16),SmartTargetSightY>>16,GUNSIGHT_GREENBOX);
				}
			}
			else
			{
		     	if (CurrentlySmartTargetingObject)	/* tracking target so use the red box */
		     	{
		     		BLTGunSightToScreen(SmartTargetSightX>>16,SmartTargetSightY>>16,GUNSIGHT_REDBOX);
				}
				else /* not tracking anything, use green box */
				{
				   	BLTGunSightToScreen(SmartTargetSightX>>16,SmartTargetSightY>>16,GUNSIGHT_GREENBOX);
				}
			}
	    }   
	}
}



/*KJL****************************************
* ************** PREDATOR HUD ************* *
****************************************KJL*/

static void InitPredatorHUD(void)
{
	PlatformSpecificInitPredatorHUD();

	SmartTarget_Object=NULL;
	Old_SmartTarget_Object=NULL;
	InitialiseGrapplingHook();
}

#if DO_PREDATOR_OVERLAY

static void UpdatePredatorStatusValues(void)
{
	PLAYER_WEAPON_DATA *weaponPtr;

    /* access the extra data hanging off the strategy block */
	PLAYER_STATUS *playerStatusPtr= (PLAYER_STATUS *) (Player->ObStrategyBlock->SBdataptr);
    GLOBALASSERT(playerStatusPtr);
    	
	{
		/* player's current weapon */
    	GLOBALASSERT(playerStatusPtr->SelectedWeaponSlot<MAX_NO_OF_WEAPON_SLOTS);
        
        /* init a pointer to the weapon's data */
        weaponPtr = &(playerStatusPtr->WeaponSlot[playerStatusPtr->SelectedWeaponSlot]);
    }
    

	{
    	int value=WideMulNarrowDiv(playerStatusPtr->Health,45,6553600);

        if (value>=37)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_HEALTH_5]= value-36;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_4]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_3]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_2]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_1]= 9;
		}
		else if (value>=28)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_HEALTH_5]=	0;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_4]= value-27;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_3]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_2]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_1]= 9;
		}
		else if (value>=19)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_HEALTH_5]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_4]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_3]= value-18;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_2]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_1]= 9;
		}
		else if (value>=10)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_HEALTH_5]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_4]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_3]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_2]= value-9;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_1]= 9;
		}
		else
		{
        	ValueOfHUDDigit[PREDATOR_HUD_HEALTH_5]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_4]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_3]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_2]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_HEALTH_1]= value;
		}
	}
	{
    	int value=WideMulNarrowDiv(playerStatusPtr->Armour,45,6553600);

        if (value>=37)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_5]= value-36;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_4]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_3]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_2]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_1]= 9;
		}
		else if (value>=28)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_5]=	0;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_4]= value-27;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_3]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_2]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_1]= 9;
		}
		else if (value>=19)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_5]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_4]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_3]= value-18;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_2]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_1]= 9;
		}
		else if (value>=10)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_5]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_4]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_3]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_2]= value-9;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_1]= 9;
		}
		else
		{
        	ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_5]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_4]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_3]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_2]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_ARMOUR_1]= value;
		}
	}
	
#if 0
	{
    	int value=playerStatusPtr->Energy>>16;	/* stored in 16.16 so shift down */
        ValueOfHUDDigit[MARINE_HUD_ENERGY_UNITS]=value%10;
		value/=10;
        ValueOfHUDDigit[MARINE_HUD_ENERGY_TENS]=value%10;
        value/=10;
		ValueOfHUDDigit[MARINE_HUD_ENERGY_HUNDREDS]=value%10;
	}
	{
    	int value=weaponPtr->RoundsRemaining>>16;
        /* ammo is in 16.16. we want the integer part, rounded up */
        if ( (weaponPtr->RoundsRemaining&0xffff) ) value+=1;
        
        ValueOfHUDDigit[MARINE_HUD_AMMO_ROUNDS_UNITS]=value%10;
		value/=10;
        ValueOfHUDDigit[MARINE_HUD_AMMO_ROUNDS_TENS]=value%10;
        value/=10;
		ValueOfHUDDigit[MARINE_HUD_AMMO_ROUNDS_HUNDREDS]=value%10;
	}
	{
    	int value=weaponPtr->MagazinesRemaining;
        ValueOfHUDDigit[MARINE_HUD_AMMO_MAGAZINES_UNITS]=value%10;
		value/=10;
        ValueOfHUDDigit[MARINE_HUD_AMMO_MAGAZINES_TENS]=value%10;
    }
#endif	
	
}

#endif

void DisplayPredatorHealthAndEnergy(void)
{
	PLAYER_WEAPON_DATA *weaponPtr = &(PlayerStatusPtr->WeaponSlot[PlayerStatusPtr->SelectedWeaponSlot]);
	int value;
	int i;
	/* Predator health/energy bars. Third of the three HUD scale sites that were
	   SDB_Width/640 in the 1999 source (the others being HUDScaleFactor in
	   d3d_hud.cpp and MotionTrackerScale in game.c) — all now SDB_Height/540 so
	   the whole HUD scales together on a wide display. Keep them in step. */
	int scale = DIV_FIXED(ScreenDescriptorBlock.SDB_Height,540);
	int size = MUL_FIXED(51,scale);
	/* VR "Show Health And Armour" covers the Predator's health and energy bars, and
	   "Show Ammo" the speargun count below them. */
	const int hideBars = VR_HudElementHidden(VRHudHideHealth);
	if (hideBars && VR_HudElementHidden(VRHudHideAmmo)) return;
	if (!hideBars)
	{
	{
		NPC_DATA *NpcData;
		switch (AvP.Difficulty) {
			case I_Easy:
				NpcData=GetThisNpcData(I_PC_Predator_Easy);
				break;
			default:
			case I_Medium:
				NpcData=GetThisNpcData(I_PC_Predator_Medium);
				break;
			case I_Hard:
				NpcData=GetThisNpcData(I_PC_Predator_Hard);
				break;
			case I_Impossible:
				NpcData=GetThisNpcData(I_PC_Predator_Impossible);
				break;
		}
		LOCALASSERT(NpcData);
		value=MUL_FIXED(PlayerStatusPtr->Health/NpcData->StartingStats.Health,59);
	}
	for (i=0; i<6; i++)
	{
		HUDCharDesc charDesc;
		charDesc.X = 0;			
		charDesc.Y = i*size;

		charDesc.Red = 255;
		charDesc.Green = 0;
		charDesc.Blue = 0;
		charDesc.Alpha= 255;

		{
			int v=value-i*9;
			if (v>9) v=9;
			else if (v<0) v=0;
			charDesc.Character=v;
		}

		D3D_DrawHUDPredatorDigit(&charDesc,scale);
	}
	value= MUL_FIXED(DIV_FIXED(PlayerStatusPtr->FieldCharge,PLAYERCLOAK_MAXENERGY),59);
	for (i=0; i<6; i++)
	{
		HUDCharDesc charDesc;
		charDesc.X = ScreenDescriptorBlock.SDB_Width-size;			
		charDesc.Y = i*size;

		charDesc.Red = 0;
		charDesc.Green = 255;
		charDesc.Blue = 255;
		charDesc.Alpha= 255;

		{
			int v=value-i*9;
			if (v>9) v=9;
			else if (v<0) v=0;
			charDesc.Character=v;
		}

		D3D_DrawHUDPredatorDigit(&charDesc,scale);
	}
	}
	if (weaponPtr->WeaponIDNumber == WEAPON_PRED_RIFLE && !VR_HudElementHidden(VRHudHideAmmo))
	{
		value = weaponPtr->PrimaryRoundsRemaining>>16;
		for (i=0; i<4; i++)
		{
			HUDCharDesc charDesc;
			charDesc.X = i*size/2;			
			charDesc.Y = ScreenDescriptorBlock.SDB_Height-size/2;

			charDesc.Red = 0;
			charDesc.Green = 0;
			charDesc.Blue = 255;
			charDesc.Alpha= 255;

			{
				int v=value-i*9;
				if (v>9) v=9;
				else if (v<0) v=0;
				charDesc.Character=v;
			}

			D3D_DrawHUDPredatorDigit(&charDesc,scale/2);
		}
	}

}
#if 0
static void DoPredatorThreatDisplay(void)
{
	/* evaluate the distance digits */
	{
    	int value=WideMulNarrowDiv(FindPredatorThreats(),72,MOTIONTRACKER_RANGE);

        if (value>=64)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_8]= value-63;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_7]= 9;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_6]= 9;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_5]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_4]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_3]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_2]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_1]= 9;
		}
        else if (value>=55)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_8]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_7]= value-54;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_6]= 9;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_5]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_4]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_3]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_2]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_1]= 9;
		}
        else if (value>=46)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_8]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_7]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_6]= value-45;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_5]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_4]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_3]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_2]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_1]= 9;
		}
        else if (value>=37)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_8]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_7]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_6]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_5]= value-36;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_4]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_3]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_2]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_1]= 9;
		}
		else if (value>=28)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_8]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_7]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_6]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_5]=	0;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_4]= value-27;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_3]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_2]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_1]= 9;
		}
		else if (value>=19)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_8]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_7]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_6]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_5]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_4]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_3]= value-18;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_2]= 9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_1]= 9;
		}
		else if (value>=10)
        {
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_8]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_7]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_6]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_5]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_4]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_3]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_2]= value-9;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_1]= 9;
		}
		else
		{
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_8]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_7]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_6]= 0;
        	ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_5]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_4]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_3]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_2]= 0;
			ValueOfHUDDigit[PREDATOR_HUD_THREATDISPLAY_1]= value;
		}
	}
   
	
	return;
}


static int FindPredatorThreats(void)
{
	DYNAMICSBLOCK *playerDynPtr = Player->ObStrategyBlock->DynPtr;
	int numberOfObjects = NumActiveStBlocks;
	int nearestDistance=MOTIONTRACKER_RANGE;
	
	while (numberOfObjects--)
	{
		STRATEGYBLOCK *objectPtr = ActiveStBlockList[numberOfObjects];
		DYNAMICSBLOCK *objectDynPtr = objectPtr->DynPtr;
		
		if (objectPtr == Player->ObStrategyBlock) continue;

  		if (objectDynPtr)
		{
		    /* 2d vector from player to object */
			int dx = objectDynPtr->Position.vx-playerDynPtr->Position.vx;
			int dz = objectDynPtr->Position.vz-playerDynPtr->Position.vz;
			int dy = objectDynPtr->Position.vy-playerDynPtr->Position.vy;
			
			if (dy > -2000 || dy <2000)
			{
				int dist = Fast2dMagnitude(dx,dz);
				/* remember distance for possible display on HUD */
				if (nearestDistance>dist) nearestDistance=dist;
  		   		
			}
		}
	}
	return nearestDistance;
}
#endif
static void HandlePredatorWeapon(void)
{
	PLAYER_WEAPON_DATA *weaponPtr;
	TEMPLATE_WEAPON_DATA *twPtr;
    
    /* access the extra data hanging off the strategy block */
	PLAYER_STATUS *playerStatusPtr= (PLAYER_STATUS *) (Player->ObStrategyBlock->SBdataptr);
    GLOBALASSERT(playerStatusPtr);
    	
	{
		/* player's current weapon */
    	GLOBALASSERT(playerStatusPtr->SelectedWeaponSlot<MAX_NO_OF_WEAPON_SLOTS);
        
        /* init a pointer to the weapon's data */
        weaponPtr = &(playerStatusPtr->WeaponSlot[playerStatusPtr->SelectedWeaponSlot]);
        twPtr = &TemplateWeapon[weaponPtr->WeaponIDNumber];
    }
	
	//PositionPlayersWeapon();

	{
		extern void RenderThisDisplayblock(DISPLAYBLOCK *dbPtr);
		
		/* draw 3d muzzle flash */
		if ((twPtr->MuzzleFlashShapeName != NULL)
		  &&(!twPtr->PrimaryIsMeleeWeapon)
		  &&(weaponPtr->CurrentState == WEAPONSTATE_FIRING_PRIMARY) )
			RenderThisDisplayblock(&PlayersWeaponMuzzleFlash);
		
		/* draw 3d weapon */
		if (twPtr->WeaponShapeName != NULL)
			RenderThisDisplayblock(&PlayersWeapon);
		
	}
	if (twPtr->PrimaryIsMeleeWeapon)
	{
		GunMuzzleSightX = (ScreenDescriptorBlock.SDB_Width<<15);
		GunMuzzleSightY = (ScreenDescriptorBlock.SDB_Height<<15);
	}
	else
	{
	    SmartTarget(twPtr->SmartTargetSpeed,ONE_FIXED);
		
		/* aim gun sight */ 
		if (weaponPtr->WeaponIDNumber == WEAPON_PRED_SHOULDERCANNON)
		{
			if (PredSight_LockOnTime)
			{	
				GunMuzzleSightX = (ScreenDescriptorBlock.SDB_Width<<15);
				GunMuzzleSightY = (ScreenDescriptorBlock.SDB_Height<<15);
			}
			else
			{
				GunMuzzleSightX = SmartTargetSightX;
				GunMuzzleSightY = SmartTargetSightY;
			}
		}
		else
	    {
	    	int aimingSpeed=twPtr->GunCrosshairSpeed * NormalFrameTime;
	        AimGunSight(aimingSpeed,twPtr);
		}
	}

}

static void DrawPredatorSights(void)
{
	/* access the extra data hanging off the strategy block */
	PLAYER_STATUS *playerStatusPtr = (PLAYER_STATUS *) (Player->ObStrategyBlock->SBdataptr);
	PLAYER_WEAPON_DATA *weaponPtr = &(playerStatusPtr->WeaponSlot[playerStatusPtr->SelectedWeaponSlot]);
 
	/* Enforce quiet unless we've got the plasmacaster. */
	if (weaponPtr->WeaponIDNumber!=WEAPON_PRED_SHOULDERCANNON) {
  		if(predHUDSoundHandle != SOUND_NOACTIVEINDEX) {
       		Sound_Stop(predHUDSoundHandle);
		}
	} else {
		/* Think about plasmacaster HUD sounds! */
		textprint("PredSight_LockOnTime %d\n",PredSight_LockOnTime);
		if ((PredSight_LockOnTime==0)
			&&(weaponPtr->CurrentState!=WEAPONSTATE_SWAPPING_IN)
			&&(weaponPtr->CurrentState!=WEAPONSTATE_READYING)
			&&(SmartTarget_Object)) {
			/* We must be locked on and steady. */
  			if(predHUDSoundHandle != SOUND_NOACTIVEINDEX) {
				if (ActiveSounds[predHUDSoundHandle].soundIndex!=SID_PREDATOR_PLASMACASTER_TARGET_LOCKED) {
		       		Sound_Stop(predHUDSoundHandle);
				}
			}
  			if(predHUDSoundHandle == SOUND_NOACTIVEINDEX) {
	  			Sound_Play(SID_PREDATOR_PLASMACASTER_TARGET_LOCKED,"elh",&predHUDSoundHandle);
			}
		} else {
			/* Not locked on - don't be looping! */
	  		if(predHUDSoundHandle != SOUND_NOACTIVEINDEX) {
	       		Sound_Stop(predHUDSoundHandle);
				/* We were locked on... */
				Sound_Play(SID_PREDATOR_PLASMACASTER_TARGET_LOST,"h");
			}
		}
	}

    if (TemplateWeapon[weaponPtr->WeaponIDNumber].IsSmartTarget)
    {
		#ifdef AVP_XR
		/* In VR, HandlePredatorWeapon (which normally drives the smart-target lock-on)
		 * is skipped to avoid double-rendering the weapon, so run the search here for
		 * auto-targeting weapons or the lock-on never updates. Eye 0 only: SmartTarget
		 * advances lock-on state, so running it once per eye would double-step it.
		 * (The reticle position itself is projected per-eye from the locked target in
		 * RenderPredatorTargetingSegment, so the screen-space SmartTargetSightX/Y this
		 * produces isn't used for placement in VR.) projectile_speed 0 = no lead. */
		if (VR_IsIn3DMode() && vr_eye_index == 0)
			SmartTarget(0, 0);
		#endif

		/* ChrisF 19/2/99 Changed this to prevent 'instant' re-targetting. */
		if ((SmartTarget_Object==NULL)||(SmartTarget_Object!=Old_SmartTarget_Object))
		{
			PredSight_LockOnTime = PREDATOR_LOCK_ON_TIME;
			PredSight_Angle = 0;
			/* Think about sound... */
			if (SmartTarget_Object) {
				Sound_Play(SID_PREDATOR_PLASMACASTER_REDTRIANGLES,"h");
			}
		}
		else
		{
			int segmentScale=PredSight_LockOnTime;

		#ifdef AVP_XR
			/* The targeting segments are WORLD-SPACE 3D geometry (RenderPredatorTargetingSegment
			 * places them along the target's view-space direction at a shallow depth), but they
			 * are drawn from MaintainHUD - i.e. after the eye pass has cleared the off-axis
			 * frustum shift for the screen-space HUD. So they were projected about the image
			 * CENTRE while the enemy they sit on was drawn about the eye's real OPTICAL AXIS,
			 * leaving them ~12% of the half-width out, in OPPOSITE directions per eye: the
			 * reticle picked up its own disparity and read as double vision on the Disc,
			 * Shoulder Cannon and Grappling Hook alike (every IsSmartTarget weapon). Reported
			 * on Quest, Air Link and SteamVR together, which is the giveaway that it is the
			 * canted frustum rather than anything runtime-specific.
			 *
			 * Put the world's shift back for these draws only. OGL_SetClipOffset flushes the
			 * triangle batch on change, so the HUD geometry already queued is drawn unshifted
			 * and the segments are drawn shifted - no need to trust draw ordering. Restored
			 * below rather than inside RenderPredatorTargetingSegment, which has six early
			 * returns out of the polygon clippers. */
			if (VR_IsIn3DMode())
				OGL_SetClipOffset(vr_eye_clip_off_x, vr_eye_clip_off_y);
		#endif

			if (segmentScale<=ONE_FIXED)
			{
				RenderPredatorTargetingSegment((PredSight_Angle+1365*2)&4095, segmentScale, PredSight_LockOnTime);
			}

			segmentScale -= PREDATOR_LOCK_ON_TIME/5;
			if (segmentScale<0) segmentScale = 0;
			if (segmentScale<=ONE_FIXED)
			{
				RenderPredatorTargetingSegment((PredSight_Angle+1365)&4095, segmentScale, PredSight_LockOnTime);
			}

			segmentScale -= PREDATOR_LOCK_ON_TIME/5;
			if (segmentScale<0) segmentScale = 0;
			if (segmentScale>ONE_FIXED) segmentScale = ONE_FIXED;

	  		RenderPredatorTargetingSegment(PredSight_Angle, segmentScale, PredSight_LockOnTime);

		#ifdef AVP_XR
			/* Back to a centred frustum: the rest of the HUD is screen-space. */
			if (VR_IsIn3DMode())
				OGL_SetClipOffset(0.0f, 0.0f);
		#endif

			/* Advance the lock-on animation once per frame. MaintainHUD runs per eye in
			 * VR, so gate the state advance to eye 0 or the lock-on plays at 2x speed. */
		#ifdef AVP_XR
			if (!VR_IsIn3DMode() || vr_eye_index == 0)
		#endif
			{
				if (PredSight_LockOnTime>0)
				{
					PredSight_LockOnTime -= NormalFrameTime*PREDATOR_LOCK_ON_SPEED;

					if (PredSight_LockOnTime<0)
					{
						PredSight_LockOnTime = 0;
						/* Locked on - play a sound. */
						if (weaponPtr->WeaponIDNumber==WEAPON_PRED_DISC) {
							Sound_Play(SID_PREDATOR_DISK_TARGET_LOCKED,"h");
						} else if (weaponPtr->WeaponIDNumber==WEAPON_PRED_SHOULDERCANNON) {
							Sound_Play(SID_PREDATOR_PLASMACASTER_TARGET_FOUND,"h");
						}
					}
				}
				else
				{
					PredSight_Angle += (NormalFrameTime>>6);
					PredSight_Angle &= 4095;
				}
			}
		}
	}
	{
		extern int HUDFontsImageNumber;
	  	HUDImageDesc imageDesc;
	  	
		imageDesc.ImageNumber = HUDFontsImageNumber;
		imageDesc.TopLeftX = (ScreenDescriptorBlock.SDB_Width-16)/2;
		imageDesc.TopLeftY = (ScreenDescriptorBlock.SDB_Height-14)/2;
		#ifdef AVP_XR
		/* In VR, attach the tri-crosshair to the weapon controller aim
		 * (GunMuzzleSightX/Y), exactly like the Marine crosshair, instead of locking
		 * it to screen centre. GunMuzzleSightX/Y is maintained for every Predator
		 * weapon (melee resets it to screen centre, so melee still shows a centred
		 * reticle). Zoom magnification is applied where GunMuzzleSightX/Y is computed
		 * (avpview.c), so it already tracks the magnified world/dots here. The image
		 * is 17x15, so offset by half to centre it on the aim. */
		imageDesc.TopLeftX = (GunMuzzleSightX>>16) - 8;
		imageDesc.TopLeftY = (GunMuzzleSightY>>16) - 7;
		/* The right (second) eye's crosshair lands a few HUD pixels too far right
		 * versus the left eye; nudge it back left so the two eyes converge. Tunable:
		 * increase to move further left, decrease (or 0) if it overshoots. */
		if (vr_eye_index != 0)
		{
			const int VR_CROSSHAIR_RIGHTEYE_NUDGE_X = 12;
			imageDesc.TopLeftX -= VR_CROSSHAIR_RIGHTEYE_NUDGE_X;
		}
		#endif
		imageDesc.TopLeftU = 1;
		imageDesc.TopLeftV = 51;
		imageDesc.Height = 15;
		imageDesc.Width = 17;
		imageDesc.Scale = ONE_FIXED;
		imageDesc.Translucency = 255;
		imageDesc.Red = 255;
		imageDesc.Green = 255;
		imageDesc.Blue = 255;

		Draw_HUDImage(&imageDesc);
	}
}
void DrawWristDisplay(void)
{
	extern HMODELCONTROLLER PlayersWeaponHModelController;
	SECTION_DATA *sectionPtr;

 	char *sectionName[]= {"Dum bar display","Dum 1 display","Dum 2 display","Dum 3 display","Dum 4 display"};

 	sectionPtr = NULL;
	#ifdef AVP_XR
	/* Take the anchor from the LEFT-hand rig when the hands are split. The display
	   hangs off the left arm, and the primary rig's copy of that limb is still solved
	   against the RIGHT controller (pass 2 only marks it not-drawn), so reading it
	   there left the charge bar floating in front of the eye and tracking the right
	   hand instead of sitting on the amulet. */
	{
		extern SECTION_DATA *VR_LeftRigSection(const char *name);
		sectionPtr = VR_LeftRigSection(sectionName[0]);
	}
	#endif
	if (!sectionPtr)
		sectionPtr=GetThisSectionData(PlayersWeaponHModelController.section_data,sectionName[0]);
	if (!sectionPtr) return;
	
	{
		VECTORCH wo = sectionPtr->World_Offset;
		MATRIXCH wm = sectionPtr->SecMat;
		#ifdef AVP_XR
		{
			/* Left Handed: the arm was solved in mirrored space - reflect the display
			   back with it (VR_LH_HandsSwapped, avpview.c). */
			extern int  VR_LH_RenderMirrorActive(void);
			extern void VR_LH_ReflectPointV(VECTORCH *v);
			extern void VR_LH_ReflectRows(MATRIXCH *m);
			if (VR_LH_RenderMirrorActive()) {
				VR_LH_ReflectPointV(&wo);
				VR_LH_ReflectRows(&wm);
			}
		}
		#endif
		RenderPredatorPlasmaCasterCharge(PlayerStatusPtr->PlasmaCasterCharge, &wo, &wm);
	}
	#if 0
   	for (int i=0; i<5; i++)
   	{
   		DECAL CurrentDecal;	
		extern MODULE *playerPherModule;
		int z= 0,halfWidth=50,halfHeight=50;


 		sectionPtr=GetThisSectionData(PlayersWeaponHModelController.section_data,sectionName[i]);
		if (!sectionPtr) return;
	
		CurrentDecal.DecalID = DECAL_PREDATOR_BLOOD;

 		CurrentDecal.Vertices[0].vx = -halfWidth;
		CurrentDecal.Vertices[0].vz = -halfHeight;
		CurrentDecal.Vertices[0].vy = z;
		RotateVector(&(CurrentDecal.Vertices[0]),&sectionPtr->SecMat);
		CurrentDecal.Vertices[0].vx += sectionPtr->World_Offset.vx;
		CurrentDecal.Vertices[0].vy += sectionPtr->World_Offset.vy;
		CurrentDecal.Vertices[0].vz += sectionPtr->World_Offset.vz;


		CurrentDecal.Vertices[1].vx = halfWidth;
		CurrentDecal.Vertices[1].vz = -halfHeight;
		CurrentDecal.Vertices[1].vy = z;
		RotateVector(&(CurrentDecal.Vertices[1]),&sectionPtr->SecMat);
		CurrentDecal.Vertices[1].vx += sectionPtr->World_Offset.vx;
		CurrentDecal.Vertices[1].vy += sectionPtr->World_Offset.vy;
		CurrentDecal.Vertices[1].vz += sectionPtr->World_Offset.vz;

		CurrentDecal.Vertices[2].vx = halfWidth;
		CurrentDecal.Vertices[2].vz = halfHeight;
		CurrentDecal.Vertices[2].vy = z;
		RotateVector(&(CurrentDecal.Vertices[2]),&sectionPtr->SecMat);
		CurrentDecal.Vertices[2].vx += sectionPtr->World_Offset.vx;
		CurrentDecal.Vertices[2].vy += sectionPtr->World_Offset.vy;
		CurrentDecal.Vertices[2].vz += sectionPtr->World_Offset.vz;

		CurrentDecal.Vertices[3].vx = -halfWidth;
		CurrentDecal.Vertices[3].vz = halfHeight;
		CurrentDecal.Vertices[3].vy = z;
		RotateVector(&(CurrentDecal.Vertices[3]),&sectionPtr->SecMat);
		CurrentDecal.Vertices[3].vx += sectionPtr->World_Offset.vx;
		CurrentDecal.Vertices[3].vy += sectionPtr->World_Offset.vy;
		CurrentDecal.Vertices[3].vz += sectionPtr->World_Offset.vz;

		CurrentDecal.ModuleIndex = playerPherModule->m_index;

		CurrentDecal.UOffset = 0;
		
		RenderDecal(&CurrentDecal);
	}
	#endif
}
void RotateVertex(VECTOR2D *vertexPtr, int theta)
{
	int vx,vy;
	int sin = GetSin(theta);
	int cos = GetCos(theta);

	vx = MUL_FIXED(vertexPtr->vx,cos) - MUL_FIXED(vertexPtr->vy,sin);
	vy = MUL_FIXED(vertexPtr->vx,sin) + MUL_FIXED(vertexPtr->vy,cos);

	vertexPtr->vx = vx;
	vertexPtr->vy = vy;
}	



/*KJL********
* ALIEN HUD *
********KJL*/

static void HandleAlienWeapon(void)
{
	PLAYER_WEAPON_DATA *weaponPtr;
	TEMPLATE_WEAPON_DATA *twPtr;
	extern int Alien_Visible_Weapon;
    
    /* access the extra data hanging off the strategy block */
	PLAYER_STATUS *playerStatusPtr= (PLAYER_STATUS *) (Player->ObStrategyBlock->SBdataptr);
    GLOBALASSERT(playerStatusPtr);
    	
	{
		/* player's current weapon */
    	GLOBALASSERT(playerStatusPtr->SelectedWeaponSlot<MAX_NO_OF_WEAPON_SLOTS);
        
        /* init a pointer to the weapon's data */
        weaponPtr = &(playerStatusPtr->WeaponSlot[playerStatusPtr->SelectedWeaponSlot]);
        twPtr = &TemplateWeapon[weaponPtr->WeaponIDNumber];
    }
	
	//PositionPlayersWeapon();

	{
		extern void RenderThisDisplayblock(DISPLAYBLOCK *dbPtr);
		
		/* draw 3d muzzle flash */
		if ((twPtr->MuzzleFlashShapeName != NULL)
		  &&(!twPtr->PrimaryIsMeleeWeapon)
		  &&(weaponPtr->CurrentState == WEAPONSTATE_FIRING_PRIMARY) )
			RenderThisDisplayblock(&PlayersWeaponMuzzleFlash);
		
		/* draw 3d weapon */
		/* if there is no shape name then return */
		if (twPtr->WeaponShapeName == NULL) return;
			RenderThisDisplayblock(&PlayersWeapon);
		
	}
	//if ((twPtr->PrimaryIsMeleeWeapon)&&
	if ((weaponPtr->WeaponIDNumber == WEAPON_ALIEN_CLAW)&&(Alien_Visible_Weapon==0))
	{
		GunMuzzleSightX = (ScreenDescriptorBlock.SDB_Width<<15);
		GunMuzzleSightY = (ScreenDescriptorBlock.SDB_Height<<15);
	}
	else
	{
	    SmartTarget(twPtr->SmartTargetSpeed,0);
		/* aim gun sight */ 
	    {
	    	int aimingSpeed=twPtr->GunCrosshairSpeed * NormalFrameTime;
	        AimGunSight(aimingSpeed,twPtr);
		}
	}

}

#if DO_ALIEN_OVERLAY

static void UpdateAlienStatusValues(void)
{
    /* access the extra data hanging off the strategy block */
	PLAYER_STATUS *playerStatusPtr= (PLAYER_STATUS *) (Player->ObStrategyBlock->SBdataptr);
    GLOBALASSERT(playerStatusPtr);
	{
    	int value=playerStatusPtr->Health>>16;	/* stored in 16.16 so shift down */
        ValueOfHUDDigit[ALIEN_HUD_HEALTH_UNITS]=value%10;
		value/=10;
        ValueOfHUDDigit[ALIEN_HUD_HEALTH_TENS]=value%10;
        value/=10;
		ValueOfHUDDigit[ALIEN_HUD_HEALTH_HUNDREDS]=value%10;
	}
}

#endif

static void DrawAlienTeeth(void)
{
	/* KJL 14:51:00 08/10/98 - test if bite attack is possible */
	{
		extern STRATEGYBLOCK *GetBitingTarget(void);
		if(GetBitingTarget()) 
		{
			if (AlienTeethOffset<ONE_FIXED)
			{
				AlienTeethOffset += NormalFrameTime*2;
			}
			if (AlienTeethOffset>ONE_FIXED)
			{
				AlienTeethOffset = ONE_FIXED;
			} 
		}
		else
		{
			if (AlienTeethOffset>0)
			{
				AlienTeethOffset -= NormalFrameTime;
			}
			if (AlienTeethOffset<0)
			{
				AlienTeethOffset = 0;
			} 
		}
	}

	if (AlienTeethOffset)
	{
		int offsetY;

	   	DISPLAYBLOCK displayblock;

	   	displayblock.ObMat=Global_VDB_Ptr->VDB_Mat;
		TransposeMatrixCH(&displayblock.ObMat);
	   	displayblock.name=NULL;
	   	displayblock.ObEuler.EulerX=0;
	   	displayblock.ObEuler.EulerY=0;
	   	displayblock.ObEuler.EulerZ=0;
	   	displayblock.ObFlags=ObFlag_ArbRot;
	   	displayblock.ObFlags2=0;
	   	displayblock.ObFlags3=0;
	   	displayblock.ObNumLights=0;
	   	displayblock.ObRadius=0;
	   	displayblock.ObMaxX=0;
	   	displayblock.ObMinX=0;
	   	displayblock.ObMaxY=0;
	   	displayblock.ObMinY=0;
	   	displayblock.ObMaxZ=0;
	   	displayblock.ObMinZ=0;
	   	displayblock.ObTxAnimCtrlBlks=NULL;
	   	displayblock.ObEIDPtr=NULL;
	   	displayblock.ObMorphCtrl=NULL;
	   	displayblock.ObStrategyBlock=NULL;
	   	displayblock.ShapeAnimControlBlock=NULL;
	   	displayblock.HModelControlBlock=NULL;
	   	displayblock.ObMyModule=NULL;		
	   	displayblock.SpecialFXFlags = 0;
	   	displayblock.SfxPtr=0;
	   
	   	offsetY = MUL_FIXED(GetSin(AlienTeethOffset/64),80);



	   	displayblock.ObShape=GetLoadedShapeMSL("uppertuth@tongue");
	   	displayblock.ObWorld.vx = 0;
	   	displayblock.ObWorld.vy = -200+offsetY;
	   	displayblock.ObWorld.vz = 80;
	   	displayblock.ObView = displayblock.ObWorld;
	   	{
	   		MATRIXCH myMat = Global_VDB_Ptr->VDB_Mat;
	   		TransposeMatrixCH(&myMat);
	   		RotateVector(&(displayblock.ObWorld), &(myMat));	
	   		displayblock.ObWorld.vx += Global_VDB_Ptr->VDB_World.vx;
	   		displayblock.ObWorld.vy += Global_VDB_Ptr->VDB_World.vy;
	   		displayblock.ObWorld.vz += Global_VDB_Ptr->VDB_World.vz;
	   	}

		RenderThisDisplayblock(&displayblock);  

	   	displayblock.ObShape=GetLoadedShapeMSL("lowertuth@tongue");
	   	displayblock.ObWorld.vx = 0;
	   	displayblock.ObWorld.vy = 200-offsetY;
	   	displayblock.ObWorld.vz = 80;
	   	displayblock.ObView = displayblock.ObWorld;
	   	{
	   		MATRIXCH myMat = Global_VDB_Ptr->VDB_Mat;
	   		TransposeMatrixCH(&myMat);
	   		RotateVector(&(displayblock.ObWorld), &(myMat));	
	   		displayblock.ObWorld.vx += Global_VDB_Ptr->VDB_World.vx;
	   		displayblock.ObWorld.vy += Global_VDB_Ptr->VDB_World.vy;
	   		displayblock.ObWorld.vz += Global_VDB_Ptr->VDB_World.vz;
	   	}

		RenderThisDisplayblock(&displayblock);  
	}


}



/*KJL**************
* Some useful fns *
**************KJL*/

/* returns approx. magnitude */
int Fast2dMagnitude(int dx, int dy)
{
	if (dx<0) dx = -dx;
	if (dy<0) dy = -dy;
	
	if (dx>dy)
		return dx+dy/3;
	else
		return dy+dx/3;
}
 


/*KJL*************************
* On screen messaging system *
*************************KJL*/

extern void NewOnScreenMessage(unsigned char *messagePtr)
{
	GADGET_NewOnScreenMessage( messagePtr );	
}

static void AimGunSight(int aimingSpeed, TEMPLATE_WEAPON_DATA *twPtr)
{
	int dx,dy,mag;
	int targetX,targetY;
    int boundary = twPtr->SmartTargetRadius*(ScreenDescriptorBlock.SDB_Height/2);

	/* setup target */
    targetX = SmartTargetSightX;
    targetY = SmartTargetSightY;
    
    /* restrict target to a bounding box */
    {
    	int leftBoundary = (ScreenDescriptorBlock.SDB_Width<<15) - boundary;
        int rightBoundary = (ScreenDescriptorBlock.SDB_Width<<15) + boundary;
	 
	    if (targetX<leftBoundary) targetX=leftBoundary;
    	else if (targetX>rightBoundary)	targetX=rightBoundary;
    }
    {
    	int topBoundary = (ScreenDescriptorBlock.SDB_Height<<15) - boundary;
        int bottomBoundary = (ScreenDescriptorBlock.SDB_Height<<15) + boundary;
	    
	    if (targetY<topBoundary) targetY=topBoundary;
    	else if (targetY>bottomBoundary) targetY=bottomBoundary;
    }   
	    
    dx = targetX-GunMuzzleSightX;
  	dy = targetY-GunMuzzleSightY;
    mag = Fast2dMagnitude(dx,dy);
	
    /* return if no need to move sight */
	if (mag==0) return;
    
    /* move the sight */
	if (aimingSpeed)
	{
		dx = WideMulNarrowDiv(aimingSpeed,dx,mag);
		dy = WideMulNarrowDiv(aimingSpeed,dy,mag);
	    GunMuzzleSightX += dx;
		GunMuzzleSightY += dy;

	    /* if overshoot target, move sight back */
		if ( (dx>0 && GunMuzzleSightX>targetX) || (dx<0 && GunMuzzleSightX<targetX)	)
		{
	    	GunMuzzleSightX = targetX;
	    }
		if ( (dy>0 && GunMuzzleSightY>targetY) || (dy<0 && GunMuzzleSightY<targetY)	)
		{
	    	GunMuzzleSightY = targetY;
	    }
	}
	else
	{
		GunMuzzleSightX = targetX;
		GunMuzzleSightY = targetY;
	}
	return;
}

/* returns approx. 9 times the magnitude of the vector */
int Fast3dMagnitude(VECTORCH *v)
{
	int dx,dy,dz;

	dx = v->vx;
	if (dx<0) dx = -dx;
	
	dy = v->vy;
	if (dy<0) dy = -dy;
	
	dz = v->vz*3;	 	 
	if (dz<0) dz = -dz;
						 
	{
		int temp;
		
		if (dx>dy)
			temp = 3*dx+dy;
		else
			temp = 3*dy+dx;
		
		if (temp>dz)
			return 3*temp+dz;
		else
			return 3*dz+temp;
	}
}

static const float ZoomLevels[] = {1.0f,0.4f,0.1f,0.02f};

void MaintainZoomingLevel(void)
{			  
	int i;
	float deltaZoom;
	float requestedZoomScale;

	i = 0;
	while (CameraZoomScale<=ZoomLevels[++i]);


	deltaZoom = (ZoomLevels[i-1] - ZoomLevels[i])*(float)NormalFrameTime/32768.0f;
//	textprint("deltaZoom %f, zone %d\n",deltaZoom,i);

   	requestedZoomScale = ZoomLevels[CameraZoomLevel];

	if (requestedZoomScale<CameraZoomScale)
	{
		if (CameraZoomScale==ZoomLevels[i-1]) Sound_Play(SID_PRED_ZOOM_IN,"h");
		
		CameraZoomScale -= deltaZoom;
		if (CameraZoomScale<ZoomLevels[i]) CameraZoomScale = ZoomLevels[i];
		DrawScanlineOverlay = 1;
		ScanlineLevel = (CameraZoomScale - ZoomLevels[i-1])/(ZoomLevels[i]-ZoomLevels[i-1]);

	}
	else if (requestedZoomScale>CameraZoomScale)
	{
		#if 0
		CameraZoomScale += deltaZoom;
		if (requestedZoomScale<CameraZoomScale) 
		#endif
		CameraZoomScale = requestedZoomScale;
		DrawScanlineOverlay = 1;
		ScanlineLevel=1.0f;
		Sound_Play(SID_PRED_ZOOM_OUT,"h");
	}
	else
	{
		DrawScanlineOverlay = 0;
	}

//	textprint("ScanlineLevel %f\n",ScanlineLevel);


}
