#include "Modern/FpsMovement.h"

#ifdef APPLY_FIXES

	#include "Modern/ModernSettings.h"
	#include "Toy2/Camera.h"
	#include "Renderer/Renderer.h"
	#include <stdio.h>
	#include <math.h>
	#include <string.h>

// The comments name the pm_shared.c function each part comes from. Half-Life's z is up; here y is the world's z.
namespace FpsMovement
{
	// pm_shared.c
	const float TIME_TO_DUCK = 0.4f;
	const float VEC_DUCK_VIEW = 12.0f;
	const float VEC_VIEW = 28.0f;
	const float HULL_HALF_HEIGHT = 36.0f; // VEC_HULL_MAX
	const float DUCK_HALF_HEIGHT = 18.0f; // VEC_DUCK_HULL_MAX
	const float STOP_EPSILON = 0.1f;
	const float JUMP_GRAVITY = 800.0f; // PM_Jump uses 800, not sv_gravity
	const float AIR_WISHSPEED_CAP = 30.0f;
	const float DUCK_SPEED = 0.333f;
	const float WATER_JUMP_SPEED = 100.0f;
	const float TOY2_FRAMES_PER_SECOND = 60.0f;
	const float JUMPSPEED_FADE = 0.7f; // FADE_DURATION_JUMPSPEED

	Player g_player;
	int32_t g_viewYaw;
	int32_t g_driving;

	struct StepContext
	{
		Player* player;
		const Environment* environment;
		float frameTime;
		float msec;
		float forwardMove;
		float sideMove;
		int32_t jumpHeld;
		int32_t duckHeld;
		int32_t doubleJumpPress;
		int32_t jumpDoubleJumps;
		int32_t autoJump;
		int32_t rocketBoots;
		float maxSpeed;
		float forward[3]; // with pitch, for swimming
		float flatForward[2];
		float right[2];
	};

	float Physics(int32_t which) { return ModernSettings::GetPhysics(which); }

	// Quicksand, as Buzz's own movement has it (UpdateBuzzMovement, UpdateJumpAndGravity): he stands on it, sinks at
	// most 64 a tick (20 units a second), and moves at 256 of his 896. The friction is as much more as still lets him
	// get up to that speed (ground friction past 2x stops Half-Life's accelerate from moving at all).
	const float QUICKSAND_SINK_SPEED = 64 * 60 / UNITS;
	const float QUICKSAND_SPEED_SCALE = 256.0f / 896.0f;
	const float QUICKSAND_FRICTION = 1.5f;

	// Slides: ground friction is scaled by this (none), and gravity's pull along the floor is added
	const float SLIDE_FRICTION = 0;

	// The rocket boots push Buzz along the view at up to his rocket boots speed, 2048 a tick (640 units a second,
	// UpdateRocketBoots), on top of the usual movement. Half-Life's accelerate (10) gets there in a tenth of a second
	// and holds it against ground friction.
	const float ROCKET_BOOTS_SPEED = 2048 * 60 / UNITS;
	const float ROCKET_BOOTS_ACCELERATE = 10.0f;

	int32_t IsActive() { return ModernSettings::IsFpsMovement() && (Toy2::Camera::g_cameraState == 3 || Toy2::Camera::g_cameraState == 4); }

	void SetVelocityFromWorld(Player* player, int32_t velX, int32_t velY, int32_t velZ)
	{
		const float scale = TOY2_FRAMES_PER_SECOND / UNITS;

		player->velocity[0] = velX * scale;
		player->velocity[1] = velZ * scale;
		player->velocity[2] = -velY * scale;
		player->extrapolated[0] = 0;
		player->extrapolated[1] = 0;
		player->extrapolated[2] = 0;
	}

	void GetWorldVelocity(Player* player, int32_t* velX, int32_t* velY, int32_t* velZ)
	{
		const float scale = UNITS / TOY2_FRAMES_PER_SECOND;

		*velX = (int32_t)(player->velocity[0] * scale);
		*velY = (int32_t)(-player->velocity[2] * scale);
		*velZ = (int32_t)(player->velocity[1] * scale);
	}

