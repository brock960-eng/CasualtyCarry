//------------------------------------------------------------------------------------------------
//! The dead. They have no physics and can not take a seat, so whatever holds them has them attached.
class BCL_Body
{
	protected static ref array<ACE_AnimationHelperCompartment> s_aWaiting;	//!< Holders whose body has not come into view yet

	//------------------------------------------------------------------------------------------------
	static bool IsDead(IEntity entity)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
		return character && character.GetCharacterController() && character.GetCharacterController().GetLifeState() == ECharacterLifeState.DEAD;
	}

	//------------------------------------------------------------------------------------------------
	//! Lies somewhere on its own and has come to rest
	static bool IsLoose(notnull SCR_ChimeraCharacter body)
	{
		return !body.GetParent() && !body.IsInVehicle() && !body.GetAnimationComponent().IsRagdollActive();
	}

	//------------------------------------------------------------------------------------------------
	static bool IsBagged(IEntity entity)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(entity);
		if (!character)
			return false;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		return controller && controller.BCL_IsBagged();
	}

	//------------------------------------------------------------------------------------------------
	//! Lay a body down. The way it lies may be different on every machine, so only the hips and the direction are given.
	//! \param[in] ground below the hips
	//! \param[in] yaw degrees, direction of the feet
	static void LayDown(notnull IEntity body, vector ground, float yaw)
	{
		vector feet = Vector(yaw, 0, 0).AnglesToVector();
		vector frame[4], transform[4];
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, feet, frame);
		frame[3] = ground;

		vector hips, direction;
		GetLine(body, hips, direction);
		bool lying = Math.AbsFloat(direction[1]) < 0.6;
		if (lying)
		{
			// Turn the whole body until its feet point there
			direction[1] = 0;
			float turn = yaw - direction.ToYaw();
			Math3D.AnglesToMatrix(Vector(turn, 0, 0), transform);
			transform[3] = ground + vector.Up * BCL_BodyPose.HIPS_HEIGHT - hips.Multiply3(transform);
		}
		else
		{
			Math3D.MatrixCopy(frame, transform);
		}

		// The dead keep their old origin otherwise
		body.SetWorldTransform(transform);
		body.SetOrigin(transform[3]);
		BringClothes(body);
		Settle(body);
		body.Update();
	}

	//------------------------------------------------------------------------------------------------
	//! Hips and the direction from the neck to the hips, in model space
	protected static void GetLine(notnull IEntity body, out vector hips, out vector direction)
	{
		// The way the game has it, bones that were just let go only follow in the next frame
		BCL_CharacterRig rig = new BCL_CharacterRig(body);
		rig.Begin(0);
		hips = rig.GetPosition(BCL_EBone.HIPS);
		direction = (hips - rig.GetPosition(BCL_EBone.NECK1)).Normalized();
	}

	//------------------------------------------------------------------------------------------------
	//! Straighten a body on the ground that is in a bag, or was still sitting or standing when it was let go
	static void Settle(notnull IEntity body, bool straighten = false)
	{
		if (System.IsConsoleApp() || body.GetParent())
			return;

		vector hips, direction;
		GetLine(body, hips, direction);
		vector world[4], frame[4];
		body.GetWorldTransform(world);
		direction = direction.Multiply3(world);
		bool upright = Math.AbsFloat(direction[1]) >= 0.6;
		if (!upright && !straighten && !IsBagged(body))
			return;

		vector feet = direction;
		if (upright)
			feet = world[2];

		feet[1] = 0;
		vector ground = hips.Multiply4(world);
		if (upright)
			ground = world[3];

		ground[1] = BCL_Ground.GetHeight(ground, body);

		// Follow the slope
		vector above = ground + feet.Normalized() * 0.8;
		vector below = ground - feet.Normalized() * 0.8;
		above[1] = BCL_Ground.GetHeight(above, body);
		below[1] = BCL_Ground.GetHeight(below, body);
		feet = (above - below).Normalized();
		vector up = BCL_CharacterRig.Cross(feet, BCL_CharacterRig.Cross(vector.Up, feet)).Normalized();
		BCL_CharacterRig.MatrixFromUpAndForward(up, feet, frame);
		frame[3] = vector.Lerp(above, below, 0.5);
		BCL_BodyPose.PoseLaidOut(new BCL_CharacterRig(body), frame);
	}

	//------------------------------------------------------------------------------------------------
	//! Vests and helmets of the dead stay where they are when the body is moved, until they are attached again
	static void BringClothes(notnull IEntity body)
	{
		array<IEntity> clothes = {};
		IEntity child = body.GetChildren();
		while (child)
		{
			if (child.GetPivot() == -1 && child.FindComponent(BaseLoadoutClothComponent))
				clothes.Insert(child);

			child = child.GetSibling();
		}

		vector local[4];
		foreach (IEntity cloth : clothes)
		{
			cloth.GetLocalTransform(local);
			body.RemoveChild(cloth, true);
			body.AddChild(cloth, -1);
			cloth.SetLocalTransform(local);
		}

		body.Update();
	}

	//------------------------------------------------------------------------------------------------
	//! Somebody who died in a seat never fell down, they keep the pose they got up with
	static void Straighten(IEntity body)
	{
		if (!body || body.GetParent())
			return;

		vector hips, direction;
		GetLine(body, hips, direction);
		direction = body.VectorToParent(direction);
		if (Math.AbsFloat(direction[1]) > 0.2)
			Settle(body, true);
	}

	//------------------------------------------------------------------------------------------------
	static void Wait(notnull ACE_AnimationHelperCompartment holder)
	{
		if (!s_aWaiting)
			s_aWaiting = {};

		if (!s_aWaiting.Contains(holder))
			s_aWaiting.Insert(holder);
	}

	//------------------------------------------------------------------------------------------------
	//! Somebody has come into view
	static void ResolveWaiting()
	{
		if (!s_aWaiting)
			return;

		for (int i = s_aWaiting.Count() - 1; i >= 0; i--)
		{
			ACE_AnimationHelperCompartment holder = s_aWaiting[i];
			if (!holder || holder.BCL_ResolveBody())
				s_aWaiting.Remove(i);
		}
	}
}

