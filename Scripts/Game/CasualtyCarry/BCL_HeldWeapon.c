//------------------------------------------------------------------------------------------------
//! Shows the slung rifle of a bearer in their free hand, held in front of the magazine with the muzzle down.
//! Some prefer to leave it on the back. Machine guns are too heavy to hold and always stay there.
//! The weapon stays in its inventory slot, only its place on the character changes.
//! Purely visual, runs on every machine that shows the character.
class BCL_HeldWeapon
{
	protected IEntity m_Character;
	protected BaseWeaponManagerComponent m_Manager;
	protected IEntity m_Weapon;
	protected TNodeId m_iPivot;
	protected vector m_aSlung[4];	//!< Transform on the back, relative to the pivot
	protected float m_fBlend;		//!< 0 on the back, 1 in the hand
	protected float m_fSearchDelay;
	protected int m_iSearches;
	protected BCL_EHandPose m_ePose = BCL_EHandPose.CARRY_RIFLE;
	protected float m_fLength;
	protected bool m_bHoldable;		//!< Rifles only
	protected bool m_bKeepsSlung;	//!< This soldier leaves it on the back this time
	protected int m_iPickup = -1;
	protected bool m_bInLap;		//!< It was drawn when they took hold, the game then keeps it in front of the stomach

	// Where the game slings rifles
	protected static const string BACK_BONE = "RightShoulderBlade";
	protected static const string LAP_BONE = "Stomach3";
	protected static const vector BACK_OFFSET = "0.05 -0.3 0.05";
	protected static const float BLEND_TIME_S = 0.5;
	protected static const float SEARCH_INTERVAL_S = 0.5;
	protected static const int SEARCH_TRIES = 8;	//!< It takes a moment to put a weapon on the back

	//------------------------------------------------------------------------------------------------
	void BCL_HeldWeapon(notnull IEntity character)
	{
		m_Character = character;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] hold false to put it back on the back
	//! \return 0 on the back to 1 in the hand
	float Update(bool hold, float timeSlice)
	{
		// Drawn, dropped or handed over in the meantime
		if (m_Weapon && !IsSlung(m_Weapon, m_iPivot))
		{
			Forget();
			Refresh();
		}

		if (!m_Weapon)
		{
			if (m_iSearches >= SEARCH_TRIES)
				return 0;

			m_fSearchDelay -= timeSlice;
			if (m_fSearchDelay > 0)
				return 0;

			m_fSearchDelay = SEARCH_INTERVAL_S;
			m_iSearches++;
			if (!FindWeapon())
				return 0;
		}

		// The game hides the weapons of everybody in a compartment, and shows them again when they leave it
		if (!(m_Weapon.GetFlags() & EntityFlags.VISIBLE))
			m_Manager.SetVisibleAllWeapons(true);

		if (hold && m_bHoldable && !m_bKeepsSlung)
		{
			if (m_fBlend <= 0 && !m_bInLap)
				m_Weapon.GetLocalTransform(m_aSlung);

			m_fBlend = Math.Min(m_fBlend + timeSlice / BLEND_TIME_S, 1);
		}
		else if (m_fBlend > 0)
		{
			m_fBlend = Math.Max(m_fBlend - timeSlice / BLEND_TIME_S, 0);
			if (m_fBlend <= 0)
				PutBack();
		}

		return GetBlend();
	}

	//------------------------------------------------------------------------------------------------
	//! Decides whether they hold it or leave it on the back
	//! \param[in] pickup number of the time the load is picked up, the same on all machines
	void SetPickup(int pickup)
	{
		if (pickup == m_iPickup)
			return;

		m_iPickup = pickup;
		m_bKeepsSlung = KeepsSlung(m_Character, pickup);
	}

