//------------------------------------------------------------------------------------------------
//! Shown on a casualty who is being carried by one person
class BCL_AssistCarryUserAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	protected ACE_CarriableAnimationHelperComponent GetCarry()
	{
		IEntity helper = GetOwner().GetParent();
		if (!helper)
			return null;

		return ACE_CarriableAnimationHelperComponent.Cast(helper.FindComponent(ACE_CarriableAnimationHelperComponent));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		ACE_CarriableAnimationHelperComponent carry = GetCarry();
		return carry && carry.GetCarrier() != user && carry.BCL_CanAssist();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return BCL_CanTakeHold(SCR_ChimeraCharacter.Cast(user), m_sCannotPerformReason);
	}

	//------------------------------------------------------------------------------------------------
	//! Standing, on foot and with free hands
	static bool BCL_CanTakeHold(SCR_ChimeraCharacter user, out string reason)
	{
		if (!user || user.IsInVehicle())
			return false;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(user.GetCharacterController());
		if (!controller || controller.GetLifeState() != ECharacterLifeState.ALIVE)
			return false;

		if (controller.ACE_IsCarrier() || controller.ACE_IsCarried())
		{
			reason = "#ACE-UserAction_Carrying";
			return false;
		}

		if (controller.GetStance() == ECharacterStance.PRONE)
		{
			reason = "#AR-Keybind_StanceProne";
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! On the server, things may have changed since the action was chosen
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		super.PerformAction(pOwnerEntity, pUserEntity);

		ACE_CarriableAnimationHelperComponent carry = GetCarry();
		SCR_ChimeraCharacter user = SCR_ChimeraCharacter.Cast(pUserEntity);
		string reason;
		if (carry && user && BCL_CanTakeHold(user, reason))
			Assist(carry, user);
	}

	//------------------------------------------------------------------------------------------------
	protected void Assist(notnull ACE_CarriableAnimationHelperComponent carry, notnull SCR_ChimeraCharacter user)
	{
		carry.BCL_Assist(user);
	}

	//------------------------------------------------------------------------------------------------
	//! Only run PerformAction on the server
	override bool CanBroadcastScript()
	{
		return false;
	}
}

//------------------------------------------------------------------------------------------------
//! Shown on a casualty who is being dragged by one person. Two people carry them from then on.
class BCL_TakeLegsUserAction : BCL_AssistCarryUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		ACE_CarriableAnimationHelperComponent carry = GetCarry();
		return carry && carry.GetCarrier() != user && carry.BCL_CanTakeLegs();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!super.CanBePerformedScript(user))
			return false;

		ACE_CarriableAnimationHelperComponent carry = GetCarry();
		if (carry && carry.BCL_CanTakeLegs() && carry.BCL_IsAtFeet(user))
			return true;

		m_sCannotPerformReason = "Stand at the feet";
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Assist(notnull ACE_CarriableAnimationHelperComponent carry, notnull SCR_ChimeraCharacter user)
	{
		if (carry.BCL_CanTakeLegs() && carry.BCL_IsAtFeet(user))
			carry.BCL_TakeLegs(user);
	}
}
