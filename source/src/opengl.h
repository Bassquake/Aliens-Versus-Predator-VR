#ifndef AVP_OPENGL_H
#define AVP_OPENGL_H

#include "kshape.h"

void InitOpenGL();
void ThisFramesRenderingHasBegun();
void ThisFramesRenderingHasFinished();
void D3D_SkyPolygon_Output(POLYHEADER *inputPolyPtr, RENDERVERTEX *renderVerticesPtr);
void D3D_DrawBackdrop();
void D3D_FadeDownScreen(int brightness, int colour);
void RenderString(char *stringPtr, int x, int y, int colour);
void RenderStringCentred(char *stringPtr, int centreX, int y, int colour);
void RenderStringVertically(char *stringPtr, int centreX, int bottomY, int colour);
void D3D_DecalSystem_Setup();
void D3D_DecalSystem_End();
void FlushRenderBuffer(void);
void SecondFlushD3DZBuffer();
void D3D_PlayerDamagedOverlay(int intensity);
void D3D_PredatorScreenInversionOverlay();
void D3D_ScreenInversionOverlay();
void D3D_DrawColourBar(int yTop, int yBottom, int rScale, int gScale, int bScale);
void InitGameShader(void);
void RestoreGameShaderState(void);
/* Off-axis (asymmetric) frustum shift in NDC, added to gl_Position.xy * w by the
 * game vertex shader. Zero everywhere except the VR eye pass, which sets it per eye
 * so the headset frustum is rendered exactly as the runtime reports it. */
void OGL_SetClipOffset(float x, float y);
void OGL_SetRigPrecision(float k);
void OGL_RegenerateMipmaps(void);

/* Texture filtering settings, driven by the AV Options menu. All three are 0 by
   default, and 0 reproduces the port's behaviour from before they existed (see
   the note in opengl.c — the profile blob stores them in previously-zero bytes,
   so 0 has to mean "as before"). Applied to already-loaded textures by
   OGL_ApplyTextureFilterSettings, which ThisFramesRenderingHasBegun calls
   whenever one of them changes. */
extern int AnisotropicFilterIndex; /* 0=16x(default) 1=8x 2=4x 3=2x 4=off       */
extern int TextureFilterIndex;     /* 0=trilinear(default) 1=bilinear 2=nearest */
extern int NPOTMipmapsEnabled;     /* 0=off(default) 1=on                       */
void OGL_ApplyTextureFilterSettings(void);

#ifndef __ANDROID__
/* Desktop MSAA. The frame is rendered into a multisampled FBO at window
   resolution and blitted down onto the backbuffer at present time.
   Gated by MSAASampleIndex (0 = off → these are no-ops, native rendering).
   Replaced the FSR 1 upscaler, which hooked the same three points. */
void MSAA_SetOutputSize(int w, int h); /* window size; call on (re)size            */
void MSAA_BeginFrame(void);            /* bind the MS FBO before the scene renders */
void MSAA_Resolve(void);               /* resolve the MS FBO to the backbuffer     */
void MSAA_AbortFrame(void);            /* discard a pending FBO (e.g. menu present)*/
#endif

/* ---- VR controller bindings ------------------------------------------------
 *
 * Every remappable gameplay action, and every physical control it can be put on.
 * The consumer sites call VR_Action(VR_ACT_x) instead of reading a specific
 * xr_*_pressed global, so a binding change takes effect with no other plumbing.
 *
 * LEVEL vs EDGE is a property of the SOURCE, not of the action, and the two are
 * not interchangeable. The triggers, grips, A/B/Y and the stick clicks report
 * "held"; X and the stick up/down report a press EDGE (one frame per press).
 * Binding a hold-style action such as Jetpack to an edge source therefore gives a
 * single tick rather than continuous thrust. The defaults below keep every action
 * on the kind of source it was written for, which is why they match the original
 * hard-coded bindings exactly. */
