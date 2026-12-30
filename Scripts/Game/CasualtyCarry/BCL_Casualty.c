//------------------------------------------------------------------------------------------------
//! Who counts as a casualty: the unconscious and the dead
class BCL_Casualty
{
	protected static const float BODY_LENGTH = 2.5;

	//------------------------------------------------------------------------------------------------
	static bool IsPatient(IEntity entity)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
		return character && character.GetCharacterController() && character.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE;
	}

	//------------------------------------------------------------------------------------------------
	//! Helper that holds somebody ACE Carrying moves. Escorts of ACE Captives use another class of helper.
	static ACE_Carrying_HelperCompartment GetHelper(IEntity casualty)
	{
		if (!casualty)
			return null;

		return ACE_Carrying_HelperCompartment.Cast(casualty.GetParent());
	}

	//------------------------------------------------------------------------------------------------
	//! The casualty somebody carries or drags with ACE Carrying, on any machine
	static SCR_ChimeraCharacter GetCarriedBy(IEntity carrier)
	{
		if (!carrier)
			return null;

		IEntity child = carrier.GetChildren();
		while (child)
		{
			ACE_Carrying_HelperCompartment helper = ACE_Carrying_HelperCompartment.Cast(child);
			if (helper && IsPatient(helper.GetPerformer()))
				return helper.GetPerformer();

			child = child.GetSibling();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Any part of the body within the radius. The body often lies away from its origin.
	static bool IsInReach(notnull IEntity character, vector position, float radius)
	{
		vector origin = character.GetOrigin();
		float distance = vector.DistanceSq(origin, position);
		if (distance <= radius * radius)
			return true;

		if (distance > (radius + BODY_LENGTH) * (radius + BODY_LENGTH))
			return false;

		Animation animation = character.GetAnimation();
		vector world[4], bone[4];
		character.GetWorldTransform(world);
		array<string> names = {"Hips", "Head", "LeftFoot", "RightFoot"};
		foreach (string name : names)
		{
			animation.GetBoneMatrix(animation.GetBoneIndex(name), bone);
			vector place = bone[3];
			if (vector.DistanceSq(place.Multiply4(world), position) <= radius * radius)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Lies on the ground and nobody holds them
	static bool IsLoose(notnull SCR_ChimeraCharacter character)
	{
		if (BCL_BodyBagComponent.IsResting(character))
			return true;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		return controller && !character.GetParent() && !character.IsInVehicle() && !controller.ACE_IsCarried();
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_CharacterControllerComponent
{
	protected static const int BCL_STREAM_DELAY_MS = 500;

	//------------------------------------------------------------------------------------------------
	//! Clients are not told about somebody who was already carried or in a bag when they came into view
	override void OnInit(IEntity owner)
	{
		super.OnInit(owner);
		if (GetGame().InPlayMode() && Replication.IsClient())
			GetGame().GetCallqueue().CallLater(BCL_OnStreamedIn, BCL_STREAM_DELAY_MS);
	}

	//------------------------------------------------------------------------------------------------
	protected void BCL_OnStreamedIn()
	{
		if (!GetOwner())
			return;

		BCL_FollowerCompartment follower = BCL_FollowerCompartment.Cast(GetOwner().GetParent());
		if (follower)
			follower.ResolvePerformer();

		BCL_Body.ResolveWaiting();
		BCL_OnBagged();
		m_bBCL_Streamed = true;
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().InPlayMode())
		{
			BCL_FollowerCompartment follower = BCL_FollowerCompartment.Cast(owner.GetParent());
			if (follower)
				follower.OnPerformerDeleted();

			// Somebody carries a body that is cleaned up
			ACE_Carrying_HelperCompartment helper = ACE_Carrying_HelperCompartment.Cast(owner.GetParent());
			if (helper && helper.BCL_HoldsBody() && !Replication.IsClient())
			{
				ACE_CarriableEntityComponent carry = ACE_CarriableEntityComponent.Cast(helper.FindComponent(ACE_CarriableEntityComponent));
				if (carry)
					carry.Release();
			}
		}

		super.OnDelete(owner);
	}
}
