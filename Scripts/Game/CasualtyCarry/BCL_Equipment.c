//------------------------------------------------------------------------------------------------
//! Tells carries when somebody puts on, takes off or changes clothes and weapons
class BCL_Equipment
{
	protected static ref ScriptInvokerEntity s_OnChanged;

	//------------------------------------------------------------------------------------------------
	static ScriptInvokerEntity GetOnChanged()
	{
		if (!s_OnChanged)
			s_OnChanged = new ScriptInvokerEntity();

		return s_OnChanged;
	}

	//------------------------------------------------------------------------------------------------
	static void Notify(IEntity character)
	{
		if (s_OnChanged && character)
			s_OnChanged.Invoke(character);
	}
}
