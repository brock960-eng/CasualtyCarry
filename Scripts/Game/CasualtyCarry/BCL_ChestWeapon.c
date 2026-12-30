//------------------------------------------------------------------------------------------------
//! The weapon of a casualty, laid on their chest while they are on the litter.
//! It stays in its inventory slot, only its place on the character changes.
//! Purely visual, runs on every machine that shows the casualty.
class BCL_ChestWeapon
{
	protected IEntity m_Character;
	protected IEntity m_Weapon;
	protected BaseWeaponManagerComponent m_Manager;
	protected TNodeId m_iPivot;
	protected BCL_EBone m_iBase;
	protected vector m_aSlung[4];	//!< Where the game keeps it, relative to the pivot
	protected ref array<ref BCL_Hidden> m_aHidden = {};

	// Relative to the frame of the pose, muzzle towards the feet
	protected static const float HEIGHT = 0.445;
	protected static const float GRIP_ALONG = -0.2;
	protected static const float DROP = 0.07;

	//------------------------------------------------------------------------------------------------
	void BCL_ChestWeapon(notnull IEntity character, notnull IEntity weapon)
	{
		m_Character = character;
		m_Weapon = weapon;
		m_Manager = BaseWeaponManagerComponent.Cast(character.FindComponent(BaseWeaponManagerComponent));
		weapon.GetLocalTransform(m_aSlung);
		m_iPivot = weapon.GetPivot();
		Animation animation = character.GetAnimation();
		m_iBase = BCL_EBone.SPINE5;
		if (m_iPivot == animation.GetBoneIndex("RightHandProp"))
			m_iBase = BCL_EBone.R_HAND;
		else if (m_iPivot == animation.GetBoneIndex("Stomach3"))
			m_iBase = BCL_EBone.SPINE3;
	}

	//------------------------------------------------------------------------------------------------
	//! False once it was taken, dropped or moved to another slot
	bool IsValid(IEntity character, IEntity weapon)
	{
		return m_Character && m_Weapon && m_Character == character && m_Weapon == weapon && weapon.GetParent() == character && weapon.GetPivot() == m_iPivot;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] side the sights point to, seen along the litter
	static void GetPlace(vector body[4], float side, out vector mat[4])
	{
		// Follows the body down from the chest to the belly
		vector local[4];
		BCL_CharacterRig.MatrixFromUpAndForward(Vector(side, 0, 0), Vector(0, -DROP, 1), local);
		local[3] = Vector(-side * 0.03, HEIGHT, GRIP_ALONG);
		Math3D.MatrixMultiply4(body, local, mat);
	}

	//------------------------------------------------------------------------------------------------
	//! Where it would be without us, in world space
	void GetSlung(notnull BCL_CharacterRig rig, out vector mat[4])
	{
		vector pivot[4], model[4], character[4];
		rig.GetAttachedMatrix(m_iBase, m_iPivot, pivot);
		Math3D.MatrixMultiply4(pivot, m_aSlung, model);
		m_Character.GetWorldTransform(character);
		Math3D.MatrixMultiply4(character, model, mat);
	}

	//------------------------------------------------------------------------------------------------
	//! Call once the casualty has been posed
	void Place(notnull BCL_CharacterRig rig, vector world[4])
	{
		Show();
		vector character[4], model[4], pivot[4], local[4];
		m_Character.GetWorldTransform(character);
		Math3D.MatrixInvMultiply4(character, world, model);
		rig.GetAttachedMatrix(m_iBase, m_iPivot, pivot);
		Math3D.MatrixInvMultiply4(pivot, model, local);
		m_Weapon.SetLocalTransform(local);
		m_Weapon.Update();
	}

	//------------------------------------------------------------------------------------------------
	//! The game hides all weapons of somebody in a compartment. The others would stick through the bed.
	protected void Show()
	{
		if (!m_Manager || (m_Weapon.GetFlags() & EntityFlags.VISIBLE))
			return;

		ShowHidden();
		m_Manager.SetVisibleAllWeapons(true);
		array<IEntity> weapons = {};
		m_Manager.GetWeaponsList(weapons);
		foreach (IEntity weapon : weapons)
		{
			if (!weapon || weapon == m_Weapon)
				continue;

			m_aHidden.Insert(new BCL_Hidden(weapon));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ShowHidden()
	{
		foreach (BCL_Hidden hidden : m_aHidden)
		{
			hidden.Show();
		}

		m_aHidden.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! Back to where the game keeps it
	void Release()
	{
		ShowHidden();

		// The game keeps them hidden for as long as somebody is seated
		if (m_Manager && m_Character && ACE_AnimationHelperCompartment.Cast(m_Character.GetParent()))
			m_Manager.SetVisibleAllWeapons(false);

		if (!m_Character || !m_Weapon || m_Weapon.GetParent() != m_Character || m_Weapon.GetPivot() != m_iPivot)
			return;

		m_Weapon.SetLocalTransform(m_aSlung);
		m_Weapon.Update();
	}
}

//------------------------------------------------------------------------------------------------
//! Remembers the weapon somebody let go of when they were knocked out
modded class EquipedWeaponStorageComponent
{
	protected IEntity m_BCL_LastWeapon;
	protected int m_iBCL_LastSlot = -1;

	protected static const float BCL_WEAPON_DISTANCE = 6;

	//------------------------------------------------------------------------------------------------
	override protected void OnRemovedFromSlot(IEntity item, int slotID)
	{
		super.OnRemovedFromSlot(item, slotID);
		BCL_BodyBag.ShowItem(GetOwner(), item);
		BCL_Equipment.Notify(GetOwner());
		if (!item || BCL_FoldedLitterComponent.Get(item) || !item.FindComponent(BaseWeaponComponent))
			return;

		m_BCL_LastWeapon = item;
		m_iBCL_LastSlot = slotID;
	}

	//------------------------------------------------------------------------------------------------
	//! The weapon they lost, as long as it still lies next to them
	IEntity BCL_GetDroppedWeapon(vector position)
	{
		if (!m_BCL_LastWeapon || m_BCL_LastWeapon.GetParent() || m_BCL_LastWeapon.IsDeleted())
			return null;

		// Somebody may have stowed it in a bag
		InventoryItemComponent item = InventoryItemComponent.Cast(m_BCL_LastWeapon.FindComponent(InventoryItemComponent));
		if (!item || item.GetParentSlot())
			return null;

		if (vector.Distance(m_BCL_LastWeapon.GetOrigin(), position) > BCL_WEAPON_DISTANCE)
			return null;

		return m_BCL_LastWeapon;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: give it back
	bool BCL_ReturnWeapon(notnull IEntity weapon)
	{
		InventoryStorageManagerComponent manager = InventoryStorageManagerComponent.Cast(GetOwner().FindComponent(InventoryStorageManagerComponent));
		if (!manager)
			return false;

		if (m_iBCL_LastSlot >= 0 && !Get(m_iBCL_LastSlot) && manager.TryInsertItemInStorage(weapon, this, m_iBCL_LastSlot))
			return true;

		return manager.TryInsertItemInStorage(weapon, this);
	}

	//------------------------------------------------------------------------------------------------
	//! A rifle or machine gun they still have
	IEntity BCL_GetLongGun()
	{
		for (int i = 0, count = GetSlotsCount(); i < count; i++)
		{
			IEntity weapon = Get(i);
			if (weapon && BCL_HeldWeapon.IsLongGun(weapon))
				return weapon;
		}

		return null;
	}
}
