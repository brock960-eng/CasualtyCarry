//------------------------------------------------------------------------------------------------
//! Keeps everybody behind the leader out of walls and makes turning as slow as it is with a load.
//! The others are only walked along, so the leader has to be stopped for them. Runs on the machine of
//! the player who leads, and only looks for obstacles while they walk or turn.
class BCL_CarryMovement
{
	protected SCR_ChimeraCharacter m_Leader;
	protected float m_fHeading;		//!< Last one that was allowed, radians
	protected bool m_bHasHeading;
	protected ref TraceOBB m_Trace;

	protected static const float TOP_SPEED = 3.8;		//!< Metres per second at full input
	protected static const float LOOK_AHEAD_S = 0.3;	//!< The leader needs some time to stop
	protected static const float CLEARANCE = 0.06;
	protected static const float TURN_LOOK_AHEAD = 0.07;	//!< Radians
	protected static const float MIN_TURN = 0.0005;
	protected static const float CORE_SHARE = 0.35;		//!< Of the width, for a carry that started in a tight spot

	//------------------------------------------------------------------------------------------------
	void BCL_CarryMovement(notnull SCR_ChimeraCharacter leader)
	{
		m_Leader = leader;
		m_Trace = new TraceOBB();
		m_Trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		m_Trace.LayerMask = EPhysicsLayerDefs.CharNoCollide;
	}

	//------------------------------------------------------------------------------------------------
	SCR_ChimeraCharacter GetLeader()
	{
		return m_Leader;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] frame of the carry, seen from the leader
	//! \param[in] mins, maxs of everything behind the leader, in terms of the frame
	//! \param[in] turnRate degrees per second
	void Update(vector frame[4], vector mins, vector maxs, float turnRate, float timeSlice)
	{
		LimitTurn(frame, mins, maxs, turnRate * Math.DEG2RAD * timeSlice);
		LimitWalk(frame, mins, maxs);
	}

	//------------------------------------------------------------------------------------------------
	protected static float WrapAngle(float angle)
	{
		while (angle > Math.PI)
			angle -= Math.PI2;

		while (angle < -Math.PI)
			angle += Math.PI2;

		return angle;
	}

