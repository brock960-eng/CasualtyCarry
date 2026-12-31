//------------------------------------------------------------------------------------------------
class BCL_BodyBagComponentClass : BCL_LitterComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! Handles of a closed body bag. Exists for as long as a body in a bag lies on its own, the bag itself is shown
//! by BCL_BodyBag. Front is +Z, where the feet are, the origin is in the middle of the bag.
//! Works like a litter, except that the leader faces the bag: alone they drag it backwards, with somebody at
//! the other end they walk behind it. Two at one end take the handles at the sides. When nobody has the other
//! end, those two turn round and pull the bag behind them.
class BCL_BodyBagComponent : BCL_LitterComponent
{
	[RplProp()]
	protected float m_fGearWeight;		//!< Kilograms on the body
	protected bool m_bHadBody;
	protected float m_fRaised;			//!< 0 on the ground, 1 carried
	[RplProp(onRplName: "OnFacingChanged")]
	protected bool m_bAway;				//!< The leader faces away from the bag
	protected bool m_bAppliedAway;
	protected bool m_bTurnInPlace;
	protected bool m_bLeaderTurned = true;
	protected bool m_bLeaderAligned = true;	//!< The bag follows the leader again
	protected vector m_vTurnHeading;
	protected float m_fTurnTime;

	protected static const ResourceName PREFAB = "{6BC1A77E0D2F2006}Prefabs/Props/Military/BCL_BodyBagFilled.et";
	protected static const int DELETE_DELAY_MS = 1500;

	static const float HIPS_BEHIND = 0.05;				//!< From the middle of the bag to the hips
	protected static const float STAND_END = 1.47;		//!< Bearers from the middle of the bag
	protected static const float STAND_SIDE = 0.72;
	protected static const float SIDE_OFFSET = 0.72;
	protected static const float GRIP_END = 1.31;
	protected static const float GRIP_END_ASIDE = 0.25;
	protected static const float GRIP_SIDE_ASIDE = 0.44;
	protected static const float HAND_HEIGHT = 0.74;
	protected static const float HAND_HEIGHT_DRAG = 0.58;
	protected static const float BAG_HEIGHT = 0.4;		//!< Of the hips while carried
	protected static const float END_ANGLE = 12;		//!< Degrees both halves hang from the handles
	protected static const float DRAG_ANGLE = 20;
	protected static const float PULL_ANGLE = 28;		//!< Two are stronger
	protected static const float LEAN_DRAG_BAG = 30;
	protected static const float LEAN_CARRY = 5;
	protected static const float LEAN_PULL = 13;		//!< Bag behind them
	protected static const float PULL_AHEAD = 0.06;		//!< In front of the handles
	protected static const float HAND_HEIGHT_PULL = 0.7;
	protected static const float HOLD_INWARD = 30;		//!< Degrees the thumbs point to each other
	protected static const float HOLD_INWARD_DRAG = 65;
	protected static const float LEADER_TURN_RATE = 200;	//!< Degrees per second
	protected static const float LEADER_TURNED_DOT = 0.8;	//!< Characters stop turning on the spot somewhere near
	protected static const float LEADER_ALIGNED_DOT = 0.95;
	protected static const float LEADER_TURN_TIMEOUT_S = 2.5;

	protected static const float WEIGHT_FREE = 5;		//!< Kilograms of gear nobody notices
	protected static const float WEIGHT_SHARE = 0.012;	//!< Slower for each kilogram a bearer has on top
	protected static const float WEIGHT_MIN = 0.65;

	//------------------------------------------------------------------------------------------------
	//! Authority: give a body in a bag its handles, unless something else holds it
	static void Hold(IEntity body)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(body);
		if (!character || Replication.IsClient() || !BCL_Body.IsBagged(character) || character.GetParent() || character.IsInVehicle() || IsAwaited(character))
			return;