	float GetEyeHeight(Player* player) { return (player->ducking ? DUCK_HALF_HEIGHT : HULL_HALF_HEIGHT) + player->viewOffset; }

	float Length3(const float* v) { return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }

	// PM_CheckVelocity
	void CheckVelocity(Player* player)
	{
		float maxVelocity = Physics(ModernSettings::PHYS_MAXVELOCITY);

		for (int32_t i = 0; i < 3; i++)
		{
			if (player->velocity[i] != player->velocity[i])
				player->velocity[i] = 0;

			if (player->velocity[i] > maxVelocity)
				player->velocity[i] = maxVelocity;
			else if (player->velocity[i] < -maxVelocity)
				player->velocity[i] = -maxVelocity;
		}
	}

	void ClipVelocity(Player* player, float normalX, float normalY, float normalZ)
	{
		// To Half-Life axes
		float normal[3] = { normalX, normalZ, -normalY };
		float backoff = player->velocity[0] * normal[0] + player->velocity[1] * normal[1] + player->velocity[2] * normal[2];

		// Only what goes into the surface
		if (backoff >= 0)
			return;

		// The part of the last frame's move shown ahead of the simulation went into the surface too
		player->extrapolated[0] = 0;
		player->extrapolated[1] = 0;
		player->extrapolated[2] = 0;

		for (int32_t i = 0; i < 3; i++)
		{
			player->velocity[i] -= normal[i] * backoff;

			if (player->velocity[i] > -STOP_EPSILON && player->velocity[i] < STOP_EPSILON)
				player->velocity[i] = 0;
		}
	}

	// PM_AddCorrectGravity / PM_FixupGravityVelocity: half the gravity before the move, half after
	void AddHalfGravity(StepContext* step) { step->player->velocity[2] -= Physics(ModernSettings::PHYS_GRAVITY) * 0.5f * step->frameTime; }

	void Move(StepContext* step)
	{
		for (int32_t i = 0; i < 3; i++)
			step->player->move[i] += step->player->velocity[i] * step->frameTime;
	}

	// PM_Accelerate
	void Accelerate(StepContext* step, const float* wishDir, float wishSpeed, float accel)
	{
		Player* player = step->player;
		float currentSpeed = player->velocity[0] * wishDir[0] + player->velocity[1] * wishDir[1] + player->velocity[2] * wishDir[2];
		float addSpeed = wishSpeed - currentSpeed;

		if (addSpeed <= 0)
			return;

		float accelSpeed = accel * step->frameTime * wishSpeed;

		if (accelSpeed > addSpeed)
			accelSpeed = addSpeed;

		for (int32_t i = 0; i < 3; i++)
			player->velocity[i] += accelSpeed * wishDir[i];
	}

	// PM_AirAccelerate: the wish speed counted against the current speed is capped at 30, which is what makes air
	// strafing gain speed
	void AirAccelerate(StepContext* step, const float* wishDir, float wishSpeed, float accel)
	{
		Player* player = step->player;
		float wishSpd = wishSpeed;

		if (wishSpd > AIR_WISHSPEED_CAP)
			wishSpd = AIR_WISHSPEED_CAP;

		float currentSpeed = player->velocity[0] * wishDir[0] + player->velocity[1] * wishDir[1] + player->velocity[2] * wishDir[2];
		float addSpeed = wishSpd - currentSpeed;

		if (addSpeed <= 0)
			return;

		float accelSpeed = accel * wishSpeed * step->frameTime;

		if (accelSpeed > addSpeed)
			accelSpeed = addSpeed;

		for (int32_t i = 0; i < 3; i++)
			player->velocity[i] += accelSpeed * wishDir[i];
	}