enum VR_ACTION {
    VR_ACT_FIRE_PRIMARY = 0,
    VR_ACT_FIRE_SECONDARY,
    VR_ACT_JUMP,
    VR_ACT_CROUCH,
    VR_ACT_OPERATE,
    VR_ACT_VISION,
    VR_ACT_TAUNT,
    VR_ACT_SPECIAL,        /* Marine jetpack / Predator disc recall */
    VR_ACT_FLARE,          /* Marine flare, an edge action */
    VR_ACT_NEXT_WEAPON,
    VR_ACT_PREV_WEAPON,
    /* Marine and Predator manual reload (A Hold by default). Replaced the old
       "touch the controllers together" gesture. Appended, so it lands in the 12th and
       last slot of the profile's VRBindingPlus1[3][12]; profiles written before it
       have a zero there and get the default. */
    VR_ACT_RELOAD,
    /* Alien wall climb: grab a climbable surface / let go. Appended 2026-10-10. Left
       Grip by default since 2026-10-17; it was B, shared with Jump (VR_ACTIONS_MAY_SHARE),
       which reproduced the original jump + forward grab. Stored outside VRBindingPlus1[3][12], which this
       13th action no longer fits - see VRClimbBindingPlus1 in avp_userprofile.h. */
    VR_ACT_CLIMB,
    VR_ACT_COUNT
};

/* Two actions that may sit on the same control. Everything else is kept to one action
   per control (the menu skips a taken control and the profile loader rejects a set with
   duplicates). CLIMB is exempt with ANY action: it is an extra meaning layered on a
   control rather than a competing one - grab the wall in front, if there is one - so it
   can ride on Jump (its default, where pmove.c also wants forward held) or on Crouch's
   stick click or anything else, and that action still does its own job. */
#define VR_ACTIONS_MAY_SHARE(a, b) ((a) == VR_ACT_CLIMB || (b) == VR_ACT_CLIMB)

enum VR_SOURCE {
    VR_SRC_NONE = 0,
    VR_SRC_R_TRIGGER,
    VR_SRC_R_GRIP,
    VR_SRC_A,
    VR_SRC_B,
    VR_SRC_L_TRIGGER,
    VR_SRC_L_GRIP,
    VR_SRC_X,
    VR_SRC_Y,
    VR_SRC_L_STICK_CLICK,
    VR_SRC_R_STICK_UP,
    VR_SRC_R_STICK_DOWN,
    /* Appended, never inserted: a stored binding is a source INDEX, so putting a new
       one in the middle would silently re-point every saved binding after it. */
    VR_SRC_R_STICK_CLICK,
    /* Stick directions. "Left" is the MOVEMENT stick and "Right" the TURN stick, so
       they follow Swap Joysticks the same way the original Right Stick Up/Down always
       have. Each reads as held while pushed past 0.6 and released below 0.3. A
       direction bound to an action stops doing its built-in job (moving or turning that
       way) - see VR_StickDirIsBound. */
    VR_SRC_L_STICK_UP,
    VR_SRC_L_STICK_DOWN,
    VR_SRC_L_STICK_LEFT,
    VR_SRC_L_STICK_RIGHT,
    VR_SRC_R_STICK_LEFT,
    VR_SRC_R_STICK_RIGHT,
    VR_SRC_COUNT
};

/* HOLD bindings. A binding value is a VR_SOURCE, optionally with VR_BIND_HOLD set:
   "A Hold" fires once A has been held past the long-press threshold
   (INPUT_LONG_PRESS_SECS, 0.5s), so one control can carry two actions - a tap and a
   hold. When a control has BOTH, its plain binding fires on a quick release instead
   of on the press, since a press cannot yet tell which of the two it will become.
   A control with no Hold binding behaves exactly as it always did.

   A FLAG rather than a second run of source values so every existing value - and
   every saved profile, which stores them +1 in a byte - keeps its meaning; nothing
   before this ever set the bit. 0x40 is clear of any source index.

   Not offered on X - on PCVR it is already a staged hold of its own (taunt / mission
   log / pause), since SteamVR keeps the menu button - nor on any stick direction. */
