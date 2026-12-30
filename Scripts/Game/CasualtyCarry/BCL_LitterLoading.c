//------------------------------------------------------------------------------------------------
//! Loading the way medics do it with a folding litter: somebody picks the litter up, stands it on its edge
//! next to the casualty, reaches over it and rolls them onto their far side. The litter is pushed against
//! their back, then casualty and litter are pulled down together and the casualty is moved to the middle.
//! Nobody ever hangs in the air: the casualty rolls on the ground and is then carried by the bed.
//! At last the loader fetches the weapon the casualty has lost and lays it on their chest.
//!
//! Taking them off again is the same the other way round, a little faster: the near edge of the litter is
//! raised, the litter is pulled away from behind their back, they are let down onto it and it is laid aside.
//!
//! Every machine plays this on its own. Places are relative to the ground frame, which is where the litter
//! ends up. The litter and the loader are on the same side of the casualty. "Near" is the side of the loader.
class BCL_LitterLoading
{
	protected float m_fTime = -1;		//!< Negative until the casualty is known
	protected float m_fWalk;			//!< Seconds until the loader has reached the litter
	protected float m_fCarry;			//!< Seconds to bring the litter to the casualty
	protected float m_fSide = 1;		//!< Near side, seen along the litter
	protected vector m_aGround[4];
	protected vector m_aLitterFrom[4];
	protected vector m_aBodyFrom[4];
	protected vector m_vLoaderFrom;		//!< Relative to where the litter was
	protected float m_fLoaderYaw;
	protected bool m_bHasLoader;
	protected bool m_bWeapon;			//!< There is one to lay on their chest
	protected bool m_bFetch;			//!< It lies on the ground
	protected vector m_aWeaponFrom[4];
	protected BCL_EHandPose m_eWeaponPose = BCL_EHandPose.RIFLE;
	protected float m_fFetchWalk;		//!< Seconds for one way
	protected vector m_vFetchPlace;		//!< Where the loader picks it up, on the ground frame
	protected float m_fFetchYaw;
	protected vector m_vGaze;			//!< Of the loader, seen from them
	protected bool m_bUnloading;		//!< The time runs backwards once the loader has arrived
	protected float m_fArrive;			//!< Seconds until then
	protected float m_fArrived;
	protected float m_fWeaponSide = 1;	//!< Side the weapon was laid down from

	// Seconds
	protected static const float GRAB_S = 0.8;
	protected static const float REACH_S = 0.6;
	protected static const float ROLL_S = 1.2;
	protected static const float PUSH_S = 0.8;
	protected static const float GRIP_S = 0.5;
	protected static const float LOWER_S = 1.4;
	protected static const float CENTER_S = 0.7;
	protected static const float RISE_S = 0.8;
	protected static const float PICK_S = 1.1;
	protected static const float LAY_S = 1.4;
	protected static const float HANDS_S = 1.0;			//!< To put the hands of the casualty on the weapon
	protected static const float UNLOAD_SPEED = 1.3;
	protected static const float LEAVE_S = 0.6;			//!< To get up from the litter that was laid aside
	protected static const float SETTLE_S = 0.15;
	protected static const float FETCH_SPEED = 1.7;
	protected static const float WALK_SPEED = 2.2;
	protected static const float MIN_WALK_S = 1;
	protected static const float MAX_WALK_S = 4;
	protected static const float CARRY_SPEED = 0.9;
	protected static const float MIN_CARRY_S = 1.6;
	protected static const float MAX_CARRY_S = 4.5;

	// Of the litter, metres
	protected static const float POLE_HEIGHT = 0.135;
	protected static const float POLE_OFFSET = 0.264;
	protected static const float POLE_RADIUS = 0.025;
	protected static const float FOOT_OFFSET = 0.25;
	protected static const float TILT = 1.4;			//!< Radians, standing on its edge
	protected static const float BESIDE = 0.45;			//!< On its edge next to the casualty, from where it ends up
	protected static const float CARRY_LIFT = 0.3;

	// Of the casualty, metres
	static const float SHIFT = 0.26;					//!< From where they lie to where the litter ends up
	static const float ASIDE = 0.65;					//!< From where the litter was to where it is laid aside
	protected static const float BODY_AXIS = 0.245;		//!< Hips above the origin of the pose
	protected static const float LYING_AXIS = 0.108;	//!< Hips above the ground
	protected static const float SIDE_AXIS = 0.235;		//!< Hips above the ground, on their side
	protected static const float OFF_CENTER = -0.085;	//!< On the litter before they are moved to the middle

	// Of the loader, metres
	protected static const float ALONG = -0.22;			//!< Between the shoulder and the hip of the casualty
	protected static const float GRIP_HEIGHT = 0.86;	//!< Of the upper pole while the litter is carried on level ground
	protected static const float HAND_SPACING = 0.24;
	protected static const float CLEAR_OF_ENDS = 1.55;
	protected static const float CLEAR_OF_SIDES = 0.68;
	protected static const float PICK_BEND = 2.1;
	protected static const float END_REACH = 0.85;
	protected static const float PICK_DISTANCE = 0.42;	//!< From the weapon on the ground

	//------------------------------------------------------------------------------------------------
	//! \param[in] litter where it is now
	//! \param[in] ground where it ends up
	//! \param[in] side of the casualty the litter is on, seen along the ground frame, -1 or 1
	void BCL_LitterLoading(vector litter[4], vector ground[4], float side, float walk)
	{
		Math3D.MatrixCopy(ground, m_aGround);
		m_fWalk = walk;
		m_fSide = side;
		m_fWeaponSide = side;
		GetNearestEnd(litter, ground, m_aLitterFrom);
		vector beside = ground[3] + ground[0] * (side * BESIDE);
		float turn = Math.AbsFloat(Turn(Math.Atan2(m_aLitterFrom[2][0], m_aLitterFrom[2][2]), Math.Atan2(ground[2][0], ground[2][2]), 1) - Math.Atan2(m_aLitterFrom[2][0], m_aLitterFrom[2][2]));
		m_fCarry = Math.Clamp((vector.Distance(beside, litter[3]) + turn * 0.6) / CARRY_SPEED + 1, MIN_CARRY_S, MAX_CARRY_S);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] ground where the litter stands with the casualty
	//! \param[in] aside where it ends up
	//! \param[in] side of the loader
	//! \param[in] weaponSide side the weapon was laid down from
	static BCL_LitterLoading CreateUnloading(vector ground[4], vector aside[4], float side, float walk, float weaponSide)
	{
		BCL_LitterLoading unloading = new BCL_LitterLoading(aside, ground, side, LEAVE_S);
		unloading.m_bUnloading = true;
		unloading.m_fArrive = walk;
		unloading.m_fWeaponSide = weaponSide;
		return unloading;
	}