	// The flat wish direction and speed of PM_WalkMove / PM_AirMove, clamped to maxspeed
	float GetFlatWish(StepContext* step, float* wishDir)
	{
		float wishVel[3];

		wishVel[0] = step->flatForward[0] * step->forwardMove + step->right[0] * step->sideMove;
		wishVel[1] = step->flatForward[1] * step->forwardMove + step->right[1] * step->sideMove;
		wishVel[2] = 0;

		float wishSpeed = Length3(wishVel);

		wishDir[0] = 0;
		wishDir[1] = 0;
		wishDir[2] = 0;

		if (wishSpeed > 0)
		{
			wishDir[0] = wishVel[0] / wishSpeed;
			wishDir[1] = wishVel[1] / wishSpeed;
		}

		if (wishSpeed > step->maxSpeed)
			wishSpeed = step->maxSpeed;

		return wishSpeed;
	}

	// PM_Friction (ground)
	void Friction(StepContext* step)
	{
		Player* player = step->player;
		float speed = Length3(player->velocity);

		if (speed < 0.1f)
			return;

		float friction = Physics(ModernSettings::PHYS_FRICTION);

		if (step->environment->quicksand)
			friction *= QUICKSAND_FRICTION;

		if (step->environment->slide)
			friction *= SLIDE_FRICTION;

		// Half-Life traces 34 units down, 16 ahead: nothing there means a drop-off
		if (step->environment->onEdge)
			friction *= Physics(ModernSettings::PHYS_EDGEFRICTION);

		float stopSpeed = Physics(ModernSettings::PHYS_STOPSPEED);
		float control = speed < stopSpeed ? stopSpeed : speed;
		float newSpeed = speed - control * friction * step->frameTime;

		if (newSpeed < 0)
			newSpeed = 0;

		newSpeed /= speed;

		for (int32_t i = 0; i < 3; i++)
			player->velocity[i] *= newSpeed;
	}

	// PM_WalkMove (the stepping and sliding are Buzz's collision)
	void WalkMove(StepContext* step)
	{
		Player* player = step->player;
		float wishDir[3];
		float wishSpeed = GetFlatWish(step, wishDir);

		player->velocity[2] = 0;
		Accelerate(step, wishDir, wishSpeed, Physics(ModernSettings::PHYS_ACCELERATE));
		player->velocity[2] = 0;

		if (Length3(player->velocity) < 1.0f)
		{
			player->velocity[0] = 0;
			player->velocity[1] = 0;
			player->velocity[2] = 0;
		}

		// A belt or a fan carries Buzz along without the speed being his own, so friction doesn't take it (Half-Life
		// adds basevelocity for the move and takes it out again)
		player->velocity[0] += player->baseVelocity[0];
		player->velocity[1] += player->baseVelocity[1];
		Move(step);
		player->velocity[0] -= player->baseVelocity[0];
		player->velocity[1] -= player->baseVelocity[1];
	}

	// PM_AirMove
	void AirMove(StepContext* step)
	{
		float wishDir[3];
		float wishSpeed = GetFlatWish(step, wishDir);

		AirAccelerate(step, wishDir, wishSpeed, Physics(ModernSettings::PHYS_AIRACCELERATE));

		// A fan's push in the air, as in WalkMove
		step->player->velocity[0] += step->player->baseVelocity[0];
		step->player->velocity[1] += step->player->baseVelocity[1];
		Move(step);
		step->player->velocity[0] -= step->player->baseVelocity[0];
		step->player->velocity[1] -= step->player->baseVelocity[1];
	}

