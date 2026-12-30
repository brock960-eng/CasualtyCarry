//------------------------------------------------------------------------------------------------
//! Lets more than one person carry the same thing.
//! The person who picked it up leads and steers, everyone else is seated in a BCL_FollowerCompartment
//! and gets walked along. Runs on every machine.
modded class ACE_CarriableEntityComponent
{
	protected ref array<BCL_FollowerCompartment> m_aBCL_Followers = {};
	protected ref map<IEntity, ref BCL_CharacterRig> m_mBCL_Rigs = new map<IEntity, ref BCL_CharacterRig>();
	protected ref map<IEntity, ref BCL_Gait> m_mBCL_Gaits = new map<IEntity, ref BCL_Gait>();
	protected ref map<IEntity, ref BCL_HeldWeapon> m_mBCL_Weapons = new map<IEntity, ref BCL_HeldWeapon>();
	protected vector m_vBCL_Heading;	//!< Heading of the carry, trails behind the leader when turning
	protected bool m_bBCL_HasHeading;
	protected bool m_bBCL_Seen = true;	//!< The local player can see poses
	protected float m_fBCL_Waited;		//!< Since the last update
	protected float m_fBCL_Still;		//!< Since the leader last moved
	protected bool m_bBCL_Listening;
	protected vector m_vBCL_LastPosition;	//!< Of the leader when they last moved
	protected vector m_vBCL_LastForward;
	protected bool m_bBCL_OwnerHandlers;	//!< Input of the local player is limited by this carry
	protected ref BCL_CarryMovement m_BCL_Movement;	//!< Of the local player, while they lead somebody

	static const int BCL_SLOT_CASUALTY = 100;
	static const int BCL_SLOT_LOADER = 50;	//!< Puts the casualty on the litter
	static const float BCL_SPEED_SOLO = 0.5;	//!< 1.90 m/s, same as ACE
	static const float BCL_SPEED_DRAG = 0.591;	//!< +18 %, one person who drags a litter
	static const float BCL_SPEED_BUDDY = 0.641;	//!< +28 %, two people without a litter
	static const float BCL_SPEED_TWO = 0.675;	//!< +35 %, two people with a litter
	static const float BCL_SPEED_FOUR = 0.85;	//!< +70 %, four people with a litter who walk forward
	static const float BCL_SPEED_FOUR_ASIDE = 0.75;	//!< To the side and back
	protected static const float BCL_TURN_RATE = 45;		//!< Degrees per second with a litter
	protected static const float BCL_TURN_RATE_DRAG = 55;
	protected static const float BCL_TURN_RATE_BUDDY = 70;
	protected static const float BCL_TURN_SMOOTHING = 6;
	protected static const float BCL_MIN_TRAIL_DOT = 0.7;
	protected static const float BCL_UNSEEN_STEP = 0.1;		//!< Metres the leader walks before others are moved along again
	protected static const float BCL_SEEN_STEP = 0.004;
	protected static const float BCL_REST_S = 1.2;			//!< For steps and turns to come to an end

	//------------------------------------------------------------------------------------------------
	//! Something has happened, look at it again. Litters rest in between.
	void BCL_Wake();

	//------------------------------------------------------------------------------------------------
	//! Clothes or weapons of somebody have changed
	protected void BCL_OnEquipmentChanged(IEntity character)
	{
		BCL_HeldWeapon weapon = m_mBCL_Weapons.Get(character);
		if (weapon)
			weapon.Refresh();
	}

	//------------------------------------------------------------------------------------------------
	//! Far away, out of sight and on dedicated servers it is enough to follow the leader now and then
	//! \param[inout] timeSlice time since the last update
	//! \param[in] steady nothing moves but the leader
	//! \param[in] closely every frame, for the last look before resting
	protected bool BCL_ShouldUpdate(inout float timeSlice, bool steady, bool closely = false)
	{
		m_fBCL_Waited += timeSlice;
		bool wasSeen = m_bBCL_Seen;
		float interval = BCL_View.GetInterval(GetOwner().GetOrigin(), m_bBCL_Seen);
		if (closely && !System.IsConsoleApp())
		{
			m_bBCL_Seen = true;
			interval = 0;
		}

		if (m_fBCL_Waited < interval)
			return false;

		timeSlice = m_fBCL_Waited;
		m_fBCL_Waited = 0;
		m_fBCL_Still += timeSlice;

		// Poses may be missing or old
		if (m_bBCL_Seen && !wasSeen)
			m_fBCL_Still = 0;

		if (!m_pCarrier)
			return true;

		float step = BCL_UNSEEN_STEP;
		if (m_bBCL_Seen)
			step = BCL_SEEN_STEP;

		vector leader[4];
		m_pCarrier.GetWorldTransform(leader);
		if (vector.DistanceSq(leader[3], m_vBCL_LastPosition) > step * step || vector.DistanceSq(leader[2], m_vBCL_LastForward) > step * step)
		{
			m_vBCL_LastPosition = leader[3];
			m_vBCL_LastForward = leader[2];
			m_fBCL_Still = 0;
		}

		return m_bBCL_Seen || !BCL_IsStill(steady);
	}

	//------------------------------------------------------------------------------------------------
	//! The leader stands and everybody else has come to rest
	protected bool BCL_IsStill(bool steady)
	{
		return steady && m_fBCL_Still > BCL_REST_S;
	}

	//------------------------------------------------------------------------------------------------
	//! Only while somebody takes part whose weapons or clothes matter
	protected void BCL_UpdateListening()
	{
		bool listen = !System.IsConsoleApp() && (m_pCarrier || !m_aBCL_Followers.IsEmpty());
		if (listen == m_bBCL_Listening)
			return;

		m_bBCL_Listening = listen;
		if (listen)
			BCL_Equipment.GetOnChanged().Insert(BCL_OnEquipmentChanged);
		else
			BCL_Equipment.GetOnChanged().Remove(BCL_OnEquipmentChanged);
	}

	//------------------------------------------------------------------------------------------------
	//! Space taken by everything behind the leader
	//! \param[out] frame seen from the leader
	//! \return false when nobody has to be looked after
	protected bool BCL_GetSpace(out vector frame[4], out vector mins, out vector maxs)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Degrees per second
	protected float BCL_GetTurnRate()
	{
		return BCL_TURN_RATE_BUDDY;
	}

	//------------------------------------------------------------------------------------------------
	//! Only on the machine of the player who leads
	override protected void EOnFrame(IEntity owner, float timeSlice)
	{
		super.EOnFrame(owner, timeSlice);

		vector frame[4], mins, maxs;
		if (!m_pCarrier || !BCL_GetSpace(frame, mins, maxs))
		{
			m_BCL_Movement = null;
			return;
		}

		if (!m_BCL_Movement || m_BCL_Movement.GetLeader() != m_pCarrier)
			m_BCL_Movement = new BCL_CarryMovement(m_pCarrier);

		m_BCL_Movement.Update(frame, mins, maxs, BCL_GetTurnRate(), timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	override protected void AttachHandlersOwner()
	{
		super.AttachHandlersOwner();
		m_bBCL_OwnerHandlers = true;
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (controller)
			controller.m_OnControlledEntityChanged.Insert(BCL_OnControlledEntityChanged);
	}

	//------------------------------------------------------------------------------------------------
	override protected void DetachHandlersOwner()
	{
		super.DetachHandlersOwner();
		m_bBCL_OwnerHandlers = false;
		m_BCL_Movement = null;
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (controller)
			controller.m_OnControlledEntityChanged.Remove(BCL_OnControlledEntityChanged);
	}

	//------------------------------------------------------------------------------------------------
	//! ACE leaves the input of a player limited when the carrier stopped being theirs before they let go,
	//! such as after death and respawn
	override protected void OnCarrierChanged()
	{
		super.OnCarrierChanged();
		if (m_bBCL_OwnerHandlers && (!m_pCarrier || !m_pCarrier.GetRplComponent() || !m_pCarrier.GetRplComponent().IsOwner()))
			DetachHandlersOwner();

		BCL_UpdateListening();
	}

	//------------------------------------------------------------------------------------------------
	//! The player who leads became a spectator or was given another character
	protected void BCL_OnControlledEntityChanged(IEntity from, IEntity to)
	{
		if (!m_bBCL_OwnerHandlers || to == m_pCarrier)
			return;

		DetachHandlersOwner();
		RplComponent rpl = RplComponent.Cast(GetOwner().FindComponent(RplComponent));
		if (rpl && rpl.IsOwner())
			Rpc(Release);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnDelete(IEntity owner)
	{
		if (m_bBCL_OwnerHandlers && GetGame() && GetGame().GetInputManager())
			DetachHandlersOwner();

		if (m_bBCL_Listening)
			BCL_Equipment.GetOnChanged().Remove(BCL_OnEquipmentChanged);

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	void BCL_AddFollower(notnull BCL_FollowerCompartment follower)
	{
		if (m_aBCL_Followers.Contains(follower))
			return;

		m_aBCL_Followers.Insert(follower);
		BCL_UpdateListening();
		BCL_Wake();
		BCL_OnFollowersChanged();
	}

	//------------------------------------------------------------------------------------------------
	void BCL_RemoveFollower(notnull BCL_FollowerCompartment follower)
	{
		if (!m_aBCL_Followers.Contains(follower))
			return;

		m_aBCL_Followers.RemoveItem(follower);
		BCL_UpdateListening();
		BCL_Wake();
		if (!BCL_KeepsPose(follower.GetPerformer()))
			BCL_ReleaseRig(follower.GetPerformer());

		BCL_OnFollowersChanged();
	}

	//------------------------------------------------------------------------------------------------
	//! Leaves their seat, but stays at the handles
	protected bool BCL_KeepsPose(IEntity character)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	BCL_FollowerCompartment BCL_GetFollower(int slot)
	{
		foreach (BCL_FollowerCompartment follower : m_aBCL_Followers)
		{
			if (follower && follower.GetSlot() == slot)
				return follower;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Everyone with their hands on it, including the leader
	int BCL_GetBearerCount()
	{
		int count;
		if (m_pCarrier)
			count++;

		foreach (BCL_FollowerCompartment follower : m_aBCL_Followers)
		{
			if (follower && follower.IsBearer())
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected void BCL_OnFollowersChanged();

	//------------------------------------------------------------------------------------------------
	//! Authority: everyone except the casualty lets go
	protected void BCL_DismissBearers()
	{
		if (Replication.IsClient())
			return;

		for (int i = m_aBCL_Followers.Count() - 1; i >= 0; i--)
		{
			BCL_FollowerCompartment follower = m_aBCL_Followers[i];
			if (follower && follower.IsBearer())
				follower.Leave();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Heading and position of the carry
	protected void BCL_GetCarryFrame(float timeSlice, out vector frame[4])
	{
		vector leader[4];
		m_pCarrier.GetWorldTransform(leader);
		vector forward = leader[2];
		forward[1] = 0;
		forward.Normalize();
		if (!m_bBCL_HasHeading)
		{
			m_vBCL_Heading = forward;
			m_bBCL_HasHeading = true;
		}

		// The body of the leader turns in quick steps, the load does not
		vector heading = vector.Lerp(m_vBCL_Heading, forward, Math.Clamp(timeSlice * BCL_TURN_SMOOTHING, 0, 1)).Normalized();
		float turned = vector.Distance(heading, m_vBCL_Heading);
		float limit = BCL_GetTurnRate() * Math.DEG2RAD * timeSlice;
		if (turned > limit)
			heading = vector.Lerp(m_vBCL_Heading, heading, limit / turned).Normalized();

		m_vBCL_Heading = heading;

		// Do not trail too far behind on quick turns
		float excess = BCL_MIN_TRAIL_DOT - vector.Dot(m_vBCL_Heading, forward);
		if (excess > 0)
			m_vBCL_Heading = vector.Lerp(m_vBCL_Heading, forward, Math.Clamp(excess * 2, 0, 1)).Normalized();

		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, m_vBCL_Heading, frame);
		frame[3] = leader[3];
	}

	//------------------------------------------------------------------------------------------------
	//! Attach to a parent at a world transform
	protected void BCL_PlaceOn(notnull IEntity parent, notnull IEntity entity, vector worldTransform[4])
	{
		if (entity.GetParent() != parent)
		{
			if (entity.GetParent())
				entity.GetParent().RemoveChild(entity, true);

			parent.AddChild(entity, -1);
		}

		vector origin[4], local[4];
		parent.GetWorldTransform(origin);
		Math3D.MatrixInvMultiply4(origin, worldTransform, local);
		entity.SetLocalTransform(local);
	}

	//------------------------------------------------------------------------------------------------
	//! Null on dedicated servers and out of sight, nobody can see poses there
	protected BCL_CharacterRig BCL_GetRig(IEntity character)
	{
		if (!character || !m_bBCL_Seen || System.IsConsoleApp())
			return null;

		return BCL_MakeRig(character);
	}

	//------------------------------------------------------------------------------------------------
	//! Bullets are checked on the server, so it has to know how people lie even though nobody looks there.
	//! A pose stays until it is released, it is only made again while something changes.
	//! \param[in] steady nothing moves but the leader
	protected BCL_CharacterRig BCL_GetCasualtyRig(IEntity character, bool steady)
	{
		BCL_CharacterRig rig = BCL_GetRig(character);
		if (rig || !character || steady || Replication.IsClient() || BCL_Body.IsDead(character))
			return rig;

		return BCL_MakeRig(character);
	}

	//------------------------------------------------------------------------------------------------
	protected BCL_CharacterRig BCL_MakeRig(notnull IEntity character)
	{
		BCL_CharacterRig rig = m_mBCL_Rigs.Get(character);
		if (!rig)
		{
			rig = new BCL_CharacterRig(character);
			m_mBCL_Rigs.Set(character, rig);
		}

		return rig;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] phase of the first step
	protected BCL_Gait BCL_GetGait(notnull IEntity character, float phase = 0)
	{
		BCL_Gait gait = m_mBCL_Gaits.Get(character);
		if (!gait)
		{
			gait = new BCL_Gait(phase);
			m_mBCL_Gaits.Set(character, gait);
		}

		return gait;
	}

	//------------------------------------------------------------------------------------------------
	protected BCL_HeldWeapon BCL_GetHeldWeapon(notnull IEntity character)
	{
		BCL_HeldWeapon weapon = m_mBCL_Weapons.Get(character);
		if (!weapon)
		{
			weapon = new BCL_HeldWeapon(character);
			m_mBCL_Weapons.Set(character, weapon);
		}

		return weapon;
	}

	//------------------------------------------------------------------------------------------------
	protected void BCL_ReleaseRig(IEntity character)
	{
		if (!character)
			return;

		BCL_CharacterRig rig = m_mBCL_Rigs.Get(character);
		if (rig)
			rig.Release();

		BCL_HeldWeapon weapon = m_mBCL_Weapons.Get(character);
		if (weapon)
			weapon.Release();

		m_mBCL_Weapons.Remove(character);
		m_mBCL_Rigs.Remove(character);
		m_mBCL_Gaits.Remove(character);
	}

	//------------------------------------------------------------------------------------------------
	protected void BCL_ReleaseAllRigs()
	{
		foreach (IEntity character, BCL_CharacterRig rig : m_mBCL_Rigs)
		{
			if (character)
				rig.Release();
		}

		foreach (IEntity owner, BCL_HeldWeapon weapon : m_mBCL_Weapons)
		{
			if (owner)
				weapon.Release();
		}

		m_mBCL_Weapons.Clear();
		m_mBCL_Rigs.Clear();
		m_mBCL_Gaits.Clear();
	}
}
