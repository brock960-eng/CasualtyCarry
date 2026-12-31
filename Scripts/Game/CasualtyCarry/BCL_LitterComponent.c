//------------------------------------------------------------------------------------------------
class BCL_LitterComponentClass : ACE_CarriableEntityComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! Unfolded litter. Front is +Z, where the feet of the casualty are: litters are carried feet first.
//! The first person on a front handle leads and steers. It leaves the ground once both ends are manned.
//! When one end lets go on the way, whoever is left at the other end drags it.
//! One person at an end walks between the poles, two walk outside of them.
class BCL_LitterComponent : ACE_CarriableEntityComponent
{
	[Attribute("{6BC1A77E0D2F2004}Prefabs/Items/Equipment/BCL_LitterFolded.et", UIWidgets.ResourceNamePicker, desc: "Item it folds into", params: "et")]
	protected ResourceName m_sFoldedPrefab;

	[Attribute("{6BC1A77E0D2F3004}Assets/CasualtyCarry/Litter/BCL_LitterRig.xob", UIWidgets.ResourceNamePicker, desc: "Skinned copy of the litter, shown while it is unfolded or folded", params: "xob")]
	protected ResourceName m_sFoldingModel;

	[RplProp(onRplName: "BCL_Wake")]
	protected vector m_vRestPosition;
	[RplProp(onRplName: "BCL_Wake")]
	protected float m_fRestYaw;
	[RplProp(onRplName: "BCL_Wake")]
	protected bool m_bDragging;		//!< Nobody at the trailing end, which slides over the ground
	[RplProp(onRplName: "BCL_Wake")]
	protected bool m_bReversed;		//!< The leader is at the rear end. Slots count from the leader.
	[RplProp(onRplName: "OnSuccessorChanged")]
	protected RplId m_iSuccessorID;
	[RplProp(onRplName: "OnFoldingChanged")]
	protected int m_iFolding;				//!< 1 unfolding, -1 folding, 0 open
	[RplProp()]
	protected int m_iPickup;				//!< Goes up each time it is put down, seed for who slings their rifle
	[RplProp()]
	protected vector m_vBundlePosition;	//!< Of the folded item
	[RplProp()]
	protected vector m_vBundleAngles;

	[RplProp(onRplName: "OnLoadingChanged")]
	protected float m_fLoadingWalk;		//!< Time the loader needs to get in place, 0 when nobody is loaded
	[RplProp()]
	protected bool m_bLoadingFromLeft;	//!< Side of the casualty the litter comes from

	[RplProp()]
	protected int m_iUnloading;			//!< Side of whoever takes the casualty off, -1 or 1. 0 while loading.

	[RplProp(onRplName: "BCL_Wake")]
	protected RplId m_iWeaponID;		//!< Of the casualty, shown on their chest
	[RplProp()]
	protected bool m_bWeaponLost;		//!< It lay on the ground, the loader fetches it
	[RplProp()]
	protected vector m_vWeaponPosition;
	[RplProp()]
	protected vector m_vWeaponAngles;

	[RplProp(onRplName: "BCL_Wake")]
	protected RplId m_iTiltedID = RplId.Invalid();	//!< Casualty whose head was tilted back to clear their airway

	[RplProp(onRplName: "OnVehicleChanged")]
	protected RplId m_iVehicleID = RplId.Invalid();		//!< Truck or helicopter it lies in
	[RplProp()]
	protected vector m_vVehiclePosition;	//!< In terms of the vehicle
	[RplProp()]
	protected vector m_vVehicleAngles;
	protected IEntity m_Vehicle;
	protected float m_fStowed = 1;		//!< 0 just moved in, 1 in place

	protected ref BCL_LitterLoading m_Loading;
	protected ref BCL_ChestWeapon m_ChestWeapon;
	protected ref array<vector> m_aLimpPose = {};	//!< Of the casualty before they were touched
	protected SCR_ChimeraCharacter m_PendingLoader;
	protected ref BCL_LitterFolding m_Folding;
	protected float m_fFoldingTime;

	protected SCR_ChimeraCharacter m_pSuccessor;	//!< Still in their seat, takes over from a leader who let go
	protected float m_fSuccessorTime;
	protected bool m_bSuccessorLeaving;	//!< Authority: on the way out of the seat
	protected bool m_bAppliedReversed;
	protected float m_fTurn = 1;		//!< 0 facing the litter, 1 facing away from it
	protected vector m_vHoldPosition;	//!< Where the successor stands
	protected vector m_vLeaderShift;
	protected float m_fTakeoverTime = WEAPON_GRACE_S;	//!< Since the successor became the carrier
	protected float m_fHolsterDelay;
	protected float m_fDrag;			//!< 0 trailing end carried, 1 on the ground

	protected vector m_vAppliedRestPosition;
	protected float m_fAppliedRestYaw = -1;
	protected vector m_aRest[4];
	protected float m_fLift;	//!< 0 on the ground, 1 carried
	protected bool m_bManned;
	protected ref array<float> m_aLateral = {0, 0, 0, 0};	//!< Sideways position of each bearer
	protected ref array<ref BCL_Hidden> m_aHiddenPacks = {};
	protected ACE_AnimationHelperCompartment m_Medic;	//!< Gives CPR to whoever lies here
	protected SCR_ChimeraCharacter m_PendingCasualty;
	protected float m_fPendingTime;
	protected IEntity m_Lying;			//!< Casualty who gets lifted onto the litter or lies on it
	protected static const int BODY_SETTLE_MS = 100;	//!< The game moves whoever died here once more
	protected IEntity m_LiftedOff;		//!< Casualty who gets lifted off
	protected ref BCL_CharacterRig m_LiftedOffRig;
	protected vector m_aLiftedOffFrom[4];
	protected vector m_aLiftedOffTo[4];
	protected float m_fLiftedOffTime;
	protected float m_fUnloadedTime;	//!< Since they were laid on the ground
	protected float m_fLoadingOverTime;	//!< Since the server was done with loading
	protected float m_fSettled;		//!< Since the last thing happened, other than walking
	protected float m_fHeadTilt;	//!< 1 when it is tilted back
	protected bool m_bAsleep;
	protected vector m_aLitter[4];		//!< At the last update, seen from the leader
	protected ref BCL_GroundProbe m_EndGround = new BCL_GroundProbe();	//!< Below the end away from the leader
	protected ref array<ref BCL_GroundProbe> m_aBearerGround = {new BCL_GroundProbe(), new BCL_GroundProbe(), new BCL_GroundProbe(), new BCL_GroundProbe()};

	protected static ref array<BCL_LitterComponent> s_aLitters;	//!< All unfolded ones

	static const int SLOT_FRONT_LEADER = 0;
	static const int SLOT_REAR = 1;
	static const int SLOT_FRONT_SECOND = 2;
	static const int SLOT_REAR_SECOND = 3;
	protected static const float LOADING_LAG_S = 1;
	static const float LOAD_RADIUS = 3;	//!< From the middle of the litter to any part of the casualty

	protected static const float POLE_HEIGHT = 0.135;		//!< Of the model, on the ground
	protected static const float POLE_OFFSET = 0.264;
	protected static const float CARRY_HEIGHT = 0.8;		//!< Of the poles
	protected static const float GRIP_DISTANCE = 1.075;
	protected static const float BEARER_DISTANCE = 1.11;
	protected static const float REAR_BEARER_DISTANCE = 1.24;	//!< The handles end in front of the thighs
	protected static const float PAIR_OFFSET = 0.56;		//!< Of a bearer outside of the poles
	protected static const float PAIR_WIDTH = 0.74;		//!< Half of the space two bearers next to each other need
	protected static const float LEAN_PAIR = 4;			//!< Degrees away from the litter
	protected static const float LEAN_FORWARD = 3;
	protected static const float STEP_LENGTH = 0.65;		//!< Between the feet when the arm has swung out
	protected static const float BOB = 0.012;			//!< Of the litter with each step
	protected static const float SHOULDER_DROP = 5;
	protected static const float STEP_PHASES[4] = {0, 0.37, 0.62, 0.92};	//!< Bearers break step
	protected static const float LEAN_PAIR_RUN = 6;
	protected static const float SHOULDER_DROP_RUN = 9;
	protected static const float SHAKE_TILT = 1.1;		//!< How much of the bounce of the bearers tilts the litter
	protected static const float MUZZLE_CLEARANCE = 0.16;	//!< Of a held rifle above the ground
	protected static const float MAX_SLOPE = 0.9;
	protected static const float GROUND_SEARCH_LIFT = 0.5;
	protected static const float PACK_BEHIND = 0.12;
	protected static const float LIFT_TIME_S = 1.5;
	protected static const float DROP_TIME_S = 0.5;
	protected static const float CROUCH_SHARE = 0.4;	//!< Part of the lift spent reaching for the handles
	protected static const float DRAG_HEIGHT = 0.78;		//!< Of the poles in the hands
	protected static const float DRAG_GRIP_BEHIND = 0.1;
	protected static const float DRAG_LENGTH = 2.076;	//!< On the ground, from the hands to the ends of the poles
	protected static const float POLE_RADIUS = 0.02;
	protected static const float LEAN_DRAG = 9;
	protected static const float DRAG_DROP_TIME_S = 0.45;
	protected static const float DRAG_RAISE_TIME_S = 1.1;
	protected static const float TURN_TIME_S = 1.1;
	protected static const float SUCCESSOR_TIMEOUT_S = 5;
	protected static const float WEAPON_GRACE_S = 3;
	protected static const float HOLSTER_INTERVAL_S = 0.4;
	protected static const float LOAD_TIMEOUT_S = 8;
	protected static const float CASUALTY_LIFT_TIME_S = 1.1;	//!< Onto the litter or off it
	protected static const float CASUALTY_LIFT_HEIGHT = 0.25;
	protected static const float CASUALTY_MAX_DISTANCE = 7;
	protected static const float LIFT_OFF_TIMEOUT_S = 2.5;
	protected static const float SETTLE_S = 3;			//!< Until nothing is expected to change any more
	protected static const float MOVED_DISTANCE = 0.05;
	protected static const float STOW_TIME_S = 0.8;
	protected static const float HEAD_TILT_TIME_S = 0.6;
	static const float VEHICLE_RADIUS = 2.5;	//!< From the middle of the litter to any part of the vehicle
	protected static const float LYING_HIPS_HEIGHT = 0.245;		//!< Above the origin of the pose

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		if (!GetGame().InPlayMode())
			return;

		m_fCarrierSpeedLimit = 0;
		if (!Replication.IsClient())
			StoreRestTransform();

		if (!s_aLitters)
			s_aLitters = {};

