[ComponentEditorProps(category: "GameScripted/CasualtyCarry", description: "Shows where a litter held in the hands would be unfolded")]
class BCL_LitterPlacingComponentClass : SCR_PlaceableItemComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! While the folded litter is held, the game shows an outline of the open one, as it does for mines and ladders.
//! This puts the outline where the litter would stand and unfolds it there. Only runs for the player who holds it.
class BCL_LitterPlacingComponent : SCR_PlaceableItemComponent
{
	static const float MAX_DISTANCE = 2.8;	//!< From the feet to the middle of the litter
	protected static const float MIN_DISTANCE = 1.65;
	protected static const float EYE_HEIGHT = 1.65;

	protected static const int SET_DOWN_MS = 1300;		//!< Until the bundle touches the ground
	protected static const float LITTER_SPACING = 0.7;	//!< Between the middles of two litters

	// Free space around the litter
	protected static const vector SPACE_MINS = "-0.28 0.12 -1.05";
	protected static const vector SPACE_MAXS = "0.28 0.6 1.05";

	protected vector m_aPlace[4];
	protected bool m_bSetDown;
	protected ref Resource m_Preview;	//!< The model is gone as soon as nobody holds on to this

	//------------------------------------------------------------------------------------------------
	override VObject GetPreviewVobject()
	{
		SCR_PlaceableItemComponentClass data = SCR_PlaceableItemComponentClass.Cast(GetComponentData(GetOwner()));
		m_Preview = Resource.Load(data.GetPreviewObjectResource());
		if (!m_Preview.IsValid())
			return super.GetPreviewVobject();

		return m_Preview.GetResource().ToVObject();
	}

	//------------------------------------------------------------------------------------------------
	override void OverridePreviewTransform(notnull SCR_ItemPlacementComponent caller, inout vector transform[4])
	{
		IEntity user = SCR_PlayerController.GetLocalControlledEntity();
		if (!user)
			return;

		// As far away as they look, within reach
		vector away = transform[3] - user.GetOrigin();
		away[1] = 0;
		away.Normalize();
		float distance = MAX_DISTANCE;
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		if (camera)
		{
			vector look = camera.GetWorldTransformAxis(2);
			if (look[1] < -0.3)
				distance = Math.Clamp(EYE_HEIGHT * Vector(look[0], 0, look[2]).Length() / -look[1], MIN_DISTANCE, MAX_DISTANCE);
		}

		vector position = user.GetOrigin() + away * distance;
		position[1] = BCL_Ground.GetHeight(position, GetOwner());
		BCL_LitterComponent.GetStand(position, away.ToYaw(), GetOwner(), m_aPlace);
		Math3D.MatrixCopy(m_aPlace, transform);
	}

