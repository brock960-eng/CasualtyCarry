//------------------------------------------------------------------------------------------------
//! Procedural walk for a bearer who is moved along by the carry instead of by their own input.
//! Feet stay planted at any speed and direction, and stand on the ground below them.
class BCL_Gait
{
	protected vector m_vLastPosition;
	protected vector m_vVelocity;	//!< Local to the bearer
	protected float m_fPhase;
	protected float m_fStride;		//!< 0 standing, 1 walking
	protected bool m_bHasPosition;
	protected float m_fSinceMoved;
	protected ref BCL_GroundProbe m_LeftGround = new BCL_GroundProbe();
	protected ref BCL_GroundProbe m_RightGround = new BCL_GroundProbe();

	protected static const float SMOOTHING = 9;
	protected static const float MAX_SPEED = 6;
	protected static const float STANDING_S = 0.06;
	protected static const float ANKLE_HEIGHT = 0.1;
	protected static const float FOOT_SPACING = 0.12;
	protected static const float LIFT_HEIGHT = 0.11;
	protected static const float HIPS_HEIGHT = 0.915;
	protected static const float HIPS_FORWARD = -0.03;
	protected static const float HIPS_TURN = 0.09;
	protected static const float SHOULDER_TURN = 0.08;
	protected static const float STAGGER = 0.09;
	protected static const float RUN_FROM = 2.55;	//!< Metres per second
	protected static const float RUN_FULL = 3;
	protected static const float RUN_HIPS_HEIGHT = 0.86;
	protected static const float RUN_BOB = 0.02;
	protected static const float RUN_HIPS_LEAN = 0.08;	//!< From the hips on, so that the back stays straight
	protected static const float RUN_HIPS_FORWARD = 0.03;	//!< Above the feet instead of behind them
	protected static const float RUN_HIPS_TURN = 0.08;
	protected static const float RUN_CHEST_TURN = 0.1;	//!< Less than without a litter in one hand
	protected static const float RUN_CHEST_LEAN = 0.17;
	protected static const float RUN_RISE = 0.6;	//!< Under a load the feet stay close to the ground
	protected static const float RUN_HEEL = 0.75;
	protected static const float RUN_CYCLE = 2.2;	//!< Metres per cycle in the lists

	// Of the right foot through one cycle, as soldiers run at this speed. It starts with the foot
	// furthest ahead, is on the ground up to about a third and swings forward again from the middle on.
	protected static ref array<float> s_aRunAlong;	//!< Ahead of the hips
	protected static ref array<float> s_aRunRise;	//!< Ankle above where it is on the ground
	protected static ref array<float> s_aRunHeel;	//!< Heel up in degrees

	//------------------------------------------------------------------------------------------------
	//! \param[in] phase where in the cycle to start, so that not everybody walks in step
	void BCL_Gait(float phase = 0)
	{
		m_fPhase = phase;
		if (s_aRunAlong)
			return;

		s_aRunAlong = {0.34, 0.305, 0.22, 0.115, 0.005, -0.11, -0.217, -0.31, -0.372, -0.415, -0.441, -0.443, -0.398, -0.316, -0.216, -0.102, 0.015, 0.142, 0.249, 0.316};
		s_aRunRise = {0.044, 0.026, 0.007, 0, 0, 0.009, 0.024, 0.063, 0.105, 0.145, 0.184, 0.214, 0.237, 0.237, 0.215, 0.173, 0.126, 0.082, 0.057, 0.052};
		s_aRunHeel = {-29, -23, -12, -5, -1, 2, 8, 21, 37, 50, 60, 66, 69, 68, 59, 44, 26, 5, -13, -25};
	}

	//------------------------------------------------------------------------------------------------
	//! Smooth value of a list that covers one cycle
	protected static float Sample(notnull array<float> list, float cycle)
	{
		int count = list.Count();
		float at = Math.Repeat(cycle, 1) * count;
		int i = at;
		float t = at - i;
		float a = list[(i + count - 1) % count];
		float b = list[i % count];
		float c = list[(i + 1) % count];
		float d = list[(i + 2) % count];
		return b + 0.5 * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
	}