		s_aLitters.Insert(this);
		m_bAsleep = true;
		BCL_Wake();
	}

	//------------------------------------------------------------------------------------------------
	//! Closest litter on the ground with nobody on it
	static BCL_LitterComponent FindEmpty(notnull IEntity casualty, float radius)
	{
		if (!s_aLitters)
			return null;

		BCL_LitterComponent closest;
		float closestDistance;
		foreach (BCL_LitterComponent litter : s_aLitters)
		{
			if (!litter || litter.IsOccupied() || !litter.IsIdle())
				continue;

			vector position = litter.GetOwner().GetOrigin();
			float distance = vector.DistanceSq(position, casualty.GetOrigin());
			if ((closest && distance >= closestDistance) || !BCL_Casualty.IsInReach(casualty, position, radius))
				continue;

			closest = litter;
			closestDistance = distance;
		}

		return closest;
	}

	//------------------------------------------------------------------------------------------------
	//! Litters have no collision that others could find
	static bool IsAnyNear(vector position, float distance)
	{
		if (!s_aLitters)
			return false;

		foreach (BCL_LitterComponent litter : s_aLitters)
		{
			if (litter && vector.DistanceSq(litter.GetOwner().GetOrigin(), position) < distance * distance)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Look after the litter until everything has come to rest again
	override void BCL_Wake()
	{
		m_fSettled = 0;
		if (!m_bAsleep)
			return;

		m_bAsleep = false;
		SetEventMask(GetOwner(), EntityEvent.POSTFRAME);

		// Somebody, such as a game master, may have moved it
		if (!Replication.IsClient() && m_fAppliedRestYaw != -1 && !GetOwner().GetParent() && vector.Distance(GetOwner().GetOrigin(), m_aRest[3]) > MOVED_DISTANCE)
			StoreRestTransform();
	}

	//------------------------------------------------------------------------------------------------
	protected void Rest()
	{
		m_bAsleep = true;
		ClearEventMask(GetOwner(), EntityEvent.POSTFRAME);
	}

	//------------------------------------------------------------------------------------------------
	//! Nothing is in progress. Somebody may still carry it around.
	protected bool IsSettled()
	{
		if (m_PendingCasualty || m_Loading || m_fLoadingWalk > 0 || m_iFolding != 0 || m_LiftedOffRig || m_iSuccessorID.IsValid() || m_fTurn < 1 || m_fStowed < 1 || (m_iVehicleID.IsValid() && !m_Vehicle))
			return false;

		if (m_bManned)
		{
			if (m_fLift < 1 || m_fTakeoverTime < WEAPON_GRACE_S)
				return false;

			if ((m_bDragging && m_fDrag < 1) || (!m_bDragging && m_fDrag > 0))
				return false;
		}
		else if (m_fLift > 0 || m_fDrag > 0)
		{
			return false;
		}

		foreach (BCL_FollowerCompartment follower : m_aBCL_Followers)
		{
			if (follower && follower.GetPerformer() && !follower.IsSeated())
				return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected void BCL_OnEquipmentChanged(IEntity character)
	{
		super.BCL_OnEquipmentChanged(character);
		if (m_mBCL_Weapons.Get(character) || character == GetCasualty())
			BCL_Wake();
	}

	//------------------------------------------------------------------------------------------------
	static BCL_LitterComponent Get(IEntity entity)
	{
		if (!entity)
			return null;

		return BCL_LitterComponent.Cast(entity.FindComponent(BCL_LitterComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! ACE only knows on the server what somebody carries
	static BCL_LitterComponent GetLedBy(notnull IEntity carrier)
	{
		IEntity child = carrier.GetChildren();
		while (child)
		{
			BCL_LitterComponent litter = Get(child);
			if (litter)
				return litter;

			child = child.GetSibling();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	SCR_ChimeraCharacter GetCasualty()
	{
		BCL_FollowerCompartment follower = BCL_GetFollower(BCL_SLOT_CASUALTY);
		if (!follower)
			return null;

		return follower.GetPerformer();
	}

	//------------------------------------------------------------------------------------------------
	bool IsOccupied()
	{
		return BCL_GetFollower(BCL_SLOT_CASUALTY) || m_PendingCasualty;
	}

	//------------------------------------------------------------------------------------------------
	//! The carrier, or whoever is about to take over from them
	protected SCR_ChimeraCharacter GetLeader()
	{
		if (m_pCarrier)
			return m_pCarrier;

		return m_pSuccessor;
	}

	//------------------------------------------------------------------------------------------------
	bool IsDragged()
	{
		return m_bDragging;
	}

	//------------------------------------------------------------------------------------------------
	protected int GetSlotOf(notnull BCL_FollowerCompartment follower)
	{
		SCR_ChimeraCharacter performer = follower.GetPerformer();
		if (performer && performer == GetLeader())
			return SLOT_FRONT_LEADER;

		return follower.GetSlot();
	}

	//------------------------------------------------------------------------------------------------
	override BCL_FollowerCompartment BCL_GetFollower(int slot)
	{
		foreach (BCL_FollowerCompartment follower : m_aBCL_Followers)
		{
			if (follower && GetSlotOf(follower) == slot)
				return follower;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! On the ground with nobody at the handles
	bool IsIdle()
	{
		return !IsStowed() && BCL_GetBearerCount() == 0 && m_fLift <= 0 && m_iFolding == 0 && m_fLoadingWalk <= 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Free place at one end, -1 if there is none
	int GetFreeSlot(bool front)
	{
		if (m_iFolding != 0 || m_fLoadingWalk > 0 || IsStowed())
			return -1;

		if (front != m_bReversed)
		{
			if (!GetLeader())
				return SLOT_FRONT_LEADER;

			if (!BCL_GetFollower(SLOT_FRONT_SECOND))
				return SLOT_FRONT_SECOND;

			return -1;
		}

		if (!BCL_GetFollower(SLOT_REAR))
			return SLOT_REAR;

		if (!BCL_GetFollower(SLOT_REAR_SECOND))
			return SLOT_REAR_SECOND;

		return -1;
	}

	//------------------------------------------------------------------------------------------------
	bool IsStowed()
	{
		return m_iVehicleID.IsValid();
	}

	//------------------------------------------------------------------------------------------------
	//! Someone is about to be put on a litter
	static bool IsAwaited(notnull IEntity body)
	{
		if (!s_aLitters)
			return false;

		foreach (BCL_LitterComponent litter : s_aLitters)
		{
			if (litter && litter.m_PendingCasualty == body)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Half of the room it takes in a vehicle
	vector GetHalfSize()
	{
		return "0.3 0.17 1.17";
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when it has not been put into this vehicle
	bool GetStowedTransform(notnull IEntity vehicle, out vector local[4])
	{
		if (m_Vehicle != vehicle)
			return false;

		Math3D.AnglesToMatrix(m_vVehicleAngles, local);
		local[3] = m_vVehiclePosition;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! All that lie in the same vehicle
	static void GetStowedIn(notnull IEntity vehicle, notnull array<BCL_LitterComponent> stowed)
	{
		stowed.Clear();
		if (!s_aLitters)
			return;

		foreach (BCL_LitterComponent litter : s_aLitters)
		{
			if (litter && litter.m_Vehicle == vehicle)
				stowed.Insert(litter);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: those who carry it let go
	//! \return false when there is no room left
	bool Stow(notnull IEntity vehicle)
	{
		if (IsStowed() || m_iFolding != 0 || m_fLoadingWalk > 0 || m_PendingCasualty)
			return false;

		vector local[4];
		if (!BCL_VehicleSpace.Find(vehicle, GetHalfSize(), GetOwner().GetOrigin(), local))
			return false;

		SetMedic(null);
		BCL_DismissBearers();
		if (m_iSuccessorID.IsValid())
		{
			m_iSuccessorID = RplId.Invalid();
			OnSuccessorChanged();
		}

		Release();
		m_bReversed = false;
		m_vVehiclePosition = local[3];
		m_vVehicleAngles = Math3D.MatrixToAngles(local);
		m_iVehicleID = Replication.FindItemId(vehicle);
		OnVehicleChanged();
		Replication.BumpMe();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: onto the ground
	void Unstow(vector position, float yaw)
	{
		if (!IsStowed())
			return;

		m_vRestPosition = position;
		m_fRestYaw = yaw;
		m_iVehicleID = RplId.Invalid();
		OnVehicleChanged();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnVehicleChanged()
	{
		BCL_Wake();
		SetVehicle(null);
		if (m_iVehicleID.IsValid())
		{
			SetVehicle(IEntity.Cast(Replication.FindItem(m_iVehicleID)));
			return;
		}

		// Sink to the new place
		UpdateRestTransform();
		m_fLift = 1;
	}

	//------------------------------------------------------------------------------------------------
	//! Every machine attaches it on its own
	protected void SetVehicle(IEntity vehicle)
	{
		if (m_Vehicle == vehicle)
			return;

		if (m_Vehicle)
		{
			SCR_DamageManagerComponent previous = SCR_DamageManagerComponent.GetDamageManager(m_Vehicle);
			if (previous && !Replication.IsClient())
				previous.GetOnDamageStateChanged().Remove(OnVehicleDamaged);

			vector transform[4];
			GetOwner().GetWorldTransform(transform);
			if (GetOwner().GetParent() == m_Vehicle)
				m_Vehicle.RemoveChild(GetOwner(), true);

			GetOwner().SetWorldTransform(transform);
		}

		m_Vehicle = vehicle;
		if (!vehicle)
			return;

		m_fStowed = 0;
		m_fLift = 0;
		m_fDrag = 0;
		SCR_DamageManagerComponent damage = SCR_DamageManagerComponent.GetDamageManager(vehicle);
		if (damage && !Replication.IsClient())
			damage.GetOnDamageStateChanged().Insert(OnVehicleDamaged);
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: the wreck gets cleaned up, whoever lies in it must not
	protected void OnVehicleDamaged(EDamageState state)
	{
		if (state != EDamageState.DESTROYED || !m_Vehicle)
			return;

		vector exit[4];
		BCL_VehicleSpace.GetExit(m_Vehicle, GetOwner(), GetHalfSize(), exit);
		vector forward = exit[2];
		Unstow(exit[3], forward.ToYaw());
	}

	//------------------------------------------------------------------------------------------------
	//! Place next to the vehicle for somebody who gets off
	bool GetVehicleExit(out vector position)
	{
		if (!m_Vehicle)
			return false;

		vector exit[4];
		BCL_VehicleSpace.GetExit(m_Vehicle, GetOwner(), GetHalfSize(), exit);
		position = exit[3];
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] transform where it lies in the vehicle
	protected bool UpdateStowed(float timeSlice, out vector transform[4])
	{
		// It may come into view before the vehicle does
		if (m_iVehicleID.IsValid() && !m_Vehicle)
			SetVehicle(IEntity.Cast(Replication.FindItem(m_iVehicleID)));

		if (!m_Vehicle)
			return false;

		vector local[4], vehicle[4], target[4], current[4];
		GetStowedTransform(m_Vehicle, local);
		m_Vehicle.GetWorldTransform(vehicle);
		Math3D.MatrixMultiply4(vehicle, local, target);
		m_fStowed = Math.Min(m_fStowed + timeSlice / STOW_TIME_S, 1);
		GetOwner().GetWorldTransform(current);
		Blend(current, target, Smooth(m_fStowed), transform);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: take a handle at one end
	void Grab(notnull SCR_ChimeraCharacter user, bool front)
	{
		if (GetFreeSlot(front) < 0)
			return;

		// The first one leads, from whichever end they take
		if (!GetLeader() && BCL_GetBearerCount() == 0)
			m_bReversed = !front;

		int slot = GetFreeSlot(front);
		SetMedic(null);
		if (slot == SLOT_FRONT_LEADER)
			Carry(user);
		else
			BCL_FollowerCompartment.Create(ACE_EAnimationHelperID.BCL_BEARER, user, this, slot);
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: put a casualty on the litter. If they are being carried, their carrier puts them down first.
	//! \param[in] loader who rolls them, may be null
	void Load(notnull SCR_ChimeraCharacter casualty, SCR_ChimeraCharacter loader = null)
	{
		if (IsOccupied() || !BCL_Casualty.IsPatient(casualty))
			return;

		m_PendingCasualty = casualty;
		m_PendingLoader = loader;
		m_fPendingTime = 0;
		BCL_Wake();
		BCL_BodyBagComponent bag = BCL_BodyBagComponent.GetHolding(casualty);
		if (bag)
			bag.GiveUp();

		ACE_CarriableEntityComponent carry = ACE_CarriableEntityComponent.GetCarriableEntity(casualty);
		if (carry)
			carry.Release();
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: somebody who can walk gets on by themselves
	void LieDown(notnull SCR_ChimeraCharacter user)
	{
		string reason;
		if (IsOccupied() || !IsIdle() || !BCL_AssistCarryUserAction.BCL_CanTakeHold(user, reason))
			return;

		if (!BCL_FollowerCompartment.Create(ACE_EAnimationHelperID.BCL_LITTER_PATIENT, user, this, BCL_SLOT_CASUALTY))
			return;

		m_iUnloading = 0;
		m_fLoadingWalk = 0;
		m_bWeaponLost = false;
		m_iWeaponID = RplId.Invalid();
		EquipedWeaponStorageComponent storage = EquipedWeaponStorageComponent.Cast(user.FindComponent(EquipedWeaponStorageComponent));
		if (storage)
			SetCasualtyWeapon(storage.BCL_GetLongGun());

		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! Of the unconscious casualty who lies here
	bool IsHeadTilted()
	{
		SCR_ChimeraCharacter casualty = GetCasualty();
		return casualty && m_iTiltedID.IsValid() && casualty.GetCharacterController().GetLifeState() == ECharacterLifeState.INCAPACITATED && Replication.FindItem(m_iTiltedID) == casualty.GetRplComponent();
	}

	//------------------------------------------------------------------------------------------------
	//! Authority
	void TiltHead()
	{
		SCR_ChimeraCharacter casualty = GetCasualty();
		if (!casualty)
			return;

		m_iTiltedID = Replication.FindItemId(casualty.GetRplComponent());
		Replication.BumpMe();
		BCL_Wake();
	}

	//------------------------------------------------------------------------------------------------
	//! Beside the chest of whoever lies here, facing them
	void GetTreatmentPlace(vector medic, float distance, float forward, out vector transform[4])
	{
		vector litter[4];
		GetOwner().GetWorldTransform(litter);
		float side = 1;
		if (vector.Dot(medic - litter[3], litter[0]) < 0)
			side = -1;

		vector position = litter[3] + litter[0] * (side * distance) - litter[2] * forward;
		position[1] = BCL_Ground.GetHeight(position, GetOwner());
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, litter[0] * -side, transform);
		transform[3] = position;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: they stop when the litter is picked up or the casualty is taken off
	void SetMedic(ACE_AnimationHelperCompartment medic)
	{
		if (m_Medic && m_Medic != medic)
			m_Medic.Terminate();

		m_Medic = medic;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority
	//! \param[in] helper who takes the casualty off, may be null
	void Unload(SCR_ChimeraCharacter helper = null)
	{
		BCL_FollowerCompartment follower = BCL_GetFollower(BCL_SLOT_CASUALTY);
		if (!follower || !IsIdle())
			return;

		SetMedic(null);
		string reason;
		if (!helper || !BCL_AssistCarryUserAction.BCL_CanTakeHold(helper, reason))
		{
			follower.Leave();
			return;
		}

		// They come from their side of the litter, which ends up there
		vector litter[4];
		GetOwner().GetWorldTransform(litter);
		m_iUnloading = 1;
		if (vector.Dot(helper.GetOrigin() - litter[3], litter[0]) < 0)
			m_iUnloading = -1;

		IEntity weapon = GetCasualtyWeapon();
		if (!weapon || weapon.GetParent() != follower.GetPerformer())
			m_iWeaponID = RplId.Invalid();

		m_vRestPosition = litter[3] + litter[0] * (m_iUnloading * BCL_LitterLoading.ASIDE);
		m_fRestYaw = litter[2].ToYaw();
		m_fLoadingWalk = BCL_LitterLoading.GetUnloadWalkTime(helper, litter, m_iUnloading);
		OnLoadingChanged();
		Replication.BumpMe();
		BCL_FollowerCompartment.Create(ACE_EAnimationHelperID.BCL_BEARER, helper, this, BCL_SLOT_LOADER);
	}

	//------------------------------------------------------------------------------------------------
	//! Authority
	void Fold()
	{
		if (!IsIdle() || IsOccupied())
			return;

		vector transform[4];
		GetOwner().GetWorldTransform(transform);
		StartFolding(-1, transform);
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: open up from the folded item
	void Unfold(vector item[4])
	{
		StartFolding(1, item);
	}

	//------------------------------------------------------------------------------------------------
	protected void StartFolding(int direction, vector bundle[4])
	{
		m_vBundlePosition = bundle[3];
		m_vBundleAngles = Math3D.MatrixToAngles(bundle);
		m_iFolding = direction;
		OnFoldingChanged();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnFoldingChanged()
	{
		m_fFoldingTime = 0;
		m_Folding = null;
		BCL_Wake();
		if (m_iFolding != 0 && !System.IsConsoleApp())
			m_Folding = new BCL_LitterFolding(GetOwner(), m_sFoldingModel);
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateFolding(float timeSlice)
	{
		if (m_iFolding == 0)
			return;

		m_fFoldingTime += timeSlice;
		if (m_Folding)
		{
			vector item[4], litter[4], bundle[4];
			Math3D.AnglesToMatrix(m_vBundleAngles, item);
			item[3] = m_vBundlePosition;
			GetOwner().GetWorldTransform(litter);
			Math3D.MatrixInvMultiply4(litter, item, bundle);
			float progress = Math.Clamp(m_fFoldingTime / BCL_LitterFolding.DURATION_S, 0, 1);
			if (m_iFolding < 0)
				progress = 1 - progress;

			m_Folding.Update(progress, bundle);
		}

		if (m_fFoldingTime < BCL_LitterFolding.DURATION_S || Replication.IsClient())
			return;

		if (m_iFolding > 0)
		{
			m_iFolding = 0;
			OnFoldingChanged();
			Replication.BumpMe();
			return;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		GetOwner().GetWorldTransform(params.Transform);
		if (GetGame().SpawnEntityPrefab(Resource.Load(m_sFoldedPrefab), GetOwner().GetWorld(), params))
			RplComponent.DeleteRplEntity(GetOwner(), false);

		m_fFoldingTime = -999;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: wait until the casualty is free to be moved
	protected void UpdatePendingCasualty(float timeSlice)
	{
		if (!m_PendingCasualty)
			return;

		// They may have woken up, died, or been picked up by somebody else in the meantime
		m_fPendingTime += timeSlice;
		if (m_fPendingTime > LOAD_TIMEOUT_S || !BCL_Casualty.IsPatient(m_PendingCasualty) || BCL_GetFollower(BCL_SLOT_CASUALTY))
		{
			DropPending();
			return;
		}

		if (m_PendingCasualty.GetParent() || m_PendingCasualty.IsInVehicle())
			return;

		CharacterAnimationComponent animation = m_PendingCasualty.GetCharacterController().GetAnimationComponent();
		if (animation && animation.IsRagdollActive())
			return;

		if (!BCL_Casualty.IsInReach(m_PendingCasualty, GetOwner().GetOrigin(), CASUALTY_MAX_DISTANCE))
		{
			DropPending();
			return;
		}

		// The litter ends up next to where they lie now, on its side of them
		vector litter[4], body[4];
		GetOwner().GetWorldTransform(litter);
		if (!GetLyingFrame(m_PendingCasualty, body))
			Math3D.MatrixCopy(litter, body);

		if (!BCL_FollowerCompartment.Create(ACE_EAnimationHelperID.BCL_LITTER_PATIENT, m_PendingCasualty, this, BCL_SLOT_CASUALTY))
			return;

		string reason;
		if (m_PendingLoader && !BCL_AssistCarryUserAction.BCL_CanTakeHold(m_PendingLoader, reason))
			m_PendingLoader = null;

		float side = BCL_LitterLoading.GetSide(litter, body);
		m_iUnloading = 0;
		m_bLoadingFromLeft = side < 0;
		m_vRestPosition = body[3] + body[0] * (side * BCL_LitterLoading.SHIFT);
		m_vRestPosition[1] = litter[3][1];
		m_fRestYaw = body[2].ToYaw();
		m_fLoadingWalk = BCL_LitterLoading.GetWalkTime(m_PendingLoader, litter, body);
		TakeWeapon(m_PendingCasualty);
		OnLoadingChanged();
		Replication.BumpMe();
		if (m_PendingLoader)
			BCL_FollowerCompartment.Create(ACE_EAnimationHelperID.BCL_BEARER, m_PendingLoader, this, BCL_SLOT_LOADER);

		m_PendingCasualty = null;
		m_PendingLoader = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void DropPending()
	{
		SCR_ChimeraCharacter casualty = m_PendingCasualty;
		m_PendingCasualty = null;
		m_PendingLoader = null;
		if (casualty)
			BCL_BodyBagComponent.Hold(casualty);
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: the casualty gets the weapon back they have dropped. It is theirs again from the start,
	//! but is shown on the ground until the loader picks it up.
	protected void TakeWeapon(notnull SCR_ChimeraCharacter casualty)
	{
		m_iWeaponID = RplId.Invalid();
		m_bWeaponLost = false;
		EquipedWeaponStorageComponent storage = EquipedWeaponStorageComponent.Cast(casualty.FindComponent(EquipedWeaponStorageComponent));
		if (!storage || BCL_Body.IsBagged(casualty))
			return;

		IEntity weapon = storage.BCL_GetDroppedWeapon(casualty.GetOrigin());
		if (weapon)
		{
			vector transform[4];
			weapon.GetWorldTransform(transform);
			m_vWeaponPosition = transform[3];
			m_vWeaponAngles = Math3D.MatrixToAngles(transform);
			m_bWeaponLost = storage.BCL_ReturnWeapon(weapon);
		}

		if (!m_bWeaponLost)
			weapon = storage.BCL_GetLongGun();

		SetCasualtyWeapon(weapon);
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: what lies on their chest
	protected void SetCasualtyWeapon(IEntity weapon)
	{
		if (!weapon)
			return;

		RplComponent rpl = RplComponent.Cast(weapon.FindComponent(RplComponent));
		if (rpl)
			m_iWeaponID = rpl.Id();
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity GetCasualtyWeapon()
	{
		if (!m_iWeaponID.IsValid())
			return null;

		RplComponent rpl = RplComponent.Cast(Replication.FindItem(m_iWeaponID));
		if (!rpl)
			return null;

		return rpl.GetEntity();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnLoadingChanged()
	{
		BCL_Wake();

		// Everybody plays it to the end on their own
		if (m_fLoadingWalk <= 0)
			return;

		m_fLoadingOverTime = 0;

		vector litter[4];
		GetOwner().GetWorldTransform(litter);
		UpdateRestTransform();
		float side = 1;
		if (m_bLoadingFromLeft)
			side = -1;

		IEntity weapon = GetCasualtyWeapon();
		if (m_iUnloading != 0)
		{
			m_Loading = BCL_LitterLoading.CreateUnloading(litter, m_aRest, m_iUnloading, m_fLoadingWalk, side);
			if (weapon)
				m_Loading.SetWeapon(litter, false, BCL_HandPose.FindForWeapon(weapon));

			m_Loading.StartUnloading();
			return;
		}

		m_Loading = new BCL_LitterLoading(litter, m_aRest, side, m_fLoadingWalk);
		if (!weapon)
			return;

		vector from[4];
		Math3D.AnglesToMatrix(m_vWeaponAngles, from);
		from[3] = m_vWeaponPosition;
		m_Loading.SetWeapon(from, m_bWeaponLost, BCL_HandPose.FindForWeapon(weapon));
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateLoading(float timeSlice)
	{
		if (!m_Loading)
			return;

		m_Loading.Update(timeSlice);
		SCR_ChimeraCharacter casualty = GetCasualty();
		if (casualty && !m_Loading.HasStarted())
		{
			if (casualty == m_LiftedOff)
				FinishLiftOff();

			vector body[4];
			if (!GetLyingFrame(casualty, body))
				Math3D.MatrixCopy(m_aRest, body);

			m_Loading.Start(body);
			BCL_CharacterRig.StorePose(casualty, m_aLimpPose);
		}

		BCL_FollowerCompartment loader = BCL_GetFollower(BCL_SLOT_LOADER);
		if (loader && loader.GetPerformer())
			m_Loading.SetLoader(loader.GetPerformer());

		// The casualty may be gone before they were loaded
		BCL_FollowerCompartment patient = BCL_GetFollower(BCL_SLOT_CASUALTY);
		bool lost = !Replication.IsClient() && !patient && !m_Loading.IsUnloading();
		if (!lost && !m_Loading.IsDone() && !IsLoadingOver(timeSlice))
			return;

		if (m_Loading.IsUnloading() && patient)
		{
			// Stay in place until the server lets go of them
			m_fUnloadedTime += timeSlice;
			if (Replication.IsClient() && m_fUnloadedTime < LIFT_OFF_TIMEOUT_S)
				return;

			if (!Replication.IsClient())
				patient.Leave();
		}

		m_Loading = null;
		m_fUnloadedTime = 0;
		m_fLoadingOverTime = 0;
		if (Replication.IsClient())
			return;

		m_fLoadingWalk = 0;
		Replication.BumpMe();
		if (loader)
			loader.Leave();
	}

	//------------------------------------------------------------------------------------------------
	//! Whoever came into view during the loading or whose machine is slow lags behind the server.
	//! The litter must not stay on the ground for them while others already walk off with it.
	protected bool IsLoadingOver(float timeSlice)
	{
		if (!Replication.IsClient() || m_fLoadingWalk > 0)
			return false;

		m_fLoadingOverTime += timeSlice;
		return GetLeader() || m_fLoadingOverTime > LOADING_LAG_S;
	}

	//------------------------------------------------------------------------------------------------
	override protected void BCL_OnFollowersChanged()
	{
		UpdateManned();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnCarrierChanged()
	{
		BCL_Wake();
		if (!Replication.IsClient() && !Replication.FindItem(m_iCarrierID) && !ChooseSuccessor())
		{
			BCL_DismissBearers();
			m_bReversed = false;
		}

		if (m_pCarrier)
			BCL_ReleaseRig(m_pCarrier);

		// Stay in place when changing hands
		vector transform[4];
		GetOwner().GetWorldTransform(transform);
		FreeSeatOf(Replication.FindItem(m_iCarrierID));
		super.OnCarrierChanged();
		if (m_pCarrier)
		{
			BCL_PlaceOn(m_pCarrier, GetOwner(), transform);
			m_vLeaderShift = vector.Zero;
			if (m_pCarrier == m_pSuccessor)
			{
				m_vLeaderShift = m_vHoldPosition - m_pCarrier.GetOrigin();
				m_fTakeoverTime = 0;
			}
			else
				m_bAppliedReversed = m_bReversed;

			m_pSuccessor = null;
		}
		else
		{
			GetOwner().SetWorldTransform(transform);
			ApplySuccessor();
		}

		UpdateManned();
	}

	//------------------------------------------------------------------------------------------------
	//! On other machines the new carrier may still be on the way out of a seat that is attached to the litter.
	//! The litter gets attached to them, the game does not survive a circle of parents.
	protected void FreeSeatOf(Managed carrier)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(carrier);
		if (!character)
			return;

		foreach (BCL_FollowerCompartment follower : m_aBCL_Followers)
		{
			if (follower && follower.GetPerformer() == character && follower.GetParent() == GetOwner())
				GetOwner().RemoveChild(follower, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: somebody else keeps hold of the litter when the leader lets go
	protected bool ChooseSuccessor()
	{
		m_iSuccessorID = RplId.Invalid();
		m_bSuccessorLeaving = false;
		if (!m_bManned || m_fLift < CROUCH_SHARE)
			return false;

		array<int> slots = {SLOT_FRONT_SECOND, SLOT_REAR_SECOND, SLOT_REAR};
		foreach (int slot : slots)
		{
			BCL_FollowerCompartment follower = BCL_GetFollower(slot);
			if (!follower || !follower.CanLetGo() || follower.GetPerformer().GetParent() != follower)
				continue;

			m_iSuccessorID = Replication.FindItemId(follower.GetPerformer());
			if (slot == SLOT_FRONT_SECOND)
				return true;

			// The rear end becomes the leading one
			BCL_FollowerCompartment second = BCL_GetFollower(SLOT_REAR);
			BCL_FollowerCompartment late = BCL_GetFollower(SLOT_FRONT_SECOND);
			if (second && second != follower)
				second.SetSlot(SLOT_FRONT_SECOND);

			if (late)
				late.SetSlot(SLOT_REAR);

			m_bReversed = !m_bReversed;
			return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnSuccessorChanged()
	{
		BCL_Wake();
		if (m_iSuccessorID.IsValid())
		{
			ApplySuccessor();
			UpdateManned();
		}
		else if (m_pSuccessor && !Replication.FindItem(m_iCarrierID))
		{
			SCR_ChimeraCharacter previous = m_pSuccessor;
			m_pSuccessor = null;
			BCL_ReleaseRig(previous);
			UpdateManned();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Hold the litter where it is until the successor has turned round and left their seat
	protected void ApplySuccessor()
	{
		SCR_ChimeraCharacter successor;
		if (m_iSuccessorID.IsValid())
			successor = SCR_ChimeraCharacter.Cast(Replication.FindItem(m_iSuccessorID));

		if (!successor || successor == m_pSuccessor)
			return;

		int slot = SLOT_REAR;
		foreach (BCL_FollowerCompartment follower : m_aBCL_Followers)
		{
			if (follower && follower.GetPerformer() == successor)
				slot = follower.GetSlot();
		}

		m_pSuccessor = successor;
		m_fSuccessorTime = 0;
		if (m_bReversed != m_bAppliedReversed)
		{
			m_bAppliedReversed = m_bReversed;
			m_fTurn = 0;
			m_aLateral[SLOT_FRONT_LEADER] = -m_aLateral[slot];
			m_aLateral[SLOT_FRONT_SECOND] = -m_aLateral[SLOT_REAR];
		}
		else
		{
			m_aLateral[SLOT_FRONT_LEADER] = m_aLateral[slot];
		}

		vector litter[4];
		GetOwner().GetWorldTransform(litter);
		SetHeading(litter);
		vector right = Vector(m_vBCL_Heading[2], 0, -m_vBCL_Heading[0]);
		m_vHoldPosition = litter[3] + m_vBCL_Heading * GetAlong(SLOT_FRONT_LEADER) + right * m_aLateral[SLOT_FRONT_LEADER];
		m_vHoldPosition[1] = BCL_Ground.GetHeight(m_vHoldPosition, successor);
	}

	//------------------------------------------------------------------------------------------------
	//! The front of the entity points away from where the leader looks
	protected bool IsFlipped()
	{
		return m_bReversed;
	}

	//------------------------------------------------------------------------------------------------
	//! Place of a bearer in walking direction, seen from the middle
	protected float GetAlong(int slot)
	{
		if (slot % 2 == 1)
			return -REAR_BEARER_DISTANCE;

		return BEARER_DISTANCE;
	}

	//------------------------------------------------------------------------------------------------
	//! How far somebody walks along the litter while they turn round
	protected float GetTurnShift(int slot)
	{
		return -GetAlong(slot + 1) - GetAlong(slot);
	}

	//------------------------------------------------------------------------------------------------
	//! Side of the first bearer at each end, seen from the leader
	protected float GetFirstSide()
	{
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetPairOffset()
	{
		return PAIR_OFFSET;
	}

	//------------------------------------------------------------------------------------------------
	//! Where a hand closes, seen from the leader
	//! \param[in] pole sideways place of the handle on the litter
	protected vector GetGripPoint(int slot, float pole)
	{
		if (slot % 2 == 1)
			return Vector(pole, POLE_HEIGHT, -GRIP_DISTANCE);

		return Vector(pole, POLE_HEIGHT, GRIP_DISTANCE);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] center where the hand closes, model space
	//! \param[in] along direction of the pole, to the front
	//! \param[out] hand its transform in model space
	protected void GetHandleHold(notnull BCL_CharacterRig rig, int slot, bool left, vector center, vector along, out vector hand[4])
	{
		rig.GetHandleGrip(left, center, along, hand);
	}

	//------------------------------------------------------------------------------------------------
	protected BCL_EHandPose GetHandleHandPose()
	{
		return BCL_EHandPose.HANDLE;
	}

	//------------------------------------------------------------------------------------------------
	//! A hand has been posed
	//! \param[in] reach how far it is at the handle, 0 to 1
	protected void OnHandleHeld(notnull BCL_CharacterRig rig, int slot, bool left, float pole, float reach);

	//------------------------------------------------------------------------------------------------
	protected void OnBearersPosed();

	//------------------------------------------------------------------------------------------------
	//! Degrees somebody bends forward under the load
	protected float GetLean(int slot)
	{
		if (slot % 2 == 1)
			return LEAN_FORWARD;

		return Math.Lerp(LEAN_FORWARD, LEAN_DRAG, m_fDrag * m_fTurn);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetHeading(vector litter[4])
	{
		m_vBCL_Heading = litter[2];
		if (IsFlipped())
			m_vBCL_Heading = -m_vBCL_Heading;

		m_vBCL_Heading[1] = 0;
		m_vBCL_Heading.Normalize();
		m_bBCL_HasHeading = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateSuccessor(float timeSlice)
	{
		m_fTurn = Math.Min(m_fTurn + timeSlice / TURN_TIME_S, 1);
		m_fTakeoverTime += timeSlice;
		HolsterWeapon(timeSlice);
		if (m_pCarrier || !m_iSuccessorID.IsValid())
			return;

		m_fSuccessorTime += timeSlice;
		if (Replication.IsClient())
			return;

		if (!m_pSuccessor || m_fSuccessorTime > SUCCESSOR_TIMEOUT_S || m_pSuccessor.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
		{
			LoseSuccessor();
			return;
		}

		BCL_FollowerCompartment follower = BCL_GetFollower(SLOT_FRONT_LEADER);
		if (!m_bSuccessorLeaving)
		{
			if (m_fTurn < 1)
				return;

			m_bSuccessorLeaving = true;
			if (follower)
				follower.Terminate();

			return;
		}

		if (follower || m_pSuccessor.GetParent() || m_pSuccessor.IsInVehicle())
			return;

		m_iSuccessorID = RplId.Invalid();
		Carry(m_pSuccessor);
	}

	//------------------------------------------------------------------------------------------------
	//! The game draws the weapon again when somebody leaves a seat. That is not a wish to let go.
	override protected void OnCarrierWeaponSelected(BaseWeaponComponent newWeaponSlot)
	{
		if (!newWeaponSlot || m_fTakeoverTime >= WEAPON_GRACE_S)
			super.OnCarrierWeaponSelected(newWeaponSlot);
	}

	//------------------------------------------------------------------------------------------------
	//! Until it stays on the back
	protected void HolsterWeapon(float timeSlice)
	{
		if (!m_pCarrier || m_fTakeoverTime >= WEAPON_GRACE_S || !m_pCarrier.GetRplComponent().IsOwner())
			return;

		m_fHolsterDelay -= timeSlice;
		BaseWeaponManagerComponent weaponManager = m_pCarrier.GetWeaponManager();
		if (m_fHolsterDelay > 0 || !weaponManager || !weaponManager.GetCurrentWeapon())
			return;

		m_fHolsterDelay = HOLSTER_INTERVAL_S;
		SCR_CharacterControllerComponent.Cast(m_pCarrier.GetCharacterController()).SelectWeapon(null);
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: they let go or got shot before they took over
	protected void LoseSuccessor()
	{
		SCR_ChimeraCharacter previous = m_pSuccessor;
		m_pSuccessor = null;
		BCL_ReleaseRig(previous);
		if (ChooseSuccessor())
		{
			ApplySuccessor();
		}
		else
		{
			BCL_DismissBearers();
			m_bReversed = false;
		}

		UpdateManned();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	override protected bool BCL_KeepsPose(IEntity character)
	{
		return character && character == GetLeader();
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateManned()
	{
		bool led = GetLeader() != null;
		bool trailing = BCL_GetFollower(SLOT_REAR) || BCL_GetFollower(SLOT_REAR_SECOND);

		// Clients do not wait for the server to tell them
		bool dragging = led && !trailing;
		if (dragging != m_bDragging)
		{
			m_bDragging = dragging;
			if (!Replication.IsClient())
				Replication.BumpMe();
		}

		if (led == m_bManned)
			return;

		m_bManned = led;
		if (led)
		{
			vector transform[4];
			GetOwner().GetWorldTransform(transform);
			SetHeading(transform);
		}
		else
		{
			if (!Replication.IsClient())
				m_iPickup++;

			StoreRestTransform();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Remember the current place as the one to put the litter down at
	protected void StoreRestTransform()
	{
		vector transform[4];
		GetOwner().GetWorldTransform(transform);
		m_vRestPosition = transform[3];
		m_fRestYaw = transform[2].ToYaw();
		if (!Replication.IsClient())
			Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! Put the four feet on the ground
	protected void UpdateRestTransform()
	{
		if (m_vAppliedRestPosition == m_vRestPosition && m_fAppliedRestYaw == m_fRestYaw)
			return;

		m_vAppliedRestPosition = m_vRestPosition;
		m_fAppliedRestYaw = m_fRestYaw;
		GetStand(m_vRestPosition, m_fRestYaw, GetOwner(), m_aRest);
	}

	//------------------------------------------------------------------------------------------------
	//! How a litter stands on the ground
	static void GetStand(vector position, float yaw, IEntity exclude, out vector stand[4])
	{
		vector forward = Vector(yaw, 0, 0).AnglesToVector();
		vector right = Vector(forward[2], 0, -forward[0]);
		vector front = GroundBelow(position + forward * 0.72, exclude);
		vector rear = GroundBelow(position - forward * 0.72, exclude);
		vector rightSide = GroundBelow(position + right * POLE_OFFSET, exclude);
		vector leftSide = GroundBelow(position - right * POLE_OFFSET, exclude);
		vector slopeForward = (front - rear).Normalized();
		vector up = BCL_CharacterRig.Cross(slopeForward, (rightSide - leftSide).Normalized());
		if (up[1] < 0.6)
			up = vector.Up;

		BCL_CharacterRig.MatrixFromUpAndForward(up, slopeForward, stand);
		stand[3] = (front + rear) * 0.5;
	}

	//------------------------------------------------------------------------------------------------
	protected static vector GroundBelow(vector position, IEntity exclude)
	{
		position[1] = BCL_Ground.GetHeight(position, exclude, GROUND_SEARCH_LIFT);
		return position;
	}

	//------------------------------------------------------------------------------------------------
	protected static float Smooth(float value)
	{
		value = Math.Clamp(value, 0, 1);
		return value * value * (3 - 2 * value);
	}

	//------------------------------------------------------------------------------------------------
	//! Sideways place of a bearer, seen from the middle of the litter
	protected void UpdateLateral(float timeSlice)
	{
		bool pairFront = BCL_GetFollower(SLOT_FRONT_SECOND);
		bool pairRear = BCL_GetFollower(SLOT_REAR) && BCL_GetFollower(SLOT_REAR_SECOND);
		for (int slot; slot < 4; slot++)
		{
			bool front = slot % 2 == 0;
			float target;
			if ((front && pairFront) || (!front && pairRear))
			{
				target = -GetFirstSide() * GetPairOffset();
				if (slot < 2)
					target = -target;
			}

			// New arrivals start at their own side
			if (slot > 0 && !BCL_GetFollower(slot))
				m_aLateral[slot] = target;
			else
				m_aLateral[slot] = Math.Lerp(m_aLateral[slot], target, Math.Clamp(timeSlice * 4, 0, 1));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Position of the leader and heading of the litter
	protected void GetLeaderFrame(float timeSlice, out vector frame[4])
	{
		if (!m_pCarrier)
		{
			BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, m_vBCL_Heading, frame);
			frame[3] = m_vHoldPosition;
			return;
		}

		BCL_GetCarryFrame(timeSlice, frame);
		m_vLeaderShift = m_vLeaderShift * (1 - Math.Clamp(timeSlice * 5, 0, 1));
		frame[3] = frame[3] + m_vLeaderShift;
	}

	//------------------------------------------------------------------------------------------------
	//! Handles in the hands of the leader, the other ends of the poles on the ground
	protected void GetDraggedTransform(vector frame[4], out vector transform[4])
	{
		float base = frame[3][1];
		vector grip = frame[3] - frame[0] * m_aLateral[SLOT_FRONT_LEADER] - frame[2] * DRAG_GRIP_BEHIND + vector.Up * DRAG_HEIGHT;
		vector tip = grip - frame[2] * DRAG_LENGTH;
		tip[1] = base;
		tip[1] = base + POLE_RADIUS + Math.Clamp(m_EndGround.GetHeight(tip, GetLeader(), GROUND_SEARCH_LIFT) - base, -MAX_SLOPE, MAX_SLOPE);
		vector forward = (grip - tip).Normalized();
		vector up = BCL_CharacterRig.Cross(forward, frame[0]).Normalized();
		BCL_CharacterRig.MatrixFromUpAndForward(up, forward, transform);
		transform[3] = grip - forward * GRIP_DISTANCE - up * POLE_HEIGHT;
	}

	//------------------------------------------------------------------------------------------------
	protected void GetCarriedTransform(vector frame[4], out vector transform[4])
	{
		vector leaderPos = frame[3];
		vector front = leaderPos - frame[0] * m_aLateral[SLOT_FRONT_LEADER];
		vector rear = front - frame[2] * (2 * BEARER_DISTANCE);
		rear[1] = leaderPos[1] + Math.Clamp(m_EndGround.GetHeight(rear, GetLeader(), GROUND_SEARCH_LIFT) - leaderPos[1], -MAX_SLOPE, MAX_SLOPE);
		vector forward = (front - rear).Normalized();
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, frame[2], transform);

		// Keep the poles level sideways and let them follow the slope
		vector up = BCL_CharacterRig.Cross(forward, transform[0]).Normalized();
		BCL_CharacterRig.MatrixFromUpAndForward(up, forward, transform);
		transform[3] = (front + rear) * 0.5 + vector.Up * (CARRY_HEIGHT + BOB * GetLeaderBob()) - up * POLE_HEIGHT;
		Shake(transform);
	}

	//------------------------------------------------------------------------------------------------
	//! Runners break step, so each of them pulls on their own corner at another time
	protected void Shake(inout vector transform[4])
	{
		if (!GetLeader() || BCL_GetGait(GetLeader()).GetRun() <= 0)
			return;

		float lift, pitch, roll;
		int bearers;
		for (int slot = 0; slot < 4; slot++)
		{
			SCR_ChimeraCharacter bearer = GetLeader();
			if (slot > 0)
			{
				BCL_FollowerCompartment follower = BCL_GetFollower(slot);
				if (!follower || !follower.GetPerformer())
					continue;

				bearer = follower.GetPerformer();
			}

			float bounce = BCL_GetGait(bearer).GetBounce();
			bearers++;
			lift += bounce;
			if (slot % 2 == 0)
				pitch += bounce;
			else
				pitch -= bounce;

			roll += bounce * m_aLateral[slot] / GetPairOffset();
		}

		if (bearers == 0)
			return;

		pitch *= SHAKE_TILT / (bearers * BEARER_DISTANCE);
		roll *= SHAKE_TILT / (bearers * GetPairOffset());
		vector position = transform[3] + vector.Up * (lift / bearers);
		vector up = transform[1] - transform[0] * roll - transform[2] * pitch;
		vector forward = transform[2] + transform[1] * pitch;
		BCL_CharacterRig.MatrixFromUpAndForward(up, forward, transform);
		transform[3] = position;
	}

	//------------------------------------------------------------------------------------------------
	protected float GetLeaderBob()
	{
		if (!GetLeader())
			return 0;

		return BCL_GetGait(GetLeader()).GetBob();
	}

	//------------------------------------------------------------------------------------------------
	//! Seen from the leader, while the entity keeps its front where the feet of the casualty are
	protected void Reverse(inout vector transform[4])
	{
		if (!IsFlipped())
			return;

		transform[0] = -transform[0];
		transform[2] = -transform[2];
	}

	//------------------------------------------------------------------------------------------------
	protected static void Blend(vector from[4], vector to[4], float share, out vector result[4])
	{
		vector position = vector.Lerp(from[3], to[3], share);
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Lerp(from[1], to[1], share), vector.Lerp(from[2], to[2], share), result);
		result[3] = position;
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnPostFrame(IEntity owner, float timeSlice)
	{
		super.EOnPostFrame(owner, timeSlice);
		if (IsSettled())
			m_fSettled += timeSlice;
		else
			m_fSettled = 0;

		bool steady = m_fSettled > SETTLE_S;
		bool resting = m_fSettled > 0 && !GetLeader();
		if (!BCL_ShouldUpdate(timeSlice, steady, resting))
			return;

		// Only the leader still moves, their hands have to stay on the poles
		if (GetLeader() && BCL_IsStill(steady))
		{
			PoseBearer(GetLeader(), SLOT_FRONT_LEADER, m_aLitter, timeSlice, false);
			OnBearersPosed();
			return;
		}

		if (!Replication.IsClient())
			UpdatePendingCasualty(timeSlice);

		UpdateSuccessor(timeSlice);
		UpdateRestTransform();
		UpdateLoading(timeSlice);
		UpdateLift(timeSlice);
		UpdateLateral(timeSlice);
		float raised = Smooth((m_fLift - CROUCH_SHARE) / (1 - CROUCH_SHARE));
		vector transform[4];
		Math3D.MatrixCopy(m_aRest, transform);
		if (raised > 0 && GetLeader() && m_bManned)
		{
			vector frame[4], carried[4], dragged[4], held[4];
			GetLeaderFrame(timeSlice, frame);
			if (m_fDrag < 1)
				GetCarriedTransform(frame, carried);

			if (m_fDrag > 0)
				GetDraggedTransform(frame, dragged);

			if (m_fDrag <= 0)
				Math3D.MatrixCopy(carried, held);
			else if (m_fDrag >= 1)
				Math3D.MatrixCopy(dragged, held);
			else
				Blend(carried, dragged, Smooth(m_fDrag), held);

			Reverse(held);
			Blend(m_aRest, held, raised, transform);
		}
		else if (raised > 0)
		{
			// Sinking to the ground without its leader
			vector current[4];
			owner.GetWorldTransform(current);
			Blend(current, m_aRest, Math.Clamp(timeSlice * 9, 0, 1), transform);
		}

		if (m_Loading)
			m_Loading.GetLitter(transform);

		bool stowed = UpdateStowed(timeSlice, transform);
		if (m_pCarrier)
			BCL_PlaceOn(m_pCarrier, owner, transform);
		else if (stowed)
			BCL_PlaceOn(m_Vehicle, owner, transform);
		else
			owner.SetWorldTransform(transform);

		vector litter[4];
		Math3D.MatrixCopy(transform, litter);
		Reverse(litter);
		Math3D.MatrixCopy(litter, m_aLitter);
		bool seated;
		UpdateLying(timeSlice);
		foreach (BCL_FollowerCompartment follower : m_aBCL_Followers)
		{
			if (!follower || (m_pCarrier && follower.GetPerformer() == m_pCarrier))
				continue;

			if (follower.GetSlot() == BCL_SLOT_LOADER)
			{
				UpdateLoader(follower, timeSlice);
				continue;
			}

			if (follower.IsBearer())
				PlaceBearer(follower, litter);
			else
				BCL_PlaceOn(owner, follower, transform);

			SCR_ChimeraCharacter performer = follower.GetPerformer();
			if (!performer)
				continue;

			// Also before they are seated, the game would show them standing
			if (!follower.IsBearer() && performer == m_Lying)
			{
				vector lying[4];
				Math3D.MatrixCopy(transform, lying);
				float roll, limp, hold, twist;
				if (m_ChestWeapon)
					hold = 1;

				if (m_Loading && m_Loading.HasStarted())
				{
					m_Loading.GetBody(lying);
					roll = m_Loading.GetRoll();
					limp = m_Loading.GetLimp();
					hold = m_Loading.GetLaid();
					twist = m_Loading.GetTwist();
				}

				PoseCasualty(BCL_GetCasualtyRig(performer, steady), lying, timeSlice, roll, limp, hold, twist);
				continue;
			}

			if (!follower.IsBearer() || performer.GetParent() != follower)
				continue;

			PoseBearer(performer, GetSlotOf(follower), litter, timeSlice, true);
			if (performer == GetLeader())
				seated = true;
		}

		// Afterwards only when somebody changes their clothes or weapons
		if (!steady && !System.IsConsoleApp())
		{
			UpdateChestWeapon(transform);
			UpdateBackpack();
		}

		if (GetLeader() && !seated)
			PoseBearer(GetLeader(), SLOT_FRONT_LEADER, litter, timeSlice, false);

		OnBearersPosed();
		owner.Update();
		if (steady && !GetLeader() && m_fSettled > SETTLE_S)
			Rest();

		// The litter may be gone after this
		UpdateFolding(timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateLift(float timeSlice)
	{
		// One person only ever lifts their own end
		if (m_bDragging && m_fLift <= 0)
			m_fDrag = 1;

		if (m_bManned)
			m_fLift = Math.Min(m_fLift + timeSlice / LIFT_TIME_S, 1);
		else
			m_fLift = Math.Max(m_fLift - timeSlice / DROP_TIME_S, 0);

		if (m_bDragging)
			m_fDrag = Math.Min(m_fDrag + timeSlice / DRAG_DROP_TIME_S, 1);
		else if (m_bManned || m_fLift <= 0)
			m_fDrag = Math.Max(m_fDrag - timeSlice / DRAG_RAISE_TIME_S, 0);

		// Nobody walks off before it is up
		m_fCarrierSpeedLimit = 0;
		if (m_bManned && m_fLift >= 1 && m_bDragging)
		{
			m_fCarrierSpeedLimit = GetSpeedLimit(true, 1);
		}
		else if (m_bManned && m_fLift >= 1 && m_fDrag <= 0)
		{
			m_fCarrierSpeedLimit = GetSpeedLimit(false, BCL_GetBearerCount());
		}

		// Do not bump into the people carrying it
		Physics physics = GetOwner().GetPhysics();
		if (!physics)
			return;

		SimulationState state = SimulationState.COLLISION;
		if (m_fLift > 0 || GetLeader() || m_iFolding != 0 || m_Loading || IsStowed())
			state = SimulationState.NONE;

		if (physics.GetSimulationState() != state)
			physics.ChangeSimulationState(state);
	}

	//------------------------------------------------------------------------------------------------
	protected float GetSpeedLimit(bool dragged, int bearers)
	{
		if (dragged)
			return BCL_SPEED_DRAG;

		if (bearers >= 4)
			return BCL_SPEED_FOUR;

		return BCL_SPEED_TWO;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool BCL_GetSpace(out vector frame[4], out vector mins, out vector maxs)
	{
		if (!m_bManned || m_fLift < 1)
			return false;

		// Around the leader, with the slope of the litter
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
		if (m_bDragging)
		{
			mins = Vector(middle - 0.3, 0.35, -2.1);
			maxs = Vector(middle + 0.3, 0.9, -0.3);
			return true;
		}

		// Two next to each other are as wide as they look
		float half = 0.3;
		float front = -0.3;
		if (BCL_GetFollower(SLOT_REAR) && BCL_GetFollower(SLOT_REAR_SECOND))
			half = PAIR_WIDTH;

		if (BCL_GetFollower(SLOT_FRONT_SECOND))
		{
			half = PAIR_WIDTH;
			front = 0.1;
		}

		mins = Vector(middle - half, 0.5, -BEARER_DISTANCE - REAR_BEARER_DISTANCE - 0.25);
		maxs = Vector(middle + half, 1.6, front);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected float BCL_GetTurnRate()
	{
		if (m_bDragging)
			return BCL_TURN_RATE_DRAG;

		return BCL_TURN_RATE;
	}

	//------------------------------------------------------------------------------------------------
	//! Four people are faster when they walk forward
	override protected void EOnFrame(IEntity owner, float timeSlice)
	{
		InputManager inputManager = GetGame().GetInputManager();
		float limit = m_fCarrierSpeedLimit;
		bool four = m_pCarrier && !m_bDragging && BCL_GetBearerCount() >= 4;
		if (four && inputManager.GetActionValue("CharacterForward") <= Math.AbsFloat(inputManager.GetActionValue("CharacterRight")))
			m_fCarrierSpeedLimit = limit * BCL_SPEED_FOUR_ASIDE / BCL_SPEED_FOUR;

		super.EOnFrame(owner, timeSlice);
		m_fCarrierSpeedLimit = limit;
	}

	//------------------------------------------------------------------------------------------------
	//! Whoever rolls the casualty onto the litter
	protected void UpdateLoader(notnull BCL_FollowerCompartment follower, float timeSlice)
	{
		SCR_ChimeraCharacter performer = follower.GetPerformer();
		if (!m_Loading || !m_Loading.HasStarted() || !performer)
			return;

		vector place[4];
		m_Loading.SetLoader(performer);
		m_Loading.GetLoaderPlace(place);
		vector position = place[3];
		position[1] = BCL_Ground.GetHeight(position, performer);
		place[3] = position;
		BCL_PlaceOn(GetOwner(), follower, place);
		if (performer.GetParent() != follower)
			return;

		BCL_CharacterRig rig = BCL_GetRig(performer);
		if (!rig)
			return;

		BCL_Gait gait = BCL_GetGait(performer);
		gait.Update(performer, timeSlice);

		vector body[4];
		m_Loading.GetBody(body);
		vector weapon[4], slung[4];
		SCR_ChimeraCharacter casualty = GetCasualty();
		if (m_ChestWeapon && casualty && BCL_GetRig(casualty))
			m_ChestWeapon.GetSlung(BCL_GetRig(casualty), slung);
		else
			Math3D.MatrixCopy(body, slung);

		m_Loading.GetWeapon(place, body, slung, gait.GetArmSwing(m_Loading.IsLeftHanded()), weapon);
		m_Loading.PoseLoader(rig, gait, BCL_GetHeldWeapon(performer), body, weapon, timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	//! The weapon of the casualty: on the ground, in the hand of the loader, then on their chest
	protected void UpdateChestWeapon(vector litter[4])
	{
		SCR_ChimeraCharacter casualty = GetCasualty();
		IEntity weapon = GetCasualtyWeapon();
		if (m_ChestWeapon && !m_ChestWeapon.IsValid(casualty, weapon))
		{
			m_ChestWeapon.Release();
			m_ChestWeapon = null;
		}

		if (!casualty || !weapon || weapon.GetParent() != casualty)
			return;

		if (!m_ChestWeapon)
			m_ChestWeapon = new BCL_ChestWeapon(casualty, weapon);

		BCL_CharacterRig rig = BCL_GetRig(casualty);
		if (!rig)
			return;

		vector transform[4];
		if (m_Loading && m_Loading.HasStarted())
		{
			vector body[4], place[4], slung[4];
			m_Loading.GetBody(body);
			m_Loading.GetLoaderPlace(place);
			vector position = place[3];
			position[1] = BCL_Ground.GetHeight(position, casualty);
			place[3] = position;
			m_ChestWeapon.GetSlung(rig, slung);
			float swing;
			BCL_FollowerCompartment loader = BCL_GetFollower(BCL_SLOT_LOADER);
			if (loader && loader.GetPerformer())
				swing = BCL_GetGait(loader.GetPerformer()).GetArmSwing(m_Loading.IsLeftHanded());

			m_Loading.GetWeapon(place, body, slung, swing, transform);
		}
		else
		{
			float side = 1;
			if (m_bLoadingFromLeft)
				side = -1;

			BCL_ChestWeapon.GetPlace(litter, side, transform);
		}

		m_ChestWeapon.Place(rig, transform);
	}

	//------------------------------------------------------------------------------------------------
	protected void PlaceBearer(notnull BCL_FollowerCompartment follower, vector litter[4])
	{
		int slot = GetSlotOf(follower);
		float along = GetAlong(slot);
		vector forward = litter[2];
		forward[1] = 0;
		vector transform[4];
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, forward, transform);
		vector position = litter[3] + transform[2] * along + transform[0] * m_aLateral[slot];
		if (slot == SLOT_FRONT_LEADER)
			position = m_vHoldPosition;

		// Turning round on the way from the rear to the front of the new heading
		if (m_fTurn < 1 && slot % 2 == 0)
		{
			float angle = (1 - Smooth(m_fTurn)) * Math.PI;
			position = position + transform[2] * (GetTurnShift(slot) * (1 - Smooth(m_fTurn)));
			forward = transform[2] * Math.Cos(angle) - transform[0] * Math.Sin(angle);
			BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, forward, transform);
		}

		vector ground = m_aRest[3];
		if (m_pCarrier)
			ground = m_pCarrier.GetOrigin();
		else if (m_pSuccessor)
			ground = m_vHoldPosition;

		float baseHeight = ground[1];

		position[1] = baseHeight + Math.Clamp(m_aBearerGround[slot].GetHeight(Vector(position[0], baseHeight, position[2]), GetLeader(), GROUND_SEARCH_LIFT) - baseHeight, -MAX_SLOPE, MAX_SLOPE);
		transform[3] = position;
		BCL_PlaceOn(GetOwner(), follower, transform);
	}

	//------------------------------------------------------------------------------------------------
	//! One hand after the other changes from one pole to the other, so that somebody always holds the litter
	//! \param[out] pole sideways place of the pole for this hand
	//! \return how far the hand is at the pole, 0 to 1
	protected float GetTurnReach(bool left, float lateral, bool pair, out float pole)
	{
		// Two bearers stay on their own side of the litter and only change hands
		if (pair)
		{
			pole = POLE_OFFSET;
			if (lateral < 0)
				pole = -POLE_OFFSET;

			if (left == (lateral < 0))
				return 1 - Smooth((m_fTurn - 0.2) / 0.3);

			return Smooth((m_fTurn - 0.4) / 0.4);
		}

		// They turn to the right: the left hand takes over the pole of the right hand
		float change = 0.6;
		pole = -POLE_OFFSET;
		if (left)
		{
			change = 0.2;
			if (m_fTurn < change)
				pole = POLE_OFFSET;
		}
		else if (m_fTurn >= change)
		{
			pole = POLE_OFFSET;
		}

		if (m_fTurn < change)
			return 1 - Smooth((m_fTurn - change + 0.15) / 0.15);

		return Smooth((m_fTurn - change) / 0.3);
	}

	//------------------------------------------------------------------------------------------------
	protected void PoseBearer(notnull IEntity bearer, int slot, vector litter[4], float timeSlice, bool seated)
	{
		bool leader = !seated;
		bool turning = m_fTurn < 1 && slot % 2 == 0;
		float lift = m_fLift;

		// Whoever takes the end on the ground bends down for it
		if (slot % 2 == 1)
			lift = Math.Min(lift, 1 - (1 - CROUCH_SHARE) * m_fDrag);

		float reach = Smooth(lift / CROUCH_SHARE);
		float crouch = reach - Smooth((lift - CROUCH_SHARE) / (1 - CROUCH_SHARE));
		if (leader && m_fLift <= 0)
		{
			BCL_ReleaseRig(bearer);
			return;
		}

		BCL_CharacterRig rig = BCL_GetRig(bearer);
		if (!rig)
			return;

		// Bearers break step, so that the litter does not bounce
		BCL_Gait gait = BCL_GetGait(bearer, STEP_PHASES[slot]);
		gait.Update(bearer, timeSlice, turning);

		rig.Begin(timeSlice);

		// The leader walks on their own, except for bending down and for running like the others
		float run = gait.GetRun();
		if (!leader || crouch > 0.01)
			gait.PoseLegs(rig, 0.05, crouch);
		else if (run > 0)
			PoseRunningLeader(rig, gait);

		float lateral = m_aLateral[slot];
		bool pair = Math.AbsFloat(lateral) > GetPairOffset() * 0.5;

		// The free hand takes the rifle once the litter is up
		BCL_HeldWeapon weapon = BCL_GetHeldWeapon(bearer);
		weapon.SetPickup(m_iPickup);
		float held = weapon.Update(pair && m_bManned && lift >= 1 && !turning, timeSlice);

		// Bearing the weight
		float load = reach - crouch;
		float leanForward = GetLean(slot);

		if (pair && !turning)
			rig.Lean(lateral / GetPairOffset() * Math.Lerp(LEAN_PAIR, LEAN_PAIR_RUN, run) * load, leanForward * load);
		else
			rig.Lean(0, leanForward * load);

		vector along = rig.ToModelDir(litter[2]);
		if (along[2] < 0)
			along = -along;

		for (int i; i < 2; i++)
		{
			bool left = i == 0;
			float side = 1;
			if (left)
				side = -1;

			vector hanging = Vector(side * 0.29, 0.87 - 0.35 * crouch, 0.02 + 0.2 * crouch);

			// Of two bearers next to each other, each only uses the hand next to the litter
			if (turning)
			{
				// The rifle goes back over the shoulder
				if (pair && held > 0 && left == (lateral > 0))
				{
					PoseRifle(rig, weapon, left, 0, held);
					continue;
				}
			}
			else if (pair && lateral * side > 0)
			{
				// The leader is walked by the game, their steps have to be read from their feet
				float swing = gait.GetArmSwing(left);
				if (leader && crouch <= 0.01)
					swing = GetStep(rig, left);

				if (held > 0)
				{
					PoseRifle(rig, weapon, left, swing, held, run);
					continue;
				}

				rig.SetHandPose(left, BCL_EHandPose.HANDLE, 0);
				if (leader && crouch <= 0.01)
					continue;

				// With bent elbows when they run
				hanging = vector.Lerp(hanging + Vector(0, 0.05 * Math.AbsFloat(swing), 0.2 * swing), Vector(side * (0.27 - 0.08 * swing), 1.05 + 0.08 * swing, 0.15 + 0.18 * swing), run);
				vector pointing = vector.Lerp(Vector(0, -1, 0.15 + 0.4 * swing), Vector(-side * 0.25, 0.1 + 0.4 * swing, 1), run);
				rig.SetArm(left, hanging, Vector(side * 0.4, 0, -1), pointing, Vector(-side, 0, 0));
				continue;
			}

			float pole = side * POLE_OFFSET;
			if (pair)
				pole = -side * POLE_OFFSET;

			float handReach = reach;
			if (turning)
				handReach = reach * GetTurnReach(left, lateral, pair, pole);

			rig.DropShoulder(left, Math.Lerp(SHOULDER_DROP, SHOULDER_DROP_RUN, run) * load * handReach);
			vector grip = GetGripPoint(slot, pole);
			vector hand[4];
			GetHandleHold(rig, slot, left, rig.ToModel(grip.Multiply4(litter)), along, hand);
			vector fingers = hand[1] * -side;
			vector palm = hand[2] * side;
			rig.SetArm(left, vector.Lerp(hanging, hand[3], handReach), Vector(side * 0.35, 0, -1), vector.Lerp("0 -1 0.12", fingers, handReach), vector.Lerp(Vector(-side, 0, 0), palm, handReach));
			rig.SetHandPose(left, GetHandleHandPose(), handReach);
			OnHandleHeld(rig, slot, left, pole, handReach);
		}

		weapon.PoseOnBack(rig);
		rig.End();
	}

	//------------------------------------------------------------------------------------------------
	//! The head still looks where the player looks
	protected void PoseRunningLeader(notnull BCL_CharacterRig rig, notnull BCL_Gait gait)
	{
		vector head[4];
		rig.GetMatrix(BCL_EBone.HEAD, head);
		gait.PoseLegs(rig, 0.05);
		rig.SetRotation(BCL_EBone.HEAD, head[0], head[1], head[2]);
		rig.Soften(gait.GetRun());
	}

	//------------------------------------------------------------------------------------------------
	//! How far the opposite foot is ahead, -1 to 1
	protected float GetStep(notnull BCL_CharacterRig rig, bool left)
	{
		vector leftFoot = rig.GetPosition(BCL_EBone.L_FOOT);
		vector rightFoot = rig.GetPosition(BCL_EBone.R_FOOT);
		float ahead = Math.Clamp((rightFoot[2] - leftFoot[2]) / STEP_LENGTH, -1, 1);
		if (left)
			return ahead;

		return -ahead;
	}

	//------------------------------------------------------------------------------------------------
	//! Rifle at the side with the muzzle down, held at its balance point, the stock beside the forearm
	protected void PoseRifle(notnull BCL_CharacterRig rig, notnull BCL_HeldWeapon weapon, bool left, float swing, float held, float run = 0)
	{
		float side = 1;
		if (left)
			side = -1;

		// The elbow stays bent and the arm goes along with the steps
		vector grip = vector.Lerp(Vector(side * 0.33, 0.87 + 0.01 * swing, 0.09 + 0.07 * swing), Vector(side * 0.33, 0.87 + 0.02 * swing, 0.13 + 0.09 * swing), run);

		// Long ones are tilted more to stay off the ground
		float down = 0.62 - 0.06 * swing;
		if (weapon.GetLength() > 0.1)
			down = Math.Min(down, (grip[1] - 0.05 - MUZZLE_CLEARANCE) / weapon.GetLength());

		vector muzzle = Vector(side * (0.06 - 0.03 * swing), -down, Math.Sqrt(1 - down * down));
		vector top = Vector(side * 0.1, 1, 1);
		vector hand[4];
		weapon.GetHand(left, muzzle, top, hand);

		// From hanging down, past the shoulder strap, to the grip
		vector hanging = Vector(side * 0.29, 0.87, 0.02);
		vector fingers = vector.Lerp("0 -1 0.15", hand[1] * -side, held);
		vector palm = vector.Lerp(Vector(-side, 0, 0), hand[2] * side, held);
		rig.SetArm(left, vector.Lerp(hanging, grip, held), Vector(side * 0.45, 0, -1), fingers, palm);
		rig.SetHandPose(left, weapon.GetHandPose(), held);
		weapon.Pose(rig, left, muzzle, top);
	}

	//------------------------------------------------------------------------------------------------
	//! Follow the casualty from the ground onto the litter
	protected void UpdateLying(float timeSlice)
	{
		m_Lying = GetCasualty();
		if (IsHeadTilted())
			m_fHeadTilt = Math.Min(m_fHeadTilt + timeSlice / HEAD_TILT_TIME_S, 1);
		else
			m_fHeadTilt = Math.Max(m_fHeadTilt - timeSlice / HEAD_TILT_TIME_S, 0);

		if (!m_LiftedOffRig)
			return;

		// Until the body goes limp
		m_fLiftedOffTime += timeSlice;
		SCR_ChimeraCharacter liftedOff = SCR_ChimeraCharacter.Cast(m_LiftedOff);
		if (!liftedOff || m_fLiftedOffTime > LIFT_OFF_TIMEOUT_S)
		{
			FinishLiftOff();
			return;
		}

		CharacterAnimationComponent animation = liftedOff.GetCharacterController().GetAnimationComponent();
		if (!liftedOff.GetParent() && animation && (animation.IsRagdollActive() || BCL_Body.IsDead(liftedOff)))
		{
			FinishLiftOff();
			if (BCL_Body.IsDead(liftedOff))
				GetGame().GetCallqueue().CallLater(BCL_Body.Straighten, BODY_SETTLE_MS, false, liftedOff);

			return;
		}

		vector frame[4];
		GetLiftFrame(m_aLiftedOffFrom, m_aLiftedOffTo, m_fLiftedOffTime, frame);
		PoseCasualty(m_LiftedOffRig, frame, timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	protected void FinishLiftOff()
	{
		if (m_LiftedOff && m_LiftedOffRig)
			m_LiftedOffRig.Release();

		m_LiftedOff = null;
		m_LiftedOffRig = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Whoever is taken off is lifted to the side
	protected bool LiftsOff()
	{
		return !IsStowed();
	}

	//------------------------------------------------------------------------------------------------
	override void BCL_RemoveFollower(notnull BCL_FollowerCompartment follower)
	{
		SCR_ChimeraCharacter performer = follower.GetPerformer();
		bool lifted = LiftsOff();
		bool laidDown = m_Loading && m_Loading.IsUnloading() && !follower.IsBearer() && m_aBCL_Followers.Contains(follower);
		vector laid[4];
		if (laidDown)
		{
			m_Loading.GetBody(laid);
			follower.SetExit(laid[3]);
		}

		if (lifted && m_aBCL_Followers.Contains(follower) && !follower.IsBearer() && performer && performer.GetParent() == follower && !follower.CanLetGo())
		{
			// Keep the pose while they get lifted off
			FinishLiftOff();
			m_LiftedOff = performer;
			m_LiftedOffRig = m_mBCL_Rigs.Get(performer);
			m_mBCL_Rigs.Remove(performer);
			m_fLiftedOffTime = 0;
			GetOwner().GetWorldTransform(m_aLiftedOffFrom);
			vector forward = m_aLiftedOffFrom[2];
			forward[1] = 0;
			BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, forward, m_aLiftedOffTo);
			vector position = m_aLiftedOffFrom[3] + m_aLiftedOffTo[0] * BCL_FollowerCompartment.CASUALTY_EXIT_DISTANCE;
			position[1] = BCL_Ground.GetHeight(position, GetOwner()) - 0.1;
			m_aLiftedOffTo[3] = position;
			if (laidDown)
			{
				Math3D.MatrixCopy(laid, m_aLiftedOffFrom);
				Math3D.MatrixCopy(laid, m_aLiftedOffTo);
			}
		}

		bool lost = !Replication.IsClient() && performer && performer == m_pSuccessor && !m_bSuccessorLeaving && m_aBCL_Followers.Contains(follower);
		super.BCL_RemoveFollower(follower);
		if (lost)
			LoseSuccessor();
	}

	//------------------------------------------------------------------------------------------------
	//! Place and direction of a body on the ground, in terms of the pose on the litter
	//! \return false when they do not lie next to the litter
	protected bool GetLyingFrame(notnull IEntity casualty, out vector frame[4])
	{
		Animation animation = casualty.GetAnimation();
		vector hips[4], neck[4], world[4];
		animation.GetBoneMatrix(animation.GetBoneIndex("Hips"), hips);
		animation.GetBoneMatrix(animation.GetBoneIndex("Neck1"), neck);
		casualty.GetWorldTransform(world);
		vector hipsPos = hips[3];
		vector neckPos = neck[3];
		hipsPos = hipsPos.Multiply4(world);
		vector forward = (hipsPos - neckPos.Multiply4(world)).Normalized();
		if (Math.AbsFloat(forward[1]) > 0.7 || vector.Distance(hipsPos, GetOwner().GetOrigin()) > CASUALTY_MAX_DISTANCE)
			return false;

		forward[1] = 0;
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, forward, frame);
		frame[3] = hipsPos - vector.Up * LYING_HIPS_HEIGHT;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Between two places, raised on the way
	protected static void GetLiftFrame(vector from[4], vector to[4], float time, out vector frame[4])
	{
		float progress = Smooth(time / CASUALTY_LIFT_TIME_S);
		if (progress >= 1)
		{
			Math3D.MatrixCopy(to, frame);
			return;
		}

		// Turn the short way
		float yaw = Math.Atan2(from[2][0], from[2][2]);
		float turn = Math.Atan2(to[2][0], to[2][2]) - yaw;
		if (turn > Math.PI)
			turn -= Math.PI2;
		else if (turn < -Math.PI)
			turn += Math.PI2;

		yaw += turn * progress;
		vector up = vector.Lerp(from[1], to[1], progress);
		BCL_CharacterRig.MatrixFromUpAndForward(up, Vector(Math.Sin(yaw), 0, Math.Cos(yaw)), frame);
		frame[3] = vector.Lerp(from[3], to[3], progress) + vector.Up * (CASUALTY_LIFT_HEIGHT * Math.Min(vector.Distance(from[3], to[3]), 1) * Math.Sin(progress * Math.PI));
	}

	//------------------------------------------------------------------------------------------------
	protected static vector ToRig(notnull BCL_CharacterRig rig, vector frame[4], vector point)
	{
		return rig.ToModel(point.Multiply4(frame));
	}

	//------------------------------------------------------------------------------------------------
	protected static vector ToRigDir(notnull BCL_CharacterRig rig, vector frame[4], vector direction)
	{
		return rig.ToModelDir(direction.Multiply3(frame));
	}

	//------------------------------------------------------------------------------------------------
	//! On the back with the head at the rear end of the frame, hands on the belly
	//! \param[in] roll -1 on the left side, 0 on the back, 1 on the right side
	//! \param[in] limp 1 for the pose they had before they were loaded
	//! \param[in] hold 1 with the hands on the weapon on their chest
	protected void PoseCasualty(BCL_CharacterRig rig, vector frame[4], float timeSlice, float roll = 0, float limp = 0, float hold = 0, float twist = 0)
	{
		if (!rig)
			return;

		rig.SkipBlend();
		rig.Begin(timeSlice);
		rig.SetTorso(ToRig(rig, frame, "0 0.245 -0.02"), ToRigDir(rig, frame, "0 -0.04 -1"), ToRigDir(rig, frame, "0 1 -0.04"), ToRigDir(rig, frame, "0 0.03 -1"), ToRigDir(rig, frame, Vector(twist, 1, 0.03)));

		// The head is heavy: it falls to the side they are rolled to and rocks with the steps
		float rock;
		if (GetLeader())
			rock = BCL_GetGait(GetLeader()).GetSway() * Smooth(m_fLift);

		// Everything that is not strapped down gives a little with the steps of runners
		float bounce;
		if (GetLeader())
			bounce = BCL_GetGait(GetLeader()).GetBounce() * Smooth(m_fLift);

		float nod = roll * 0.3 + rock * (0.06 + 2 * Math.AbsFloat(bounce));
		vector crown = vector.Lerp(Vector(0.1 + nod * 0.4, 0.16 - 2 * bounce, -1), "0 -0.45 -1", Smooth(m_fHeadTilt));
		vector face = vector.Lerp(Vector(0.22 + nod + twist, 1, 0.16), "0 1 -0.45", Smooth(m_fHeadTilt));
		rig.SetHead(ToRigDir(rig, frame, crown), ToRigDir(rig, frame, face));
		for (int i; i < 2; i++)
		{
			bool left = i == 0;
			float side = 1;
			if (left)
				side = -1;

			vector hand = BCL_LitterLoading.GetWrist(side, hold);
			rig.SetArm(left, ToRig(rig, frame, hand + vector.Up * (0.3 * bounce)), ToRigDir(rig, frame, Vector(side, -0.35, 0.1)), ToRigDir(rig, frame, Vector(-side, -0.12, 0.25)), ToRigDir(rig, frame, "0 -1 0.1"));
			// On their side the lower leg lies on the ground and the upper one on the lower one
			float spread = Math.Lerp(0.11, 0.15, Math.Max(side * roll, 0)) - 0.13 * Math.Max(-side * roll, 0);
			rig.SetLeg(left, ToRig(rig, frame, Vector(side * spread, 0.21, 0.8)), ToRigDir(rig, frame, Vector(side * 0.35, 1, 0)), ToRigDir(rig, frame, Vector(side * (0.45 + 4 * bounce) + rock * 0.05, 1, 0.3)), ToRigDir(rig, frame, "0 0.3 -1"));
		}

		if (limp > 0)
			rig.BlendStoredPose(m_aLimpPose, limp);

		rig.End();
	}

	//------------------------------------------------------------------------------------------------
	//! Packs and canteens would stick through the bed, so they are not shown while their owner lies on the litter
	protected void UpdateBackpack()
	{
		SCR_ChimeraCharacter casualty = GetCasualty();
		if (casualty && (!casualty.GetParent() || casualty.GetParent().GetParent() != GetOwner()))
			casualty = null;

		// Also when somebody takes the pack from the casualty
		for (int i = m_aHiddenPacks.Count() - 1; i >= 0; i--)
		{
			IEntity pack = m_aHiddenPacks[i].GetRoot();
			if (pack && casualty && pack.GetParent() == casualty)
				continue;

			m_aHiddenPacks[i].Show();
			m_aHiddenPacks.Remove(i);
		}

		if (!casualty)
			return;

		IEntity backpack;
		EquipedLoadoutStorageComponent storage = EquipedLoadoutStorageComponent.Cast(casualty.FindComponent(EquipedLoadoutStorageComponent));
		if (storage)
			backpack = storage.GetClothFromArea(LoadoutBackpackArea);

		IEntity weapon = GetCasualtyWeapon();
		IEntity child = casualty.GetChildren();
		while (child)
		{
			if (child != weapon && (child == backpack || IsBehindBack(child)) && !IsPackHidden(child))
				m_aHiddenPacks.Insert(new BCL_Hidden(child));

			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsPackHidden(IEntity item)
	{
		foreach (BCL_Hidden pack : m_aHiddenPacks)
		{
			if (pack.GetRoot() == item)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Attached to a bone and behind it, such as a butt pack or canteens. Pouches at the front stay visible.
	protected static bool IsBehindBack(notnull IEntity item)
	{
		vector mat[4];
		item.GetLocalTransform(mat);
		vector position = mat[3];
		return position[2] < -PACK_BEHIND;
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (s_aLitters)
			s_aLitters.RemoveItem(this);

		SetVehicle(null);

		foreach (BCL_Hidden pack : m_aHiddenPacks)
		{
			pack.Show();
		}

		if (m_ChestWeapon)
			m_ChestWeapon.Release();

		m_Folding = null;
		FinishLiftOff();
		BCL_ReleaseAllRigs();
		super.OnDelete(owner);
	}
}
