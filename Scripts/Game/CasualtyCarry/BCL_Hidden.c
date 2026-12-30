//------------------------------------------------------------------------------------------------
//! Hides an entity with everything attached to it. Shows only what it has hidden itself.
class BCL_Hidden
{
	protected IEntity m_Root;
	protected ref array<IEntity> m_aParts = {};

	//------------------------------------------------------------------------------------------------
	void BCL_Hidden(notnull IEntity root)
	{
		m_Root = root;
		Hide(root);
	}

	//------------------------------------------------------------------------------------------------
	IEntity GetRoot()
	{
		return m_Root;
	}

	//------------------------------------------------------------------------------------------------
	protected void Hide(notnull IEntity entity)
	{
		if (entity.GetFlags() & EntityFlags.VISIBLE)
		{
			entity.ClearFlags(EntityFlags.VISIBLE, false);
			m_aParts.Insert(entity);
		}

		IEntity child = entity.GetChildren();
		while (child)
		{
			Hide(child);
			child = child.GetSibling();
		}
	}

	//------------------------------------------------------------------------------------------------
	void Show()
	{
		// Somebody may have put it into a bag in the meantime
		bool stored = m_Root && !m_aParts.IsEmpty() && IsStored();
		foreach (IEntity part : m_aParts)
		{
			if (part)
				part.SetFlags(EntityFlags.VISIBLE, false);
		}

		m_aParts.Clear();
		if (stored)
			InventoryItemComponent.Cast(m_Root.FindComponent(InventoryItemComponent)).HideOwner();
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsStored()
	{
		InventoryItemComponent item = InventoryItemComponent.Cast(m_Root.FindComponent(InventoryItemComponent));
		if (!item || !item.GetParentSlot())
			return false;

		BaseInventoryStorageComponent storage = item.GetParentSlot().GetStorage();
		return SCR_UniversalInventoryStorageComponent.Cast(storage) != null;
	}
}