	// PM_WaterMove. Half-Life uses accelerate (not wateraccelerate) and friction here, so these do too.
	void WaterMove(StepContext* step)
	{
		Player* player = step->player;
		float wishVel[3];

		wishVel[0] = step->forward[0] * step->forwardMove + step->right[0] * step->sideMove;
		wishVel[1] = step->forward[1] * step->forwardMove + step->right[1] * step->sideMove;
		wishVel[2] = step->forward[2] * step->forwardMove;

		// Sinking after no other movement occurs (there is no +moveup; jump swims up)
		if (! step->forwardMove && ! step->sideMove)
			wishVel[2] -= 60;

		float wishSpeed = Length3(wishVel);

		if (wishSpeed > step->maxSpeed)
		{
			for (int32_t i = 0; i < 3; i++)
				wishVel[i] *= step->maxSpeed / wishSpeed;

			wishSpeed = step->maxSpeed;
		}

		wishSpeed *= 0.8f;

		float speed = Length3(player->velocity);
		float newSpeed = 0;

		if (speed)
		{
			newSpeed = speed - step->frameTime * speed * Physics(ModernSettings::PHYS_FRICTION);

			if (newSpeed < 0)
				newSpeed = 0;

			for (int32_t i = 0; i < 3; i++)
				player->velocity[i] *= newSpeed / speed;
		}

		if (wishSpeed >= 0.1f)
		{
			float addSpeed = wishSpeed - newSpeed;

			if (addSpeed > 0)
			{
				float length = Length3(wishVel);
				float accelSpeed = Physics(ModernSettings::PHYS_ACCELERATE) * wishSpeed * step->frameTime;

				if (accelSpeed > addSpeed)
					accelSpeed = addSpeed;

				if (length > 0)
				{
					for (int32_t i = 0; i < 3; i++)
						player->velocity[i] += accelSpeed * wishVel[i] / length;
				}
			}
		}

		Move(step);
	}

	// Toy 2's double jump: up to a set height above where the first jump left the ground, wherever in the jump it's
	// pressed (UpdateJumpAndGravity), with Half-Life's gravity
	void DoubleJump(StepContext* step)
	{
		Player* player = step->player;
		float height = Physics(ModernSettings::PHYS_DOUBLE_JUMP_HEIGHT);
		float remaining = height - step->environment->risenSinceTakeoff - player->move[2];

		// The original's limits: at least 1/11 of the height, at most all of it
		if (remaining < height * 0.088f)
			remaining = height * 0.088f;

		if (remaining > height)
			remaining = height;

		float gravity = Physics(ModernSettings::PHYS_GRAVITY);

		if (gravity <= 0)
			gravity = JUMP_GRAVITY;

		player->velocity[2] = sqrtf(2 * gravity * remaining);
		AddHalfGravity(step);
		player->doubleJumped = 1;
	}

	// PM_Jump
	void Jump(StepContext* step)
	{
		Player* player = step->player;

		// Swimming, not jumping
		if (step->environment->waterLevel >= 2)
		{
			player->onGround = 0;
			player->velocity[2] = WATER_JUMP_SPEED;
			return;
		}

		if (! player->onGround)
		{
			if (step->jumpDoubleJumps && ! player->oldJump && step->environment->canDoubleJump && ! player->doubleJumped)
				DoubleJump(step);

			player->oldJump = 1;
			return;
		}

		// Don't pogo stick (unless auto jump is on: then that's the point)
		if (player->oldJump && ! step->autoJump)
			return;

		player->onGround = 0;
		player->velocity[2] = sqrtf(2 * JUMP_GRAVITY * Physics(ModernSettings::PHYS_JUMP_HEIGHT));

		AddHalfGravity(step);

		player->oldJump = 1;
		player->jumped = 1;
	}

	float SplineFraction(float value, float scale)
	{
		value = scale * value;
		float valueSquared = value * value;

		return 3 * valueSquared - 2 * valueSquared * value;
	}

	// Where the bottom of the hull is, from the centre (Half-Life's origin)
	float FeetBelowCentre(Player* player) { return player->ducking ? DUCK_HALF_HEIGHT : HULL_HALF_HEIGHT; }

	// PM_UnDuck. Buzz's collision has no short hull, so only the feet move: up 18 when a duck that hadn't finished
	// is let go on the ground (ducktapping), down 18 when letting go of a duck in the air.
	void UnDuck(StepContext* step)
	{
		Player* player = step->player;
		float feetBefore = -FeetBelowCentre(player);
		float originShift = player->onGround ? HULL_HALF_HEIGHT - DUCK_HALF_HEIGHT : 0;

		player->ducking = 0;
		player->inDuck = 0;
		player->viewOffset = VEC_VIEW;
		player->duckTime = 0;

		float feetAfter = originShift - HULL_HALF_HEIGHT;
		player->feetShift += feetAfter - feetBefore;

		// Recategorize: popped up off the ground
		if (feetAfter - feetBefore > 0)
			player->onGround = 0;
	}