#define VR_BIND_HOLD          0x40
#define VR_BIND_SRC(v)        ((v) & ~VR_BIND_HOLD)
#define VR_BIND_IS_HOLD(v)    (((v) & VR_BIND_HOLD) != 0)
#define VR_SOURCE_IS_STICK_DIR(s) ((s) == VR_SRC_R_STICK_UP || (s) == VR_SRC_R_STICK_DOWN \
                                   || ((s) >= VR_SRC_L_STICK_UP && (s) <= VR_SRC_R_STICK_RIGHT))
#define VR_SOURCE_CAN_HOLD(s) ((s) > VR_SRC_NONE && (s) < VR_SRC_COUNT \
                               && (s) != VR_SRC_X && !VR_SOURCE_IS_STICK_DIR(s))
/* A stored value is usable: a real source, and the Hold flag only where it can apply. */
#define VR_BINDING_VALID(v)   ((v) >= 0 && VR_BIND_SRC(v) < VR_SRC_COUNT                                && (((v) & ~(VR_BIND_HOLD | 0x3F)) == 0)                                && (!VR_BIND_IS_HOLD(v) || VR_SOURCE_CAN_HOLD(VR_BIND_SRC(v))))

/* Bindings are PER SPECIES: each plays differently enough to want its own layout,
   and the three menus mirror the per-species key configuration the flat game already
   has. Indexed [AvP.PlayerType][action] - I_Marine/I_Predator/I_Alien are 0/1/2, so
   the player type indexes this directly. Menu-editable, profile-stored. */
#define VR_SPECIES_COUNT 3
extern int VRBinding[VR_SPECIES_COUNT][VR_ACT_COUNT];

/* The same table as first shipped. The Controller Configuration menu marks whichever
   value matches it as "(Default)", so a player who has remapped something can always
   see what it started as. */
extern const int VRBindingDefault[VR_SPECIES_COUNT][VR_ACT_COUNT];

/* Current state of whatever is bound to this action. 0 when unbound. */
extern int VR_Action(int action);

/* The same binding read as a short tap or as a hold past ~0.5s - the headset
   counterpart of Pad_ActionTapShort / Pad_ActionLong. Used for the Predator's vision
   control, which taps to cycle vision mode and holds to step the zoom. Reading the
   BINDING rather than a fixed button means rebinding moves both together. */
extern int VR_ActionTapShort(int action);

/* Climb is NEVER a Hold binding (user decision, 2026-10-10). A Hold fights "Climb by
   keeping button pressed?" - the climb would start half a second into the press and the
   two notions of "held" overlap - and on a control another action shares it turns that
   action into a tap-on-release. So the menu does not offer one on the Climb row, in
   either mode, and this converts an existing one to the same control without Hold -
   always possible, since Climb may share any control. Called after a profile loads,
   and when the hold-to-climb option changes (harmless either way). */
extern void VR_ClimbBindingDropHold(void);

/* "Grip Weapon With Opposing Grip Button": whether Left Grip may be bound to this
   species' action, and the clean-up when the option is on (main.c). */
extern int  VR_LeftGripBindable(int species, int action);
extern void VR_DropLeftGripBindings(void);
extern int VR_ActionLong(int action);

/* World Scale, as a menu setting.
 *
 * The menu system's sliders are integer-only, so the setting is an INDEX and the scale
 * is derived from it: 1.00 + index*0.05, giving 1.00 .. 1.50 in 0.05 steps.
 * VR_WORLD_SCALE_DEFAULT_INDEX is 1.30. Keep the three in step - the range is stated
 * once here and everything else derives from it.
 *
 * The range was 0.10 .. 3.00 while it was being tuned. It is narrowed to the band that
 * is actually usable: below 1.00 the character/reach scaling stands down entirely (all
 * of it is gated on > 1.001) so the low half of the slider only shrank the player
 * against an unscaled world, and the far end was never playable.
 *
 * Changing MIN or STEP RE-MEANS EVERY STORED INDEX - the profile keeps the index, not
 * the value (VRWorldScaleIndexPlus1), so an old profile's number now decodes to a
 * different scale. The load-time range check in avp_userprofile.cpp catches anything
 * past the new maximum and falls back to the default; a stored index that still fits
 * silently becomes a different scale, which is the accepted cost of a range change. */
