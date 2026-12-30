//------------------------------------------------------------------------------------------------
class BCL_FollowerCompartmentClass : ACE_AnimationHelperCompartmentClass
{
}

//------------------------------------------------------------------------------------------------
//! Holds a bearer or a casualty who is moved along by a carry.
//! Every machine attaches it to the carried object on its own, only the assignment is replicated.
class BCL_FollowerCompartment : ACE_AnimationHelperCompartment
{
	[RplProp(onRplName: "OnHostChanged")]
	protected RplId m_iHostID;
	[RplProp()]
	protected int m_iSlot = -1;

	protected ACE_CarriableEntityComponent m_Host;
	protected IEntity m_Carried;	//!< What the performer was told they carry or are carried by
	protected bool m_bEntered;
	protected bool m_bHasExit;
	protected vector m_vExit;	//!< Where a casualty was laid down
	protected bool m_bListening;
	protected bool m_bCleared;	//!< They may carry something else by the time the seat is gone
	protected float m_fWaitTime;
	protected float m_fRetryTime;
	protected SCR_ChimeraCharacter m_pWatched;		//!< Performer whose events we listen to
	protected ref array<int> m_aCollisionLayers;	//!< Of the performer, before they were seated

	protected static const float ENTER_TIMEOUT_S = 6;
	protected static const float ENTER_RETRY_S = 0.7;
	static const float CASUALTY_EXIT_DISTANCE = 0.8;
	protected static const int CASUALTY_EXIT_DELAY_MS = 250;
	protected static const int CASUALTY_LIFT_OFF_DELAY_MS = 1100;	//!< The litter shows them being lifted off

	//------------------------------------------------------------------------------------------------
	//! Authority: seat a character for a carry
	static BCL_FollowerCompartment Create(ACE_EAnimationHelperID helperID, notnull SCR_ChimeraCharacter performer, notnull ACE_CarriableEntityComponent host, int slot)
	{
		BCL_FollowerCompartment follower = BCL_FollowerCompartment.Cast(ACE_AnimationTools.AnimateWithHelperCompartment(helperID, performer));
		if (follower)
			follower.Assign(host, slot);

		return follower;
	}

	//------------------------------------------------------------------------------------------------
	protected void Assign(notnull ACE_CarriableEntityComponent host, int slot)
	{
		m_iHostID = Replication.FindItemId(host);
		m_iSlot = slot;
		Replication.BumpMe();
		ResolveHost();

		// Lets the performer send the release request
		PlayerManager playerManager = GetGame().GetPlayerManager();
		PlayerController playerController = playerManager.GetPlayerController(playerManager.GetPlayerIdFromControlledEntity(m_pPerformer));
		RplComponent rpl = RplComponent.Cast(FindComponent(RplComponent));
		if (playerController && rpl)
			rpl.Give(playerController.GetRplIdentity());

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (gameMode)
			gameMode.GetOnPlayerDisconnected().Insert(OnPlayerLeftGame);

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(m_pPerformer.GetCharacterController());
		if (!controller)
			return;

		m_Carried = host.GetOwner();
		if (IsBearer())
			controller.ACE_SetCarried(m_Carried);
		else
			controller.ACE_SetCarrier(m_Carried);
	}

	//------------------------------------------------------------------------------------------------
	int GetSlot()
	{
		return m_iSlot;
	}

	//------------------------------------------------------------------------------------------------
	//! False for the casualty
	bool IsBearer()
	{
		return m_iSlot != ACE_CarriableEntityComponent.BCL_SLOT_CASUALTY;
	}

	//------------------------------------------------------------------------------------------------
	//! On a litter that stands still on the ground
	static bool IsTreatable(notnull IEntity character)
	{
		BCL_FollowerCompartment follower = BCL_FollowerCompartment.Cast(character.GetParent());
		if (!follower || follower.IsBearer())
			return false;

		BCL_LitterComponent litter = BCL_LitterComponent.Cast(follower.GetHost());
		return litter && litter.IsIdle();
	}

