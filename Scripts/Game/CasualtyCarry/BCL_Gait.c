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
	protected ref BCL_GroundProbe m_LeftGround = new BCL_GroundProbe();
	protected ref BCL_GroundProbe m_RightGround = new BCL_GroundProbe();

	protected static const float SMOOTHING = 9;
	protected static const float MAX_SPEED = 6;
	protected static const float ANKLE_HEIGHT = 0.1;
	protected static const float FOOT_SPACING = 0.12;
	protected static const float LIFT_HEIGHT = 0.11;
	protected static const float HIPS_HEIGHT = 0.915;
	protected static const float HIPS_FORWARD = -0.03;
	protected static const float HIPS_TURN = 0.09;
	protected static const float SHOULDER_TURN = 0.08;
	protected static const float STAGGER = 0.09;
	protected static const float RUN_FROM = 2.55;	//!< Metres per second
	protected static const float RUN_FULL = 3.1;
	protected static const float RUN_LEAN = 0.1;
	protected static const float RUN_KICK = 0.2;	//!< Heel behind the runner

	//------------------------------------------------------------------------------------------------
	//! \param[in] phase where in the cycle to start, so that not everybody walks in step
	void BCL_Gait(float phase = 0)
	{
		m_fPhase = phase;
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

		vector velocity = character.VectorToLocal(position - m_vLastPosition) / timeSlice;
		m_vLastPosition = position;
		velocity[1] = 0;

		// Ignore teleports
		if (velocity.Length() > MAX_SPEED)
			return;

		m_vVelocity = vector.Lerp(m_vVelocity, velocity, Math.Clamp(timeSlice * SMOOTHING, 0, 1));
		float speed = m_vVelocity.Length();
		m_fStride = Math.Clamp((speed - 0.05) / 0.35, 0, 1);
		if (turning)
			m_fStride = Math.Max(m_fStride, 0.7);

		if (m_fStride > 0)
			m_fPhase = Math.Repeat(m_fPhase + timeSlice * GetCadence(speed), 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Full cycles per second
	protected float GetCadence(float speed)
	{
		return 0.85 + 0.24 * speed;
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
		lean += 0.85 * crouch + RUN_LEAN * run;

		// Somebody who walks is highest above the standing leg, somebody who runs between the steps
		float bob = GetBob() * Math.Lerp(0.018, -0.022, run);
		float drop = 0.055 * m_fStride * Math.Clamp(speed / 2.5, 0, 1);
		float sway = GetSway() * 0.02;

		// The hip goes forward with its leg, the shoulders the other way
		float yaw = -Math.Cos(m_fPhase * Math.PI2) * m_fStride * Math.Clamp(speed / 1.5, 0, 1);
		float roll = GetSway() * 0.03;

		vector hips[4];
		BCL_CharacterRig.MatrixFromUpAndForward(Vector(roll, 1, lean * 0.5), Vector(HIPS_TURN * yaw, 0, 1), hips);
		hips[3] = Vector(sway, HIPS_HEIGHT + bob - drop - 0.45 * crouch, HIPS_FORWARD - 0.24 * crouch);
		rig.SetMatrix(BCL_EBone.HIPS, hips);

		vector mat[4];
		for (int i = BCL_EBone.SPINE1; i <= BCL_EBone.SPINE5; i++)
		{
			// Bent a little more the further up
			float share = (i - BCL_EBone.SPINE1) * 0.25;
			float turn = yaw * Math.Lerp(HIPS_TURN * 0.6, -SHOULDER_TURN, share);
			BCL_CharacterRig.MatrixFromUpAndForward(Vector(roll * (1 - share * 1.6), 1, lean * Math.Lerp(0.8, 1.2, share)), Vector(turn, 0, 1), mat);
			rig.SetRotation(i, mat[0], mat[1], mat[2]);
		}

		rig.SetHead("0 1 0.04", vector.Forward);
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

			// The heel comes up behind before the knee goes forward
			float kick = GetRun() * Math.Sin(Math.Clamp(swing / 0.75, 0, 1) * Math.PI);
			lift += RUN_KICK * kick;
			pitch -= 0.8 * kick;
		}

		vector direction;
		if (speed > 0.01)
			direction = m_vVelocity * (1 / speed);

		// One foot in front of the other to lift something
		vector foot = Vector(side * FOOT_SPACING, 0, HIPS_FORWARD + 0.02 - side * STAGGER * crouch) + direction * (along * reach * m_fStride);
		foot[1] = GetGroundHeight(rig.GetCharacter(), foot, left) + ANKLE_HEIGHT + lift * m_fStride;
		pitch = pitch * m_fStride;

		vector footForward = Vector(side * 0.12, pitch, 1);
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
