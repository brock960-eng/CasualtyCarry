//------------------------------------------------------------------------------------------------
class BCL_Ground
{
	protected static const float TRACE_UP = 0.7;
	protected static const float TRACE_DOWN = 1.6;
	protected static ref TraceParam s_Trace;

	//------------------------------------------------------------------------------------------------
	//! Height of the walkable surface at a position, ignores characters and what is attached to them
	//! \param lift how much further up to start looking
	//! \return height of the position itself if there is no ground in reach
	static float GetHeight(vector position, IEntity exclude = null, float lift = 0)
	{
		BaseWorld world = GetGame().GetWorld();
		if (!s_Trace)
			s_Trace = new TraceParam();

		TraceParam trace = s_Trace;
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
	//! Neither characters nor what is carried
	static bool FilterEntity(notnull IEntity entity, vector start = "0 0 0", vector dir = "0 0 0")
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

//------------------------------------------------------------------------------------------------
//! Ground below something that often stays in place, such as a foot. Only looks again once it has moved.
class BCL_GroundProbe
{
	protected vector m_vPosition;
	protected float m_fHeight;
	protected bool m_bHasHeight;

	protected static const float STEP = 0.01;

	//------------------------------------------------------------------------------------------------
	float GetHeight(vector position, IEntity exclude = null, float lift = 0)
	{
		if (m_bHasHeight && vector.DistanceSq(position, m_vPosition) < STEP * STEP)
			return m_fHeight;

		m_vPosition = position;
		m_fHeight = BCL_Ground.GetHeight(position, exclude, lift);
		m_bHasHeight = true;
		return m_fHeight;
	}
}
