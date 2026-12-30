[ComponentEditorProps(category: "GameScripted/CasualtyCarry", description: "Folded litter that is carried on the back in a weapon slot")]
class BCL_FoldedLitterComponentClass : ScriptComponentClass
{
	[Attribute("{6BC1A77E0D2F2003}Prefabs/Props/Military/BCL_Litter.et", UIWidgets.ResourceNamePicker, desc: "Unfolded litter", params: "et")]
	ResourceName m_sLitterPrefab;
}

//------------------------------------------------------------------------------------------------
//! The folded litter fits the weapon slots on the back because it has a weapon component without any muzzle.
//! This places the bundle properly there. Once drawn it is held in both hands, see BCL_LitterPlacingComponent.
class BCL_FoldedLitterComponent : ScriptComponent
{
	// Size of the bundle. It is centered on its origin except that it lies on it.
	protected static const float THICKNESS = 0.224;

	// Upright on the back, beside a slung rifle
	protected static const float BACK_SIDE = 0.075;
	protected static const float BACK_HEIGHT = 1.32;
	protected static const float BACK_DEPTH = 0.135;

	// Across under the backpack
	protected static const float PACK_MIN_DEPTH = 0.3;	//!< Flatter ones, such as shoulder bags, are not in the way
	protected static const float PACK_OVERLAP = 0.045;
	protected static const float PACK_INSET = 0.17;		//!< From the outside of the backpack to the middle of the bundle
	protected static const float CLEAR_OF_BELT = 0.34;	//!< Behind the pouches of the belt

	protected static const float SET_DOWN_DISTANCE = 1;
	protected static const string HAND_BONE = "RightHandProp";
	protected static const string SPINE_BONE = "Spine5";	//!< Carries the backpack
	protected static const string LEFT_BONE = "LeftShoulderBlade";
	protected static const string RIGHT_BONE = "RightShoulderBlade";

	protected ChimeraCharacter m_Character;
	protected bool m_bLeft;		//!< Shoulder it hangs on
	protected BaseWeaponManagerComponent m_WeaponManager;
	protected SCR_CharacterInventoryStorageComponent m_Clothes;

