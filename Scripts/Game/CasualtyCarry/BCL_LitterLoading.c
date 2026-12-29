//------------------------------------------------------------------------------------------------
//! Log roll: the litter is put down next to the casualty, somebody kneels on the other side and rolls
//! them onto their side, the litter slides in behind their back and they are rolled back onto it.
//! Every machine plays this on its own. Places are relative to the ground frame, which is where the litter ends up.
class BCL_LitterLoading
{
	protected float m_fTime = -1;		//!< Negative until the casualty is known
	protected float m_fWalk;			//!< Seconds until the loader is in place
	protected float m_fSide = 1;		//!< Of the loader, seen along the litter
	protected vector m_aLitterFrom[4];
	protected vector m_aBodyFrom[4];
	protected vector m_vLoaderFrom;		//!< Relative to the ground frame
	protected float m_fLoaderYaw;
	protected bool m_bHasLoader;

	// Seconds
	protected static const float REACH_S = 0.55;
	protected static const float ROLL_S = 1;
	protected static const float SLIDE_S = 0.8;
	protected static const float BACK_S = 1.3;
	protected static const float RISE_S = 0.8;
	protected static const float WALK_SPEED = 2.2;
	protected static const float MIN_WALK_S = 1.4;
	protected static const float MAX_WALK_S = 4;

	// Metres
	protected static const float BESIDE = 0.7;			//!< Litter next to the casualty
	protected static const float BEHIND_BACK = 0.32;	//!< Litter against their back
	protected static const float ROLL_DISTANCE = 0.24;
	protected static const float BODY_AXIS = 0.245;		//!< Above the origin of the pose
	protected static const float LYING_AXIS = 0.14;		//!< Above the ground
	protected static const float SIDE_AXIS = 0.2;
	protected static const float KNEEL_DISTANCE = 0.86;
	protected static const float KNEEL_ALONG = -0.22;
	protected static const float CLEAR_OF_ENDS = 1.65;	//!< Way round the head or the feet
	protected static const float ROLL_ANGLE = 1.4;		//!< Radians

	//------------------------------------------------------------------------------------------------
	//! \param[in] litter where it is now
	//! \param[in] ground where it ends up
	void BCL_LitterLoading(vector litter[4], vector ground[4], float walk)
	{
		Math3D.MatrixCopy(litter, m_aLitterFrom);
		m_fWalk = walk;
		m_fSide = GetLoaderSide(litter[3], ground);
	}

	//------------------------------------------------------------------------------------------------
	//! The litter stays on its side of the casualty
	protected static float GetLoaderSide(vector litter, vector ground[4])
	{
		if (vector.Dot(litter - ground[3], ground[0]) > 0)
			return -1;

		return 1;
	}

	//------------------------------------------------------------------------------------------------
	static float GetWalkTime(IEntity loader, vector litter[4], vector ground[4])
	{
		if (!loader)
			return MIN_WALK_S;

		vector position = loader.GetOrigin();
		vector start = position.InvMultiply4(ground);
		start[1] = 0;
		vector target = Vector(GetLoaderSide(litter[3], ground) * KNEEL_DISTANCE, 0, KNEEL_ALONG);
		vector corner = GetCorner(start, target);
		float distance = vector.Distance(start, corner) + vector.Distance(corner, target);
		return Math.Clamp(distance / WALK_SPEED + 0.5, MIN_WALK_S, MAX_WALK_S);
	}

	//------------------------------------------------------------------------------------------------
	//! Halfway point of the walk, clear of the casualty and the litter
	protected static vector GetCorner(vector start, vector target)
	{
		float side = 1;
		if (target[0] < 0)
			side = -1;

		if (start[0] * side > 0.4)
			return (start + target) * 0.5;

		float end = 1;
		if (start[2] < target[2])
			end = -1;

		return Vector(0, 0, end * CLEAR_OF_ENDS);
	}

	//------------------------------------------------------------------------------------------------
	void Start(vector body[4])
	{
		Math3D.MatrixCopy(body, m_aBodyFrom);
		m_fTime = 0;
	}

