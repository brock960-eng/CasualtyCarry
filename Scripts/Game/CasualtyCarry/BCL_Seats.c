//------------------------------------------------------------------------------------------------
//! Game Master expects everybody who sits somewhere to be in an editable vehicle, which a carry is not
modded class SCR_EditableCharacterComponent
{
	//------------------------------------------------------------------------------------------------
	override bool SetTransform(vector transform[4], bool changedByUser = false)
	{
		IEntity owner = GetOwner();
		ACE_AnimationHelperCompartment helper = ACE_AnimationHelperCompartment.Cast(owner.GetParent());
		if (!helper || !IsServer())
			return super.SetTransform(transform, changedByUser);

		// Whoever holds a body lets go of it first
		if (helper.BCL_HoldsBody())
		{
			ACE_CarriableEntityComponent carry = ACE_CarriableEntityComponent.Cast(helper.FindComponent(ACE_CarriableEntityComponent));
			if (carry)
				carry.Release();

			helper.Terminate();
			return super.SetTransform(transform, changedByUser);
		}

		CompartmentAccessComponent access = CompartmentAccessComponent.Cast(owner.FindComponent(CompartmentAccessComponent));
		RplComponent rpl = RplComponent.Cast(owner.FindComponent(RplComponent));
		if (GetVehicle() || !access || !access.IsInCompartment() || !rpl)
			return super.SetTransform(transform, changedByUser);

		transform[3][1] = Math.Max(transform[3][1], owner.GetWorld().GetSurfaceY(transform[3][0], transform[3][2]));
		if (changedByUser && IsPlayerOrPossessed())
			Rpc(PlayerTeleportedFeedback, false);

		Rpc(GetOutVehicleOwner, rpl.Id(), transform);
		return true;
	}
}

//------------------------------------------------------------------------------------------------
//! The seats of a carry are no vehicles the group could use. The game would log an error for each of them.
modded class SCR_AIGroupUtilityComponent
{
	//------------------------------------------------------------------------------------------------
	override protected void OnAgentCompartmentEntered(AIAgent agent, IEntity targetEntity, BaseCompartmentManagerComponent manager, int mgrID, int slotID, bool move)
	{
		if (!ACE_AnimationHelperCompartment.Cast(targetEntity))
			super.OnAgentCompartmentEntered(agent, targetEntity, manager, mgrID, slotID, move);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnAgentCompartmentLeft(AIAgent agent, IEntity targetEntity, BaseCompartmentManagerComponent manager, int mgrID, int slotID, bool move)
	{
		if (!ACE_AnimationHelperCompartment.Cast(targetEntity))
			super.OnAgentCompartmentLeft(agent, targetEntity, manager, mgrID, slotID, move);
	}
}

//------------------------------------------------------------------------------------------------
//! AI that is awake in a seat looks around according to the physics of its vehicle, and these seats have none
modded class SCR_AIGetAllowedLookRange
{
	//------------------------------------------------------------------------------------------------
	override ENodeResult EOnTaskSimulate(AIAgent owner, float dt)
	{
		IEntity character = owner.GetControlledEntity();
		if (character && ACE_AnimationHelperCompartment.Cast(character.GetParent()))
			return ENodeResult.FAIL;

		return super.EOnTaskSimulate(owner, dt);
	}
}
