//------------------------------------------------------------------------------------------------
//! Shows a body bag in place of a body. It bends with the body, so that it can be dragged, carried and
//! put on a litter like any other. Purely visual, every machine has its own.
class BCL_BodyBag
{
	protected static const ResourceName MODEL = "{6BC1A77E0D2F3005}Assets/CasualtyCarry/BodyBag/BCL_BodyBag.xob";
	protected static ref array<BCL_BodyBag> s_aBags;

	protected IEntity m_Body;
	protected IEntity m_Model;
	protected ref BCL_Hidden m_Hidden;
	protected ref array<TNodeId> m_aBones = {};
	protected ref array<vector> m_aRest = {};	//!< Four vectors for each bone

	protected ref array<vector> m_aMovement = {};	//!< Four vectors for each of the first bones
	protected ref array<vector> m_aGrips = {};		//!< Hands at the straps, in the world
	protected ref array<vector> m_aGripAxes = {};	//!< Of the fists, from the little finger to the thumb
	protected ref array<float> m_aHeld = {};
	protected bool m_bHandsLater;					//!< Those who hold the straps are posed after the body
	protected float m_fHanging;						//!< How far the free straps hang down

	protected static const int STRAPS = 10;
	protected static const int FIRST_BASE = 5;		//!< Bones of the seams the straps are sewn to
	protected static const int FIRST_STRAP = 15;
	protected static const int FIRST_TIP = 25;		//!< Where both legs of a strap meet the rolled grip
	protected static const float TAUT = 0.97;		//!< Length of a strap with its loop open
	protected static const float GRIP_HALF = 0.046;	//!< Of the loop while a fist is in it

	// Joints of the model, which lies on its back with the feet at the front
	protected static const float HEIGHT = 0.12;
	protected static const float NECK = -0.55;
	protected static const float KNEE = 0.47;

	//------------------------------------------------------------------------------------------------
	void BCL_BodyBag(notnull IEntity body)
	{
		m_Body = body;
		Resource resource = Resource.Load(MODEL);
		if (!resource || !resource.IsValid())
			return;

		m_Hidden = new BCL_Hidden(body);
		m_Model = GetGame().SpawnEntity(GenericEntity, body.GetWorld());
		m_Model.SetObject(resource.GetResource().ToVObject(), "");
		body.AddChild(m_Model, -1);
		Animation animation = m_Model.GetAnimation();
		array<string> names = {
			"head", "chest", "hips", "thighs", "calves",
			"rim_l0", "rim_r0", "rim_l1", "rim_r1", "rim_l2", "rim_r2", "corner_head_l", "corner_head_r", "corner_foot_l", "corner_foot_r",
			"side_l0", "side_r0", "side_l1", "side_r1", "side_l2", "side_r2", "end_head_l", "end_head_r", "end_foot_l", "end_foot_r"
		};
		for (int strap; strap < STRAPS; strap++)
		{
			names.Insert(names[FIRST_STRAP + strap] + "_a");
			names.Insert(names[FIRST_STRAP + strap] + "_b");
		}

		foreach (string name : names)
		{
			TNodeId bone = animation.GetBoneIndex(name);
			vector rest[4];
			animation.GetBoneMatrix(bone, rest);
			m_aBones.Insert(bone);
			for (int i; i < 4; i++)
				m_aRest.Insert(rest[i]);
		}

		m_aMovement.Resize(FIRST_BASE * 4);
		m_aGrips.Resize(STRAPS);
		m_aGripAxes.Resize(STRAPS);
		m_aHeld.Resize(STRAPS);
		if (!s_aBags)
			s_aBags = {};

		s_aBags.Insert(this);
		Follow(new BCL_CharacterRig(body));
	}

	//------------------------------------------------------------------------------------------------
	void ~BCL_BodyBag()
	{
		if (s_aBags)
			s_aBags.RemoveItem(this);

		if (m_Model)
			SCR_EntityHelper.DeleteEntityAndChildren(m_Model);

		if (m_Body && m_Hidden)
			m_Hidden.Show();
	}