	//------------------------------------------------------------------------------------------------
	//! After the weapon is known, it takes longer with one
	void StartUnloading()
	{
		m_fTime = GetUnloadStart();
	}

	//------------------------------------------------------------------------------------------------
	bool IsUnloading()
	{
		return m_bUnloading;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetUnloadStart()
	{
		return m_fWalk + GetEndTime() + RISE_S + SETTLE_S;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] from where the weapon of the casualty lies
	//! \param[in] fetch false if they still have it
	void SetWeapon(vector from[4], bool fetch, BCL_EHandPose pose)
	{
		m_bWeapon = true;
		m_bFetch = fetch;
		m_eWeaponPose = pose;
		if (!fetch)
			return;

		Math3D.MatrixCopy(from, m_aWeaponFrom);
		vector weapon = from[3];
		weapon = weapon.InvMultiply4(m_aGround);
		weapon[1] = 0;
		vector kneel = GetKneelPlace();
		vector away = kneel - weapon;
		if (away.LengthSq() < 0.01)
			away = Vector(m_fSide, 0, 0);

		m_vFetchPlace = weapon + away.Normalized() * PICK_DISTANCE;
		if (Math.AbsFloat(weapon[2]) > END_REACH && Math.AbsFloat(weapon[0]) < CLEAR_OF_SIDES)
		{
			// At one end, between the handles
			float end = 1;
			if (weapon[2] < 0)
				end = -1;

			m_vFetchPlace = Vector(weapon[0], 0, end * Math.Max(Math.AbsFloat(weapon[2]) + PICK_DISTANCE, CLEAR_OF_ENDS - 0.15));
		}
		else if (Math.AbsFloat(m_vFetchPlace[0]) < CLEAR_OF_SIDES && Math.AbsFloat(m_vFetchPlace[2]) < CLEAR_OF_ENDS - 0.2)
		{
			// The side the middle of the weapon is on
			vector middle = from[3] + from[2] * 0.2;
			middle = middle.InvMultiply4(m_aGround);
			float side = m_fSide;
			if (middle[0] * m_fSide < 0)
				side = -m_fSide;

			m_vFetchPlace[0] = side * CLEAR_OF_SIDES;
		}

		m_fFetchYaw = Math.Atan2(weapon[0] - m_vFetchPlace[0], weapon[2] - m_vFetchPlace[2]);
		vector corner = GetCorner(m_vFetchPlace, kneel);
		m_fFetchWalk = Math.Clamp((vector.Distance(m_vFetchPlace, corner) + vector.Distance(corner, kneel)) / FETCH_SPEED + 0.5, 0.7, 4.5);
	}

	//------------------------------------------------------------------------------------------------
	//! Next to the litter once the casualty lies on it
	protected vector GetKneelPlace()
	{
		return Vector(m_fSide * (POLE_OFFSET + 0.52), 0, ALONG);
	}

	//------------------------------------------------------------------------------------------------
	//! Both ends of the litter look the same, so it never has to be turned around
	protected static void GetNearestEnd(vector litter[4], vector ground[4], out vector result[4])
	{
		Math3D.MatrixCopy(litter, result);
		if (vector.Dot(litter[2], ground[2]) >= 0)
			return;

		result[0] = -litter[0];
		result[2] = -litter[2];
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] body frame of the casualty
	static float GetSide(vector litter[4], vector body[4])
	{
		if (vector.Dot(litter[3] - body[3], body[0]) < 0)
			return -1;

		return 1;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] body frame of the casualty
	static float GetWalkTime(IEntity loader, vector litter[4], vector body[4])
	{
		if (!loader)
			return MIN_WALK_S;

		vector from[4];
		GetNearestEnd(litter, body, from);
		float side = GetSide(litter, body);
		vector position = loader.GetOrigin();
		vector start = position.InvMultiply4(from);
		start[1] = 0;
		vector target = GetGrabPlace(side);
		vector corner = GetCorner(start, target);
		float distance = vector.Distance(start, corner) + vector.Distance(corner, target);
		return Math.Clamp(distance / WALK_SPEED + 0.5, MIN_WALK_S, MAX_WALK_S);
	}

	//------------------------------------------------------------------------------------------------
	static float GetUnloadWalkTime(notnull IEntity loader, vector litter[4], float side)
	{
		vector position = loader.GetOrigin();
		vector start = position.InvMultiply4(litter);
		start[1] = 0;
		vector target = Vector(side * (POLE_OFFSET + 0.52), 0, ALONG);
		vector corner = GetCorner(start, target);
		float distance = vector.Distance(start, corner) + vector.Distance(corner, target);
		return Math.Clamp(distance / WALK_SPEED + 0.5, MIN_WALK_S, MAX_WALK_S);
	}

	//------------------------------------------------------------------------------------------------
	//! Relative to the litter on the ground
	protected static vector GetGrabPlace(float side)
	{
		return Vector(side * (POLE_OFFSET + 0.4), 0, ALONG);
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

		return Vector(side * 0.2, 0, end * CLEAR_OF_ENDS);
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
	bool IsDone()
	{
		if (m_bUnloading)
			return m_fTime <= 0;

		return m_fTime >= m_fWalk + GetEndTime() + RISE_S;
	}

	//------------------------------------------------------------------------------------------------
	void Update(float timeSlice)
	{
		if (m_bUnloading)
		{
			if (m_fArrive > m_fArrived)
				m_fArrived += timeSlice;
			else
				m_fTime = Math.Max(m_fTime - timeSlice * UNLOAD_SPEED, 0);

			return;
		}

		if (m_fTime >= 0)
			m_fTime += timeSlice;
	}

	//------------------------------------------------------------------------------------------------
	// Beginning of each step, seconds after the loader has reached the litter
	protected float GetReachTime()
	{
		return GRAB_S + m_fCarry;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetRollTime()
	{
		return GetReachTime() + REACH_S;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetPushTime()
	{
		return GetRollTime() + ROLL_S;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetLowerTime()
	{
		return GetPushTime() + PUSH_S + GRIP_S;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetCenterTime()
	{
		return GetLowerTime() + LOWER_S;
	}

	//------------------------------------------------------------------------------------------------
	//! The casualty is in place
	protected float GetLoadedTime()
	{
		return GetCenterTime() + CENTER_S;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetPickTime()
	{
		return GetLoadedTime() + RISE_S * 0.7 + m_fFetchWalk;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetLayTime()
	{
		if (m_bFetch)
			return GetPickTime() + PICK_S + m_fFetchWalk;

		return GetLoadedTime();
	}

	//------------------------------------------------------------------------------------------------
	//! The loader gets up for the last time
	protected float GetEndTime()
	{
		if (m_bWeapon && !m_bUnloading)
			return GetLayTime() + LAY_S + HANDS_S;

		return GetLoadedTime();
	}

	//------------------------------------------------------------------------------------------------
	//! 1 once the hands of the casualty lie on the weapon
	float GetLaid()
	{
		if (!m_bWeapon || m_fTime < 0)
			return 0;

		if (m_bUnloading)
			return Step(GetPushTime() + 0.45, 0.6);

		return Step(GetLayTime() + LAY_S + 0.2, HANDS_S - 0.3);
	}

	//------------------------------------------------------------------------------------------------
	//! Wrist of the casualty, folded on their belly or on top of the weapon
	//! \param[in] side -1 left, 1 right
	static vector GetWrist(float side, float hold)
	{
		vector folded = Vector(side * 0.1, 0.42, -0.2 + side * 0.04);
		vector onWeapon = Vector(side * 0.11, 0.51, -0.12 - side * 0.09);

		// Around the weapon instead of through it
		float around = Math.Sin(hold * Math.PI);
		return vector.Lerp(folded, onWeapon, hold) + Vector(side * 0.09 * around, 0.07 * around, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Of the casualty: the shoulders go first when they are rolled, the hips follow. Sideways, near side positive.
	float GetTwist()
	{
		if (m_fTime < 0)
			return 0;

		float roll = Step(GetRollTime(), ROLL_S);
		return -m_fSide * 0.5 * roll * (1 - roll) * (1 - Step(GetLowerTime(), LOWER_S));
	}

	//------------------------------------------------------------------------------------------------
	//! Down on the knees for the weapon
	protected float GetPick()
	{
		if (!m_bFetch)
			return 0;

		return Step(GetPickTime() - 0.35, PICK_S * 0.7) * (1 - Step(GetPickTime() + PICK_S * 0.55, PICK_S * 0.75));
	}

	//------------------------------------------------------------------------------------------------
	protected float GetLay()
	{
		if (!m_bFetch)
			return 0;

		return Step(GetLayTime() - 0.35, 0.75) * (1 - Step(GetEndTime(), RISE_S));
	}

	//------------------------------------------------------------------------------------------------
	//! The hand that lays it down with the muzzle towards the feet
	bool IsLeftHanded()
	{
		return m_fSide > 0;
	}

	//------------------------------------------------------------------------------------------------
	//! World transform of the weapon of the casualty
	//! \param[in] place of the loader
	//! \param[in] slung where it is while nobody touches it, unless it was lost
	//! \param[in] swing of the arm that carries it
	void GetWeapon(vector place[4], vector body[4], vector slung[4], float swing, out vector weapon[4])
	{
		vector chest[4];
		BCL_ChestWeapon.GetPlace(body, m_fWeaponSide, chest);
		if (m_bUnloading)
		{
			// Held on the chest until they lie on their side, then over it and behind the back
			float front = Step(GetPushTime(), PUSH_S + 0.1);
			if (front >= 1)
			{
				Math3D.MatrixCopy(chest, weapon);
				return;
			}

			// The muzzle turns away from the helper
			float angle = (1 - front) * Math.PI;
			float over = Math.Sin(angle);
			vector barrel = chest[2] * Math.Cos(angle) + body[1] * over;
			barrel = vector.Lerp(slung[2], barrel, Smooth(front * 2.5));
			vector upper = vector.Lerp(slung[1], chest[1], front) + body[0] * (m_fSide * 0.5 * over);
			BCL_HeldWeapon.GetOrientation(barrel.Normalized(), upper, weapon);
			weapon[3] = vector.Lerp(slung[3], chest[3], front) + body[0] * (m_fSide * 0.42 * over);
			return;
		}

		if (!m_bFetch)
		{
			// Around their side instead of through them
			float drawn = Step(GetLayTime(), LAY_S - 0.2);
			BCL_HeldWeapon.BlendTransform(slung, chest, drawn, weapon);
			float around = Math.Sin(drawn * Math.PI);
			weapon[3] = weapon[3] + body[0] * (m_fSide * 0.42 * around) + body[1] * (0.12 * around);
			return;
		}

		float lifted = Step(GetPickTime() + PICK_S * 0.5, PICK_S * 0.5);
		if (lifted <= 0)
		{
			Math3D.MatrixCopy(m_aWeaponFrom, weapon);
			return;
		}

		float laid = Step(GetLayTime() + 0.2, LAY_S - 0.4);
		if (laid >= 1)
		{
			Math3D.MatrixCopy(chest, weapon);
			return;
		}

		// Hanging from the hand
		float side = 1;
		if (IsLeftHanded())
			side = -1;

		vector held[4], hold[4], carried[4];
		// Muzzle down next to the leg, raised while they kneel
		float low = Math.Max(GetPick(), GetLay());
		float down = Math.Lerp(0.86, 0.35, low) - 0.03 * swing;

		// Turned across the body next to the litter, never at the face of the casualty
		float across = Step(GetLayTime() - 0.75, 0.8);
		float level = Math.Sqrt(1 - down * down);
		vector muzzle = vector.Lerp(Vector(side * 0.12, -down, level), Vector(-side * 0.85, -0.4, 0.35), across);
		vector top = vector.Lerp(Vector(side * 0.12, 0.5, 0.8), Vector(-side * 0.3, 0.9, 0.2), across);
		BCL_HeldWeapon.GetOrientation(muzzle.Normalized(), top, held);
		BCL_HandPose.GetHold(m_eWeaponPose, IsLeftHanded(), hold);
		vector wrist = hold[3];
		held[3] = Vector(side * 0.29, 0.9 - 0.36 * low + 0.012 * Math.AbsFloat(swing), 0.13 + 0.12 * low + 0.05 * swing) - wrist.Multiply3(held);
		Math3D.MatrixMultiply4(place, held, carried);
		if (laid > 0)
		{
			BCL_HeldWeapon.BlendTransform(carried, chest, laid, weapon);
			weapon[3] = weapon[3] + vector.Up * (0.14 * Math.Sin(laid * Math.PI));
			return;
		}

		// Out from under the litter first
		BCL_HeldWeapon.BlendTransform(m_aWeaponFrom, carried, lifted, weapon);
		vector position = weapon[3];
		position[1] = Math.Lerp(m_aWeaponFrom[3][1], carried[3][1], lifted * lifted);
		vector pulled = vector.Lerp(m_aWeaponFrom[3], carried[3], 1 - (1 - lifted) * (1 - lifted));
		position[0] = pulled[0];
		position[2] = pulled[2];
		weapon[3] = position;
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
	//! Radians, 0 on its feet
	protected float GetTilt()
	{
		return TILT * Step(GRAB_S - 0.1, m_fCarry * 0.45) * (1 - Step(GetLowerTime(), LOWER_S));
	}

	//------------------------------------------------------------------------------------------------
	protected float GetLift()
	{
		return CARRY_LIFT * Step(GRAB_S, m_fCarry * 0.4) * (1 - Step(GRAB_S + m_fCarry * 0.6, m_fCarry * 0.4));
	}

	//------------------------------------------------------------------------------------------------
	//! The litter as if it stood on its feet, it is tilted around the far ones
	protected void GetBase(out vector base[4])
	{
		vector beside[4];
		Math3D.MatrixCopy(m_aGround, beside);
		float away = 1 - Step(GetPushTime(), PUSH_S);
		beside[3] = beside[3] + beside[0] * (m_fSide * BESIDE * away);
		Mix(m_aLitterFrom, beside, Step(GRAB_S + 0.1, m_fCarry - 0.2), base);
	}

	//------------------------------------------------------------------------------------------------
	//! Height of the origin of the tilted litter, it always touches the ground
	protected static float GetTiltedHeight(float tilt)
	{
		float feet = FOOT_OFFSET * Math.Sin(tilt);
		float pole = POLE_OFFSET * Math.Sin(tilt) - POLE_HEIGHT * Math.Cos(tilt) + POLE_RADIUS;
		return Math.Max(feet, pole);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tilt(vector base[4], float tilt, float lift, out vector result[4])
	{
		vector up = base[1] * Math.Cos(tilt) - base[0] * (m_fSide * Math.Sin(tilt));
		BCL_CharacterRig.MatrixFromUpAndForward(up, base[2], result);
		result[3] = base[3] - base[0] * (m_fSide * FOOT_OFFSET * (1 - Math.Cos(tilt))) + base[1] * (GetTiltedHeight(tilt) + lift);
	}

	//------------------------------------------------------------------------------------------------
	void GetLitter(out vector litter[4])
	{
		if (m_fTime < 0)
		{
			Math3D.MatrixCopy(m_aLitterFrom, litter);
			return;
		}

		vector base[4];
		GetBase(base);
		Tilt(base, GetTilt(), GetLift(), litter);
	}

	//------------------------------------------------------------------------------------------------
	//! How far the casualty has been rolled, negative to the left
	float GetRoll()
	{
		if (m_fTime < 0)
			return 0;

		return -m_fSide * Step(GetRollTime(), ROLL_S) * (1 - Step(GetLowerTime(), LOWER_S));
	}

	//------------------------------------------------------------------------------------------------
	//! 1 while the casualty lies as they fell, 0 once their limbs have been put in order
	float GetLimp()
	{
		if (m_bUnloading)
			return 0;

		return 1 - Step(GetReachTime(), REACH_S + ROLL_S * 0.4);
	}

	//------------------------------------------------------------------------------------------------
	//! Frame for the pose of the casualty
	void GetBody(out vector body[4])
	{
		vector onLitter[4], shift[4];
		if (Step(GetPushTime(), PUSH_S) >= 1)
		{
			// Carried by the bed
			Tilt(m_aGround, GetTilt(), 0, onLitter);
			Math3D.MatrixIdentity4(shift);
			shift[3] = Vector(m_fSide * OFF_CENTER * (1 - Step(GetCenterTime(), CENTER_S)), 0, 0);
			Math3D.MatrixMultiply4(onLitter, shift, body);
			return;
		}

		// Rolling on the ground, to where the litter meets their back
		Tilt(m_aGround, TILT, 0, onLitter);
		vector end = onLitter[3] + onLitter[0] * (m_fSide * OFF_CENTER) + onLitter[1] * BODY_AXIS;
		end = end.InvMultiply4(m_aGround);
		float roll = Step(GetRollTime(), ROLL_S);
		float flat = LYING_AXIS * Math.Cos(TILT * roll);
		float side = Math.Sin(TILT * roll) / Math.Sin(TILT);
		float height = Math.Max(Math.Sqrt(flat * flat * (1 - side * side) + end[1] * end[1] * side * side), LYING_AXIS);
		vector local[4], rolled[4];
		vector up = Vector(-m_fSide * Math.Sin(TILT * roll), Math.Cos(TILT * roll), 0);
		BCL_CharacterRig.MatrixFromUpAndForward(up, vector.Forward, local);
		local[3] = Vector(Math.Lerp(-m_fSide * SHIFT, end[0], roll), height, 0) - up * BODY_AXIS;
		Math3D.MatrixMultiply4(m_aGround, local, rolled);

		// Limp bodies do not lie as exactly as the pose
		float share = Step(GetReachTime(), REACH_S + ROLL_S * 0.4);
		if (share >= 1 || m_bUnloading)
			Math3D.MatrixCopy(rolled, body);
		else
			Mix(m_aBodyFrom, rolled, share, body);
	}

	//------------------------------------------------------------------------------------------------
	void SetLoader(notnull IEntity loader)
	{
		if (m_bHasLoader)
			return;

		m_bHasLoader = true;
		vector position = loader.GetOrigin();
		vector direction = loader.GetTransformAxis(2);
		if (m_bUnloading)
		{
			m_vLoaderFrom = position.InvMultiply4(m_aGround);
			direction = direction.InvMultiply3(m_aGround);
		}
		else
		{
			m_vLoaderFrom = position.InvMultiply4(m_aLitterFrom);
			direction = direction.InvMultiply3(m_aLitterFrom);
		}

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
	//! Near pole of the tilted litter, sideways from its base
	protected static float GetPoleDistance(float tilt)
	{
		return POLE_OFFSET * Math.Cos(tilt) - POLE_HEIGHT * Math.Sin(tilt) - FOOT_OFFSET * (1 - Math.Cos(tilt));
	}

	//------------------------------------------------------------------------------------------------
	//! Way covered at a steady pace, with a short start and stop
	protected static float Travel(float time)
	{
		time = Math.Clamp(time, 0, 1);
		float ramp = 0.22;
		float pace = 1 / (1 - ramp);
		if (time < ramp)
			return pace * time * time * 0.5 / ramp;

		if (time > 1 - ramp)
		{
			float rest = 1 - time;
			return 1 - pace * rest * rest * 0.5 / ramp;
		}

		return pace * (time - ramp * 0.5);
	}

	//------------------------------------------------------------------------------------------------
	//! A curve past the corner, looking where they go
	protected static void Walk(vector start, vector corner, vector target, float yawFrom, float yawTo, float progress, out vector position, out vector direction)
	{
		vector middle = corner * 2 - (start + target) * 0.5;
		vector first = vector.Lerp(start, middle, progress);
		vector second = vector.Lerp(middle, target, progress);
		position = vector.Lerp(first, second, progress);
		vector travel = second - first;
		float yaw = yawFrom;
		if (travel.LengthSq() > 0.04)
			yaw = Turn(yaw, Math.Atan2(travel[0], travel[2]), Smooth(progress / 0.25));

		yaw = Turn(yaw, yawTo, Smooth((progress - 0.7) / 0.3));
		direction = Vector(Math.Sin(yaw), 0, Math.Cos(yaw));
	}

	//------------------------------------------------------------------------------------------------
	//! Walk round to the litter, then stay behind its near pole
	void GetLoaderPlace(out vector place[4])
	{
		vector position, direction, base[4], shift;
		if (m_bUnloading && m_fArrived < m_fArrive)
		{
			// To the side of the casualty
			float arriving = Travel(m_fArrived / Math.Max(m_fArrive - 0.2, 0.5));
			vector beside = GetKneelPlace();
			vector origin = m_vLoaderFrom;
			origin[1] = 0;
			Walk(origin, GetCorner(origin, beside), beside, m_fLoaderYaw, -m_fSide * Math.PI * 0.5, arriving, position, direction);
			position[1] = Math.Lerp(m_vLoaderFrom[1], 0, arriving);
			Math3D.MatrixCopy(m_aGround, base);
		}
		else if (m_bUnloading && m_fTime < m_fWalk)
		{
			position = GetGrabPlace(m_fSide);
			direction = Vector(-m_fSide, 0, 0);
			Math3D.MatrixCopy(m_aLitterFrom, base);
		}
		else if (m_fTime < m_fWalk)
		{
			float progress = Travel(m_fTime / Math.Max(m_fWalk - 0.2, 0.5));
			vector target = GetGrabPlace(m_fSide);
			vector start = m_vLoaderFrom;
			start[1] = 0;
			Walk(start, GetCorner(start, target), target, m_fLoaderYaw, -m_fSide * Math.PI * 0.5, progress, position, direction);
			position[1] = Math.Lerp(m_vLoaderFrom[1], 0, progress);
			Math3D.MatrixCopy(m_aLitterFrom, base);
		}
		else if (m_bFetch && Step(GetLoadedTime() + RISE_S * 0.7, 0.1) > 0)
		{
			// To the weapon and back
			vector kneel = GetKneelPlace();
			float kneelYaw = -m_fSide * Math.PI * 0.5;
			vector turn = GetCorner(m_vFetchPlace, kneel);
			if (m_fTime - m_fWalk < GetPickTime() + PICK_S * 0.5)
				Walk(kneel, turn, m_vFetchPlace, kneelYaw, m_fFetchYaw, Travel((m_fTime - m_fWalk - GetPickTime() + m_fFetchWalk) / m_fFetchWalk), position, direction);
			else
				Walk(m_vFetchPlace, turn, kneel, m_fFetchYaw, kneelYaw, Travel((m_fTime - m_fWalk - GetPickTime() - PICK_S) / m_fFetchWalk), position, direction);

			Math3D.MatrixCopy(m_aGround, base);
		}
		else
		{
			// Close to the pole to reach over it, back again to make room when it comes down
			GetBase(base);
			float close = Step(GetReachTime() - 0.3, REACH_S) * (1 - Step(GetLowerTime(), LOWER_S * 0.8));
			float distance = Math.Lerp(0.4, 0.22, close) + 0.12 * Step(GetCenterTime() + CENTER_S, RISE_S);
			position = Vector(m_fSide * (GetPoleDistance(GetTilt()) + distance), 0, ALONG);

			// Right behind the pole, which is not straight above its place on the ground on a slope
			vector litter[4];
			Tilt(base, GetTilt(), GetLift(), litter);
			vector pole = Vector(m_fSide * POLE_OFFSET, POLE_HEIGHT, ALONG);
			pole = pole.Multiply4(litter);
			shift = (base[1] - vector.Up) * vector.Dot(pole - base[3], base[1]);
			direction = Vector(-m_fSide, 0, 0);
		}

		direction = direction.Multiply3(base);
		direction[1] = 0;
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, direction, place);
		place[3] = position.Multiply4(base) + shift;
	}

	//------------------------------------------------------------------------------------------------
	//! Where a hand has to be, in the model space of the loader
	//! \param[in] point on the casualty
	//! \param[in] fingers and palm directions relative to the casualty
	protected static void BlendHand(BCL_CharacterRig rig, vector body[4], vector point, vector fingers, vector palm, float share, inout vector hand, inout vector handFingers, inout vector handPalm)
	{
		if (share <= 0)
			return;

		hand = vector.Lerp(hand, rig.ToModel(point.Multiply4(body)), share);
		handFingers = vector.Lerp(handFingers, rig.ToModelDir(fingers.Multiply3(body)), share);
		handPalm = vector.Lerp(handPalm, rig.ToModelDir(palm.Multiply3(body)), share);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] load transform of the weapon of the casualty
	void PoseLoader(notnull BCL_CharacterRig rig, notnull BCL_Gait gait, notnull BCL_HeldWeapon weapon, vector body[4], vector load[4], float timeSlice)
	{
		// Without a weapon to fetch they stay down until the end
		float end = GetEndTime();
		float pick = GetPick();
		float lay = GetLay();
		float hold, hands;
		if (m_bFetch)
		{
			end = GetLoadedTime();
			hold = Step(GetPickTime() - 0.1, PICK_S * 0.5) * (1 - Step(GetLayTime() + LAY_S - 0.15, 0.35));
		}
		else if (m_bWeapon && !m_bUnloading)
		{
			hold = Step(GetLayTime() + LAY_S * 0.3, LAY_S * 0.4) * (1 - Step(GetLayTime() + LAY_S - 0.15, 0.35));
		}

		if (m_bWeapon && !m_bUnloading)
			hands = Step(GetLayTime() + LAY_S - 0.1, 0.35) * (1 - Step(GetEndTime() - 0.1, 0.4));

		float standing = Step(GRAB_S, m_fCarry * 0.4) * (1 - Step(GRAB_S + m_fCarry * 0.55, m_fCarry * 0.45));
		float kneel = Step(-0.35, 0.8) * (1 - standing) * (1 - Step(end, RISE_S));
		kneel = Math.Max(kneel, Math.Max(pick, lay));
		float push = Step(GetReachTime(), REACH_S);
		float pull = Step(GetPushTime() + PUSH_S - 0.1, GRIP_S);
		float raise;
		if (m_bUnloading)
		{
			// Both hands raise the near edge of the litter
			pull = Step(GetCenterTime() + 0.2, 0.5);
			raise = Step(GetPushTime() + PUSH_S * 0.5, 0.45) * (1 - pull);
			if (m_bWeapon)
				hold = Step(GetPushTime() - 0.15, 0.25) * (1 - Step(GetPushTime() + PUSH_S, 0.35));
		}

		float release = Step(end - 0.1, 0.45);
		float over = push * (1 - 0.5 * Step(GetLowerTime(), LOWER_S));

		// Down to the pole on the ground, further down over the edge of the litter
		float low = Step(-0.1, GRAB_S * 0.8) * (1 - Step(GRAB_S, m_fCarry * 0.35));
		float bend = Math.Max(low * 1.1, Math.Lerp(0.3, 0.85, push)) + over * 0.75;
		bend = Math.Lerp(bend, 0.2, release);
		bend = Math.Max(bend, Math.Max(pick * PICK_BEND, lay * (0.95 + 0.5 * hands)));

		// Their weight goes back to pull and follows the litter down
		float rolling = Step(GetRollTime(), ROLL_S) * (1 - Step(GetPushTime(), PUSH_S));
		float pulling = Step(GetLowerTime() - 0.3, 0.6) * (1 - Step(GetLowerTime() + LOWER_S * 0.4, LOWER_S * 0.6));
		bend -= 0.12 * rolling + 0.16 * pulling;

		// The back bends before the knees do and straightens after them
		float early = Math.Max(Step(-0.55, 0.8) * (1 - standing) * (1 - Step(end + 0.12, RISE_S)), kneel);
		bend = bend * early + (0.02 * Math.Sin(m_fTime * 1.9) + 0.012 * Math.Sin(m_fTime * 3.1 + 1)) * early;

		// On one knee, on both only to reach over the litter
		float half = 1 - Step(GRAB_S + m_fCarry * 0.4, m_fCarry * 0.15) * (1 - Step(end - 0.15, 0.5));
		float turn = (pick * 0.4 + lay * 0.12) * kneel;
		if (!IsLeftHanded())
			turn = -turn;

		weapon.Update(false, timeSlice);
		rig.Begin(timeSlice);

		vector base[4], litter[4];
		GetBase(base);
		Tilt(base, GetTilt(), GetLift(), litter);

		// Across a slope one end of the pole is lower, go down until both hands reach it
		float lowest = GRIP_HEIGHT;
		for (int which = -1; which <= 1; which += 2)
		{
			vector onLitter = Vector(m_fSide * POLE_OFFSET, POLE_HEIGHT, ALONG + HAND_SPACING * which);
			vector gripAt = rig.ToModel(onLitter.Multiply4(litter));
			lowest = Math.Min(lowest, gripAt[1]);
		}

		gait.PoseLegs(rig, 0.03 + standing * (0.12 + Math.Min((GRIP_HEIGHT - lowest) * 3, 0.45)));
		if (kneel > 0)
		{
			vector hips[4], mat[4];
			float ahead = 1;
			if (!IsLeftHanded())
				ahead = -1;

			BCL_CharacterRig.MatrixFromUpAndForward(Vector(0, 1, bend * 0.5), Vector(-ahead * 0.12 * half * kneel, 0, 1), hips);
			hips[3] = Vector(0, Math.Lerp(0.915, 0.53, kneel) - 0.05 * pick + 0.02 * half * kneel, -0.03 - 0.06 * kneel - 0.03 * pulling);
			rig.SetMatrix(BCL_EBone.HIPS, hips);
			for (int bone = BCL_EBone.SPINE1; bone <= BCL_EBone.SPINE5; bone++)
			{
				// A round back, the shoulder of the reaching arm goes ahead
				float share = (bone - BCL_EBone.SPINE1) * 0.25;
				BCL_CharacterRig.MatrixFromUpAndForward(Vector(0, 1, bend * Math.Lerp(0.72, 1.18, share) + 0.03), Vector(turn * share, 0, 1), mat);
				rig.SetRotation(bone, mat[0], mat[1], mat[2]);
			}

		}

		Look(rig, body, load, pick, timeSlice);

		for (int i; i < 2; i++)
		{
			bool left = i == 0;
			float side = 1;
			if (left)
				side = -1;

			if (kneel > 0)
			{
				// The one on the side of the working hand goes down first, the other foot stays in front
				float planted;
				if (left != IsLeftHanded())
					planted = half;

				float back = kneel * (1 - planted);
				vector foot = vector.Lerp(Vector(side * 0.12, 0.1, -0.01), Vector(side * 0.14, 0.12, -0.42), back) + Vector(side * 0.06, 0, 0.2) * (kneel * planted);
				foot[1] = foot[1] + 0.07 * Math.Sin(back * Math.PI) + 0.05 * Math.Sin(kneel * Math.PI) * planted;
				vector footForward = vector.Lerp(Vector(side * 0.12, 0, 1), Vector(side * 0.1, -1, 0.25), back);
				vector footUp = vector.Lerp(vector.Up, Vector(0, 0.2, -1), back);
				rig.SetLeg(left, foot, Vector(side * (0.2 + 0.25 * kneel * planted), 0.1 * planted, 1), footForward, footUp);
			}

			// One hand at the shoulder of the casualty, the other at the hip
			bool atHip = side * m_fSide > 0;
			float along = ALONG - HAND_SPACING;
			if (atHip)
				along = ALONG + HAND_SPACING;

			vector hand = Vector(side * 0.27, Math.Lerp(0.87, 0.55, kneel), Math.Lerp(0.02, 0.22, kneel));
			float swing = gait.GetArmSwing(left) * Math.Clamp(gait.GetSpeed() / 1.5, 0, 1) * (1 - kneel);
			hand = hand + Vector(-side * 0.03 * Math.Max(swing, 0), 0.03 * Math.AbsFloat(swing), 0.21 * swing);
			vector fingers = Vector(0, -1, 0.15 + 0.45 * swing);
			vector palm = Vector(-side, 0, 0);

			// The other hand rests on the knee in front
			if (left != IsLeftHanded() && m_bWeapon)
			{
				float rest = Math.Max(pick, lay) * half;
				hand = vector.Lerp(hand, Vector(side * 0.2, 0.6, 0.27), rest);
				fingers = vector.Lerp(fingers, Vector(-side * 0.35, -0.35, 1), rest);
				palm = vector.Lerp(palm, Vector(-side * 0.2, -1, -0.2), rest);
			}

			vector free = hand;
			vector freeFingers = fingers;
			vector freePalm = palm;

			// The hand at the shoulder goes back to the pole to push the litter against their back
			float onPole = Step(0.05, GRAB_S * 0.75) * (1 - push);
			if (!atHip)
				onPole = Math.Max(onPole, Step(GetPushTime() - 0.25, 0.4) * (1 - pull));

			// One hand keeps the litter up while the other one takes the weapon
			if (atHip && m_bUnloading && m_bWeapon)
				onPole = Math.Max(onPole, Step(GetPushTime() - 0.1, 0.4) * (1 - pull));

			onPole = Math.Max(onPole, raise);
			if (onPole > 0)
			{
				vector grip[4];
				vector center = Vector(m_fSide * POLE_OFFSET, POLE_HEIGHT, along);
				vector direction = rig.ToModelDir(litter[2] * -(side * m_fSide));
				rig.GetHandleGrip(left, rig.ToModel(center.Multiply4(litter)), direction, grip);
				if (push > 0)
					BlendHand(rig, body, GetPushPoint(along), GetPushFingers(), GetPushPalm(), 1, hand, fingers, palm);

				hand = vector.Lerp(hand, grip[3], onPole);
				fingers = vector.Lerp(fingers, grip[1] * -side, onPole);
				palm = vector.Lerp(palm, grip[2] * side, onPole);
			}
			else
			{
				BlendHand(rig, body, GetPushPoint(along), GetPushFingers(), GetPushPalm(), push, hand, fingers, palm);
			}

			// Over the top to the front of the casualty, who is pulled down with the litter
			float front = 0.47;
			if (atHip)
				front = 0.41;

			front = Math.Lerp(0.36, front, Math.AbsFloat(GetRoll()));

			BlendHand(rig, body, Vector(m_fSide * 0.06, front, along), Vector(-m_fSide * 0.9, -0.1, 0.1), Vector(-m_fSide * 0.15, -1, 0), pull * (1 - release), hand, fingers, palm);
			if (release > 0)
			{
				hand = vector.Lerp(hand, free, release);
				fingers = vector.Lerp(fingers, freeFingers, release);
				palm = vector.Lerp(palm, freePalm, release);
			}

			if (hold > 0 && left == IsLeftHanded())
			{
				vector holdHand[4], onWeapon[4];
				BCL_HandPose.GetHold(m_eWeaponPose, left, holdHand);
				Math3D.MatrixMultiply4(load, holdHand, onWeapon);
				vector grab = rig.ToModel(onWeapon[3]);
				vector grabFingers = rig.ToModelDir(onWeapon[1]) * -side;
				vector grabPalm = rig.ToModelDir(onWeapon[2]) * side;
				if (m_bFetch)
				{
					// From above, whichever side it lies on. The grip only once it is off the ground.
					float gripped = Step(GetPickTime() + PICK_S * 0.55, PICK_S * 0.45);
					vector above = rig.ToModel(load[3] + vector.Up * 0.12);
					grab = vector.Lerp(above, grab, gripped);
					grabFingers = vector.Lerp("0 -0.8 0.6", grabFingers, gripped);
					grabPalm = vector.Lerp("0 -0.6 -0.8", grabPalm, gripped);
				}

				hand = vector.Lerp(hand, grab, hold);
				fingers = vector.Lerp(fingers, grabFingers, hold);
				palm = vector.Lerp(palm, grabPalm, hold);
			}
			else if (m_bWeapon && !m_bUnloading && left != IsLeftHanded())
			{
				// The other one steadies the front of the weapon
				float steady = Step(GetLayTime() + LAY_S * 0.35, LAY_S * 0.35) * (1 - Step(GetLayTime() + LAY_S - 0.15, 0.35));
				vector handguard = load[3] + load[2] * 0.3 + body[1] * 0.07 + body[0] * (m_fSide * 0.09);
				handguard = handguard.InvMultiply4(body);
				BlendHand(rig, body, handguard, Vector(-m_fSide, -0.1, 0.1), Vector(-m_fSide * 0.1, -1, 0), steady, hand, fingers, palm);
			}

			// Takes the wrists of the casualty to lay their hands on the weapon
			if (hands > 0)
			{
				float whose = -1;
				if (left == IsLeftHanded())
					whose = 1;

				vector wrist = GetWrist(whose, GetLaid()) + Vector(m_fSide * 0.09, 0.065, 0);
				BlendHand(rig, body, wrist, Vector(-m_fSide, -0.35, 0), Vector(-m_fSide * 0.35, -1, 0), hands, hand, fingers, palm);
			}

			rig.SetArm(left, hand, Vector(side * 0.7, 0.1, -0.8), fingers, palm);
			if (hold > 0 && left == IsLeftHanded())
				rig.SetHandPose(left, m_eWeaponPose, hold);
			else if (onPole > 0.5)
				rig.SetHandPose(left, BCL_EHandPose.HANDLE, onPole);
			else
				rig.SetHandPose(left, BCL_EHandPose.CHEST, Math.Max(Math.Max(push * (1 - release), onPole), hands));
		}

		weapon.PoseOnBack(rig);
		rig.End();
	}

	//------------------------------------------------------------------------------------------------
	//! Eyes on what they are working on, now and then on the face of the casualty
	protected void Look(notnull BCL_CharacterRig rig, vector body[4], vector load[4], float pick, float timeSlice)
	{
		float time = m_fTime - m_fWalk;
		vector pole = Vector(m_fSide * POLE_OFFSET, POLE_HEIGHT, ALONG);
		vector face = Vector(0, 0.3, -0.62);
		vector chest = Vector(0, 0.35, -0.15);
		vector target;
		if (time < 0)
			target = pole.Multiply4(m_aLitterFrom);
		else if (time < GetReachTime() - 0.4)
			target = chest.Multiply4(body);
		else if (time < GetReachTime() + 0.2)
			target = face.Multiply4(body);
		else if (time < GetLoadedTime() - 0.3)
			target = chest.Multiply4(body);
		else if (m_bFetch && time < GetLayTime() - 0.3 && time > GetLoadedTime() + 0.2)
		{
			// The weapon, then back to them
			if (time < GetPickTime() + PICK_S * 0.6)
				target = m_aWeaponFrom[3];
			else
				target = face.Multiply4(body);
		}
		else if (m_bWeapon && time < GetEndTime() - 0.2)
			target = chest.Multiply4(body);
		else
			target = face.Multiply4(body);

		vector head = rig.GetPosition(BCL_EBone.HEAD);
		vector direction = (rig.ToModel(target) - head).Normalized();

		// As far as a neck turns, on the way they mostly look ahead
		direction[2] = Math.Max(direction[2], 0.35);
		direction[0] = Math.Clamp(direction[0] / direction[2], -0.8, 0.8);
		direction[1] = Math.Clamp(direction[1] / direction[2], -1.1, 0.2);
		direction[2] = 1;
		if (m_vGaze == vector.Zero)
			m_vGaze = vector.Forward;

		m_vGaze = vector.Lerp(m_vGaze, direction, Math.Clamp(timeSlice * 5, 0, 1));
		vector forward = m_vGaze.Normalized();
		rig.SetHead(vector.Up - forward * forward[1], forward);
	}

	//------------------------------------------------------------------------------------------------
	//! Near side of the casualty: on top of the shoulder and the hip while they lie on their back, the
	//! same places end up on top again when they have been rolled over
	protected vector GetPushPoint(float along)
	{
		return vector.Lerp(Vector(m_fSide * 0.16, 0.37, along), Vector(m_fSide * 0.235, 0.27, along), Math.AbsFloat(GetRoll()));
	}

	//------------------------------------------------------------------------------------------------
	protected vector GetPushFingers()
	{
		return vector.Lerp(Vector(-m_fSide, -0.1, 0), Vector(-m_fSide * 0.3, 0.95, 0), Math.AbsFloat(GetRoll()));
	}

	//------------------------------------------------------------------------------------------------
	protected vector GetPushPalm()
	{
		return vector.Lerp(Vector(m_fSide * 0.1, -1, 0), Vector(-m_fSide, -0.3, 0), Math.AbsFloat(GetRoll()));
	}
}