#define VR_WORLD_SCALE_MIN            1.00f
#define VR_WORLD_SCALE_STEP           0.05f
#define VR_WORLD_SCALE_MAX_INDEX      10        /* 1.00 + 10*0.05 = 1.50 */
#define VR_WORLD_SCALE_DEFAULT_INDEX  6         /* 1.00 +  6*0.05 = 1.30 */
#define VR_WorldScaleFromIndex(i)     (VR_WORLD_SCALE_MIN + (i) * VR_WORLD_SCALE_STEP)

extern int   VRWorldScaleIndex;   /* menu-editable, profile-stored */
extern float vr_world_scale;      /* what the eye pass actually multiplies by */

/* "Eye Separation" (VR Comfort & Display): narrows the two eye cameras about the
 * mid-eye point and moves nothing else. World Scale sets eye separation, eye height and
 * movement together; this splits the stereo cue off, so the world can look larger while
 * the player stays the same height. 0% to 200% in 10% steps; the default is index 10
 * (100%), stored +1 in the profile so a zero byte decodes to the default. */
#define VR_EYE_SEP_MAX_INDEX          20        /* 20 * 10% = 200% */
#define VR_EYE_SEP_DEFAULT_INDEX      10        /* 100% */
#define VR_EyeSepFromIndex(i)         ((i) * 0.10f)
extern int   VREyeSeparationIndex;  /* menu-editable, profile-stored */

/* "Sitting Mode" (VR Comfort & Display): 0 = off (default), 1 = on. Lifts a seated head
 * to a standing eye height and keeps the world scale at its standing value; see
 * VR_SittingLiftFor in avpview.c. Profile byte SittingMode. */
extern int   VRSittingMode;
/* VR Comfort & Display "Adjust HUD On X/Y Axis": slider 0..VR_HUD_OFFSET_MAX, centre
   VR_HUD_OFFSET_CENTRE is the default. Each step moves the whole VR HUD by
   VR_HUD_OFFSET_STEP_PX pixels of the HUD's virtual screen (avpview.c); X+ is right,
   Y+ is up. Profile byte HUDOffsetXY. */
#define VR_HUD_OFFSET_MAX      10
#define VR_HUD_OFFSET_CENTRE   5
#define VR_HUD_OFFSET_STEP_PX  40
extern int   VRHudOffsetX;
extern int   VRHudOffsetY;
/* VR Comfort & Display "Show Motion Tracker / Health And Armour / Ammo": 0 = On
   (default), 1 = Off. Read by MaintainHUD (hud.c) and only while the headset is
   presenting, since flat builds do not offer the rows. Profile byte VRHudHideBits. */
extern int   VRHudHideTracker;
extern int   VRHudHideHealth;
extern int   VRHudHideAmmo;
/* VR Comfort & Display "Silence Motion Tracker": 0 = No (default), 1 = Yes. Mutes the
   tracker's click and pings and its controller pulse (hud.c). Bit 8 of VRHudHideBits. */
extern int   VRHudSilenceTracker;

/* VR render diagnostics, compiled IN. Same dev-tool pattern as the two tuners: set to 1,
 * rebuild, and the diagnostics are on with no launch argument and no config file.
 *
 * That matters on QUEST specifically. The runtime switches - -vrdiag / --vrdiag / -D and
 * AVP_VR_DIAG - need a launch path that can pass an argument or an environment variable,
 * and an Android app started from the headset's library gets neither. Editing config.cfg
 * on the device to reach it is possible but awkward, so for on-device work this define is
 * the practical route; the runtime switches remain for PCVR, where redirecting a log is
 * easy anyway.
 *
 * ORs with the runtime flag rather than replacing it, so a build with this on cannot be
 * turned off by the absence of an argument.
 *
 * DELIBERATELY OUTSIDE the #ifdef AVP_XR below, so this is the ONE line in the tree that
 * defines it and every target sees it. It used to live inside the guard with a matching
 * #ifndef fallback in main.c for non-VR builds - and that fallback, sitting right beside
 * "int vr_diag_enabled = AVP_VR_DIAG;", read exactly like the switch. Editing it did
 * nothing, because opengl.h is included first and had already defined the macro.
 *
 * What it enables (all one-shot or capped, so there is no steady-state cost):
 *   XR: reference spaces supported   which spaces the runtime offers
 *   VR scale:                        eyeline scale, IPD, units-per-metre
 *   VR eye0 / VR eye1:               per-eye pose, fov, off-axis shift, ProjX/Y
 *   VR rig:                          first-person rig scale and its inputs (capped at 60)
 *   VR budget:                       work vs frame vs xrWaitFrame, once a second
 * On Quest these reach `adb logcat`. */