	//------------------------------------------------------------------------------------------------
	ACE_CarriableEntityComponent GetHost()
	{
		return m_Host;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: move to another place in the carry
	void SetSlot(int slot)
	{
		m_iSlot = slot;
		Replication.BumpMe();
		if (m_Host)
			m_Host.BCL_Wake();
	}

	//------------------------------------------------------------------------------------------------
	//! Place on the ground for a casualty who was taken off with care
	void SetExit(vector position)
	{
		m_bHasExit = true;
		m_vExit = position;
	}

	//------------------------------------------------------------------------------------------------
	protected void ResolveHost()
	{
		if (m_Host || !m_iHostID.IsValid())
			return;

		m_Host = ACE_CarriableEntityComponent.Cast(Replication.FindItem(m_iHostID));
		if (m_Host)
			m_Host.BCL_AddFollower(this);
	}

	//------------------------------------------------------------------------------------------------
	//! The carry is only looked at again when something happens
	protected void WakeUp()
	{
		SetEventMask(EntityEvent.FRAME);
		if (m_Host)
			m_Host.BCL_Wake();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnHostChanged()
	{
		if (m_Host && !m_iHostID.IsValid())
		{
			m_Host.BCL_RemoveFollower(this);
			m_Host = null;
			DetachFromCarry();
		}

		WakeUp();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnPerformerChanged()
	{
		super.OnPerformerChanged();
		WatchPerformer(m_pPerformer);
		WakeUp();
	}

	//------------------------------------------------------------------------------------------------
	//! The helper can reach a player before the character who sits in it does
	void ResolvePerformer()
	{
		if (!m_pPerformer && m_iPerformerID.IsValid() && Replication.FindItem(m_iPerformerID))
			OnPerformerChanged();
	}

	//------------------------------------------------------------------------------------------------
	//! Every machine has to know when they get in, get out, wake up or die
	protected void WatchPerformer(SCR_ChimeraCharacter performer)
	{
		if (m_pWatched == performer)
			return;

		if (m_pWatched)
		{
			SCR_CharacterControllerComponent previous = SCR_CharacterControllerComponent.Cast(m_pWatched.GetCharacterController());
			if (previous)
				previous.m_OnLifeStateChanged.Remove(OnPerformerStateChanged);

			SCR_CompartmentAccessComponent previousAccess = SCR_CompartmentAccessComponent.Cast(m_pWatched.GetCompartmentAccessComponent());
			if (previousAccess)
			{
				previousAccess.GetOnCompartmentEntered().Remove(OnPerformerSeatChanged);
				previousAccess.GetOnCompartmentLeft().Remove(OnPerformerSeatChanged);
			}
		}

		m_pWatched = performer;
		if (!performer)
			return;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(performer.GetCharacterController());
		if (controller)
			controller.m_OnLifeStateChanged.Insert(OnPerformerStateChanged);

		SCR_CompartmentAccessComponent access = SCR_CompartmentAccessComponent.Cast(performer.GetCompartmentAccessComponent());
		if (access)
		{
			access.GetOnCompartmentEntered().Insert(OnPerformerSeatChanged);
			access.GetOnCompartmentLeft().Insert(OnPerformerSeatChanged);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPerformerStateChanged(ECharacterLifeState previousLifeState, ECharacterLifeState newLifeState)
	{
		WakeUp();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnPerformerSeatChanged(IEntity targetEntity, BaseCompartmentManagerComponent manager, int mgrID, int slotID, bool move)
	{
		WakeUp();
	}

	//------------------------------------------------------------------------------------------------
	bool IsSeated()
	{
		return m_pPerformer && m_pPerformer.GetParent() == this;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: the performer leaves the carry
	void Leave()
	{
		int liftOff = CASUALTY_LIFT_OFF_DELAY_MS;
		BCL_LitterComponent litter = BCL_LitterComponent.Cast(m_Host);
		vector exit;
		if (litter && !IsBearer() && litter.GetVehicleExit(exit))
			SetExit(exit);

		if (m_bHasExit && BCL_BodyBagComponent.Cast(m_Host))
			liftOff = CASUALTY_EXIT_DELAY_MS;

		if (m_Host)
			m_Host.BCL_RemoveFollower(this);

		m_Host = null;
		m_iHostID = RplId.Invalid();
		Replication.BumpMe();
		DetachFromCarry();

		// The body has to arrive next to the litter before it goes limp
		if (IsBearer())
			Terminate();
		else if (CanLetGo())
			GetGame().GetCallqueue().CallLater(Terminate, CASUALTY_EXIT_DELAY_MS);
		else
			GetGame().GetCallqueue().CallLater(Terminate, liftOff);
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: nobody could let go for them, should their character stay for them to come back
	protected void OnPlayerLeftGame(int playerId, KickCauseCode cause, int timeout)
	{
		if (m_Host && IsBearer() && m_pPerformer && GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId) == m_pPerformer)
			Leave();
	}

	//------------------------------------------------------------------------------------------------
	//! The performer is being deleted
	void OnPerformerDeleted()
	{
		if (m_Host)
			m_Host.BCL_RemoveFollower(this);

		m_Host = null;
		m_pWatched = null;
		m_aCollisionLayers = null;
		if (!Replication.IsClient())
			GetGame().GetCallqueue().Call(SCR_EntityHelper.DeleteEntityAndChildren, this);
	}

	//------------------------------------------------------------------------------------------------
	void DetachFromCarry()
	{
		IEntity parent = GetParent();
		if (!parent)
			return;

		vector mat[4];
		GetWorldTransform(mat);
		parent.RemoveChild(this, true);

		// Stand upright on the ground
		vector forward = mat[2];
		forward[1] = 0;
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, forward, mat);
		vector position = mat[3];
		if (m_bHasExit)
			position = m_vExit;
		else if (!IsBearer())
			position = position + mat[0] * CASUALTY_EXIT_DISTANCE;

		position[1] = BCL_Ground.GetHeight(position, this);

		mat[3] = position;
		SetWorldTransform(mat);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_Leave()
	{
		if (CanLetGo())
			Leave();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnReleaseInput()
	{
		Rpc(RpcAsk_Leave);
	}

	//------------------------------------------------------------------------------------------------
	//! Somebody who is unconscious on the litter can not get up
	bool CanLetGo()
	{
		return m_pPerformer && m_pPerformer.GetCharacterController().GetLifeState() == ECharacterLifeState.ALIVE;
	}

	//------------------------------------------------------------------------------------------------
	//! Someone who wakes up or dies on the litter stays there
	override protected void OnPerformerLifeStateChanged(ECharacterLifeState previousLifeState, ECharacterLifeState newLifeState)
	{
		if (IsBearer())
			super.OnPerformerLifeStateChanged(previousLifeState, newLifeState);
	}

	//------------------------------------------------------------------------------------------------
	//! Release key for the player on the handle, and for a casualty who woke up
	protected void UpdateInput()
	{
		bool listen = m_Host && m_pPerformer && m_pPerformer == SCR_PlayerController.GetLocalControlledEntity() && CanLetGo();
		InputManager inputManager = GetGame().GetInputManager();
		if (listen)
			inputManager.ActivateContext("BCL_BearerContext");

		if (listen == m_bListening)
			return;

		m_bListening = listen;

		// They became a spectator or were given another character
		if (!listen && IsBearer() && m_Host && m_pPerformer && m_pPerformer != SCR_PlayerController.GetLocalControlledEntity())
			OnReleaseInput();

		if (listen)
			inputManager.AddActionListener("ACE_StopCarrying", EActionTrigger.DOWN, OnReleaseInput);
		else
			inputManager.RemoveActionListener("ACE_StopCarrying", EActionTrigger.DOWN, OnReleaseInput);
	}

	//------------------------------------------------------------------------------------------------
	//! Bearers and casualty stand too close to the leader, who would be pushed around by them.
	//! Runs on every machine, as the movement of the leader is simulated on their own.
	protected void UpdateCollision()
	{
		bool disable = m_Host && IsSeated();
		if (disable == (m_aCollisionLayers != null) || !m_pPerformer)
			return;

		Physics physics = m_pPerformer.GetPhysics();
		if (!physics)
			return;

		if (disable)
		{
			m_aCollisionLayers = {};
			for (int i, count = physics.GetNumGeoms(); i < count; i++)
			{
				m_aCollisionLayers.Insert(physics.GetGeomInteractionLayer(i));
			}

			// Bullets must only find the body. The capsule for walking stands upright wherever they lie.
			foreach (int part, int original : m_aCollisionLayers)
			{
				if (original & EPhysicsLayerDefs.CharCollide)
					physics.SetGeomInteractionLayer(part, EPhysicsLayerPresets.CharNoCollide);
				else
					physics.SetGeomInteractionLayer(part, EPhysicsLayerPresets.FireGeo);
			}

			return;
		}

		foreach (int geom, int layer : m_aCollisionLayers)
		{
			if (geom < physics.GetNumGeoms())
				physics.SetGeomInteractionLayer(geom, layer);
		}

		m_aCollisionLayers = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority: do not keep a place for someone who never took it
	protected void CheckOccupant(float timeSlice)
	{
		if (Replication.IsClient() || !m_Host)
			return;

		if (IsSeated())
		{
			m_bEntered = true;
			return;
		}

		m_fWaitTime += timeSlice;
		if (m_bEntered || m_fWaitTime > ENTER_TIMEOUT_S)
		{
			m_Host.BCL_RemoveFollower(this);
			m_Host = null;
			ClearCarriedState();
			if (!m_bEntered)
				SCR_EntityHelper.DeleteEntityAndChildren(this);

			return;
		}

		// The game sometimes refuses to seat somebody who has just come to rest
		m_fRetryTime += timeSlice;
		if (m_fRetryTime < ENTER_RETRY_S || !m_pPerformer || m_pPerformer.GetParent() || m_pPerformer.IsInVehicle())
			return;

		m_fRetryTime = 0;
		if (m_bBCL_Body)
			return;

		SCR_CompartmentAccessComponent access = SCR_CompartmentAccessComponent.Cast(m_pPerformer.FindComponent(SCR_CompartmentAccessComponent));
		if (access && !access.ACE_IsGettingIn())
			access.ACE_GetInVehicle(this);
	}

	//------------------------------------------------------------------------------------------------
	protected void ClearCarriedState()
	{
		if (Replication.IsClient() || !m_pPerformer || m_bCleared)
			return;

		m_bCleared = true;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(m_pPerformer.GetCharacterController());
		if (!controller)
			return;

		// Only our own mark
		if (IsBearer())
		{
			if (!controller.ACE_GetCarried() || controller.ACE_GetCarried() == m_Carried)
				controller.ACE_SetCarried(null);
		}
		else if (!controller.ACE_GetCarrier() || controller.ACE_GetCarrier() == m_Carried)
		{
			controller.ACE_SetCarrier(null);
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnCompartmentLeft()
	{
		if (m_Host)
			m_Host.BCL_RemoveFollower(this);

		m_Host = null;
		if (m_iHostID.IsValid())
		{
			m_iHostID = RplId.Invalid();
			Replication.BumpMe();
		}

		ClearCarriedState();
		super.OnCompartmentLeft();
	}

	//------------------------------------------------------------------------------------------------
	//! Only until everybody is in place, and for the player who may press the release key
	override protected void EOnFrame(IEntity owner, float timeSlice)
	{
		ResolveHost();
		ResolvePerformer();
		UpdateCollision();
		UpdateInput();
		CheckOccupant(timeSlice);
		bool waiting = m_iHostID.IsValid() && (!m_Host || (m_pPerformer && !IsSeated()));
		if (!waiting && !m_bListening)
			ClearEventMask(EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	void BCL_FollowerCompartment(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	void ~BCL_FollowerCompartment()
	{
		if (m_Host)
			m_Host.BCL_RemoveFollower(this);

		m_Host = null;
		UpdateCollision();
		WatchPerformer(null);
		if (GetGame() && GetGame().InPlayMode())
		{
			ClearCarriedState();
			SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
			if (gameMode)
				gameMode.GetOnPlayerDisconnected().Remove(OnPlayerLeftGame);
		}

		if (m_bListening && GetGame() && GetGame().GetInputManager())
			GetGame().GetInputManager().RemoveActionListener("ACE_StopCarrying", EActionTrigger.DOWN, OnReleaseInput);
	}
}
