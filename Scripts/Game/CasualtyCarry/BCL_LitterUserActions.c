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
//! Puts the casualty the user is carrying, or else the closest one, on the litter
class BCL_LoadLitterUserAction : BCL_LitterUserAction
{
	//------------------------------------------------------------------------------------------------
	protected SCR_ChimeraCharacter FindCasualty(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
			return null;

		SCR_ChimeraCharacter carried = BCL_Casualty.GetCarriedBy(character);
		if (carried)
			return carried;

		// Leading a prisoner or holding something else
		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!controller || controller.ACE_IsCarrier())
			return null;

		return BCL_Casualty.FindClosest(GetOwner().GetOrigin(), BCL_LitterComponent.CASUALTY_SEARCH_RADIUS);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		BCL_LitterComponent litter = GetLitter();
		return litter && !litter.IsOccupied() && litter.IsIdle() && FindCasualty(user);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		super.PerformAction(pOwnerEntity, pUserEntity);
		SCR_ChimeraCharacter casualty = FindCasualty(pUserEntity);
		if (casualty)
			GetLitter().Load(casualty, SCR_ChimeraCharacter.Cast(pUserEntity));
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
	[Attribute("{6BC1A77E0D2F2003}Prefabs/Props/Military/BCL_Litter.et", UIWidgets.ResourceNamePicker, desc: "Unfolded litter", params: "et")]
	protected ResourceName m_sLitterPrefab;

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
		vector user[4];
		pUserEntity.GetWorldTransform(user);
		vector forward = user[2];
		forward[1] = 0;
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, forward, params.Transform);
		params.Transform[3] = GetPlace(pOwnerEntity, user[3], params.Transform[2]);
		BCL_LitterComponent litter = BCL_LitterComponent.Get(GetGame().SpawnEntityPrefab(Resource.Load(m_sLitterPrefab), pOwnerEntity.GetWorld(), params));
		if (!litter)
			return;

		vector item[4];
		pOwnerEntity.GetWorldTransform(item);
		litter.Unfold(item);
		RplComponent.DeleteRplEntity(pOwnerEntity, false);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}