		vector ground;
		float yaw;
		BCL_Body.GetPlace(character, ground, yaw);
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.AnglesToMatrix(Vector(yaw, 0, 0), params.Transform);
		params.Transform[3] = ground + params.Transform[2] * HIPS_BEHIND;
		IEntity entity = GetGame().SpawnEntityPrefab(Resource.Load(PREFAB), character.GetWorld(), params);
		if (!entity)
			return;

		BCL_BodyBagComponent bag = BCL_BodyBagComponent.Cast(entity.FindComponent(BCL_BodyBagComponent));
		if (!bag || !BCL_FollowerCompartment.Create(ACE_EAnimationHelperID.BCL_LITTER_PATIENT, character, bag, BCL_SLOT_CASUALTY))
			SCR_EntityHelper.DeleteEntityAndChildren(entity);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the handles of the bag a body is in, null when it lies on a litter or somewhere else
	static BCL_BodyBagComponent GetHolding(notnull IEntity body)
	{
		BCL_FollowerCompartment follower = BCL_FollowerCompartment.Cast(body.GetParent());
		if (!follower)
			return null;

		return BCL_BodyBagComponent.Cast(follower.GetHost());
	}

	//------------------------------------------------------------------------------------------------
	//! In a bag on the ground with nobody at the handles
	static bool IsResting(notnull IEntity body)
	{
		BCL_BodyBagComponent bag = GetHolding(body);
		return bag && bag.IsIdle();
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: let go of the body, which stays where it is
	void GiveUp()
	{
		BCL_FollowerCompartment follower = BCL_GetFollower(BCL_SLOT_CASUALTY);
		if (!follower)
			return;

		vector transform[4];
		GetOwner().GetWorldTransform(transform);
		follower.SetExit(transform[3] - transform[2] * HIPS_BEHIND);
		follower.Leave();
	}

	//------------------------------------------------------------------------------------------------
	//! Never an empty litter
	override bool IsOccupied()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override void Fold();

	//------------------------------------------------------------------------------------------------
	override void Unload(SCR_ChimeraCharacter helper = null);

	//------------------------------------------------------------------------------------------------
	override vector GetHalfSize()
	{
		return "0.3 0.13 1.1";
	}

	//------------------------------------------------------------------------------------------------
	override void Grab(notnull SCR_ChimeraCharacter user, bool front)
	{
		UpdateWeight();
		super.Grab(user, front);
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: nobody can take anything out while it is moved, so once at the start is enough
	protected void UpdateWeight()
	{
		SCR_ChimeraCharacter body = GetCasualty();
		if (!body || !IsIdle())
			return;

		SCR_InventoryStorageManagerComponent inventory = SCR_InventoryStorageManagerComponent.Cast(body.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inventory)
			return;

		m_fGearWeight = inventory.GetTotalWeightOfAllStorages();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	float GetGearWeight()
	{
		return m_fGearWeight;
	}

	//------------------------------------------------------------------------------------------------
	override protected float GetSpeedLimit(bool dragged, int bearers)
	{
		float load = Math.Max(m_fGearWeight - WEIGHT_FREE, 0);
		if (dragged && m_bAppliedAway)
			return BCL_SPEED_DRAG * Math.Max(1 - load * 0.25 * WEIGHT_SHARE, WEIGHT_MIN);

		if (dragged)
			return BCL_SPEED_SOLO * Math.Max(1 - load * 0.5 * WEIGHT_SHARE, WEIGHT_MIN);

		return super.GetSpeedLimit(dragged, bearers) * Math.Max(1 - load / bearers * WEIGHT_SHARE, WEIGHT_MIN);
	}

	//------------------------------------------------------------------------------------------------
	//! The leader looks at the bag, which is in front of them, unless two of them pull it
	override protected bool IsFlipped()
	{
		return m_bReversed == m_bAppliedAway;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: two at the same end turn round to walk forward. They only turn back when one is left to drag it.
	protected void UpdateFacing()
	{
		if (Replication.IsClient())
			return;

		bool away = m_bAway;
		if (!GetLeader())
			away = false;
		else if (m_bDragging && m_pCarrier && !m_iSuccessorID.IsValid())
			away = BCL_GetFollower(SLOT_FRONT_SECOND) != null;

		if (away == m_bAway)
			return;

		m_bAway = away;
		OnFacingChanged();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! Everybody turns where they stand, the bag stays where it is
	protected void OnFacingChanged()
	{
		if (m_bAway == m_bAppliedAway)
			return;

		m_bAppliedAway = m_bAway;
		BCL_Wake();
		if (!m_pCarrier || !m_bManned)
			return;

		for (int slot; slot < 4; slot++)
		{
			m_aLateral[slot] = -m_aLateral[slot];
		}

		m_vBCL_Heading = -m_vBCL_Heading;
		m_vTurnHeading = m_vBCL_Heading;
		m_fTurn = 0;
		m_fTurnTime = 0;
		m_bTurnInPlace = true;
		m_bLeaderTurned = false;
		m_bLeaderAligned = false;
		m_bCarrierAllowWalkingForward = !m_bDragging || m_bAppliedAway;
	}

	//------------------------------------------------------------------------------------------------
	override protected void ApplySuccessor()
	{
		m_bTurnInPlace = false;
		m_bLeaderTurned = true;
		m_bLeaderAligned = true;
		super.ApplySuccessor();
	}

	//------------------------------------------------------------------------------------------------
	override protected bool IsSettled()
	{
		return m_bLeaderTurned && super.IsSettled();
	}

	//------------------------------------------------------------------------------------------------
	//! The bag does not turn along with the leader
	override protected void BCL_GetCarryFrame(float timeSlice, out vector frame[4])
	{
		if (!m_bLeaderTurned)
		{
			m_fTurnTime += timeSlice;
			m_bLeaderTurned = m_fTurnTime > LEADER_TURN_TIMEOUT_S || vector.Dot(m_pCarrier.GetTransformAxis(2), m_vTurnHeading) > LEADER_TURNED_DOT;
		}
		else if (!m_bLeaderAligned)
		{
			// The first steps do the rest, or they went somewhere else
			float dot = vector.Dot(m_pCarrier.GetTransformAxis(2), m_vTurnHeading);
			m_bLeaderAligned = dot > LEADER_ALIGNED_DOT || dot < LEADER_TURNED_DOT;
		}

		if (m_bLeaderAligned)
		{
			super.BCL_GetCarryFrame(timeSlice, frame);
			return;
		}

		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, m_vTurnHeading, frame);
		frame[3] = m_pCarrier.GetOrigin();
	}

	//------------------------------------------------------------------------------------------------
	//! Only on the machine of the player who leads
	override protected void EOnFrame(IEntity owner, float timeSlice)
	{
		super.EOnFrame(owner, timeSlice);
		if (!m_pCarrier)
			return;

		InputManager inputManager = GetGame().GetInputManager();
		if (m_bLeaderTurned)
		{
			// Nobody pushes it
			if (m_bAppliedAway && m_bDragging && inputManager.GetActionValue("CharacterForward") < 0)
				inputManager.SetActionValue("CharacterForward", 0);

			return;
		}

		inputManager.SetActionValue("CharacterForward", 0);
		inputManager.SetActionValue("CharacterRight", 0);
		CharacterControllerComponent controller = m_pCarrier.GetCharacterController();
		float heading = controller.GetInputContext().GetHeadingAngle();
		float turn = BCL_CarryMovement.WrapAngle(Math.Atan2(m_vTurnHeading[0], m_vTurnHeading[2]) - heading);
		float limit = LEADER_TURN_RATE * Math.DEG2RAD * timeSlice;
		controller.SetHeadingAngle(BCL_CarryMovement.WrapAngle(heading + Math.Clamp(turn, -limit, limit)), true);
	}

	//------------------------------------------------------------------------------------------------
	override protected float GetTurnShift(int slot)
	{
		if (m_bTurnInPlace)
			return 0;

		return super.GetTurnShift(slot);
	}

	//------------------------------------------------------------------------------------------------
	override protected float GetFirstSide()
	{
		if (m_bAppliedAway)
			return 1;

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	//! 1 when the leader pulls the bag behind them
	protected float GetPull()
	{
		if (!m_bAppliedAway)
			return 0;

		return Smooth(m_fDrag) * Smooth(m_fTurn);
	}

	//------------------------------------------------------------------------------------------------
	protected float GetSpread(int slot)
	{
		return Math.AbsFloat(m_aLateral[slot]) / SIDE_OFFSET;
	}

	//------------------------------------------------------------------------------------------------
	//! Where they stand, seen from the leader
	protected float GetDirection(int slot)
	{
		if ((slot % 2 == 0) != m_bAppliedAway)
			return -1;

		return 1;
	}

	//------------------------------------------------------------------------------------------------
	override protected float GetAlong(int slot)
	{
		float distance = Math.Lerp(STAND_END, STAND_SIDE, Smooth((GetSpread(slot % 4) - 0.25) / 0.75));
		if (slot % 2 == 0)
			distance += PULL_AHEAD * GetPull();

		return GetDirection(slot) * distance;
	}

	//------------------------------------------------------------------------------------------------
	override protected float GetPairOffset()
	{
		return SIDE_OFFSET;
	}

	//------------------------------------------------------------------------------------------------
	//! Of the frame above the ground
	protected float GetFrameHeight()
	{
		return BAG_HEIGHT * m_fRaised * (1 - Smooth(m_fDrag));
	}

	//------------------------------------------------------------------------------------------------
	override protected vector GetGripPoint(int slot, float pole)
	{
		float side = 1;
		if (pole < 0)
			side = -1;

		float share = Smooth((GetSpread(slot) - 0.25) / 0.75);
		float height = HAND_HEIGHT;
		if (slot % 2 == 0)
			height = Math.Lerp(HAND_HEIGHT, Math.Lerp(HAND_HEIGHT_DRAG, HAND_HEIGHT_PULL, GetPull()), Smooth(m_fDrag));

		return Vector(side * Math.Lerp(GRIP_END_ASIDE, GRIP_SIDE_ASIDE, share), height - GetFrameHeight(), GetDirection(slot) * Math.Lerp(GRIP_END, STAND_SIDE, share));
	}

	//------------------------------------------------------------------------------------------------
	override protected float GetLean(int slot)
	{
		if (slot % 2 == 1)
			return LEAN_CARRY;

		if (m_bAppliedAway)
			return Math.Lerp(LEAN_CARRY, LEAN_PULL, m_fDrag * m_fTurn);

		return Math.Lerp(LEAN_CARRY, LEAN_DRAG_BAG, m_fDrag * m_fTurn);
	}

	//------------------------------------------------------------------------------------------------
	//! Level with the ground below it, the ends are raised by the pose of the body
	protected void GetFrame(vector leader[4], float height, out vector transform[4])
	{
		vector middle = leader[3] - leader[2] * GetAlong(SLOT_FRONT_LEADER) - leader[0] * m_aLateral[SLOT_FRONT_LEADER];
		float direction = GetDirection(SLOT_FRONT_LEADER);
		vector near = middle + leader[2] * (direction * STAND_END);
		vector far = middle - leader[2] * (direction * STAND_END);
		float base = leader[3][1];
		near[1] = base;
		far[1] = base + Math.Clamp(m_EndGround.GetHeight(Vector(far[0], base, far[2]), GetLeader(), GROUND_SEARCH_LIFT) - base, -MAX_SLOPE, MAX_SLOPE);
		vector forward = (near - far).Normalized() * direction;
		vector up = BCL_CharacterRig.Cross(forward, leader[0]).Normalized();
		BCL_CharacterRig.MatrixFromUpAndForward(up, forward, transform);
		transform[3] = (near + far) * 0.5 + vector.Up * height;
	}

	//------------------------------------------------------------------------------------------------
	override protected void GetDraggedTransform(vector frame[4], out vector transform[4])
	{
		GetFrame(frame, 0, transform);
	}

	//------------------------------------------------------------------------------------------------
	override protected void GetCarriedTransform(vector frame[4], out vector transform[4])
	{
		GetFrame(frame, BAG_HEIGHT + BOB * GetLeaderBob(), transform);
		Shake(transform);
	}

	//------------------------------------------------------------------------------------------------
	override protected bool BCL_GetSpace(out vector frame[4], out vector mins, out vector maxs)
	{
		if (!m_bManned || m_fLift < 1 || !m_bLeaderTurned)
			return false;

		vector leader[4];
		m_pCarrier.GetWorldTransform(leader);
		float slope = m_aLitter[2][1];
		vector forward = leader[2] * Math.Sqrt(Math.Max(1 - slope * slope, 0));
		forward[1] = slope;
		frame[0] = leader[0];
		frame[2] = forward;
		frame[1] = BCL_CharacterRig.Cross(frame[2], frame[0]).Normalized();
		frame[3] = leader[3];
		float middle = -m_aLateral[SLOT_FRONT_LEADER];
		float centre = -GetAlong(SLOT_FRONT_LEADER);
		if (m_bDragging)
		{
			// Somebody next to the leader needs room as well
			if (BCL_GetFollower(SLOT_FRONT_SECOND))
			{
				mins = Vector(middle - SIDE_OFFSET - 0.18, 0.5, centre - 1.15);
				maxs = Vector(middle + SIDE_OFFSET + 0.18, 1.2, centre + 1.15);
				return true;
			}

			mins = Vector(middle - 0.3, 0.3, centre - 1.1);
			maxs = Vector(middle + 0.3, 0.6, centre + 1.15);
			return true;
		}

		float half = 0.3;
		centre = Math.AbsFloat(centre);
		float start = 0.35;
		float end = centre + STAND_END + 0.25;
		bool pairFar = BCL_GetFollower(SLOT_REAR) && BCL_GetFollower(SLOT_REAR_SECOND);
		if (BCL_GetFollower(SLOT_FRONT_SECOND))
		{
			half = SIDE_OFFSET + 0.18;
			start = centre - 1.15;
		}

		if (pairFar)
		{
			half = SIDE_OFFSET + 0.18;
			end = centre + 1.2;
		}

		mins = Vector(middle - half, 0.5, start);
		maxs = Vector(middle + half, 1.6, end);
		if (m_bAppliedAway)
		{
			mins[2] = -end;
			maxs[2] = -start;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Whoever drags alone can only walk backwards
	override protected void UpdateManned()
	{
		super.UpdateManned();
		UpdateFacing();
		m_bCarrierAllowWalkingForward = !m_bDragging || m_bAppliedAway;
	}

	//------------------------------------------------------------------------------------------------
	//! The bag goes with the body
	override protected void BCL_OnFollowersChanged()
	{
		super.BCL_OnFollowersChanged();
		if (BCL_GetFollower(BCL_SLOT_CASUALTY))
		{
			m_bHadBody = true;
			return;
		}

		if (!m_bHadBody || Replication.IsClient())
			return;

		m_bHadBody = false;
		BCL_DismissBearers();
		Release();
		GetGame().GetCallqueue().CallLater(DeleteBag, DELETE_DELAY_MS);
	}

	//------------------------------------------------------------------------------------------------
	protected void DeleteBag()
	{
		if (GetOwner())
			RplComponent.DeleteRplEntity(GetOwner(), false);
	}

	//------------------------------------------------------------------------------------------------
	override protected bool LiftsOff()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! All of it is in the bag
	override protected void UpdateBackpack();

	//------------------------------------------------------------------------------------------------
	override protected void PoseCasualty(BCL_CharacterRig rig, vector frame[4], float timeSlice, float roll = 0, float limp = 0, float hold = 0, float twist = 0)
	{
		m_fRaised = Smooth((m_fLift - CROUCH_SHARE) / (1 - CROUCH_SHARE));
		if (!rig)
			return;

		// The end at the leader is off the ground while it is dragged
		float drag = Smooth(m_fDrag);
		float near = m_fRaised * Math.Lerp(END_ANGLE, Math.Lerp(DRAG_ANGLE, PULL_ANGLE, GetPull()), drag);
		float far = m_fRaised * END_ANGLE * (1 - drag);
		float head = far;
		float feet = near;
		if (m_bReversed)
		{
			head = near;
			feet = far;
		}

		BCL_BodyBag bag = BCL_BodyBag.Get(rig.GetCharacter());
		if (bag)
			bag.ClearGrips(m_fRaised * (1 - drag));

		vector place[4];
		Math3D.MatrixCopy(frame, place);
		place[3] = frame[3] - frame[2] * HIPS_BEHIND;
		BCL_BodyPose.PoseInBag(rig, place, head, feet);
	}

	//------------------------------------------------------------------------------------------------
	//! Straps are held with a straight wrist, across the direction of the arm
	override protected void GetHandleHold(notnull BCL_CharacterRig rig, int slot, bool left, vector center, vector along, out vector hand[4])
	{
		// Thumbs point ahead, and to each other when somebody pulls the bag towards them
		float inward = HOLD_INWARD * (1 - GetSpread(slot));
		if (slot % 2 == 0)
			inward = Math.Lerp(inward, HOLD_INWARD_DRAG, Smooth(m_fDrag) * (1 - GetPull()) * m_fTurn);

		int arm = BCL_EBone.R_ARM;
		if (left)
			arm = BCL_EBone.L_ARM;
		else
			inward = -inward;

		vector reach = (rig.GetPosition(arm) - center).Normalized();
		along = Vector(Math.Sin(inward * Math.DEG2RAD), 0, Math.Cos(inward * Math.DEG2RAD));
		rig.GetGrip(left, center, BCL_CharacterRig.Perpendicular(along, reach), BCL_HandPose.STRAP_CENTER, 0, hand);
	}

	//------------------------------------------------------------------------------------------------
	override protected BCL_EHandPose GetHandleHandPose()
	{
		return BCL_EHandPose.STRAP;
	}

	//------------------------------------------------------------------------------------------------
	//! Straps go to the hands that hold them, wherever those really are
	override protected void OnHandleHeld(notnull BCL_CharacterRig rig, int slot, bool left, float pole, float reach)
	{
		BCL_BodyBag bag = BCL_BodyBag.Get(GetCasualty());
		if (!bag || reach <= 0)
			return;

		// The leader is at the head when the bag is reversed for them
		bool atHead = (slot % 2 == 0) == m_bReversed;
		bool right = (pole > 0) != IsFlipped();
		vector center, along;
		rig.GetHeld(left, BCL_HandPose.STRAP_CENTER, center, along);
		bag.SetGrip(BCL_BodyBag.GetStrap(atHead, right, GetSpread(slot) > 0.5), center, along, reach);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnBearersPosed()
	{
		BCL_BodyBag bag = BCL_BodyBag.Get(GetCasualty());
		if (bag)
			bag.FollowHands();
	}
}

//------------------------------------------------------------------------------------------------
class BCL_GrabBagUserAction : BCL_GrabLitterUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		BCL_LitterComponent bag = GetLitter();
		outName = "Drag body bag";
		if (bag && bag.BCL_GetBearerCount() > 0)
			outName = "Help carry body bag";

		if (bag)
			outName = BCL_NameTagUserAction.AddName(outName, bag.GetCasualty());

		return true;
	}
}