	//------------------------------------------------------------------------------------------------
	bool HasStarted()
	{
		return m_fTime >= 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The casualty lies on the litter
	bool IsLoaded()
	{
		return m_fTime >= m_fWalk + REACH_S + ROLL_S + SLIDE_S + BACK_S;
	}

	//------------------------------------------------------------------------------------------------
	bool IsDone()
	{
		return m_fTime >= m_fWalk + REACH_S + ROLL_S + SLIDE_S + BACK_S + RISE_S;
	}

	//------------------------------------------------------------------------------------------------
	void Update(float timeSlice)
	{
		if (m_fTime >= 0)
			m_fTime += timeSlice;
	}

	//------------------------------------------------------------------------------------------------
	protected static float Smooth(float value)
	{
		value = Math.Clamp(value, 0, 1);
		return value * value * (3 - 2 * value);
	}

	//------------------------------------------------------------------------------------------------
	//! Progress of a step that begins after the loader has arrived
	protected float Step(float delay, float duration)
	{
		return Smooth((m_fTime - m_fWalk - delay) / duration);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Mix(vector from[4], vector to[4], float share, out vector result[4])
	{
		// Turn the short way, also from the opposite direction
		float yaw = Math.Atan2(from[2][0], from[2][2]);
		yaw = Turn(yaw, Math.Atan2(to[2][0], to[2][2]), share);
		vector position = vector.Lerp(from[3], to[3], share);
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Lerp(from[1], to[1], share), Vector(Math.Sin(yaw), 0, Math.Cos(yaw)), result);
		result[3] = position;
	}

	//------------------------------------------------------------------------------------------------
	void GetLitter(vector ground[4], out vector litter[4])
	{
		if (m_fTime < 0)
		{
			Math3D.MatrixCopy(m_aLitterFrom, litter);
			return;
		}

		float slide = Step(REACH_S + ROLL_S * 0.7, SLIDE_S + ROLL_S * 0.3);
		float under = Step(REACH_S + ROLL_S + SLIDE_S, BACK_S * 0.5);
		float lateral = Math.Lerp(BESIDE, BEHIND_BACK, slide) * (1 - under);
		vector beside[4];
		Math3D.MatrixCopy(ground, beside);
		beside[3] = ground[3] - ground[0] * (m_fSide * lateral);
		float moved = Smooth(m_fTime / Math.Max(m_fWalk - 0.2, 0.5));
		Mix(m_aLitterFrom, beside, moved, litter);
		litter[3] = litter[3] + vector.Up * (0.12 * Math.Sin(moved * Math.PI));
	}

	//------------------------------------------------------------------------------------------------
	//! Frame for the pose of the casualty
	void GetBody(vector ground[4], out vector body[4])
	{
		float back = REACH_S + ROLL_S + SLIDE_S;
		float roll = Step(REACH_S, ROLL_S) * (1 - Step(back + BACK_S * 0.3, BACK_S * 0.7));
		float lift = Step(back, BACK_S * 0.4);
		float height = Math.Lerp(LYING_AXIS, SIDE_AXIS, roll) + (BODY_AXIS - LYING_AXIS) * lift + 0.05 * lift * roll;
		vector local[4], rolled[4];
		vector up = Vector(m_fSide * Math.Sin(ROLL_ANGLE * roll), Math.Cos(ROLL_ANGLE * roll), 0);
		BCL_CharacterRig.MatrixFromUpAndForward(up, vector.Forward, local);
		local[3] = Vector(m_fSide * ROLL_DISTANCE * roll, height, 0) - up * BODY_AXIS;
		Math3D.MatrixMultiply4(ground, local, rolled);

		// Limp bodies do not lie as exactly as the pose
		float share = Step(0, REACH_S + ROLL_S * 0.5);
		if (share >= 1)
			Math3D.MatrixCopy(rolled, body);
		else
			Mix(m_aBodyFrom, rolled, share, body);
	}

	//------------------------------------------------------------------------------------------------
	void SetLoader(notnull IEntity loader, vector ground[4])
	{
		if (m_bHasLoader)
			return;

		m_bHasLoader = true;
		vector position = loader.GetOrigin();
		vector direction = loader.GetTransformAxis(2);
		m_vLoaderFrom = position.InvMultiply4(ground);
		direction = direction.InvMultiply3(ground);
		m_fLoaderYaw = Math.Atan2(direction[0], direction[2]);
	}

	//------------------------------------------------------------------------------------------------
	//! From one direction to another the short way, radians
	protected static float Turn(float from, float to, float share)
	{
		float turn = to - from;
		while (turn > Math.PI)
		{
			turn -= Math.PI2;
		}

		while (turn < -Math.PI)
		{
			turn += Math.PI2;
		}

		return from + turn * share;
	}

	//------------------------------------------------------------------------------------------------
	//! Walk round the casualty and face them
	void GetLoaderPlace(vector ground[4], out vector place[4])
	{
		float progress = Smooth(m_fTime / Math.Max(m_fWalk - 0.45, 0.5));
		vector target = Vector(m_fSide * KNEEL_DISTANCE, 0, KNEEL_ALONG);
		vector start = m_vLoaderFrom;
		start[1] = 0;

		// A curve through the corner, looking where they go
		vector corner = GetCorner(start, target) * 2 - (start + target) * 0.5;
		vector first = vector.Lerp(start, corner, progress);
		vector second = vector.Lerp(corner, target, progress);
		vector position = vector.Lerp(first, second, progress);
		position[1] = Math.Lerp(m_vLoaderFrom[1], 0, progress);
		vector travel = second - first;
		float yaw = m_fLoaderYaw;
		if (travel.LengthSq() > 0.04)
			yaw = Turn(yaw, Math.Atan2(travel[0], travel[2]), Smooth(progress / 0.25));

		yaw = Turn(yaw, -m_fSide * Math.PI * 0.5, Smooth((progress - 0.7) / 0.3));
		vector direction = Vector(Math.Sin(yaw), 0, Math.Cos(yaw));
		direction = direction.Multiply3(ground);
		direction[1] = 0;
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, direction, place);
		place[3] = position.Multiply4(ground);
	}

