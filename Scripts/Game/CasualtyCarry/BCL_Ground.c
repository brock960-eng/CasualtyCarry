//------------------------------------------------------------------------------------------------
class BCL_Ground
{
	protected static const float TRACE_UP = 0.7;
	protected static const float TRACE_DOWN = 1.6;

	//------------------------------------------------------------------------------------------------
	//! Height of the walkable surface at a position, ignores characters and what is attached to them
	//! \param lift how much further up to start looking
	//! \return height of the position itself if there is no ground in reach
	static float GetHeight(vector position, IEntity exclude = null, float lift = 0)
	{
		BaseWorld world = GetGame().GetWorld();
		TraceParam trace = new TraceParam();
		trace.Start = position + vector.Up * (TRACE_UP + lift);
		trace.End = position - vector.Up * TRACE_DOWN;
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.LayerMask = EPhysicsLayerDefs.CharNoCollide;
		trace.Exclude = exclude;

		float fraction = world.TraceMove(trace, FilterEntity);
		if (fraction >= 1)
			return position[1];

		return vector.Lerp(trace.Start, trace.End, fraction)[1];
	}

	//------------------------------------------------------------------------------------------------
	protected static bool FilterEntity(notnull IEntity entity, vector start = "0 0 0", vector dir = "0 0 0")
	{
		while (entity)
		{
			if (ChimeraCharacter.Cast(entity) || entity.FindComponent(ACE_CarriableEntityComponent))
				return false;

			entity = entity.GetParent();
		}

		return true;
	}
}
