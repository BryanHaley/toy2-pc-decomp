#pragma once

#include "Common.h"

// Not in the original game: "FPS movement", Buzz moving in the visor with Half-Life's player movement.
//
// The velocity code is a port of Half-Life's pm_shared.c (PM_PlayerMove: friction, accelerate, airaccelerate, jump,
// duck, water) in Half-Life units, stepped at a fixed rate (100 Hz, fps_max 100, by default) whatever the game's frame
// rate, so it behaves like Half-Life at that rate: bunnyhopping, air strafing, wall strafing, surfing, sharking and
// ducktapping come out of the same code. Collision is still Buzz's own (ResolveFooting), so moving platforms, pushing,
// hazards and the rest of the level keep working; the velocity is clipped against whatever that collision blocked.
//
// Toy 2's moves (double jump, spin, ground slam, ziplines, poles, swinging, ledges...) run Buzz's original code for
// the frames they're active; see Buzz::HandleGameplay.
namespace FpsMovement
{
	// Toy 2 world units per Half-Life unit: Buzz's eyes are 12288 above his feet, Half-Life's 64 above the bottom of
	// the player
	const float UNITS = 192.0f;

	struct Command
	{
		float forwardMove; // Half-Life's cmd.forwardmove / sidemove (cl_forwardspeed 400 when held)
		float sideMove;
		int32_t jumpHeld;
		int32_t jumpPresses; // separate presses this frame (mouse wheel notches), each pressed for one step
		int32_t duckHeld;
		int32_t doubleJumpPress; // the double jump button went down this frame (with "separate double jump")
		int32_t jumpDoubleJumps; // jump in the air double jumps (no separate double jump button)
		int32_t autoJump;		 // holding jump jumps again on landing
		float maxSpeed;			 // 0, or a lower cap (pushing a box)
		int32_t rocketBoots;	 // pushed forward along the view, flat (the rocket boots)
		int32_t yaw;			 // the view, Toy 2 angles (4096 a turn); pitch positive looks down
		int32_t pitch;
	};

	struct Environment
	{
		int32_t onGround;
		int32_t onEdge;		// no ground 16 units ahead (Half-Life's edgefriction)
		int32_t waterLevel; // 0 dry, 1 feet, 2 waist, 3 eyes
		int32_t quicksand;	// in quicksand (Toy 2's fluids past water): standing on it, sinking slowly, slowed down
		int32_t slide;		// on a slide (Toy 2's surface 13): no friction, and gravity pulls Buzz down the floor
		float floorNormal[3]; // the floor's unit normal, Half-Life axes (z up), for the slide's pull
		int32_t hover;		  // the gravity boots: hoverVelocity moves Buzz up and down, Half-Life's ground movement across
		float hoverVelocity; // units per second, up
		float baseVelocity[2]; // a conveyor belt's speed under Buzz, flat (Half-Life's basevelocity), units per second
		float windVelocity[2]; // a fan's push, flat, on the ground or in the air (as a trigger_push), units per second
		int32_t canDoubleJump;
		float risenSinceTakeoff; // units above where the last jump left the ground
	};

	struct Player
	{
		float velocity[3]; // units per second: x = world x, y = world z, z = up
		int32_t onGround;
		int32_t oldJump; // Half-Life's oldbuttons & IN_JUMP
		int32_t oldDuck;
		int32_t ducking; // FL_DUCKING: the short hull
		int32_t inDuck;	 // bInDuck: going down
		float duckTime;	 // flDuckTime, ms
		float viewOffset; // view_ofs[2], from the centre of the hull
		int32_t wheelPending;
		int32_t wheelRelease;
		double accumulator;	 // seconds not stepped yet
		float baseVelocity[2]; // the push of a belt or a fan while in it, added to the velocity when it stops
		float extrapolated[3]; // the part of the last frame's move that was ahead of the simulation

		// The speed indicators (Bunnymod XT's speedometer and jumpspeed)
		float prevStepVelocity[3];
		float jumpSpeed;
		float jumpSpeedFade; // seconds left of the green (faster) or red (slower) flash
		int32_t jumpSpeedFaster;

		// This frame's results
		float move[3];	 // units moved
		float feetShift; // units the feet moved up when the hull changed (ducking in the air, ducktapping)
		int32_t jumped;
		int32_t doubleJumped;
	};

	extern Player g_player;
	extern int32_t g_viewYaw; // the visor's view while FPS movement is on, apart from where Buzz's model faces
	extern int32_t g_driving; // Half-Life moved Buzz this frame (not one of Toy 2's moves)

	// FPS movement is on and Buzz is in the visor
	int32_t IsActive();

	// Starts from a Toy 2 velocity (per 1/60 s, y down)
	void SetVelocityFromWorld(Player* player, int32_t velX, int32_t velY, int32_t velZ);
	void GetWorldVelocity(Player* player, int32_t* velX, int32_t* velY, int32_t* velZ);

	void RunFrame(Player* player, const Command* command, const Environment* environment, int32_t frameDelta);

	// Removes the part of the velocity going into a surface, normal in world space (y down); Half-Life's
	// PM_ClipVelocity with an overbounce of 1
	void ClipVelocity(Player* player, float normalX, float normalY, float normalZ);

	// Eye height above the feet, in units (64 standing, 30 ducked)
	float GetEyeHeight(Player* player);

	// The speedometer and jumpspeed, when they're on and FPS movement is in the visor
	void DrawHud();
}
