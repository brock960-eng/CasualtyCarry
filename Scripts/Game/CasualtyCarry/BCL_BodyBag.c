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
		array<string> names = {"head", "chest", "hips", "thighs", "calves"};
		foreach (string name : names)
		{
			TNodeId bone = animation.GetBoneIndex(name);
			vector rest[4];
			animation.GetBoneMatrix(bone, rest);
			m_aBones.Insert(bone);
			for (int i; i < 4; i++)
				m_aRest.Insert(rest[i]);
		}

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
	//! A body has been posed
	static void OnPosed(IEntity body, notnull BCL_CharacterRig rig)
	{
		if (!s_aBags)
			return;

		foreach (BCL_BodyBag bag : s_aBags)
		{
			if (bag.m_Body == body)
			{
				bag.Follow(rig);
				return;
			}
		}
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
		m_Model.Update();
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] joint where the body has it
	//! \param[in] along towards the feet
	//! \param[in] rest place of the joint along the model
	protected void SetBone(int index, vector joint, vector along, vector right, float rest)
	{
		vector movement[4], bind[4], pose[4], offset[4];
		vector up = BCL_CharacterRig.Cross(along, right).Normalized();
		BCL_CharacterRig.MatrixFromUpAndForward(up, along, movement);
		movement[3] = joint - Vector(0, HEIGHT, rest).Multiply3(movement);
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

		m_bBCL_Bagged = bagged;
		BCL_OnBagged();
		Replication.BumpMe();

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
		BCL_Body.Settle(GetOwner());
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
	override bool CanBeShownScript(IEntity user)
	{
		return IsReady(user) && BCL_Body.IsBagged(GetOwner());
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
	override bool CanBePerformedScript(IEntity user)
	{
		return !BCL_Body.IsBagged(GetOwner()) && super.CanBePerformedScript(user);
	}
}
