//------------------------------------------------------------------------------------------------
//! ACE Medical hides some of its actions for everybody who sits in something, which people on a litter do.
//! These take their place there. ACE Medical is optional, so all of it is called by name.
class BCL_LitterTreatmentUserAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	protected static Managed GetVitals(notnull IEntity patient)
	{
		typename type = "ACE_Medical_VitalsComponent".ToType();
		if (!type)
			return null;

		return patient.FindComponent(type);
	}

	//------------------------------------------------------------------------------------------------
	protected static bool Ask(Managed instance, string function)
	{
		bool result;
		return instance && GetGame().GetScriptModule().Call(instance, function, false, result) && result;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsNeeded(Managed vitals)
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsForAwake()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected static BCL_LitterComponent GetLitter(notnull IEntity patient)
	{
		BCL_FollowerCompartment follower = BCL_FollowerCompartment.Cast(patient.GetParent());
		if (!follower)
			return null;

		return BCL_LitterComponent.Cast(follower.GetHost());
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		SCR_ChimeraCharacter medic = SCR_ChimeraCharacter.Cast(user);
		if (!medic || medic.IsInVehicle() || !BCL_FollowerCompartment.IsTreatable(GetOwner()))
			return false;

		CharacterControllerComponent controller = medic.GetCharacterController();
		if (!controller || controller.GetLifeState() != ECharacterLifeState.ALIVE || controller.IsSwimming() || controller.IsFalling())
			return false;

		ECharacterLifeState state = SCR_ChimeraCharacter.Cast(GetOwner()).GetCharacterController().GetLifeState();
		if (state != ECharacterLifeState.INCAPACITATED && (state != ECharacterLifeState.ALIVE || !IsForAwake()))
			return false;

		Managed vitals = GetVitals(GetOwner());
		return vitals && IsNeeded(vitals);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}

//------------------------------------------------------------------------------------------------
//! ACE Medical shows it with an animation that nobody on a litter plays, so the litter poses the head
class BCL_LitterTiltHeadUserAction : BCL_LitterTreatmentUserAction
{
	//------------------------------------------------------------------------------------------------
	override protected bool IsNeeded(Managed vitals)
	{
		BCL_LitterComponent litter = GetLitter(GetOwner());
		return litter && (!litter.IsHeadTilted() || Ask(vitals, "IsAirwayObstructed"));
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		BCL_LitterComponent litter = GetLitter(pOwnerEntity);
		if (!litter)
			return;

		litter.TiltHead();
		int result;
		GetGame().GetScriptModule().Call(SCR_ChimeraCharacter.Cast(pOwnerEntity).GetCharacterController(), "ACE_Medical_TiltHead", false, result);
	}
}

//------------------------------------------------------------------------------------------------
class BCL_LitterClearVomitUserAction : BCL_LitterTreatmentUserAction
{
	//------------------------------------------------------------------------------------------------
	override protected bool IsNeeded(Managed vitals)
	{
		return Ask(vitals, "IsAirwayOccluded");
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		int result;
		Managed vitals = GetVitals(pOwnerEntity);
		if (vitals)
			GetGame().GetScriptModule().Call(vitals, "SetIsAirwayOccluded", false, result, false);
	}
}

//------------------------------------------------------------------------------------------------
//! King LT or oxygen mask. On the ground they are taken from the inventory, which nobody can open on a litter.
class BCL_LitterTakeOffUserAction : BCL_LitterTreatmentUserAction
{
	[Attribute("", desc: "Name in ACE_EEquipementSlot, which ACE Medical extends")]
	protected string m_sSlot;

	//------------------------------------------------------------------------------------------------
	protected IEntity GetItem()
	{
		int slot = typename.StringToEnum(ACE_EEquipementSlot, m_sSlot);
		ACE_EquipmentStorageComponent storage = ACE_EquipmentStorageComponent.Cast(GetOwner().FindComponent(ACE_EquipmentStorageComponent));
		if (slot < 0 || !storage || slot >= storage.GetSlotsCount())
			return null;

		return storage.Get(slot);
	}

	//------------------------------------------------------------------------------------------------
	override protected bool IsForAwake()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool IsNeeded(Managed vitals)
	{
		return GetItem() != null;
	}

	//------------------------------------------------------------------------------------------------
	//! Into the inventory of the medic, or on the ground when it is full
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		IEntity item = GetItem();
		InventoryStorageManagerComponent patient = InventoryStorageManagerComponent.Cast(pOwnerEntity.FindComponent(InventoryStorageManagerComponent));
		InventoryStorageManagerComponent medic = InventoryStorageManagerComponent.Cast(pUserEntity.FindComponent(InventoryStorageManagerComponent));
		if (!item || !patient || !medic)
			return;

		array<BaseInventoryStorageComponent> pockets = {};
		medic.GetStorages(pockets, EStoragePurpose.PURPOSE_DEPOSIT);
		foreach (BaseInventoryStorageComponent pocket : pockets)
		{
			// The game would also leave it in their hand
			if (!SCR_HandSlotStorageComponent.Cast(pocket) && patient.CanMoveItemToStorage(item, pocket) && patient.TryMoveItemToStorage(item, pocket))
				return;
		}

		InventoryItemComponent component = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
		patient.TryRemoveItemFromStorage(item, component.GetParentSlot().GetStorage());
	}
}

//------------------------------------------------------------------------------------------------
class BCL_LitterCPRUserAction : BCL_LitterTreatmentUserAction
{
	protected static const float REACH = 0.8;		//!< From the knees of the medic to the middle of the litter
	protected static const float SHOULDER = 0.3;	//!< The medic kneels a bit closer to the head

	//------------------------------------------------------------------------------------------------
	override protected bool IsNeeded(Managed vitals)
	{
		return !Ask(vitals, "IsCPRPerformed");
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		Managed vitals = GetVitals(pOwnerEntity);
		SCR_ChimeraCharacter medic = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!vitals || !medic || !CanBeShownScript(pUserEntity))
			return;

		BCL_LitterComponent litter = GetLitter(pOwnerEntity);
		int helperID = typename.StringToEnum(ACE_EAnimationHelperID, "CPR");
		if (!litter || helperID < 0)
			return;

		vector transform[4];
		litter.GetTreatmentPlace(pUserEntity.GetOrigin(), REACH, SHOULDER, transform);
		ACE_AnimationHelperCompartment helper = ACE_AnimationTools.AnimateWithHelperCompartment(helperID, medic, transform);
		if (!helper)
			return;

		int result;
		GetGame().GetScriptModule().Call(helper, "SetPatient", false, result, pOwnerEntity);
		litter.SetMedic(helper);
	}
}
