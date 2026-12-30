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
	override bool CanBeShownScript(IEntity user)
	{
		SCR_ChimeraCharacter medic = SCR_ChimeraCharacter.Cast(user);
		if (!medic || medic.IsInVehicle() || !BCL_FollowerCompartment.IsTreatable(GetOwner()))
			return false;

		CharacterControllerComponent controller = medic.GetCharacterController();
		if (!controller || controller.GetLifeState() != ECharacterLifeState.ALIVE || controller.IsSwimming() || controller.IsFalling())
			return false;

		if (SCR_ChimeraCharacter.Cast(GetOwner()).GetCharacterController().GetLifeState() != ECharacterLifeState.INCAPACITATED)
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
class BCL_LitterTiltHeadUserAction : BCL_LitterTreatmentUserAction
{
	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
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
		BCL_FollowerCompartment follower = BCL_FollowerCompartment.Cast(pOwnerEntity.GetParent());
		SCR_ChimeraCharacter medic = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!vitals || !follower || !medic || !CanBeShownScript(pUserEntity))
			return;

		BCL_LitterComponent litter = BCL_LitterComponent.Cast(follower.GetHost());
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