#define AVP_VR_DIAG 0


/* True when a VR "Show ..." HUD row (VRHudHideTracker/Health/Ammo/Silence) is set and
   the headset is rendering, so a profile carried to a flat build never hides anything.
   OUTSIDE the AVP_XR block below on purpose: hud.c calls it on every target, and a
   flat build (no AVP_XR) has nothing to hide. Inside it, the flat builds failed to
   link (2026-12-13). */
#ifdef AVP_XR
int VR_IsIn3DMode(void);
#define VR_HudElementHidden(hideFlag) ((hideFlag) && VR_IsIn3DMode())
#else
#define VR_HudElementHidden(hideFlag) 0
#endif

#ifdef AVP_XR
/* Clip-space HUD controls — set during MaintainHUD() in VR, reset afterwards.
   vr_hud_clip_scale: < 1.0 shrinks toward centre (1.0 = no scale).
   vr_hud_offset_x/y: shift entire HUD left/right/up/down in clip space. */
extern float vr_hud_clip_scale;
extern float vr_hud_offset_x;
extern float vr_hud_offset_y;
/* The current eye's off-axis (canted-frustum) correction in NDC, added to the HUD's clip
   coords on top of vr_hud_offset_x/y. Kept separate from those on purpose - the three
   world-direction-to-HUD-pixel inverses rely on it cancelling. See opengl.c. */
extern float vr_eye_clip_off_x;
extern float vr_eye_clip_off_y;

/* Set GL viewport to 640x480 when in VR 2D mode so readback is 1:1. */
void VR_Set2DViewport(void);
/* Returns non-zero during 3D VR gameplay (eye FBOs active, not 2D menu/loading mode). */
int VR_IsIn3DMode(void);
/* HMD horizontal heading for locomotion — ONE_FIXED (65536) scale sin/cos of game yaw.
 * Updated each frame from xr_views; pmove.c uses these to rotate movement velocity. */
extern int xr_hmd_move_sin;
extern int xr_hmd_move_cos;
extern int xr_snap_yaw;

/* Game-space controller hand poses — computed in avpview.c before per-eye loop.
 * vr_right_hand_world/mat are in game world coordinates; ObMat is local-to-world.
 * Valid flags are 0 when the controller is not tracked. */
extern VECTORCH vr_right_hand_world;
extern MATRIXCH  vr_right_hand_mat;
extern int       vr_right_hand_valid;
extern VECTORCH vr_left_hand_world;
extern MATRIXCH  vr_left_hand_mat;
extern int       vr_left_hand_valid;

/* The first-person rig's view scale (VR_WEAPON_VIEW_SCALE times the eyeline ratio),
   published by the eye pass each frame. Any code that poses PlayersWeapon and then
   solves the rig MUST apply this the same way the renderer does, or its solve comes
   out at a different size than the rig on screen. 0 until the first eye pass. */
extern float     vr_weapon_view_scale;

