//------------------------------------------------------------------------------------------------
//! Only to be read. While a bag lies on the ground, the name is on the other actions.
class BCL_NameTagUserAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	//! \return text with who is in the bag
	static string AddName(string text, IEntity owner)
	{
		SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(owner);
		if (!body)
			return text;

		return string.Format("%1 (%2)", text, SCR_CharacterControllerComponent.Cast(body.GetCharacterController()).BCL_GetName());
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return BCL_Body.IsBagged(GetOwner()) && !BCL_BodyBagComponent.IsResting(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(GetOwner());
		if (!body)
			return false;

		outName = "Name tag: " + SCR_CharacterControllerComponent.Cast(body.GetCharacterController()).BCL_GetName();
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}
