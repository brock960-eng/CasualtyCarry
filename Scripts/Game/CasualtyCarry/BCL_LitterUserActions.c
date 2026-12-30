//------------------------------------------------------------------------------------------------
//! Base for actions on an unfolded litter, performed on the server
class BCL_LitterUserAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	protected BCL_LitterComponent GetLitter()
	{
		return BCL_LitterComponent.Get(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}

//------------------------------------------------------------------------------------------------
class BCL_GrabLitterUserAction : BCL_LitterUserAction
{
	[Attribute("1", desc: "Handles at the front end, where the feet are")]
	protected bool m_bFront;

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		BCL_LitterComponent litter = GetLitter();
		return litter && litter.GetFreeSlot(m_bFront) >= 0 && user != litter.GetCarrier();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return BCL_AssistCarryUserAction.BCL_CanTakeHold(SCR_ChimeraCharacter.Cast(user), m_sCannotPerformReason);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		super.PerformAction(pOwnerEntity, pUserEntity);
		SCR_ChimeraCharacter user = SCR_ChimeraCharacter.Cast(pUserEntity);
		string reason;
		if (user && BCL_AssistCarryUserAction.BCL_CanTakeHold(user, reason))
			GetLitter().Grab(user, m_bFront);
	}
}

//------------------------------------------------------------------------------------------------
//! On a casualty close to an empty litter, puts them on it
class BCL_LoadLitterUserAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	protected BCL_LitterComponent FindLitter(IEntity user)
	{
		SCR_ChimeraCharacter casualty = SCR_ChimeraCharacter.Cast(GetOwner());
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character || character == casualty || character.IsInVehicle() || !BCL_Casualty.IsPatient(casualty))
			return null;

		if (BCL_Casualty.GetCarriedBy(character) != casualty)
		{
			// Leading a prisoner or holding something else
			SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
			if (!controller || controller.ACE_IsCarrier() || !BCL_Casualty.IsLoose(casualty))
				return null;
		}

		return BCL_LitterComponent.FindEmpty(casualty, BCL_LitterComponent.LOAD_RADIUS);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return FindLitter(user) != null;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		super.PerformAction(pOwnerEntity, pUserEntity);
		BCL_LitterComponent litter = FindLitter(pUserEntity);
		if (litter)
			litter.Load(SCR_ChimeraCharacter.Cast(pOwnerEntity), SCR_ChimeraCharacter.Cast(pUserEntity));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}

//------------------------------------------------------------------------------------------------
class BCL_UnloadLitterUserAction : BCL_LitterUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		BCL_LitterComponent litter = GetLitter();
		return litter && litter.IsIdle() && litter.GetCasualty() && litter.GetCasualty() != user;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		super.PerformAction(pOwnerEntity, pUserEntity);
		GetLitter().Unload(SCR_ChimeraCharacter.Cast(pUserEntity));
	}
}

//------------------------------------------------------------------------------------------------
//! The same on the body of whoever lies there, which is often in front of the litter
class BCL_LeaveLitterUserAction : BCL_UnloadLitterUserAction
{
	//------------------------------------------------------------------------------------------------
	override protected BCL_LitterComponent GetLitter()
	{
		BCL_FollowerCompartment follower = BCL_FollowerCompartment.Cast(GetOwner().GetParent());
		if (!follower || follower.IsBearer() || BCL_BodyBagComponent.Cast(follower.GetHost()))
			return null;

		return BCL_LitterComponent.Cast(follower.GetHost());
	}
}

//------------------------------------------------------------------------------------------------
//! For those who can still walk
class BCL_LieDownUserAction : BCL_LitterUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		BCL_LitterComponent litter = GetLitter();
		return litter && litter.IsIdle() && !litter.IsOccupied();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		return BCL_AssistCarryUserAction.BCL_CanTakeHold(SCR_ChimeraCharacter.Cast(user), m_sCannotPerformReason);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		super.PerformAction(pOwnerEntity, pUserEntity);
		SCR_ChimeraCharacter user = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (user)
			GetLitter().LieDown(user);
	}
}

//------------------------------------------------------------------------------------------------
class BCL_FoldLitterUserAction : BCL_LitterUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		BCL_LitterComponent litter = GetLitter();
		return litter && litter.IsIdle() && !litter.IsOccupied();
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		super.PerformAction(pOwnerEntity, pUserEntity);
		GetLitter().Fold();
	}
}

//------------------------------------------------------------------------------------------------
//! On the folded item while it lies on the ground
class BCL_UnfoldLitterUserAction : ScriptedUserAction
{
	protected static const float HALF_LENGTH = 1.15;
	protected static const float CLEARANCE = 1.75;	//!< From the user to the middle of the litter

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return !GetOwner().GetParent();
	}

	//------------------------------------------------------------------------------------------------
	//! Far enough from the user that it does not open through their feet, unless something is in the way
	protected vector GetPlace(notnull IEntity item, vector user, vector forward)
	{
		vector position = item.GetOrigin();
		float shift = Math.Clamp(CLEARANCE - vector.Dot(position - user, forward), 0, CLEARANCE);
		if (shift <= 0)
			return position;

		TraceParam trace = new TraceParam();
		trace.Start = position + vector.Up * 0.35;
		trace.End = trace.Start + forward * (shift + HALF_LENGTH);
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.LayerMask = EPhysicsLayerDefs.Projectile;
		trace.Exclude = item;
		float free = item.GetWorld().TraceMove(trace, null) * (shift + HALF_LENGTH) - HALF_LENGTH;
		position = position + forward * Math.Clamp(free, 0, shift);
		position[1] = BCL_Ground.GetHeight(position, item);
		return position;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		super.PerformAction(pOwnerEntity, pUserEntity);

		// Front end away from the user
		vector forward = pUserEntity.GetWorldTransformAxis(2);
		forward[1] = 0;
		forward.Normalize();
		BCL_FoldedLitterComponent folded = BCL_FoldedLitterComponent.Get(pOwnerEntity);
		if (folded)
			folded.Unfold(GetPlace(pOwnerEntity, pUserEntity.GetOrigin(), forward), forward.ToYaw());
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}
