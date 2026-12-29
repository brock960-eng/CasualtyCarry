//------------------------------------------------------------------------------------------------
class BCL_FollowerCompartmentClass : ACE_AnimationHelperCompartmentClass
{
}

//------------------------------------------------------------------------------------------------
//! Holds a bearer or a casualty who is moved along by a carry.
//! Every machine attaches it to the carried object on its own, only the assignment is replicated.
class BCL_FollowerCompartment : ACE_AnimationHelperCompartment
{
	[RplProp()]
	protected RplId m_iHostID;
	[RplProp()]
	protected int m_iSlot = -1;

	protected ACE_CarriableEntityComponent m_Host;
	protected bool m_bEntered;
	protected bool m_bListening;
	protected bool m_bCleared;	//!< They may carry something else by the time the seat is gone
	protected float m_fWaitTime;
	protected ref array<int> m_aCollisionLayers;	//!< Of the performer, before they were seated

	protected static const float ENTER_TIMEOUT_S = 6;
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

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(m_pPerformer.GetCharacterController());
		if (!controller)
			return;

		if (IsBearer())
			controller.ACE_SetCarried(host.GetOwner());
		else
			controller.ACE_SetCarrier(host.GetOwner());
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
	//! Authority: the performer leaves the carry
	void Leave()
	{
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
			GetGame().GetCallqueue().CallLater(Terminate, CASUALTY_LIFT_OFF_DELAY_MS);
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
		if (!IsBearer())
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
		bool disable = m_Host && m_pPerformer && m_pPerformer.GetParent() == this;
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

			physics.SetInteractionLayer(EPhysicsLayerPresets.FireGeo);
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

		if (m_pPerformer && m_pPerformer.GetParent() == this)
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
		}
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

		if (IsBearer())
			controller.ACE_SetCarried(null);
		else
			controller.ACE_SetCarrier(null);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnCompartmentLeft()
	{
		if (m_Host)
			m_Host.BCL_RemoveFollower(this);

		m_Host = null;
		ClearCarriedState();
		super.OnCompartmentLeft();
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnFrame(IEntity owner, float timeSlice)
	{
		if (m_Host && !m_iHostID.IsValid())
		{
			m_Host.BCL_RemoveFollower(this);
			m_Host = null;
			DetachFromCarry();
		}

		ResolveHost();
		UpdateCollision();
		UpdateInput();
		CheckOccupant(timeSlice);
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

		if (m_bListening && GetGame() && GetGame().GetInputManager())
			GetGame().GetInputManager().RemoveActionListener("ACE_StopCarrying", EActionTrigger.DOWN, OnReleaseInput);
	}
}