	//------------------------------------------------------------------------------------------------
	override bool OverrideSpaceValidation(notnull SCR_ItemPlacementComponent caller, inout vector transform[4], out ENotification cantPlaceReason)
	{
		IEntity user = SCR_PlayerController.GetLocalControlledEntity();
		if (!user)
			return false;

		if (!HasSpace(user, GetOwner(), m_aPlace))
			cantPlaceReason = ENotification.PLACEABLE_ITEM_CANT_PLACE_NOT_ENOUGH_SPACE;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool FilterEntity(notnull IEntity entity, vector start = "0 0 0", vector dir = "0 0 0")
	{
		return !ChimeraCharacter.Cast(entity.GetRootParent());
	}

	//------------------------------------------------------------------------------------------------
	//! Nothing in the way of the open litter, nor between it and the user
	static bool HasSpace(notnull IEntity user, notnull IEntity item, vector place[4])
	{
		if (BCL_LitterComponent.IsAnyNear(place[3], LITTER_SPACING))
			return false;

		array<IEntity> exclude = {user, item};
		TraceOBB box = new TraceOBB();
		box.Mat[0] = place[0];
		box.Mat[1] = place[1];
		box.Mat[2] = place[2];
		box.Start = place[3];
		box.Mins = SPACE_MINS;
		box.Maxs = SPACE_MAXS;
		box.Flags = TraceFlags.ENTS;
		box.LayerMask = EPhysicsLayerPresets.Projectile;
		box.ExcludeArray = exclude;
		user.GetWorld().TracePosition(box, FilterEntity);
		if (box.TraceEnt)
			return false;

		TraceParam line = new TraceParam();
		line.Start = user.GetOrigin() + vector.Up;
		line.End = place[3] + vector.Up * 0.4;
		line.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		line.LayerMask = EPhysicsLayerPresets.Projectile;
		line.ExcludeArray = exclude;
		return user.GetWorld().TraceMove(line, FilterEntity) >= 1;
	}

	//------------------------------------------------------------------------------------------------
	//! They kneel and set the bundle down like an anti-tank mine
	override bool OverrideStartPlaceAction(notnull SCR_ItemPlacementComponent caller, out bool skipItemUsage = false)
	{
		m_bSetDown = false;
		GetGame().GetCallqueue().Remove(OnSetDown);
		GetGame().GetCallqueue().CallLater(OnSetDown, SET_DOWN_MS);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! The bundle touches the ground. What follows in the animation is the arming of a mine.
	protected void OnSetDown()
	{
		ChimeraCharacter user = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (m_bSetDown || !user || GetOwner().GetParent() != user || !user.GetCharacterController().IsUsingItem())
			return;

		m_bSetDown = true;
		user.GetAnimationComponent().GetCommandHandler().CancelItemUse();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true once after the bundle was set down
	bool TakeSetDown()
	{
		bool setDown = m_bSetDown;
		m_bSetDown = false;
		return setDown;
	}

	//------------------------------------------------------------------------------------------------
	override bool OverrideOnPlacingEnded(notnull SCR_ItemPlacementComponent caller)
	{
		SCR_ChimeraCharacter user = SCR_ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!user)
			return false;

		Unlock(user);
		SCR_CharacterControllerComponent.Cast(user.GetCharacterController()).BCL_PlaceLitter(GetOwner(), m_aPlace[3], m_aPlace[2].ToYaw());
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(OnSetDown);

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! The game locks these while an item is placed
	static void Unlock(notnull ChimeraCharacter user)
	{
		user.GetCharacterController().SetDisableWeaponControls(false);
		user.GetCharacterController().SetDisableMovementControls(false);
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_ItemPlacementComponent
{
	//------------------------------------------------------------------------------------------------
	override protected void OnPlacingEnded(IEntity item, bool successful, ItemUseParameters animParams)
	{
		BCL_LitterPlacingComponent litter = BCL_LitterPlacingComponent.Cast(m_PlaceableItem);
		bool setDown = litter && litter.TakeSetDown();
		super.OnPlacingEnded(item, successful || setDown, animParams);
		ChimeraCharacter user = ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (litter && user && !successful && !setDown)
			BCL_LitterPlacingComponent.Unlock(user);
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_CharacterControllerComponent
{
	protected static const float BCL_PLACE_TOLERANCE = 1.5;	//!< The server may see them somewhere else

	//------------------------------------------------------------------------------------------------
	//! Unfold a litter they hold
	void BCL_PlaceLitter(notnull IEntity item, vector position, float yaw)
	{
		RplComponent rpl = RplComponent.Cast(item.FindComponent(RplComponent));
		if (rpl)
			Rpc(RpcAsk_BCL_PlaceLitter, rpl.Id(), position, yaw);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_BCL_PlaceLitter(RplId itemID, vector position, float yaw)
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(itemID));
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetOwner());
		if (!rpl || !character || GetLifeState() != ECharacterLifeState.ALIVE || character.IsInVehicle())
			return;

		IEntity item = rpl.GetEntity();
		BCL_FoldedLitterComponent folded = BCL_FoldedLitterComponent.Get(item);
		if (!folded || item.GetParent() != character || !folded.IsHeldBy(character))
			return;

		if (vector.Distance(position, character.GetOrigin()) > BCL_LitterPlacingComponent.MAX_DISTANCE + BCL_PLACE_TOLERANCE)
			return;

		vector place[4];
		BCL_LitterComponent.GetStand(position, yaw, item, place);
		if (BCL_LitterPlacingComponent.HasSpace(character, item, place))
			folded.Unfold(position, yaw);
	}
}