/* --- VR weapon / hand alignment tuning ----------------------------------
 * Nudge the weapon (and its held-hand geometry) relative to the physical
 * right controller. The three offsets are applied in the controller's LOCAL
 * frame, so they move/rotate with your hand. Units are game units
 * (GAME_UNITS_PER_METRE = 2200, so ~2.2 units = 1 mm; 300 units ~= 13 cm).
 *
 *   FORWARD  along the aim/barrel axis. NEGATIVE pulls the weapon back over
 *            the hand (this is the old "pullback"; -300 = the previous 13 cm).
 *   RIGHT    +right / -left across the grip.
 *   UP       +up / -down along the grip.
 *   PITCH_DEG  extra barrel tilt in degrees on top of the fixed +90 barrel
 *              alignment: +tips the muzzle down, -tips it up.
 *
 * Signs/axes depend on the runtime grip pose — if a nudge goes the "wrong"
 * way, flip its sign. Both the visible weapon (avpview.c) and the shot spawn
 * point (weapons.c) read these via VR_ComputeWeaponAnchor(), so they stay in
 * sync. Marine / Predator guns only (the Alien claw rig is placed separately).
 *
 * These four values are the shared DEFAULT. Each weapon sits slightly
 * differently in the hand, so per-weapon overrides live in the
 * vr_weapon_offset[] table in avpview.c — edit a weapon's row there to tune
 * just that gun; anything left at VR_WPN_DEFAULT uses the values below. */
/* In-world hand tuner: set to 1 to build it in, 0 to leave it out entirely.
 *
 * A DEV TOOL, off by default so it cannot be reached in a shipped build. It edits
 * vr_weapon_offset[] and vr_left_hand_trim[] live from inside the game (toggle with
 * left stick click + B; right stick picks a field and changes it; the values are
 * drawn beside the frame rate and logged as VRTUNE lines). It PERSISTS NOTHING -
 * copy the logged rows back into the tables when you are happy with them.
 *
 * Turning it off compiles out the tuner, its HUD readout and its input handling; the
 * tables themselves stay exactly as written here. */

/* How long the weapon takes to ease between the hand-held pose and the released
 * (animated) pose - reloads, medicomp use, shoulder-cannon fire. Without it the
 * weapon jumps between the two in a single frame. */
#define VR_FREE_BLEND_SECS 0.18f

#define AVP_VR_HAND_TUNER 0

/* In-world WORLD SCALE tuner. Same idea and the same cost as the hand tuner above:
 * a dev tool for finding a number on-device, compiled out entirely when 0. Toggled
 * separately so both can be built independently. */
#define AVP_VR_WORLD_TUNER 0

/* In-world TWO-HANDED GRIP tuner (Auto Two-Handed Weapons): where the left hand sits
 * once it has taken hold of a two-handed weapon. Toggle with LEFT STICK CLICK + RIGHT
 * GRIP; the right stick then picks a field (up/down) and changes it (left/right). Per
 * weapon, logged as VRGRIP lines, persists nothing - bake the logged rows into
 * vr_two_hand_grip_adj[] in avpview.c. Its toggle is distinct from the hand tuner's
 * (click + B) and the world-scale tuner's (click + A), so all three can be built in. */
/* In-world FIRST-PERSON SIZE tuner: one multiplier on the size of the arms, hands and
 * weapon (vr_rig_size in avpview.c), applied to the gun rig and the Alien's claws alike.
 * Toggle with LEFT STICK CLICK + RIGHT TRIGGER; the right stick then changes it -
 * left/right by 0.01, up/down by 0.05. Logged as VRSIZE lines, persists nothing - bake
 * the final value into vr_rig_size's initialiser. */
#define AVP_VR_SIZE_TUNER 0

/* Predator hand ROTATION stabiliser (VR). The Predator rig's root sits ~900 units
 * (~40 cm) back from the grip, so the controller's ordinary rotation noise - measured at
 * ~0.02 deg/frame typical, ~0.1 deg in the noisier frames, with the controller held still
 * - is swung through a long forearm right next to the eye and reads as the whole arm
 * shaking. A hard rotation lock made it go away (2026-10-05), which is what identified it.
 *
 * Each hand's orientation is held while the controller stays within
 * VR_HAND_ROT_DEADBAND_DEG of it, eased toward the controller over
 * VR_HAND_ROT_SETTLE_SECS so no permanent offset builds up, and dragged along 1:1 by
 * anything that leaves the band - so deliberate movement is never lagged by more than the
 * band. Applied after two-handed aiming, so the line between the hands is stabilised
 * too. Position is untouched. 0 = off. See VR_StabiliseHandRotation in avpview.c. */