	// PM_Duck
	void Duck(StepContext* step)
	{
		Player* player = step->player;
		int32_t pressed = step->duckHeld && ! player->oldDuck;

		player->oldDuck = step->duckHeld;

		if (player->ducking)
		{
			step->forwardMove *= DUCK_SPEED;
			step->sideMove *= DUCK_SPEED;
		}

		if (! step->duckHeld && ! player->inDuck && ! player->ducking)
			return;

		if (! step->duckHeld)
		{
			UnDuck(step);
			return;
		}

		if (pressed && ! player->ducking)
		{
			// 1 second, so super long jump will work
			player->duckTime = 1000;
			player->inDuck = 1;
		}

		float time = 1.0f - player->duckTime / 1000.0f;

		if (time < 0)
			time = 0;

		if (! player->inDuck)
			return;

		// Finish ducking at once when the duck time is over or in the air
		if (player->duckTime / 1000.0f <= 1.0f - TIME_TO_DUCK || ! player->onGround)
		{
			// On the ground the origin moves down with the hull, so the feet stay; in the air the hull shrinks
			// around the origin, so the feet come up
			if (! player->onGround)
				player->feetShift += HULL_HALF_HEIGHT - DUCK_HALF_HEIGHT;

			player->ducking = 1;
			player->inDuck = 0;
			player->viewOffset = VEC_DUCK_VIEW;
		}
		else
		{
			float more = HULL_HALF_HEIGHT - DUCK_HALF_HEIGHT;
			float fraction = SplineFraction(time, 1.0f / TIME_TO_DUCK);

			player->viewOffset = (VEC_DUCK_VIEW - more) * fraction + VEC_VIEW * (1 - fraction);
		}
	}

	// The gravity boots: Toy 2's hover gives the vertical speed, and across Buzz walks as on the ground (the boots
	// used his walking movement). No jumping (jump raises the hover), no gravity, no double jump.
	void HoverMove(StepContext* step)
	{
		Player* player = step->player;
		float wishDir[3];

		player->onGround = 0;
		player->oldJump = 1; // a jump held as they run out doesn't jump
		player->wheelPending = 0;
		player->velocity[2] = 0;

		Friction(step);

		float wishSpeed = GetFlatWish(step, wishDir);

		Accelerate(step, wishDir, wishSpeed, Physics(ModernSettings::PHYS_ACCELERATE));
		CheckVelocity(player);

		player->velocity[2] = step->environment->hoverVelocity;
		Move(step);
	}