	//------------------------------------------------------------------------------------------------
	//! A coin toss with the same result on all machines, without sending it
	static bool KeepsSlung(notnull IEntity character, int pickup)
	{
		string seed = pickup.ToString();
		RplComponent rpl = RplComponent.Cast(character.FindComponent(RplComponent));
		if (rpl)
			seed = Replication.FindItemId(rpl).AsString() + ":" + seed;

		return Mix(seed);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Mix(string seed)
	{
		// Soldiers and pickups have numbers next to each other. RandomGenerator gives nearly the same for those.
		int mixed = seed.Hash();
		for (int i; i < 3; i++)
		{
			mixed = (mixed ^ (mixed >> 15)) * 739982445;
		}

		return (mixed >> 16) & 1;
	}

	//------------------------------------------------------------------------------------------------
	//! Look for a weapon again
	void Refresh()
	{
		m_iSearches = 0;
		m_fSearchDelay = 0;
	}

	//------------------------------------------------------------------------------------------------
	float GetBlend()
	{
		return m_fBlend * m_fBlend * (3 - 2 * m_fBlend);
	}

	//------------------------------------------------------------------------------------------------
	BCL_EHandPose GetHandPose()
	{
		return m_ePose;
	}

	//------------------------------------------------------------------------------------------------
	//! From the origin of the weapon to the muzzle
	float GetLength()
	{
		return m_fLength;
	}

	//------------------------------------------------------------------------------------------------
	//! Orientation of the hand for a direction of the weapon, model space
	void GetHand(bool left, vector muzzle, vector top, out vector hand[4])
	{
		vector weapon[4], hold[4];
		GetOrientation(muzzle, top, weapon);
		BCL_HandPose.GetHold(m_ePose, left, hold);
		Math3D.MatrixMultiply4(weapon, hold, hand);
	}

	//------------------------------------------------------------------------------------------------
	//! Call once the arms have been posed
	void Pose(notnull BCL_CharacterRig rig, bool left, vector muzzle, vector top)
	{
		if (!m_Weapon || m_fBlend <= 0)
			return;

		int hand = BCL_EBone.R_HAND;
		if (left)
			hand = BCL_EBone.L_HAND;

		vector held[4], slung[4], hold[4];
		GetOrientation(muzzle, top, held);
		BCL_HandPose.GetHold(m_ePose, left, hold);
		vector wrist = hold[3];
		held[3] = rig.GetPosition(hand) - wrist.Multiply3(held);

		float blend = GetBlend();
		if (blend < 1)
		{
			GetSlungMatrix(rig, slung);
			BlendTransform(slung, held, blend, held);
		}

		Place(rig, held);
	}

	//------------------------------------------------------------------------------------------------
	//! Call once the arms have been posed, for somebody who needs both hands
	void PoseOnBack(notnull BCL_CharacterRig rig)
	{
		if (!m_Weapon || !m_bInLap || m_fBlend > 0)
			return;

		vector slung[4];
		GetSlungMatrix(rig, slung);
		Place(rig, slung);
	}

	//------------------------------------------------------------------------------------------------
	protected void GetPivotMatrix(notnull BCL_CharacterRig rig, out vector pivot[4])
	{
		int base = BCL_EBone.SPINE5;
		if (m_bInLap)
			base = BCL_EBone.SPINE3;

		rig.GetAttachedMatrix(base, m_iPivot, pivot);
	}

	//------------------------------------------------------------------------------------------------
	//! On the back, in model space
	protected void GetSlungMatrix(notnull BCL_CharacterRig rig, out vector slung[4])
	{
		vector pivot[4];
		if (!m_bInLap)
		{
			GetPivotMatrix(rig, pivot);
			Math3D.MatrixMultiply4(pivot, m_aSlung, slung);
			return;
		}

		vector offset[4];
		offset[0] = "1 0 0";
		offset[1] = "0 0 -1";
		offset[2] = "0 1 0";
		offset[3] = BACK_OFFSET;
		rig.GetAttachedMatrix(BCL_EBone.SPINE5, m_Character.GetAnimation().GetBoneIndex(BACK_BONE), pivot);
		Math3D.MatrixMultiply4(pivot, offset, slung);
	}

	//------------------------------------------------------------------------------------------------
	protected void Place(notnull BCL_CharacterRig rig, vector model[4])
	{
		vector pivot[4], local[4];
		GetPivotMatrix(rig, pivot);
		Math3D.MatrixInvMultiply4(pivot, model, local);
		m_Weapon.SetLocalTransform(local);
		m_Weapon.Update();
	}

	//------------------------------------------------------------------------------------------------
	//! Back to where the game keeps it
	void Release()
	{
		if (m_Weapon && (m_fBlend > 0 || m_bInLap) && IsSlung(m_Weapon, m_iPivot))
			PutBack();

		Forget();
	}

	//------------------------------------------------------------------------------------------------
	protected void PutBack()
	{
		m_Weapon.SetLocalTransform(m_aSlung);
		m_Weapon.Update();
	}

	//------------------------------------------------------------------------------------------------
	protected void Forget()
	{
		m_Weapon = null;
		m_fBlend = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsSlung(notnull IEntity weapon, TNodeId pivot)
	{
		return m_Character && weapon.GetParent() == m_Character && weapon.GetPivot() == pivot;
	}

	//------------------------------------------------------------------------------------------------
	//! The gun they had drawn, otherwise a slung rifle, otherwise a slung machine gun
	protected bool FindWeapon()
	{
		if (!m_Character)
			return false;

		m_Manager = BaseWeaponManagerComponent.Cast(m_Character.FindComponent(BaseWeaponManagerComponent));
		if (!m_Manager)
			return false;

		TNodeId handNode = m_Character.GetAnimation().GetBoneIndex("RightHandProp");
		array<IEntity> weapons = {};
		m_Manager.GetWeaponsList(weapons);
		TNodeId lapNode = m_Character.GetAnimation().GetBoneIndex(LAP_BONE);
		int best;
		foreach (IEntity weapon : weapons)
		{
			if (!weapon || weapon.GetParent() != m_Character || weapon.GetPivot() == handNode || !IsLongGun(weapon))
				continue;

			bool holdable = !IsMachineGun(weapon);
			int score = 1;
			if (weapon.GetPivot() == lapNode)
				score = 3;
			else if (holdable)
				score = 2;

			if (score <= best)
				continue;

			best = score;
			m_Weapon = weapon;
			m_bHoldable = holdable;
		}

		if (!m_Weapon)
			return false;

		m_iPivot = m_Weapon.GetPivot();
		m_bInLap = m_iPivot == lapNode;
		m_Weapon.GetLocalTransform(m_aSlung);
		m_ePose = BCL_HandPose.FindForCarry(m_Weapon);
		vector mins, maxs;
		m_Weapon.GetBounds(mins, maxs);
		m_fLength = maxs[2];
		return true;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsLongGun(notnull IEntity weapon)
	{
		BaseWeaponComponent component = BaseWeaponComponent.Cast(weapon.FindComponent(BaseWeaponComponent));
		if (!component)
			return false;

		EWeaponType type = component.GetWeaponType();
		return type == EWeaponType.WT_RIFLE || type == EWeaponType.WT_SNIPERRIFLE || type == EWeaponType.WT_MACHINEGUN;
	}

	//------------------------------------------------------------------------------------------------
	//! Some light machine guns are set up as rifles, so the name counts as well
	protected static bool IsMachineGun(notnull IEntity weapon)
	{
		BaseWeaponComponent component = BaseWeaponComponent.Cast(weapon.FindComponent(BaseWeaponComponent));
		if (component && component.GetWeaponType() == EWeaponType.WT_MACHINEGUN)
			return true;

		string name = BCL_HandPose.GetPrefabFileName(weapon);
		if (name.StartsWith("MG_"))
			return true;

		foreach (string part : {"LMG", "HMG", "GPMG", "RPK", "RPD", "PKM", "PKP", "M249", "M240", "MINIMI"})
		{
			if (name.Contains(part))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	static void GetOrientation(vector muzzle, vector top, out vector mat[4])
	{
		mat[2] = muzzle.Normalized();
		mat[1] = BCL_CharacterRig.Perpendicular(top, mat[2]);
		mat[0] = BCL_CharacterRig.Cross(mat[1], mat[2]);
		mat[3] = vector.Zero;
	}

	//------------------------------------------------------------------------------------------------
	static void BlendTransform(vector from[4], vector to[4], float weight, out vector result[4])
	{
		vector rotationFrom[3], rotationTo[3];
		for (int i; i < 3; i++)
		{
			rotationFrom[i] = from[i];
			rotationTo[i] = to[i];
		}

		float quatFrom[4], quatTo[4], quat[4];
		Math3D.MatrixToQuat(rotationFrom, quatFrom);
		Math3D.MatrixToQuat(rotationTo, quatTo);
		Math3D.QuatLerp(quat, quatFrom, quatTo, weight);
		Math3D.QuatToMatrix(quat, rotationTo);
		vector position = vector.Lerp(from[3], to[3], weight);
		for (int i; i < 3; i++)
		{
			result[i] = rotationTo[i];
		}

		result[3] = position;
	}
}