	//------------------------------------------------------------------------------------------------
	static BCL_BodyBag Get(IEntity body)
	{
		if (!s_aBags)
			return null;

		foreach (BCL_BodyBag bag : s_aBags)
		{
			if (bag.m_Body == body)
				return bag;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] right side of the body, seen from its feet to its head it is on the other side
	static int GetStrap(bool atHead, bool right, bool atSide)
	{
		int strap = 4;
		if (atHead && atSide)
			strap = 0;
		else if (atHead)
			strap = 6;
		else if (!atSide)
			strap = 8;

		if (right)
			strap++;

		return strap;
	}

	//------------------------------------------------------------------------------------------------
	//! Call before posing the body, and FollowHands afterwards
	void ClearGrips(float hanging)
	{
		m_bHandsLater = true;
		m_fHanging = hanging;
		foreach (int i, float held : m_aHeld)
			m_aHeld[i] = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] hand middle of the fist, in the world
	//! \param[in] axis the grip runs through the fist this way
	void SetGrip(int strap, vector hand, vector axis, float held)
	{
		if (held < m_aHeld[strap])
			return;

		m_aGripAxes[strap] = axis;
		m_aGrips[strap] = hand;
		m_aHeld[strap] = held;
	}

	//------------------------------------------------------------------------------------------------
	//! Something was taken off the body
	static void ShowItem(IEntity body, IEntity item)
	{
		BCL_BodyBag bag = Get(body);
		if (bag && item && bag.m_Hidden)
			bag.m_Hidden.Forget(item);
	}

	//------------------------------------------------------------------------------------------------
	//! A body has been posed
	static void OnPosed(IEntity body, notnull BCL_CharacterRig rig)
	{
		BCL_BodyBag bag = Get(body);
		if (bag)
			bag.Follow(rig);
	}

	//------------------------------------------------------------------------------------------------
	protected void Follow(notnull BCL_CharacterRig rig)
	{
		if (!m_Model)
			return;

		vector pelvis[4], chest[4];
		rig.GetMatrix(BCL_EBone.HIPS, pelvis);
		rig.GetMatrix(BCL_EBone.SPINE5, chest);
		vector hips = pelvis[3];
		vector neck = rig.GetPosition(BCL_EBone.NECK1);
		vector head = rig.GetPosition(BCL_EBone.HEAD);
		vector knees = vector.Lerp(rig.GetPosition(BCL_EBone.L_LEG + 2), rig.GetPosition(BCL_EBone.R_LEG + 2), 0.5);
		vector feet = vector.Lerp(rig.GetPosition(BCL_EBone.L_LEG + 4), rig.GetPosition(BCL_EBone.R_LEG + 4), 0.5);
		vector back = (hips - neck).Normalized();
		vector thighs = (knees - hips).Normalized();
		SetBone(0, neck, neck - head, chest[0], NECK);
		SetBone(1, neck, back, chest[0], NECK);
		SetBone(2, hips, back + thighs, pelvis[0], 0);
		SetBone(3, knees, thighs, pelvis[0], KNEE);
		SetBone(4, knees, feet - knees, pelvis[0], KNEE);
		if (!m_bHandsLater)
			FollowHands();
	}

	//------------------------------------------------------------------------------------------------
	//! Straps go to the hands, which are posed after the body
	void FollowHands()
	{
		if (!m_Model)
			return;

		m_bHandsLater = false;
		for (int i; i < STRAPS; i++)
			SetStrap(i);

		m_Model.Update();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] joint where the body has it
	//! \param[in] along towards the feet
	//! \param[in] rest place of the joint along the model
	protected void SetBone(int index, vector joint, vector along, vector right, float rest)
	{
		vector movement[4];
		vector up = BCL_CharacterRig.Cross(along, right).Normalized();
		BCL_CharacterRig.MatrixFromUpAndForward(up, along, movement);
		movement[3] = joint - Vector(0, HEIGHT, rest).Multiply3(movement);
		for (int i; i < 4; i++)
			m_aMovement[index * 4 + i] = movement[i];

		ApplyMovement(index, movement);
	}

	//------------------------------------------------------------------------------------------------
	//! The seam below a strap follows the body until the strap is tight, the strap points to the hand
	protected void SetStrap(int strap)
	{
		// Where they are sewn on and point to, with the feet at the front
		int tip = FIRST_TIP + strap * 2;
		vector restA = m_aRest[tip * 4 + 3];
		vector restB = m_aRest[tip * 4 + 7];
		vector sewn = m_aRest[(FIRST_STRAP + strap) * 4 + 3];
		vector outward = (restA + restB) * 0.5 - sewn;
		float length = outward.Length() * TAUT;
		outward[1] = 0;
		outward.Normalize();
		int bone = 0;
		if (sewn[2] > 0.5)
			bone = 4;
		else if (sewn[2] > -0.5)
			bone = 2;

		vector movement[4], rest[4], current[4], identity[4], inverse[4];
		for (int i; i < 4; i++)
			movement[i] = m_aMovement[bone * 4 + i];

		vector place = sewn.Multiply4(movement);
		vector direction = vector.Lerp(outward, outward * 0.25 - vector.Up, m_fHanging).Multiply3(movement).Normalized();
		float held = m_aHeld[strap];
		if (held > 0)
		{
			vector hand = m_Body.CoordToLocal(m_aGrips[strap]);
			vector line = hand - place;
			float distance = line.Length();
			if (distance > length)
			{
				vector shift = line * ((1 - length / distance) * held);
				movement[3] = movement[3] + shift;
				place = place + shift;
			}

			direction = vector.Lerp(direction, (hand - place).Normalized(), held).Normalized();
		}

		ApplyMovement(FIRST_BASE + strap, movement);

		// Edges of the strap stay level with the bag
		vector across = BCL_CharacterRig.Cross(vector.Up, outward);
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, outward, rest);
		rest[3] = sewn;
		current[2] = direction;
		current[0] = BCL_CharacterRig.Perpendicular(across.Multiply3(movement), direction);
		current[1] = BCL_CharacterRig.Cross(current[2], current[0]);
		current[3] = place;
		Math3D.MatrixIdentity4(identity);
		Math3D.MatrixInvMultiply4(rest, identity, inverse);
		Math3D.MatrixMultiply4(current, inverse, movement);
		ApplyMovement(FIRST_STRAP + strap, movement);
		if (held <= 0)
		{
			ApplyMovement(tip, movement);
			ApplyMovement(tip + 1, movement);
			return;
		}

		// The loop opens around the fist
		vector grip = m_Body.CoordToLocal(m_aGrips[strap]);
		vector axis = m_Body.VectorToLocal(m_aGripAxes[strap]).Normalized();
		vector flat = (restA - restB).Normalized().Multiply3(movement);
		if (vector.Dot(axis, flat) < 0)
			axis = -axis;

		axis = vector.Lerp(flat, axis, held).Normalized();
		BCL_CharacterRig.MatrixFromUpAndForward(BCL_CharacterRig.Cross(outward, restA - restB).Normalized(), outward, rest);
		current[2] = BCL_CharacterRig.Perpendicular(direction, axis);
		current[0] = axis;
		if (vector.Dot(rest[0], restA - restB) < 0)
			current[0] = -axis;

		current[1] = BCL_CharacterRig.Cross(current[2], current[0]);
		vector open[4];
		for (int way = 1; way >= -1; way -= 2)
		{
			rest[3] = restA;
			if (way < 0)
				rest[3] = restB;

			current[3] = vector.Lerp(rest[3].Multiply4(movement), grip + axis * (way * GRIP_HALF), held);
			Math3D.MatrixInvMultiply4(rest, identity, inverse);
			Math3D.MatrixMultiply4(current, inverse, open);
			if (way > 0)
				ApplyMovement(tip, open);
			else
				ApplyMovement(tip + 1, open);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] movement from the model as it was built to where it is now
	protected void ApplyMovement(int index, vector movement[4])
	{
		vector bind[4], pose[4], offset[4];
		for (int i; i < 4; i++)
			bind[i] = m_aRest[index * 4 + i];

		Math3D.MatrixMultiply4(movement, bind, pose);
		Math3D.MatrixInvMultiply4(bind, pose, offset);
		m_Model.GetAnimation().SetBoneMatrix(m_Model, m_aBones[index], offset);
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_CharacterControllerComponent
{
	[RplProp(onRplName: "BCL_OnBagged")]
	protected bool m_bBCL_Bagged;
	protected bool m_bBCL_Garbage;		//!< Would have been cleaned up after some time
	protected ref BCL_BodyBag m_BCL_Bag;
	protected bool m_bBCL_Streamed;		//!< In view for long enough to hear what happens

	//------------------------------------------------------------------------------------------------
	bool BCL_IsBagged()
	{
		return m_bBCL_Bagged;
	}

	//------------------------------------------------------------------------------------------------
	//! Authority
	void BCL_SetBagged(bool bagged)
	{
		if (m_bBCL_Bagged == bagged)
			return;

		if (bagged)
			BCL_WriteName();

		m_bBCL_Bagged = bagged;
		BCL_OnBagged();
		Replication.BumpMe();

		if (bagged)
		{
			BCL_BodyBagComponent.Hold(GetOwner());
		}
		else
		{
			BCL_BodyBagComponent handles = BCL_BodyBagComponent.GetHolding(GetOwner());
			if (handles)
				handles.GiveUp();
		}

		// Nobody goes to the trouble of a bag for a body that disappears
		SCR_GarbageSystem garbage = SCR_GarbageSystem.GetByEntityWorld(GetOwner());
		if (!garbage)
			return;

		if (!bagged)
		{
			if (m_bBCL_Garbage)
				garbage.Insert(GetOwner());
		}
		else if (garbage.IsInserted(GetOwner()))
		{
			m_bBCL_Garbage = garbage.Withdraw(GetOwner());
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void BCL_OnBagged()
	{
		if (System.IsConsoleApp() || m_bBCL_Bagged == (m_BCL_Bag != null))
			return;

		m_BCL_Bag = null;
		if (!m_bBCL_Bagged)
			return;

		m_BCL_Bag = new BCL_BodyBag(GetOwner());
		BCL_PlayZip();
		BCL_Body.Settle(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	//! Not for those who come by later
	protected void BCL_PlayZip()
	{
		if (Replication.IsClient() && !m_bBCL_Streamed)
			return;

		vector transform[4], pelvis[4];
		GetOwner().GetWorldTransform(transform);
		Animation animation = GetOwner().GetAnimation();
		animation.GetBoneMatrix(animation.GetBoneIndex("Hips"), pelvis);
		vector hips = pelvis[3];
		transform[3] = hips.Multiply4(transform);
		AudioSystem.PlayEvent("{6BC1A77E0D2F8001}Sounds/CasualtyCarry/BCL_BodyBag.acp", "SOUND_BCL_ZIP", transform);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnDelete(IEntity owner)
	{
		m_BCL_Bag = null;
		super.OnDelete(owner);
	}
}

//------------------------------------------------------------------------------------------------
class BCL_PrefabPredicate : InventorySearchPredicate
{
	protected ResourceName m_sPrefab;

	//------------------------------------------------------------------------------------------------
	void BCL_PrefabPredicate(ResourceName prefab)
	{
		m_sPrefab = prefab;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool IsMatch(BaseInventoryStorageComponent storage, IEntity item, array<GenericComponent> queriedComponents, array<BaseItemAttributeData> queriedAttributes)
	{
		return item.GetPrefabData() && item.GetPrefabData().GetPrefabName() == m_sPrefab;
	}
}

//------------------------------------------------------------------------------------------------
//! On a body that lies on the ground
class BCL_PutInBagUserAction : ScriptedUserAction
{
	[Attribute("{6BC1A77E0D2F2005}Prefabs/Items/Equipment/BCL_BodyBag.et", UIWidgets.ResourceNamePicker, desc: "Item", params: "et")]
	protected ResourceName m_sBagPrefab;

	//------------------------------------------------------------------------------------------------
	protected bool IsReady(IEntity user)
	{
		SCR_ChimeraCharacter body = SCR_ChimeraCharacter.Cast(GetOwner());
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		return character && !character.IsInVehicle() && BCL_Body.IsDead(body) && BCL_Body.IsLoose(body);
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity FindBag(IEntity user)
	{
		SCR_InventoryStorageManagerComponent inventory = SCR_InventoryStorageManagerComponent.Cast(user.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inventory)
			return null;

		return inventory.FindItem(new BCL_PrefabPredicate(m_sBagPrefab), EStoragePurpose.PURPOSE_ANY);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return IsReady(user) && !BCL_Body.IsBagged(GetOwner()) && FindBag(user);
	}

	//------------------------------------------------------------------------------------------------
	//! They kneel down for it
	override void OnActionStart(IEntity pUserEntity)
	{
		SCR_ChimeraCharacter user = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!user || user != SCR_PlayerController.GetLocalControlledEntity())
			return;

		CharacterControllerComponent controller = user.GetCharacterController();
		if (controller && controller.GetStance() == ECharacterStance.STAND)
			controller.SetStanceChange(ECharacterStanceChange.STANCECHANGE_TOCROUCH);
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		super.PerformAction(pOwnerEntity, pUserEntity);
		if (!IsReady(pUserEntity) || BCL_Body.IsBagged(pOwnerEntity))
			return;

		IEntity bag = FindBag(pUserEntity);
		if (!bag)
			return;

		SCR_InventoryStorageManagerComponent.Cast(pUserEntity.FindComponent(SCR_InventoryStorageManagerComponent)).TryDeleteItem(bag);
		SCR_CharacterControllerComponent.Cast(SCR_ChimeraCharacter.Cast(pOwnerEntity).GetCharacterController()).BCL_SetBagged(true);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}

//------------------------------------------------------------------------------------------------
class BCL_OpenBagUserAction : BCL_PutInBagUserAction
{
	//------------------------------------------------------------------------------------------------
	override protected bool IsReady(IEntity user)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		return character && !character.IsInVehicle() && BCL_Body.IsDead(GetOwner()) && BCL_BodyBagComponent.IsResting(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return IsReady(user) && BCL_Body.IsBagged(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = BCL_NameTagUserAction.AddName("Take out of body bag", GetOwner());
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The bag goes back to the user, or on the ground when they have no room for it
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!CanBeShownScript(pUserEntity))
			return;

		SCR_CharacterControllerComponent.Cast(SCR_ChimeraCharacter.Cast(pOwnerEntity).GetCharacterController()).BCL_SetBagged(false);
		SCR_InventoryStorageManagerComponent inventory = SCR_InventoryStorageManagerComponent.Cast(pUserEntity.FindComponent(SCR_InventoryStorageManagerComponent));
		if (inventory && inventory.TrySpawnPrefabToStorage(m_sBagPrefab))
			return;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		vector position = pUserEntity.GetOrigin();
		position[1] = BCL_Ground.GetHeight(position, pUserEntity) + 0.05;
		params.Transform[3] = position;
		GetGame().SpawnEntityPrefab(Resource.Load(m_sBagPrefab), pUserEntity.GetWorld(), params);
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_LootDeadBodyAction
{
	//------------------------------------------------------------------------------------------------
	//! The bag is opened a bit for it, unless somebody carries it
	override bool CanBePerformedScript(IEntity user)
	{
		if (BCL_Body.IsBagged(GetOwner()) && !BCL_BodyBagComponent.IsResting(GetOwner()))
			return false;

		return super.CanBePerformedScript(user);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (!BCL_Body.IsBagged(GetOwner()))
			return super.GetActionNameScript(outName);

		outName = "Take gear out of body bag";
		return true;
	}
}