	// PM_PlayerMove for MOVETYPE_WALK
	void Step(StepContext* step)
	{
		Player* player = step->player;

		// PM_CheckParamters
		float speed = sqrtf(step->forwardMove * step->forwardMove + step->sideMove * step->sideMove);

		if (speed != 0 && speed > step->maxSpeed)
		{
			step->forwardMove *= step->maxSpeed / speed;
			step->sideMove *= step->maxSpeed / speed;
		}

		// PM_ReduceTimers
		if (player->duckTime > 0)
		{
			player->duckTime -= step->msec;

			if (player->duckTime < 0)
				player->duckTime = 0;
		}

		if (step->environment->hover)
		{
			HoverMove(step);
			return;
		}

		// PM_CatagorizePosition: shooting up really fast is never on the ground
		if (player->velocity[2] > 180)
			player->onGround = 0;

		// Quicksand holds Buzz up unless he's going up out of it (as supportGraceTimer while gravityVel >= 0)
		int32_t quicksand = step->environment->quicksand;

		if (quicksand && player->velocity[2] <= 0)
			player->onGround = 1;

		Duck(step);

		int32_t inWater = step->environment->waterLevel >= 2;

		if (! inWater)
			AddHalfGravity(step);

		// The separate double jump button
		if (step->doubleJumpPress)
		{
			step->doubleJumpPress = 0;

			if (! player->onGround && step->environment->canDoubleJump && ! player->doubleJumped)
				DoubleJump(step);
		}

		if (step->jumpHeld)
			Jump(step);
		else
			player->oldJump = 0;

		if (inWater)
		{
			WaterMove(step);
			return;
		}

		// Friction before any base velocity, and not on the step a jump left the ground
		if (player->onGround)
		{
			player->velocity[2] = 0;
			Friction(step);

			// A frictionless slope: gravity's pull along it, flat, is gravity * up * the normal's flat part
			if (step->environment->slide)
			{
				const float* normal = step->environment->floorNormal;
				float pull = Physics(ModernSettings::PHYS_GRAVITY) * normal[2] * step->frameTime;

				player->velocity[0] += pull * normal[0];
				player->velocity[1] += pull * normal[1];
			}
		}

		// The rocket boots' push, flat: it adds to the velocity along the view, up to their speed
		if (step->rocketBoots)
		{
			float pushDir[3] = { step->flatForward[0], step->flatForward[1], 0 };

			Accelerate(step, pushDir, ROCKET_BOOTS_SPEED, ROCKET_BOOTS_ACCELERATE);
		}

		// Conveyor belts (on the ground only) and fans (anywhere) push as Half-Life's basevelocity: Buzz is carried
		// along without the speed being his own, and when the push stops (jumping or walking off a belt, leaving a
		// fan's stream) it's added to his velocity, as the engine does
		float base[2];

		base[0] = step->environment->windVelocity[0] + (player->onGround ? step->environment->baseVelocity[0] : 0);
		base[1] = step->environment->windVelocity[1] + (player->onGround ? step->environment->baseVelocity[1] : 0);

		if (! base[0] && ! base[1] && (player->baseVelocity[0] || player->baseVelocity[1]))
		{
			player->velocity[0] += player->baseVelocity[0];
			player->velocity[1] += player->baseVelocity[1];
		}

		player->baseVelocity[0] = base[0];
		player->baseVelocity[1] = base[1];

		CheckVelocity(player);

		if (player->onGround)
			WalkMove(step);
		else
			AirMove(step);

		CheckVelocity(player);

		AddHalfGravity(step);

		if (player->onGround)
			player->velocity[2] = 0;

		if (quicksand)
		{
			// Rising out of it, the fall is still slowed; standing on it, Buzz goes down at the sinking speed
			if (player->velocity[2] < -QUICKSAND_SINK_SPEED)
				player->velocity[2] = -QUICKSAND_SINK_SPEED;

			if (player->onGround)
				player->move[2] -= QUICKSAND_SINK_SPEED * step->frameTime;
		}
	}

	// Bunnymod XT's jumpspeed: the horizontal speed just before leaving the ground (vertical speed going from zero
	// to anything, or from down to up), flashing green when it's more than the last one and red when it's less.
	// Checked every step, as Bunnymod XT checks every Half-Life frame.
	void TrackJumpSpeed(Player* player)
	{
		float* prev = player->prevStepVelocity;

		if ((player->velocity[2] != 0 && prev[2] == 0) || (player->velocity[2] > 0 && prev[2] < 0))
		{
			float speed = sqrtf(prev[0] * prev[0] + prev[1] * prev[1]);

			if (speed != player->jumpSpeed)
			{
				player->jumpSpeedFaster = speed > player->jumpSpeed;
				player->jumpSpeedFade = JUMPSPEED_FADE;
				player->jumpSpeed = speed;
			}
		}

		prev[0] = player->velocity[0];
		prev[1] = player->velocity[1];
		prev[2] = player->velocity[2];
	}

	void DrawHud()
	{
		if (! IsActive() || Toy2::Camera::g_cameraState != 4)
			return;

		Player* player = &g_player;
		char text[16];
		const int32_t HUD = 0x80; // white

		if (ModernSettings::IsJumpspeed())
		{
			// From the flash colour back to white
			float t = player->jumpSpeedFade / JUMPSPEED_FADE;
			int32_t r = (int32_t)(HUD + ((player->jumpSpeedFaster ? 0 : HUD) - HUD) * t);
			int32_t g = (int32_t)(HUD + ((player->jumpSpeedFaster ? HUD : 0) - HUD) * t);
			int32_t b = (int32_t)(HUD - HUD * t);

			sprintf(text, "%d", (int32_t)player->jumpSpeed);
			Renderer::DrawString(ModernSettings::IsSpeedometer() ? 200 : 212, text, (uint8_t)r, (uint8_t)g, (uint8_t)b, 0);
		}

		if (ModernSettings::IsSpeedometer())
		{
			sprintf(text, "%d", (int32_t)sqrtf(player->velocity[0] * player->velocity[0] + player->velocity[1] * player->velocity[1]));
			Renderer::DrawString(212, text, HUD, HUD, HUD, 0);
		}
	}

