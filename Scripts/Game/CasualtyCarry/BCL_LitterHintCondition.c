//------------------------------------------------------------------------------------------------
//! For the key hints of the game: does the player hold the litter, or lie on it?
[BaseContainerProps()]
class BCL_LitterHintCondition : SCR_AvailableActionCondition
{
	[Attribute("0", UIWidgets.CheckBox, "Lying on the litter instead of holding it")]
	protected bool m_bLying;

	[Attribute("0", UIWidgets.CheckBox, "For body bags instead of litters. Ignored with a negated condition.")]
	protected bool m_bBag;

	//------------------------------------------------------------------------------------------------
	override bool IsAvailable(notnull SCR_AvailableActionsConditionData data)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!character)
			return GetReturnResult(false);

		BCL_FollowerCompartment follower = BCL_FollowerCompartment.Cast(character.GetParent());
		if (follower)
		{
			if (!BCL_LitterComponent.Cast(follower.GetHost()) || follower.GetSlot() == BCL_LitterComponent.BCL_SLOT_LOADER)
				return GetReturnResult(false);

			return GetReturnResult(follower.IsBearer() != m_bLying && IsRightKind(BCL_LitterComponent.Cast(follower.GetHost())));
		}

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		return GetReturnResult(!m_bLying && controller && controller.ACE_IsCarrier() && IsRightKind(BCL_LitterComponent.GetLedBy(character)));
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsRightKind(BCL_LitterComponent litter)
	{
		if (!litter || m_bNegateCondition)
			return litter != null;

		return m_bBag == (BCL_BodyBagComponent.Cast(litter) != null);
	}
}