	//------------------------------------------------------------------------------------------------
	//! Kneeling with the hands on the shoulder and the hip that are further away
	void PoseLoader(notnull BCL_CharacterRig rig, notnull BCL_Gait gait, notnull BCL_HeldWeapon weapon, vector body[4], float timeSlice)
	{
		float total = REACH_S + ROLL_S + SLIDE_S + BACK_S;
		float kneel = Step(-0.5, 0.6);
		kneel *= 1 - Step(total, RISE_S);
		float reach = Step(0, REACH_S) * (1 - Step(total - 0.15, 0.4));
		float bend = Math.Lerp(0.25, 0.95, reach) * kneel;
		weapon.Update(false, timeSlice);
		rig.Begin(timeSlice);
		gait.PoseLegs(rig, 0.03);
		if (kneel > 0)
		{
			vector hips[4], mat[4];
			BCL_CharacterRig.MatrixFromUpAndForward(Vector(0, 1, bend * 0.5), vector.Forward, hips);
			hips[3] = Vector(0, Math.Lerp(0.915, 0.53, kneel), -0.03 - 0.06 * kneel);
			rig.SetMatrix(BCL_EBone.HIPS, hips);
			for (int bone = BCL_EBone.SPINE1; bone <= BCL_EBone.SPINE5; bone++)
			{
				BCL_CharacterRig.MatrixFromUpAndForward(Vector(0, 1, bend), vector.Forward, mat);
				rig.SetRotation(bone, mat[0], mat[1], mat[2]);
			}

			rig.SetHead(Vector(0, 1, 0.5 * kneel), Vector(0, -0.5 * kneel, 1));
		}

		for (int i; i < 2; i++)
		{
			bool left = i == 0;
			float side = 1;
			if (left)
				side = -1;

			if (kneel > 0)
			{
				vector foot = vector.Lerp(Vector(side * 0.12, 0.1, -0.01), Vector(side * 0.14, 0.12, -0.42), kneel);
				vector footForward = vector.Lerp(Vector(side * 0.12, 0, 1), Vector(side * 0.1, -1, 0.25), kneel);
				vector footUp = vector.Lerp(vector.Up, Vector(0, 0.2, -1), kneel);
				rig.SetLeg(left, foot, Vector(side * 0.2, 0, 1), footForward, footUp);
			}

			// The hand towards the feet holds the hip
			vector grip = Vector(-m_fSide * 0.13, 0.37, -0.42);
			if (side * m_fSide > 0)
				grip = Vector(-m_fSide * 0.1, 0.35, -0.02);

			vector hanging = Vector(side * 0.27, Math.Lerp(0.87, 0.55, kneel), Math.Lerp(0.02, 0.22, kneel));
			vector hand = vector.Lerp(hanging, rig.ToModel(grip.Multiply4(body)), reach);
			rig.SetArm(left, hand, Vector(side * 0.6, 0.1, -1), vector.Lerp("0 -1 0.15", "0 -0.45 1", reach), vector.Lerp(Vector(-side, 0, 0), "0 -1 -0.4", reach));
			rig.SetHandPose(left, BCL_EHandPose.CHEST, reach);
		}

		weapon.PoseOnBack(rig);
		rig.End();
	}
}