	void RunFrame(Player* player, const Command* command, const Environment* environment, int32_t frameDelta)
	{
		StepContext step;
		float yaw = command->yaw * (6.2831853f / 4096.0f);
		float pitch = command->pitch * (6.2831853f / 4096.0f);
		float maxSpeed = Physics(ModernSettings::PHYS_MAXSPEED);

		if (command->maxSpeed > 0 && command->maxSpeed < maxSpeed)
			maxSpeed = command->maxSpeed;

		if (environment->quicksand)
			maxSpeed *= QUICKSAND_SPEED_SCALE;

		// Half-Life steps in whole milliseconds (fps_max 100: 10 ms)
		float msec = floorf(1000.0f / Physics(ModernSettings::PHYS_FPS) + 0.5f);

		if (msec < 1)
			msec = 1;

		memset(&step, 0, sizeof(step));
		step.player = player;
		step.environment = environment;
		step.msec = msec;
		step.frameTime = msec * 0.001f;
		step.maxSpeed = maxSpeed;
		step.doubleJumpPress = command->doubleJumpPress;
		step.jumpDoubleJumps = command->jumpDoubleJumps;
		step.autoJump = command->autoJump;
		step.rocketBoots = command->rocketBoots;

		// Toy 2's yaw: forward is (sin, cos) in world x / z and the view turns right as the angle grows; pitch
		// positive looks down
		step.flatForward[0] = sinf(yaw);
		step.flatForward[1] = cosf(yaw);
		step.right[0] = cosf(yaw);
		step.right[1] = -sinf(yaw);
		step.forward[0] = cosf(pitch) * step.flatForward[0];
		step.forward[1] = cosf(pitch) * step.flatForward[1];
		step.forward[2] = -sinf(pitch);

		player->move[0] = 0;
		player->move[1] = 0;
		player->move[2] = 0;
		player->feetShift = 0;
		player->jumped = 0;
		player->doubleJumped = environment->onGround ? 0 : player->doubleJumped;
		player->onGround = environment->onGround;

		player->wheelPending += command->jumpPresses;

		if (player->wheelPending > 4)
			player->wheelPending = 4;

		player->accumulator += frameDelta / TOY2_FRAMES_PER_SECOND;

		// A long hitch doesn't run hundreds of steps
		if (player->accumulator > 0.25)
			player->accumulator = 0.25;

		while (player->accumulator >= step.frameTime)
		{
			player->accumulator -= step.frameTime;

			step.forwardMove = command->forwardMove;
			step.sideMove = command->sideMove;
			step.duckHeld = command->duckHeld;
			step.jumpHeld = command->jumpHeld;

			// A wheel notch is a press for one step and a release for the next, like +jump / -jump from a
			// bind at 100 fps
			if (player->wheelRelease)
			{
				player->wheelRelease = 0;
			}
			else if (player->wheelPending > 0)
			{
				--player->wheelPending;
				player->wheelRelease = 1;
				step.jumpHeld = 1;
			}

			Step(&step);
			TrackJumpSpeed(player);
		}

		player->jumpSpeedFade -= frameDelta / TOY2_FRAMES_PER_SECOND;

		if (player->jumpSpeedFade < 0)
			player->jumpSpeedFade = 0;

		// Show where the simulation will be between its steps, so 100 steps a second don't judder at 60 frames
		for (int32_t i = 0; i < 3; i++)
		{
			float ahead = player->velocity[i] * (float)player->accumulator;

			player->move[i] += ahead - player->extrapolated[i];
			player->extrapolated[i] = ahead;
		}
	}
}

#endif