	//------------------------------------------------------------------------------------------------
	protected void LimitTurn(vector frame[4], vector mins, vector maxs, float limit)
	{
		CharacterControllerComponent controller = m_Leader.GetCharacterController();
		float heading = controller.GetInputContext().GetHeadingAngle();
		if (!m_bHasHeading)
		{
			m_bHasHeading = true;
			m_fHeading = heading;
			return;
		}

		float turn = WrapAngle(heading - m_fHeading);
		if (Math.AbsFloat(turn) < MIN_TURN)
			return;

		// The body follows the view in steps, so look at where it is going to end up
		float allowed = Math.Clamp(turn, -limit, limit);
		float ahead = TURN_LOOK_AHEAD;
		if (turn < 0)
			ahead = -ahead;

		float body = Math.Atan2(frame[2][0], frame[2][2]);
		vector current[4], turned[4];
		TurnFrame(frame, m_fHeading - body, current);
		TurnFrame(frame, m_fHeading + allowed + ahead - body, turned);
		if (!IsFree(turned, mins, maxs) && FitSpace(current, mins, maxs) && !IsFree(turned, mins, maxs))
			allowed = 0;

		m_fHeading = WrapAngle(m_fHeading + allowed);
		if (Math.AbsFloat(turn - allowed) > MIN_TURN)
			controller.SetHeadingAngle(m_fHeading, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Around the leader, who stands at the origin of the frame
	protected static void TurnFrame(vector frame[4], float angle, out vector turned[4])
	{
		float sine = Math.Sin(angle);
		float cosine = Math.Cos(angle);
		for (int i; i < 3; i++)
		{
			vector axis = frame[i];
			turned[i] = Vector(axis[0] * cosine + axis[2] * sine, axis[1], axis[2] * cosine - axis[0] * sine);
		}

		turned[3] = frame[3];
	}

	//------------------------------------------------------------------------------------------------
	protected void LimitWalk(vector frame[4], vector mins, vector maxs)
	{
		InputManager inputManager = GetGame().GetInputManager();
		float forward = inputManager.GetActionValue("CharacterForward");
		float right = inputManager.GetActionValue("CharacterRight");
		if (forward == 0 && right == 0)
			return;

		vector leader[4];
		m_Leader.GetWorldTransform(leader);
		vector wish = leader[2] * forward + leader[0] * right;
		wish[1] = 0;

		// Along the wall when there is one
		vector normal;
		float share = GetFreeShare(frame, mins, maxs, wish, normal);
		if (share >= 1)
			return;

		normal[1] = 0;
		vector walk = wish * share;
		if (normal.LengthSq() > 0.01)
		{
			normal.Normalize();
			vector along = wish - normal * Math.Min(vector.Dot(wish, normal), 0);
			vector other;
			along = along * GetFreeShare(frame, mins, maxs, along, other);
			if (along.LengthSq() > walk.LengthSq())
				walk = along;
		}

		inputManager.SetActionValue("CharacterForward", vector.Dot(walk, leader[2]));
		inputManager.SetActionValue("CharacterRight", vector.Dot(walk, leader[0]));
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] wish input of the leader in world space
	//! \return how much of it is possible
	protected float GetFreeShare(vector frame[4], vector mins, vector maxs, vector wish, out vector normal)
	{
		float speed = wish.Length();
		if (speed < 0.01)
			return 1;

		if (!FitSpace(frame, mins, maxs))
			return 1;

		float distance = speed * TOP_SPEED * LOOK_AHEAD_S + CLEARANCE;
		Prepare(frame, mins, maxs);
		m_Trace.End = m_Trace.Start + wish * (distance / speed);
		float free = m_Leader.GetWorld().TraceMove(m_Trace, FilterEntity);
		if (free >= 1)
			return 1;

		normal = m_Trace.TraceNorm;
		return Math.Clamp((free * distance - CLEARANCE) / (distance - CLEARANCE), 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	//! They may have taken hold in a tight spot. Until they are out of it only the middle has to get through.
	//! \return false when not even that is free, so that nobody gets stuck
	protected bool FitSpace(vector frame[4], inout vector mins, inout vector maxs)
	{
		if (IsFree(frame, mins, maxs))
			return true;

		Narrow(mins, maxs);
		return IsFree(frame, mins, maxs);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Narrow(inout vector mins, inout vector maxs)
	{
		float middle = (mins[0] + maxs[0]) * 0.5;
		float half = (maxs[0] - mins[0]) * 0.5 * CORE_SHARE;
		mins[0] = middle - half;
		maxs[0] = middle + half;
	}

	//------------------------------------------------------------------------------------------------
	protected void Prepare(vector frame[4], vector mins, vector maxs)
	{
		// The box is placed by its centre
		vector centre = (mins + maxs) * 0.5;
		for (int i; i < 3; i++)
			m_Trace.Mat[i] = frame[i];

		m_Trace.Mins = mins - centre;
		m_Trace.Maxs = maxs - centre;
		m_Trace.Start = centre.Multiply4(frame);
		m_Trace.End = m_Trace.Start;
		m_Trace.Exclude = m_Leader;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsFree(vector frame[4], vector mins, vector maxs)
	{
		Prepare(frame, mins, maxs);
		return m_Leader.GetWorld().TracePosition(m_Trace, FilterEntity) >= 0;
	}

	//------------------------------------------------------------------------------------------------
	//! People step aside and the slope of the ground is dealt with elsewhere
	protected static bool FilterEntity(notnull IEntity entity, vector start = "0 0 0", vector dir = "0 0 0")
	{
		if (GenericTerrainEntity.Cast(entity))
			return false;

		return BCL_Ground.FilterEntity(entity, start, dir);
	}
}