#define VR_PREDATOR_ROT_STABILISE   1

/* VR first-person rig drawn with SUB-UNIT positions. Every HModel section stores its world
 * position in whole game units (SECTION_DATA::World_Offset), recomputed from the root
 * matrix each frame, so any change to that matrix - hand tremor, two-handed aim -
 * re-rounds every section and each piece of the arm flips by up to a unit (~0.4 mm, about
 * half a pixel at forearm range). Measured 2026-10-05: drawn hand 0.1-0.24 mm per-frame
 * jitter in the world against ~0.01 mm controller noise. With this on, sections also keep
 * the fraction the rounding drops (World_Frac) and the renderer adds it back, and the
 * camera translation is rotated in float rather than whole units. Gameplay still uses the
 * integer positions; only drawing changes. VR only; 0 = off. */
#define VR_RIG_SUBUNIT 1

/* The last rounding step of the same kind: each vertex of the rig is rounded to whole
 * view-space units once transformed. With this it rounds to 1/VR_RIG_VIEW_PRECISION of a
 * unit instead (OGL_SetRigPrecision in opengl.c). 1 = off. Kept modest because a few
 * vision-mode effects fade on raw view-space Z past 5000. */
#define VR_RIG_VIEW_PRECISION 4.0f
#define VR_HAND_ROT_DEADBAND_DEG    0.35f
/* 0 = PURE hold: inside the band the matrix is left bit-identical frame to frame. That
 * matters more than it looks - every HModel section stores its world position in whole
 * units, so ANY change to the root matrix, however tiny, re-rounds every section and
 * each piece of the arm flips by up to a unit (~0.4 mm). A slow settle toward the
 * controller kept doing exactly that, and the arms still shook (trace, 2026-10-05). The
 * cost is a static offset of at most the band while the hand is still. */
#define VR_HAND_ROT_SETTLE_SECS     0.0f

#define AVP_VR_GRIP_TUNER 0

#define VR_WEAPON_OFFSET_FORWARD  (-300)   /* was VR_WEAPON_PULLBACK = 300 */
#define VR_WEAPON_OFFSET_RIGHT    0
#define VR_WEAPON_OFFSET_UP       0
#define VR_WEAPON_PITCH_DEG       0
#define VR_WEAPON_ROLL_DEG        0
#define VR_WEAPON_YAW_DEG         0

/* One weapon's alignment offsets (game units; angles in degrees). Same meaning
 * as the VR_WEAPON_OFFSET_* defaults above.
 *
 * All three angles are about the WEAPON's own axes, applied after the barrel fix:
 *   pitch  tips the muzzle up          (about X, the weapon's right)
 *   roll   rotates the weapon clockwise about the barrel
 *   yaw    swings the muzzle outward   (about the weapon's up)
 * Every row of vr_weapon_offset[] spells out all six fields; a row that stops early
 * simply gets 0 for the rest, so shortened rows stay valid. */
typedef struct { int forward, right, up, pitch_deg, roll_deg, yaw_deg; } VR_WEAPON_OFFSET;

/* Fill *out_world / *out_mat with the controller-attached weapon transform for
 * weapon `weaponID` (right-controller pose + that weapon's offsets + barrel
 * alignment). Caller must have checked vr_right_hand_valid. */
void VR_ComputeWeaponAnchor(int weaponID, VECTORCH *out_world, MATRIXCH *out_mat);

/* --- Alien claw rig alignment ---------------------------------------------
 * The claws/tail rig used to have its own VR_CLAW_* constants here. It now takes its
 * trim from vr_weapon_offset[WEAPON_ALIEN_CLAW] in avpview.c, alongside every gun,
 * because that table is what the in-world hand tuner edits - as constants these could
 * only be changed by a rebuild, and the tuner silently did nothing for the Alien.
 * The rig is still POSITIONED differently (from the eye/"Camera Root" offset rather
 * than a gun grip, with no barrel fix); only where its numbers live has changed. */
#endif

#endif
