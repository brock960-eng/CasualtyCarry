//------------------------------------------------------------------------------------------------
//! Fore-and-aft carry: the person who picked up the casualty walks in front, between the legs and
//! with a hand under each knee. The second person walks behind with their hands locked over the chest.
modded class ACE_CarriableAnimationHelperComponent
{
	protected bool m_bBCL_Buddy;
	protected float m_fBCL_Settled;		//!< Since the last thing happened, other than walking
	protected ref BCL_GroundProbe m_BCL_RearGround = new BCL_GroundProbe();

	protected static const float BCL_SETTLE_S = 3;

	protected static const float BCL_REAR_DISTANCE = 0.98;		//!< Close enough for the arms to reach around the casualty
	protected static const float BCL_GRIP_BEHIND_KNEE = 0.1;
	protected static const int BCL_SLOT_REAR = 1;

	//------------------------------------------------------------------------------------------------
	//! True while a single person is carrying a casualty in an upright stance and could use some help.
	//! Prisoners are led with the same component, but are none of our business.
	bool BCL_CanAssist()
	{
		return m_pCarrier && m_bCarrierAllowStandStance && ACE_Carrying_HelperCompartment.Cast(m_pOwner) && BCL_Casualty.IsPatient(m_pOwner.GetPerformer()) && !BCL_Body.IsBagged(m_pOwner.GetPerformer()) && !BCL_GetFollower(BCL_SLOT_REAR);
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
		bool buddy = m_pCarrier && BCL_GetFollower(BCL_SLOT_REAR);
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

		super.OnCarrierChanged();
		BCL_OnFollowersChanged();
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnPostFrame(IEntity owner, float timeSlice)
	{
		super.EOnPostFrame(owner, timeSlice);

		BCL_FollowerCompartment follower = BCL_GetFollower(BCL_SLOT_REAR);
		if (!m_bBCL_Buddy || !m_pCarrier || !follower)
			return;

		m_fBCL_Settled += timeSlice;
		bool steady = m_fBCL_Settled > BCL_SETTLE_S && follower.IsSeated();
		if (!BCL_ShouldUpdate(timeSlice, steady))
			return;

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
		BCL_PlaceOn(m_pCarrier, follower, rearTransform);

		vector casualtyTransform[4];
		Math3D.MatrixCopy(frame, casualtyTransform);
		casualtyTransform[3] = BCL_BuddyPoint(frame, slope, "0 0 -0.5");
		BCL_PlaceOn(m_pCarrier, owner, casualtyTransform);

		// The leader reaches for the legs of the casualty
		BCL_PoseCasualty(frame, slope, timeSlice);
		BCL_PoseLeader(frame, timeSlice);
		if (follower.GetPerformer() && follower.GetPerformer().GetParent() == follower)
			BCL_PoseRear(follower.GetPerformer(), frame, slope, timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	override protected bool BCL_GetSpace(out vector frame[4], out vector mins, out vector maxs)
	{
		if (!m_bBCL_Buddy)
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
	protected void BCL_PoseCasualty(vector frame[4], float slope, float timeSlice)
	{
		BCL_CharacterRig rig = BCL_GetRig(m_pOwner.GetPerformer());
		if (!rig)
			return;

		rig.Begin(timeSlice);
		vector hips = rig.ToModel(BCL_BuddyPoint(frame, slope, "0 0.78 -0.42"));
		rig.SetTorso(hips, "0 0.68 -0.73", "0 0.73 0.68", "0 0.9 -0.44", "0 0.44 0.9");

		// Limp, the head rolls and the legs swing with the steps
		float sway, bob;
		BCL_FollowerCompartment follower = BCL_GetFollower(BCL_SLOT_REAR);
		if (follower && follower.GetPerformer())
		{
			BCL_Gait gait = BCL_GetGait(follower.GetPerformer());
			sway = gait.GetSway();
			bob = gait.GetBob();
		}

		rig.SetHead(Vector(0.3 + 0.07 * sway, 0.72, 0.45), Vector(0.1 + 0.05 * sway, -0.5 + 0.05 * bob, 0.8));

		for (int i; i < 2; i++)
		{
			bool left = i == 0;
			float side = 1;
			if (left)
				side = -1;

			// Over the arms of the rear bearer
			vector wrist = rig.ToModel(BCL_BuddyPoint(frame, slope, Vector(side * 0.15, 0.95, -0.37)));
			rig.SetArm(left, wrist, Vector(side, 0.25, 0), Vector(-side * 0.5, -0.35, 0.7), "0 -0.9 -0.4");

			vector ankle = rig.ToModel(BCL_BuddyPoint(frame, slope, Vector(side * 0.31 + 0.02 * sway, 0.58 + 0.012 * bob, 0.12)));
			rig.SetLeg(left, ankle, Vector(side * 0.35, 1, 0.5), Vector(side * 0.25, -0.45, 1), "0 1 0.4");
		}

		rig.End();
	}

	//------------------------------------------------------------------------------------------------
	//! Arms below the armpits of the casualty, hands on their chest
	protected void BCL_PoseRear(notnull IEntity rear, vector frame[4], float slope, float timeSlice)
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
		gait.PoseLegs(rig, 0.16, 0.18);
		rig.SetHead("-0.15 1 0", "-0.1 -0.05 1");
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

			vector wrist = rig.ToModel(BCL_BuddyPoint(frame, slope, Vector(side * 0.19, 1.085 + raise, -0.44)));
			rig.SetArm(left, wrist, Vector(side * 0.8, -1, 0), Vector(-side, 0.25, -0.05), Vector(0, -0.45, -0.9));
			rig.SetHandPose(left, BCL_EHandPose.CHEST, 1);
		}

		weapon.PoseOnBack(rig);
		rig.End();
	}
}
