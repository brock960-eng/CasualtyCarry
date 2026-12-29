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

	static const int BCL_SLOT_CASUALTY = 100;
	static const int BCL_SLOT_LOADER = 50;	//!< Puts the casualty on the litter
	static const float BCL_SPEED_SOLO = 0.5;	//!< 1.90 m/s, same as ACE
	static const float BCL_SPEED_DRAG = 0.591;	//!< +18 %, one person who drags a litter
	static const float BCL_SPEED_BUDDY = 0.641;	//!< +28 %, two people without a litter
	static const float BCL_SPEED_TWO = 0.675;	//!< +35 %, two people with a litter
	static const float BCL_SPEED_FOUR = 0.75;	//!< +50 %
	protected static const float BCL_TURN_SMOOTHING = 6;
	protected static const float BCL_MIN_TRAIL_DOT = 0.8;

	//------------------------------------------------------------------------------------------------
	void BCL_AddFollower(notnull BCL_FollowerCompartment follower)
	{
		if (m_aBCL_Followers.Contains(follower))
			return;

		m_aBCL_Followers.Insert(follower);
		BCL_OnFollowersChanged();
	}

	//------------------------------------------------------------------------------------------------
	void BCL_RemoveFollower(notnull BCL_FollowerCompartment follower)
	{
		if (!m_aBCL_Followers.Contains(follower))
			return;

		m_aBCL_Followers.RemoveItem(follower);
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

		m_vBCL_Heading = vector.Lerp(m_vBCL_Heading, forward, Math.Clamp(timeSlice * BCL_TURN_SMOOTHING, 0, 1));
		m_vBCL_Heading.Normalize();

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
	//! Null on dedicated servers, nobody can see poses there
	protected BCL_CharacterRig BCL_GetRig(IEntity character)
	{
		if (!character || System.IsConsoleApp())
			return null;

		BCL_CharacterRig rig = m_mBCL_Rigs.Get(character);
		if (!rig)
		{
			rig = new BCL_CharacterRig(character);
			m_mBCL_Rigs.Set(character, rig);
		}

		return rig;
	}

	//------------------------------------------------------------------------------------------------
	protected BCL_Gait BCL_GetGait(notnull IEntity character)
	{
		BCL_Gait gait = m_mBCL_Gaits.Get(character);
		if (!gait)
		{
			gait = new BCL_Gait();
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