	//------------------------------------------------------------------------------------------------
	static BCL_FoldedLitterComponent Get(IEntity entity)
	{
		if (!entity)
			return null;

		return BCL_FoldedLitterComponent.Cast(entity.FindComponent(BCL_FoldedLitterComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! Where the spine is while the character stands upright, relative to the character
	protected static void GetRestingSpine(out vector mat[4])
	{
		mat[0] = "1 0 0";
		mat[1] = "0 0.99509 -0.09896";
		mat[2] = "0 0.09896 0.99509";
		mat[3] = "0 1.19155 -0.02528";
	}

	//------------------------------------------------------------------------------------------------
	//! Place of the bundle relative to an upright character
	protected static void GetPlace(IEntity backpack, bool left, out vector mat[4])
	{
		vector mins, maxs;
		if (backpack)
			backpack.GetBounds(mins, maxs);

		if (-mins[2] > PACK_MIN_DEPTH)
		{
			mat[0] = "0 0 -1";
			mat[1] = "0 1 0";
			mat[2] = "1 0 0";
			mat[3] = Vector((mins[0] + maxs[0]) * 0.5, mins[1] - THICKNESS + PACK_OVERLAP, Math.Min(mins[2] + PACK_INSET, -CLEAR_OF_BELT));
			return;
		}

		mat[0] = "1 0 0";
		mat[1] = "0 0 -1";
		mat[2] = "0 1 0";
		mat[3] = Vector(BACK_SIDE, BACK_HEIGHT, -BACK_DEPTH);
		if (left)
			mat[3][0] = -BACK_SIDE;
	}

	//------------------------------------------------------------------------------------------------
	void OnSlung(notnull IEntity character)
	{
		OnUnslung();
		ChimeraCharacter soldier = ChimeraCharacter.Cast(character);
		if (!soldier)
			return;

		m_Character = soldier;
		m_Clothes = SCR_CharacterInventoryStorageComponent.Cast(soldier.FindComponent(SCR_CharacterInventoryStorageComponent));
		m_WeaponManager = soldier.GetWeaponManager();
		if (m_WeaponManager)
			m_WeaponManager.m_OnWeaponChangeCompleteInvoker.Insert(OnWeaponChanged);

		if (System.IsConsoleApp())
			return;

		BCL_Equipment.GetOnChanged().Insert(OnEquipmentChanged);
		PlaceSoon();
	}

	//------------------------------------------------------------------------------------------------
	void OnUnslung()
	{
		if (m_WeaponManager)
			m_WeaponManager.m_OnWeaponChangeCompleteInvoker.Remove(OnWeaponChanged);

		if (m_Character)
			BCL_Equipment.GetOnChanged().Remove(OnEquipmentChanged);

		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Place);

		m_WeaponManager = null;
		m_Clothes = null;
		m_Character = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnEquipmentChanged(IEntity character)
	{
		if (character == m_Character)
			PlaceSoon();
	}

	//------------------------------------------------------------------------------------------------
	//! The game puts it where a weapon would hang, after each change of weapons or backpacks.
	//! We follow once it is done with that.
	protected void PlaceSoon()
	{
		ScriptCallQueue queue = GetGame().GetCallqueue();
		queue.Remove(Place);
		queue.CallLater(Place, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! It hangs on a shoulder blade, but has to move with the spine like the backpack
	protected void Place()
	{
		IEntity owner = GetOwner();
		if (!m_Character || !m_Clothes || owner.GetParent() != m_Character)
			return;

		Animation animation = m_Character.GetAnimation();
		if (owner.GetPivot() == animation.GetBoneIndex(HAND_BONE))
		{
			// Across both hands
			vector inHands[4];
			Math3D.AnglesToMatrix("90 0 0", inHands);
			inHands[3] = "0 -0.112 0";
			owner.SetLocalTransform(inHands);
			owner.Update();
			return;
		}

		TNodeId spine = animation.GetBoneIndex(SPINE_BONE);
		if (owner.GetPivot() != spine)
		{
			m_bLeft = owner.GetPivot() == animation.GetBoneIndex(LEFT_BONE);
			if (!m_bLeft && owner.GetPivot() != animation.GetBoneIndex(RIGHT_BONE))
				return;

			m_Character.RemoveChild(owner, true);
			m_Character.AddChild(owner, spine);
		}

		vector place[4], resting[4], onSpine[4];
		GetPlace(m_Clothes.GetClothFromArea(LoadoutBackpackArea), m_bLeft, place);
		GetRestingSpine(resting);
		Math3D.MatrixInvMultiply4(resting, place, onSpine);
		owner.SetLocalTransform(onSpine);
		owner.Update();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnWeaponChanged(BaseWeaponComponent weapon)
	{
		if (!System.IsConsoleApp())
			PlaceSoon();
	}

	//------------------------------------------------------------------------------------------------
	//! In the hands rather than on the back
	bool IsHeldBy(notnull ChimeraCharacter character)
	{
		if (!character.GetWeaponManager())
			return false;

		WeaponSlotComponent slot = character.GetWeaponManager().GetCurrentSlot();
		return slot && slot.GetWeaponEntity() == GetOwner();
	}

	//------------------------------------------------------------------------------------------------
	//! Out of the hands it is set down across the near end of where the litter will stand
	protected void GetSetDown(vector place[4], out vector bundle[4])
	{
		bundle[0] = place[2];
		bundle[1] = vector.Up;
		bundle[2] = -place[0];
		vector position = place[3] - place[2] * SET_DOWN_DISTANCE;
		position[1] = BCL_Ground.GetHeight(position, GetOwner());
		bundle[3] = position;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: replace the bundle with an open litter
	void Unfold(vector position, float yaw)
	{
		IEntity item = GetOwner();
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, Vector(yaw, 0, 0).AnglesToVector(), params.Transform);
		params.Transform[3] = position;
		BCL_FoldedLitterComponentClass data = BCL_FoldedLitterComponentClass.Cast(GetComponentData(item));
		BCL_LitterComponent litter = BCL_LitterComponent.Get(GetGame().SpawnEntityPrefab(Resource.Load(data.m_sLitterPrefab), item.GetWorld(), params));
		if (!litter)
			return;

		vector bundle[4];
		if (item.GetParent())
			GetSetDown(params.Transform, bundle);
		else
			item.GetWorldTransform(bundle);

		litter.Unfold(bundle);
		InventoryStorageManagerComponent manager;
		if (item.GetParent())
			manager = InventoryStorageManagerComponent.Cast(item.GetParent().FindComponent(InventoryStorageManagerComponent));

		if (!manager || !manager.TryDeleteItem(item))
			RplComponent.DeleteRplEntity(item, false);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnDelete(IEntity owner)
	{
		OnUnslung();
		super.OnDelete(owner);
	}
}

//------------------------------------------------------------------------------------------------
modded class EquipedWeaponStorageComponent
{
	//------------------------------------------------------------------------------------------------
	override protected void OnAddedToSlot(IEntity item, int slotID)
	{
		super.OnAddedToSlot(item, slotID);
		BCL_Equipment.Notify(GetOwner());
		BCL_FoldedLitterComponent litter = BCL_FoldedLitterComponent.Get(item);
		if (litter)
			litter.OnSlung(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnRemovedFromSlot(IEntity item, int slotID)
	{
		super.OnRemovedFromSlot(item, slotID);
		BCL_FoldedLitterComponent litter = BCL_FoldedLitterComponent.Get(item);
		if (litter)
			litter.OnUnslung();
	}

	//------------------------------------------------------------------------------------------------
	bool BCL_HasRoom(notnull IEntity item)
	{
		for (int i = 0, count = GetSlotsCount(); i < count; i++)
		{
			if (!Get(i) && CanStoreItem(item, i))
				return true;
		}

		return false;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_CharacterInventoryStorageComponent
{
	//------------------------------------------------------------------------------------------------
	override protected void OnAddedToSlot(IEntity item, int slotID)
	{
		super.OnAddedToSlot(item, slotID);
		BCL_Equipment.Notify(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnRemovedFromSlot(IEntity item, int slotID)
	{
		super.OnRemovedFromSlot(item, slotID);
		BCL_BodyBag.ShowItem(GetOwner(), item);
		BCL_Equipment.Notify(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	//! Equipping means slinging it on the back first. From there it can be taken in the hands like a weapon.
	override bool CanEquipItem_Inventory(notnull IEntity item)
	{
		if (BCL_FoldedLitterComponent.Get(item))
		{
			EquipedWeaponStorageComponent storage = EquipedWeaponStorageComponent.Cast(GetOwner().FindComponent(EquipedWeaponStorageComponent));
			if (storage && !storage.Contains(item) && storage.BCL_HasRoom(item))
				return true;
		}

		return super.CanEquipItem_Inventory(item);
	}

	//------------------------------------------------------------------------------------------------
	override bool UseItem(notnull IEntity item, ESlotFunction slotFunction = ESlotFunction.TYPE_GENERIC, SCR_EUseContext context = SCR_EUseContext.FROM_QUICKSLOT)
	{
		EquipedWeaponStorageComponent storage = EquipedWeaponStorageComponent.Cast(GetWeaponStorage());
		if (context != SCR_EUseContext.FROM_QUICKSLOT && BCL_FoldedLitterComponent.Get(item) && storage && !storage.Contains(item) && storage.BCL_HasRoom(item))
		{
			SCR_InventoryStorageManagerComponent manager = SCR_InventoryStorageManagerComponent.Cast(GetOwner().FindComponent(SCR_InventoryStorageManagerComponent));
			return manager && manager.TryMoveItemToStorage(item, storage);
		}

		return super.UseItem(item, slotFunction, context);
	}
}