//------------------------------------------------------------------------------------------------
modded class ACE_AnimationHelperCompartment
{
	[RplProp()]
	protected bool m_bBCL_Body;		//!< The performer is dead and attached
	[RplProp(onRplName: "BCL_OnPutDown")]
	protected bool m_bBCL_PutDown;
	[RplProp()]
	protected vector m_vBCL_Ground;	//!< Where the body was laid down
	[RplProp()]
	protected float m_fBCL_Yaw;
	protected static const int BCL_FALLING_MS = 500;
	protected bool m_bBCL_Garbage;	//!< The body would have been cleaned up after some time

	//------------------------------------------------------------------------------------------------
	bool BCL_HoldsBody()
	{
		return m_bBCL_Body;
	}

	//------------------------------------------------------------------------------------------------
	override void Init(SCR_ChimeraCharacter performer)
	{
		m_bBCL_Body = BCL_Body.IsDead(performer);
		if (!m_bBCL_Body)
		{
			super.Init(performer);
			return;
		}

		SCR_GarbageSystem garbage = SCR_GarbageSystem.GetByEntityWorld(performer);
		if (garbage && garbage.IsInserted(performer))
			m_bBCL_Garbage = garbage.Withdraw(performer);

		m_pPerformer = performer;
		m_iPerformerID = Replication.FindItemId(performer);
		m_bInitDone = true;
		OnPerformerChanged();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnPerformerChanged()
	{
		if (!m_bBCL_Body)
			super.OnPerformerChanged();
		else if (!m_bBCL_PutDown && !BCL_ResolveBody())
			BCL_Body.Wait(this);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when there is nothing left to wait for
	bool BCL_ResolveBody()
	{
		if (m_bBCL_PutDown)
			return true;

		m_pPerformer = SCR_ChimeraCharacter.Cast(Replication.FindItem(m_iPerformerID));
		if (!m_pPerformer)
			return false;

		if (m_pPerformer.GetParent() != this)
		{
			if (m_pPerformer.GetParent())
				m_pPerformer.GetParent().RemoveChild(m_pPerformer, true);

			vector identity[4];
			Math3D.MatrixIdentity4(identity);
			AddChild(m_pPerformer, -1);
			m_pPerformer.SetLocalTransform(identity);
			BCL_Body.BringClothes(m_pPerformer);
		}

		// A body that is still falling here keeps falling, whatever it is attached to
		if (m_pPerformer.GetAnimationComponent().IsRagdollActive())
			GetGame().GetCallqueue().CallLater(BCL_AttachAgain, BCL_FALLING_MS);

		BCL_PoseBody();
		if (m_OnPerformerChanged)
			m_OnPerformerChanged.Invoke(m_pPerformer);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected void BCL_AttachAgain()
	{
		if (m_bBCL_PutDown || !m_pPerformer || m_pPerformer.GetParent() != this)
			return;

		RemoveChild(m_pPerformer, true);
		BCL_ResolveBody();
	}

	//------------------------------------------------------------------------------------------------
	//! Once is enough, the dead do not move on their own
	void BCL_PoseBody();

	//------------------------------------------------------------------------------------------------
	override void Terminate()
	{
		if (!m_bBCL_Body)
		{
			super.Terminate();
			return;
		}

		if (m_bBCL_PutDown)
			return;

		vector transform[4];
		GetWorldTransform(transform);
		m_vBCL_Ground = transform[3];
		m_vBCL_Ground[1] = BCL_Ground.GetHeight(m_vBCL_Ground, this);
		vector feet = transform[2];
		feet[1] = 0;
		m_fBCL_Yaw = feet.ToYaw();
		m_bBCL_PutDown = true;
		BCL_OnPutDown();
		Replication.BumpMe();
		OnCompartmentLeft();
	}

	//------------------------------------------------------------------------------------------------
	//! Everybody lets go of the body before its holder is deleted
	protected void BCL_OnPutDown()
	{
		if (!m_bBCL_PutDown || !m_pPerformer || m_pPerformer.GetParent() != this)
			return;

		RemoveChild(m_pPerformer, true);
		BCL_CharacterRig rig = new BCL_CharacterRig(m_pPerformer);
		rig.BCL_Reset();
		BCL_Body.LayDown(m_pPerformer, m_vBCL_Ground, m_fBCL_Yaw);
		if (Replication.IsClient())
			return;

		RplComponent rpl = RplComponent.Cast(m_pPerformer.FindComponent(RplComponent));
		if (rpl)
			rpl.ForceNodeMovement(GetOrigin());

		// Nobody goes to the trouble of a bag for a body that disappears
		SCR_GarbageSystem garbage = SCR_GarbageSystem.GetByEntityWorld(m_pPerformer);
		if (garbage && m_bBCL_Garbage && !BCL_Body.IsBagged(m_pPerformer))
			garbage.Insert(m_pPerformer);
	}
}

//------------------------------------------------------------------------------------------------
//! Carried over the shoulder or dragged by one person
modded class ACE_Carrying_HelperCompartment
{
	//------------------------------------------------------------------------------------------------
	override void BCL_PoseBody()
	{
		if (!m_bBCL_Body || !m_pPerformer || System.IsConsoleApp())
			return;

		ACE_CarriableAnimationHelperComponent carry = ACE_CarriableAnimationHelperComponent.Cast(FindComponent(ACE_CarriableAnimationHelperComponent));
		BCL_BodyPose.PoseHeld(new BCL_CharacterRig(m_pPerformer), carry && !carry.BCL_IsUpright());
	}
}

//------------------------------------------------------------------------------------------------
modded class ACE_Carrying_BaseUserAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(GetOwner());
		if (BCL_Body.IsDead(body))
			return body != user && BCL_Body.IsLoose(body);

		return super.CanBeShownScript(user);
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_CharacterControllerComponent
{
	//------------------------------------------------------------------------------------------------
	override protected bool ACE_Carrying_CanCarryOrDragCasualty(SCR_ChimeraCharacter casualty, out string cannotPerformReason)
	{
		if (BCL_Body.IsDead(casualty))
			return ACE_CanCarry(casualty, cannotPerformReason) && BCL_Body.IsLoose(casualty);

		return super.ACE_Carrying_CanCarryOrDragCasualty(casualty, cannotPerformReason);
	}
}
