//------------------------------------------------------------------------------------------------
//! Who counts as a casualty. Unconscious characters are remembered when their life state changes,
//! so that nobody has to search the surroundings of a litter for them.
class BCL_Casualty
{
	protected static ref array<SCR_ChimeraCharacter> s_aUnconscious = {};
	protected static const float BODY_LENGTH = 2.5;

	//------------------------------------------------------------------------------------------------
	static bool IsPatient(IEntity entity)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
		return character && character.GetCharacterController() && character.GetCharacterController().GetLifeState() == ECharacterLifeState.INCAPACITATED;
	}

	//------------------------------------------------------------------------------------------------
	static void OnLifeStateChanged(IEntity entity, ECharacterLifeState state)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
		if (!character)
			return;

		if (state != ECharacterLifeState.INCAPACITATED)
			s_aUnconscious.RemoveItem(character);
		else if (!s_aUnconscious.Contains(character))
			s_aUnconscious.Insert(character);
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
	//! Closest one who lies on the ground
	static SCR_ChimeraCharacter FindClosest(vector position, float radius)
	{
		SCR_ChimeraCharacter closest;
		float closestDistance;
		for (int i = s_aUnconscious.Count() - 1; i >= 0; i--)
		{
			SCR_ChimeraCharacter character = s_aUnconscious[i];
			if (!character)
			{
				s_aUnconscious.Remove(i);
				continue;
			}

			float distance = vector.DistanceSq(character.GetOrigin(), position);
			if (closest && distance >= closestDistance)
				continue;

			if (character.GetParent() || character.IsInVehicle() || !IsPatient(character) || !IsInReach(character, position, radius))
				continue;

			SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
			if (!controller || controller.ACE_IsCarried())
				continue;

			closest = character;
			closestDistance = distance;
		}

		return closest;
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_CharacterControllerComponent
{
	protected static const int BCL_INIT_DELAY_MS = 500;

	//------------------------------------------------------------------------------------------------
	//! Clients are not told about somebody who was already unconscious or carried when they came into view
	override void OnInit(IEntity owner)
	{
		super.OnInit(owner);
		if (GetGame().InPlayMode() && Replication.IsClient())
			GetGame().GetCallqueue().CallLater(BCL_RememberLifeState, BCL_INIT_DELAY_MS);
	}

	//------------------------------------------------------------------------------------------------
	protected void BCL_RememberLifeState()
	{
		if (!GetOwner())
			return;

		BCL_Casualty.OnLifeStateChanged(GetOwner(), GetLifeState());
		BCL_FollowerCompartment follower = BCL_FollowerCompartment.Cast(GetOwner().GetParent());
		if (follower)
			follower.ResolvePerformer();
	}

	//------------------------------------------------------------------------------------------------
	override void OnLifeStateChanged(ECharacterLifeState previousLifeState, ECharacterLifeState newLifeState, bool isJIP)
	{
		super.OnLifeStateChanged(previousLifeState, newLifeState, isJIP);
		BCL_Casualty.OnLifeStateChanged(GetOwner(), newLifeState);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnDelete(IEntity owner)
	{
		BCL_Casualty.OnLifeStateChanged(owner, ECharacterLifeState.DEAD);
		if (GetGame() && GetGame().InPlayMode())
		{
			BCL_FollowerCompartment follower = BCL_FollowerCompartment.Cast(owner.GetParent());
			if (follower)
				follower.OnPerformerDeleted();
		}

		super.OnDelete(owner);
	}
}
