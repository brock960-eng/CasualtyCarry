//------------------------------------------------------------------------------------------------
//! Fore-and-aft carry: the person who picked up the casualty walks in front, between the legs and
//! with a hand under each knee. The second person walks behind with their hands locked over the chest.
modded class ACE_CarriableAnimationHelperComponent
{
	protected bool m_bBCL_Buddy;
	protected float m_fBCL_Settled;		//!< Since the last thing happened, other than walking
	protected ref BCL_GroundProbe m_BCL_RearGround = new BCL_GroundProbe();

	// Somebody took the legs of a casualty who was dragged. The one who dragged became the rear bearer.
	[RplProp()]
	protected bool m_bBCL_Raised;
	protected float m_fBCL_Raise = 1;		//!< 0 on the ground to 1 carried
	protected float m_fBCL_RaiseTime;
	protected bool m_bBCL_Turned = true;	//!< The leader has turned round and faces away from the casualty
	protected vector m_vBCL_RaiseHeading;
	protected vector m_vBCL_RaiseHips;		//!< In world space, before they were raised
	protected vector m_aBCL_RaiseRear[4];	//!< Where the casualty was dragged from
	protected ref array<vector> m_aBCL_RaisePose = {};

	protected static const float BCL_SETTLE_S = 3;

	protected static const float BCL_REAR_DISTANCE = 1.08;		//!< Close enough for the arms to reach around the casualty
	protected static const float BCL_GRIP_BEHIND_KNEE = 0.1;
	protected static const vector BCL_HIPS = "0 0.74 -0.45";	//!< Of the casualty
	protected static const int BCL_SLOT_REAR = 1;
	protected static const float BCL_RAISE_TIME_S = 1.3;
	protected static const float BCL_RAISE_TIMEOUT_S = 3;	//!< For the turn, and for the rear bearer to take their place
	protected static const float BCL_RAISE_CROUCH = 0.75;
	protected static const float BCL_RAISE_TURN_RATE = 200;	//!< Degrees per second
	protected static const float BCL_RAISE_TURNED_DOT = 0.95;
	protected static const float BCL_FEET_DOT = 0.5;

	//------------------------------------------------------------------------------------------------
	//! True while a single person is carrying a casualty in an upright stance and could use some help.
	//! Prisoners are led with the same component, but are none of our business.
	bool BCL_CanAssist()
	{
		return m_pCarrier && !m_bBCL_Raised && m_bCarrierAllowStandStance && ACE_Carrying_HelperCompartment.Cast(m_pOwner) && BCL_Casualty.IsPatient(m_pOwner.GetPerformer()) && !BCL_Body.IsBagged(m_pOwner.GetPerformer()) && !BCL_GetFollower(BCL_SLOT_REAR);
	}

	//------------------------------------------------------------------------------------------------
	//! True while a single person is dragging a casualty
	bool BCL_CanTakeLegs()
	{
		return m_pCarrier && !m_bBCL_Raised && !m_bCarrierAllowStandStance && ACE_Carrying_HelperCompartment.Cast(m_pOwner) && BCL_Casualty.IsPatient(m_pOwner.GetPerformer()) && !BCL_Body.IsBagged(m_pOwner.GetPerformer());
	}

	//------------------------------------------------------------------------------------------------
	//! In front of whoever drags, which is where the feet are
	bool BCL_IsAtFeet(notnull IEntity assistant)
	{
		vector direction = assistant.GetOrigin() - m_pCarrier.GetOrigin();
		direction[1] = 0;
		vector forward = m_pCarrier.GetTransformAxis(2);
		forward[1] = 0;
		return vector.Dot(direction.Normalized(), forward.Normalized()) > BCL_FEET_DOT;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: the assistant leads from now on, with the legs. Whoever dragged keeps hold of the chest.
	void BCL_TakeLegs(notnull SCR_ChimeraCharacter assistant)
	{
		SCR_ChimeraCharacter rear = m_pCarrier;
		if (!BCL_CanTakeLegs() || assistant == rear)
			return;

		// The casualty stays in the same helper
		bool terminate = m_bTerminateWhenReleased;
		m_bTerminateWhenReleased = false;
		m_bBCL_Raised = true;
		m_iCarrierID = Replication.FindItemId(assistant);
		OnCarrierChanged();
		m_bTerminateWhenReleased = terminate;
		Replication.BumpMe();

		if (!BCL_FollowerCompartment.Create(ACE_EAnimationHelperID.BCL_BEARER, rear, this, BCL_SLOT_REAR))
			Release();
	}

	//------------------------------------------------------------------------------------------------
	//! Nobody can carry them alone like this, so they are put down
	override void BCL_RemoveFollower(notnull BCL_FollowerCompartment follower)
	{
		bool held = m_aBCL_Followers.Contains(follower);
		super.BCL_RemoveFollower(follower);
		if (held && m_bBCL_Raised && m_pCarrier && !Replication.IsClient())
			Release();
	}

	//------------------------------------------------------------------------------------------------
	//! From the ground, on every machine that has seen them being dragged
	protected void BCL_StartRaise(vector previous[4])
	{
		vector heading = m_pCarrier.GetOrigin() - previous[3];
		heading[1] = 0;
		if (heading.LengthSq() < 0.01)
			heading = previous[2];

		m_vBCL_RaiseHeading = heading.Normalized();
		m_vBCL_Heading = m_vBCL_RaiseHeading;
		m_bBCL_HasHeading = true;
		m_bBCL_Turned = false;
		m_fBCL_RaiseTime = 0;
		m_fBCL_Raise = 0;
		Math3D.MatrixCopy(previous, m_aBCL_RaiseRear);
		BCL_Wake();
	}

	//------------------------------------------------------------------------------------------------
	protected void BCL_UpdateRaise(float timeSlice, BCL_FollowerCompartment follower)
	{
		m_fBCL_RaiseTime += timeSlice;
		if (!m_bBCL_Turned)
			m_bBCL_Turned = m_fBCL_RaiseTime > BCL_RAISE_TIMEOUT_S || vector.Dot(m_pCarrier.GetTransformAxis(2), m_vBCL_RaiseHeading) > BCL_RAISE_TURNED_DOT;

		if ((follower && follower.IsSeated()) || m_fBCL_RaiseTime > BCL_RAISE_TIMEOUT_S)
			m_fBCL_Raise = Math.Min(m_fBCL_Raise + timeSlice / BCL_RAISE_TIME_S, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected bool BCL_IsRaising()
	{
		return m_fBCL_Raise < 1 || !m_bBCL_Turned;
	}

	//------------------------------------------------------------------------------------------------
	protected float BCL_GetRaise()
	{
		return m_fBCL_Raise * m_fBCL_Raise * (3 - 2 * m_fBCL_Raise);
	}

	//------------------------------------------------------------------------------------------------
	//! The load does not turn along while the leader turns round
	override protected void BCL_GetCarryFrame(float timeSlice, out vector frame[4])
	{
		if (m_bBCL_Turned)
		{
			super.BCL_GetCarryFrame(timeSlice, frame);
			return;
		}

		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, m_vBCL_RaiseHeading, frame);
		frame[3] = m_pCarrier.GetOrigin();
	}

	//------------------------------------------------------------------------------------------------
	//! Only on the machine of the player who leads: turn round, and wait for the casualty to be lifted
	override protected void EOnFrame(IEntity owner, float timeSlice)
	{
		super.EOnFrame(owner, timeSlice);
		if (!m_pCarrier || !m_bBCL_Buddy || !BCL_IsRaising())
			return;

		InputManager inputManager = GetGame().GetInputManager();
		inputManager.SetActionValue("CharacterForward", 0);
		inputManager.SetActionValue("CharacterRight", 0);
		if (m_bBCL_Turned)
			return;

		CharacterControllerComponent controller = m_pCarrier.GetCharacterController();
		float heading = controller.GetInputContext().GetHeadingAngle();
		float turn = BCL_CarryMovement.WrapAngle(Math.Atan2(m_vBCL_RaiseHeading[0], m_vBCL_RaiseHeading[2]) - heading);
		float limit = BCL_RAISE_TURN_RATE * Math.DEG2RAD * timeSlice;
		controller.SetHeadingAngle(BCL_CarryMovement.WrapAngle(heading + Math.Clamp(turn, -limit, limit)), true);
	}

	//------------------------------------------------------------------------------------------------
	//! Bullets must find the body. The capsule for walking would stop them, it stands upright however they hang.
	override protected void DisableCarriedCollision(IEntity carried)
	{
		bool disabled = m_aCarriedGeomLayers != null;
		super.DisableCarriedCollision(carried);
		if (disabled || !m_aCarriedGeomLayers || !ACE_Carrying_HelperCompartment.Cast(m_pOwner))
			return;

		Physics physics = carried.GetPhysics();
		foreach (int geom, int layer : m_aCarriedGeomLayers)
		{
			if (layer & EPhysicsLayerDefs.CharCollide)
				physics.SetGeomInteractionLayer(geom, EPhysicsLayerPresets.CharNoCollide);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Carried over the shoulder rather than dragged
	bool BCL_IsUpright()
	{
		return m_bCarrierAllowStandStance;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority
	void BCL_Assist(notnull SCR_ChimeraCharacter assistant)
	{
		if (BCL_CanAssist() && assistant != m_pCarrier)
			BCL_FollowerCompartment.Create(ACE_EAnimationHelperID.BCL_BEARER, assistant, this, BCL_SLOT_REAR);
	}

	//------------------------------------------------------------------------------------------------
	override void BCL_Wake()
	{
		m_fBCL_Settled = 0;
	}

	//------------------------------------------------------------------------------------------------
	override protected void BCL_OnEquipmentChanged(IEntity character)
	{
		super.BCL_OnEquipmentChanged(character);
		if (m_mBCL_Weapons.Get(character))
			BCL_Wake();
	}

	//------------------------------------------------------------------------------------------------
	override protected void BCL_OnFollowersChanged()
	{
		bool buddy = m_pCarrier && (m_bBCL_Raised || BCL_GetFollower(BCL_SLOT_REAR));
		if (buddy == m_bBCL_Buddy)
			return;

		if (buddy)
			BCL_StartBuddyCarry();
		else
			BCL_StopBuddyCarry();
	}

	//------------------------------------------------------------------------------------------------
	protected void BCL_StartBuddyCarry()
	{
		m_bBCL_Buddy = true;
		m_bBCL_HasHeading = false;
		m_fCarrierSpeedLimit = BCL_SPEED_BUDDY;

		// Hung on the spine by the carry over the shoulder
		m_pCarrier.RemoveChild(GetOwner(), true);
		SetEventMask(GetOwner(), EntityEvent.POSTFRAME);
	}

	//------------------------------------------------------------------------------------------------
	//! Back to the carry over the shoulder
	protected void BCL_StopBuddyCarry()
	{
		m_bBCL_Buddy = false;
		m_fCarrierSpeedLimit = BCL_SPEED_SOLO;
		ClearEventMask(GetOwner(), EntityEvent.POSTFRAME);
		BCL_ReleaseAllRigs();

		IEntity owner = GetOwner();
		if (!m_pCarrier || owner.GetParent() != m_pCarrier)
			return;

		m_pCarrier.RemoveChild(owner, true);
		m_AttachmentPoint.Init(m_pCarrier);
		m_pCarrier.AddChild(owner, m_AttachmentPoint.GetNodeId());
		vector transform[4];
		m_AttachmentPoint.GetLocalTransform(transform);
		owner.SetLocalTransform(transform);
		m_pOwner.BCL_PoseBody();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnCarrierChanged()
	{
		// The leader let go, so the casualty is about to be put down
		if (m_bBCL_Buddy && !Replication.FindItem(m_iCarrierID))
		{
			BCL_DismissBearers();
			BCL_FollowerCompartment rear = BCL_GetFollower(BCL_SLOT_REAR);
			if (rear)
				rear.DetachFromCarry();

			m_bBCL_Buddy = false;
			m_fCarrierSpeedLimit = BCL_SPEED_SOLO;
			ClearEventMask(GetOwner(), EntityEvent.POSTFRAME);
			BCL_ReleaseAllRigs();
		}

		// The legs were taken by somebody else
		SCR_ChimeraCharacter previous = SCR_ChimeraCharacter.Cast(GetOwner().GetParent());
		IEntity casualty = m_pOwner.GetPerformer();
		bool raise = m_bBCL_Raised && !m_bBCL_Buddy && previous && casualty && Replication.FindItem(m_iCarrierID);
		vector transform[4], from[4];
		if (raise)
		{
			GetOwner().GetWorldTransform(transform);
			previous.GetWorldTransform(from);
			BCL_CharacterRig.StorePose(casualty, m_aBCL_RaisePose);
			m_vBCL_RaiseHips = BCL_CharacterRig.GetHips(casualty);
		}

		if (m_bBCL_Raised)
		{
			m_bCarrierAllowWalkingForward = true;
			m_bCarrierAllowWalkingSideways = true;
			m_bCarrierAllowStandStance = true;
			m_bCarrierAllowCrouchStance = false;
		}

		super.OnCarrierChanged();
		BCL_OnFollowersChanged();
		if (raise && m_pCarrier)
		{
			GetOwner().SetWorldTransform(transform);
			BCL_StartRaise(from);
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnPostFrame(IEntity owner, float timeSlice)
	{
		super.EOnPostFrame(owner, timeSlice);

		BCL_FollowerCompartment follower = BCL_GetFollower(BCL_SLOT_REAR);
		if (!m_bBCL_Buddy || !m_pCarrier || (!follower && !m_bBCL_Raised))
			return;

		m_fBCL_Settled += timeSlice;
		bool raising = BCL_IsRaising();
		bool steady = !raising && m_fBCL_Settled > BCL_SETTLE_S && follower && follower.IsSeated();
		if (!BCL_ShouldUpdate(timeSlice, steady))
			return;

		if (raising)
			BCL_UpdateRaise(timeSlice, follower);

		vector frame[4];
		BCL_GetCarryFrame(timeSlice, frame);

		// Only the leader still moves, their hands have to stay where they are
		if (BCL_IsStill(steady))
		{
			BCL_PoseLeader(frame, timeSlice);
			return;
		}

		// The rear bearer stands on their own piece of ground
		vector rearTransform[4];
		Math3D.MatrixCopy(frame, rearTransform);
		vector leaderPos = frame[3];
		vector rearPos = leaderPos - frame[2] * BCL_REAR_DISTANCE;
		float slope = Math.Clamp(m_BCL_RearGround.GetHeight(rearPos, m_pCarrier) - leaderPos[1], -0.6, 0.6);
		rearPos[1] = leaderPos[1] + slope;
		rearTransform[3] = rearPos;

		// Up from the ground, and a step closer
		float raise = BCL_GetRaise();
		vector drop;
		if (raise < 1)
		{
			drop = (m_vBCL_RaiseHips - BCL_BuddyPoint(frame, slope, BCL_HIPS)) * (1 - raise);
			rearTransform[3] = vector.Lerp(m_aBCL_RaiseRear[3], rearPos, raise);
		}

		if (follower)
			BCL_PlaceOn(m_pCarrier, follower, rearTransform);

		vector casualtyTransform[4];
		Math3D.MatrixCopy(frame, casualtyTransform);
		casualtyTransform[3] = BCL_BuddyPoint(frame, slope, "0 0 -0.5");
		BCL_PlaceOn(m_pCarrier, owner, casualtyTransform);

		// The leader reaches for the legs of the casualty
		BCL_PoseCasualty(BCL_GetCasualtyRig(m_pOwner.GetPerformer(), steady), frame, slope, drop, timeSlice);
		if (m_bBCL_Turned)
			BCL_PoseLeader(frame, timeSlice);

		if (follower && follower.IsSeated())
			BCL_PoseRear(follower.GetPerformer(), frame, slope, drop, timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	override protected bool BCL_GetSpace(out vector frame[4], out vector mins, out vector maxs)
	{
		if (!m_bBCL_Buddy || BCL_IsRaising())
			return false;

		// Heading of the leader, the others follow a moment later
		m_pCarrier.GetWorldTransform(frame);
		mins = Vector(-0.3, 0.5, -BCL_REAR_DISTANCE - 0.25);
		maxs = "0.3 1.6 -0.3";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Point of the carry to world space, following the slope between the two bearers
	protected vector BCL_BuddyPoint(vector frame[4], float slope, vector point)
	{
		point[1] = point[1] + slope * Math.Clamp(-point[2] / BCL_REAR_DISTANCE, 0, 1.2);
		return point.Multiply4(frame);
	}

	//------------------------------------------------------------------------------------------------
	//! Between the legs of the casualty, a hand below each thigh
	protected void BCL_PoseLeader(vector frame[4], float timeSlice)
	{
		BCL_CharacterRig rig = BCL_GetRig(m_pCarrier);
		BCL_CharacterRig casualty = BCL_GetRig(m_pOwner.GetPerformer());
		if (!rig || !casualty)
			return;

		rig.Begin(timeSlice);
		rig.Lean(0, 4);
		for (int i; i < 2; i++)
		{
			bool left = i == 0;
			int leg = BCL_EBone.R_LEG;
			float side = 1;
			if (left)
			{
				leg = BCL_EBone.L_LEG;
				side = -1;
			}

			rig.DropShoulder(left, 5);
			vector knee = rig.ToModel(casualty.ToWorld(casualty.GetPosition(leg + 2)));
			vector thigh = (knee - rig.ToModel(casualty.ToWorld(casualty.GetPosition(leg)))).Normalized();
			vector hand[4];
			rig.GetGrip(left, knee - thigh * BCL_GRIP_BEHIND_KNEE - "0 0.01 0", thigh, BCL_HandPose.LEG_CENTER, 28, hand);
			rig.SetArmTransform(left, hand, Vector(side * 0.5, 0, -1));
			rig.SetHandPose(left, BCL_EHandPose.LEG, 1);
		}

		rig.End();
	}

	//------------------------------------------------------------------------------------------------
	//! Semi-reclined against the chest of the rear bearer, knees at the hips of the leader
	//! \param[in] drop towards where they lay, while they are raised from the ground
	protected void BCL_PoseCasualty(BCL_CharacterRig rig, vector frame[4], float slope, vector drop, float timeSlice)
	{
		if (!rig)
			return;

		float raise = BCL_GetRaise();
		if (raise < 1)
			rig.SkipBlend();

		rig.Begin(timeSlice);
		vector hips = rig.ToModel(BCL_BuddyPoint(frame, slope, BCL_HIPS) + drop);
		rig.SetTorso(hips, "0 0.55 -0.83", "0 0.83 0.55", "0 0.8 -0.6", "0 0.6 0.8");

		// Limp, the head rolls and the legs swing with the steps
		float sway, bob;
		BCL_FollowerCompartment follower = BCL_GetFollower(BCL_SLOT_REAR);
		if (follower && follower.GetPerformer())
		{
			BCL_Gait gait = BCL_GetGait(follower.GetPerformer());
			sway = gait.GetSway();
			bob = gait.GetBob();
		}

		rig.SetHead(Vector(0.42 + 0.07 * sway, 0.8, 0.1), Vector(0.25 + 0.05 * sway, -0.2 + 0.05 * bob, 0.9));

		for (int i; i < 2; i++)
		{
			bool left = i == 0;
			float side = 1;
			if (left)
				side = -1;

			// Over the arms of the rear bearer
			vector wrist = rig.ToModel(BCL_BuddyPoint(frame, slope, Vector(side * 0.15, 0.95, -0.37)) + drop);
			rig.SetArm(left, wrist, Vector(side, 0.25, 0), Vector(-side * 0.5, -0.35, 0.7), "0 -0.9 -0.4");

			vector ankle = rig.ToModel(BCL_BuddyPoint(frame, slope, Vector(side * 0.31 + 0.02 * sway, 0.58 + 0.012 * bob, 0.12)) + drop);
			rig.SetLeg(left, ankle, Vector(side * 0.35, 1, 0.5), Vector(side * 0.25, -0.45, 1), "0 1 0.4");
		}

		if (raise < 1)
			rig.BlendStoredPose(m_aBCL_RaisePose, 1 - raise);

		rig.End();
	}

	//------------------------------------------------------------------------------------------------
	//! Arms below the armpits of the casualty, hands on their chest
	protected void BCL_PoseRear(notnull IEntity rear, vector frame[4], float slope, vector drop, float timeSlice)
	{
		BCL_CharacterRig rig = BCL_GetRig(rear);
		if (!rig)
			return;

		BCL_Gait gait = BCL_GetGait(rear);
		gait.Update(rear, timeSlice);

		// Keeps the rifle on the back visible, both hands are needed here
		BCL_HeldWeapon weapon = BCL_GetHeldWeapon(rear);
		weapon.Update(false, timeSlice);

		rig.Begin(timeSlice);
		gait.PoseLegs(rig, -0.1, Math.Lerp(BCL_RAISE_CROUCH, 0.06, BCL_GetRaise()));
		rig.SetHead("-0.08 1 -0.05", "-0.05 0.02 1");
		for (int i; i < 2; i++)
		{
			bool left = i == 0;
			float side = 1;
			float raise = 0;
			if (left)
			{
				side = -1;
				raise = 0.025;
			}

			vector wrist = rig.ToModel(BCL_BuddyPoint(frame, slope, Vector(side * 0.17, 1.06 + raise, -0.6)) + drop);
			rig.SetArm(left, wrist, Vector(side * 0.8, -1, 0), Vector(-side, 0.25, -0.05), Vector(0, -0.45, -0.9));
			rig.SetHandPose(left, BCL_EHandPose.CHEST, 1);
		}

		weapon.PoseOnBack(rig);
		rig.End();
	}
}