	//------------------------------------------------------------------------------------------------
	//! Swings between -1 and 1
	//! \param[in] peak where in the cycle it is 1
	protected float Wave(float peak, float perCycle = 1)
	{
		return Math.Cos((m_fPhase - peak) * Math.PI2 * perCycle) * m_fStride;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] turning on the spot, with small steps
	void Update(IEntity character, float timeSlice, bool turning = false)
	{
		vector position = character.GetOrigin();
		if (!m_bHasPosition || timeSlice <= 0)
		{
			m_vLastPosition = position;
			m_bHasPosition = true;
			return;
		}

		// Characters move with the ticks of the simulation, so there are frames in between without any movement
		m_fSinceMoved += timeSlice;
		if (position != m_vLastPosition || m_fSinceMoved > STANDING_S)
		{
			vector velocity = character.VectorToLocal(position - m_vLastPosition) / m_fSinceMoved;
			m_vLastPosition = position;
			velocity[1] = 0;

			// Ignore teleports
			if (velocity.Length() <= MAX_SPEED)
				m_vVelocity = vector.Lerp(m_vVelocity, velocity, Math.Clamp(m_fSinceMoved * SMOOTHING, 0, 1));

			m_fSinceMoved = 0;
		}

		float speed = m_vVelocity.Length();
		m_fStride = Math.Clamp((speed - 0.05) / 0.35, 0, 1);
		if (turning)
			m_fStride = Math.Max(m_fStride, 0.7);

		if (m_fStride > 0)
			m_fPhase = Math.Repeat(m_fPhase + timeSlice * GetCadence(speed), 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Full cycles per second. Under a load people run with quick, short steps.
	protected float GetCadence(float speed)
	{
		return Math.Lerp(0.85 + 0.24 * speed, 1.06 + 0.15 * speed, GetRun());
	}

	//------------------------------------------------------------------------------------------------
	float GetSpeed()
	{
		return m_vVelocity.Length();
	}

	//------------------------------------------------------------------------------------------------
	//! 0 walking to 1 running
	float GetRun()
	{
		return Math.Clamp((GetSpeed() - RUN_FROM) / (RUN_FULL - RUN_FROM), 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Swing of the arm on the given side, -1 back to 1 forward. Together with the opposite leg.
	float GetArmSwing(bool left)
	{
		float phase = m_fPhase;
		if (!left)
			phase += 0.5;

		return Math.Cos(phase * Math.PI2) * m_fStride;
	}

	//------------------------------------------------------------------------------------------------
	//! Up and down with each step, -1 with both feet on the ground to 1 over the standing leg
	float GetBob()
	{
		return -Math.Cos(m_fPhase * Math.PI2 * 2) * m_fStride;
	}

	//------------------------------------------------------------------------------------------------
	//! Metres the body goes up and down while running
	float GetBounce()
	{
		return RUN_BOB * Wave(0.44, 2) * GetRun();
	}

	//------------------------------------------------------------------------------------------------
	//! Over the standing leg, -1 left to 1 right
	float GetSway()
	{
		return Math.Sin(m_fPhase * Math.PI2) * m_fStride;
	}

	//------------------------------------------------------------------------------------------------
	//! Pose pelvis and legs. The upper body keeps the idle animation, tilted by the lean.
	//! \param[in] crouch 0 upright to 1 reaching for the ground
	void PoseLegs(BCL_CharacterRig rig, float lean, float crouch = 0)
	{
		float speed = GetSpeed();
		float run = GetRun();
		lean += 0.85 * crouch;

		// Somebody who walks is highest above the standing leg, somebody who runs between the steps
		float bob = GetBob() * 0.018;
		float drop = 0.055 * m_fStride * Math.Clamp(speed / 2.5, 0, 1);
		float sway = GetSway() * 0.02;

		// The hip goes forward with its leg, the shoulders the other way
		float yaw = -Math.Cos(m_fPhase * Math.PI2) * m_fStride * Math.Clamp(speed / 1.5, 0, 1);
		float roll = GetSway() * 0.03;
		float height = HIPS_HEIGHT + bob - drop;
		float hipsTurn = HIPS_TURN * yaw;
		float chestTurn = -SHOULDER_TURN * yaw;
		float chestRoll = -0.6 * roll;
		float hipsLean = lean * 0.5;
		float chestLean = lean * 1.2;
		if (run > 0)
		{
			height = Math.Lerp(height, RUN_HIPS_HEIGHT + RUN_BOB * Wave(0.44, 2), run);
			sway = Math.Lerp(sway, 0.007 * Wave(0.12), run);
			hipsTurn = Math.Lerp(hipsTurn, RUN_HIPS_TURN * Wave(0.29), run);
			chestTurn = Math.Lerp(chestTurn, RUN_CHEST_TURN * Wave(0.97), run);
			roll = Math.Lerp(roll, 0.033 * Wave(0.77), run);
			chestRoll = Math.Lerp(chestRoll, 0.042 * Wave(0.06), run);
			hipsLean += (0.015 * Wave(0.46, 2) + RUN_HIPS_LEAN) * run;
			chestLean += (RUN_CHEST_LEAN + 0.02 * Wave(0.24, 2)) * run;
		}

		vector hips[4];
		BCL_CharacterRig.MatrixFromUpAndForward(Vector(roll, 1, hipsLean), Vector(hipsTurn, 0, 1), hips);
		hips[3] = Vector(sway, height - 0.45 * crouch, HIPS_FORWARD + RUN_HIPS_FORWARD * run - 0.24 * crouch);
		rig.SetMatrix(BCL_EBone.HIPS, hips);

		vector mat[4];
		for (int i = BCL_EBone.SPINE1; i <= BCL_EBone.SPINE5; i++)
		{
			// Bent a little more the further up, and turned from the hips to the shoulders
			float share = (i - BCL_EBone.SPINE1) * 0.25;
			vector up = Vector(Math.Lerp(roll, chestRoll, share), 1, Math.Lerp(hipsLean, chestLean, 0.4 + 0.6 * share));
			BCL_CharacterRig.MatrixFromUpAndForward(up, Vector(Math.Lerp(hipsTurn * 0.6, chestTurn, share), 0, 1), mat);
			rig.SetRotation(i, mat[0], mat[1], mat[2]);
		}

		rig.SetHead(Vector(0, 1, 0.04 + 0.06 * run), vector.Forward);
		PoseLeg(rig, true, speed, crouch);
		PoseLeg(rig, false, speed, crouch);
	}

	//------------------------------------------------------------------------------------------------
	protected void PoseLeg(BCL_CharacterRig rig, bool left, float speed, float crouch)
	{
		float side = 1;
		float cycle = m_fPhase;
		if (left)
		{
			side = -1;
			cycle = Math.Repeat(cycle + 0.5, 1);
		}

		// Share of the cycle this foot stays on the ground
		float contact = Math.Clamp(0.72 - 0.1 * speed, 0.45, 0.65);
		float reach = 0.5 * speed * contact / GetCadence(speed);
		float along, lift, pitch;
		if (cycle < contact)
		{
			float stance = cycle / contact;
			along = 1 - 2 * stance;
			if (stance < 0.15)
				pitch = 0.22 * (1 - stance / 0.15);

			// Roll over the toes at the end of the step
			float roll = Math.Clamp((stance - 0.6) / 0.4, 0, 1);
			lift = 0.07 * roll * roll;
			pitch = pitch - 0.6 * roll * roll;
		}
		else
		{
			float swing = (cycle - contact) / (1 - contact);
			float ease = swing * swing * (3 - 2 * swing);
			along = -1 + 2 * ease;
			lift = LIFT_HEIGHT * Math.Sin(swing * Math.PI) + 0.07 * (1 - swing) * (1 - swing);
			pitch = Math.Lerp(-0.6, 0.22, ease);
		}

		float ahead = along * reach;
		float aside = FOOT_SPACING;
		float down = 1;
		float run = GetRun();
		if (run > 0)
		{
			// The foot goes back exactly as fast as the ground
			ahead = Math.Lerp(ahead, Sample(s_aRunAlong, cycle) * speed / (GetCadence(speed) * RUN_CYCLE), run);
			lift = Math.Lerp(lift, Sample(s_aRunRise, cycle) * RUN_RISE, run);
			aside = Math.Lerp(aside, 0.08 + 0.02 * Math.Cos((cycle - 0.75) * Math.PI2), run);
			float heel = Sample(s_aRunHeel, cycle) * RUN_HEEL * Math.DEG2RAD;
			pitch = Math.Lerp(pitch, -Math.Sin(heel), run);
			down = Math.Lerp(1, Math.Cos(heel), run);
		}

		vector direction;
		if (speed > 0.01)
			direction = m_vVelocity * (1 / speed);

		// One foot in front of the other to lift something
		vector foot = Vector(side * aside, 0, HIPS_FORWARD + 0.02 - side * STAGGER * crouch) + direction * (ahead * m_fStride);
		foot[1] = GetGroundHeight(rig.GetCharacter(), foot, left) + ANKLE_HEIGHT + lift * m_fStride;
		pitch = pitch * m_fStride;

		vector footForward = Vector(side * 0.12, pitch, down);
		rig.SetLeg(left, foot, Vector(side * 0.1, 0.1, 1), footForward, vector.Up);
	}

	//------------------------------------------------------------------------------------------------
	//! Ground below a foot, relative to the character
	protected float GetGroundHeight(IEntity character, vector localPos, bool left)
	{
		// The foot goes up and down, the ground does not
		vector mat[4];
		character.GetWorldTransform(mat);
		vector worldPos = localPos.Multiply4(mat);
		float base = mat[3][1];
		worldPos[1] = base;
		BCL_GroundProbe probe = m_RightGround;
		if (left)
			probe = m_LeftGround;

		float height = probe.GetHeight(worldPos, character) - base;
		return Math.Clamp(height, -0.35, 0.35);
	}
}
