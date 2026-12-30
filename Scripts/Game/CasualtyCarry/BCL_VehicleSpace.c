//------------------------------------------------------------------------------------------------
//! Finds room for a litter or a body bag on the floor of any vehicle that has seats for passengers.
//! Only looks when somebody loads something.
class BCL_VehicleSpace
{
	protected static const float STEP_ASIDE = 0.1;
	protected static const float STEP_ALONG = 0.15;
	protected static const float TIGHT_ASIDE = 0.2;
	protected static const float TIGHT_ALONG = 0.9;
	protected static const float MARGIN_ASIDE = 0.3;
	protected static const float MARGIN_ALONG = 0.9;
	protected static const float SEARCH_UP = 0.6;		//!< Above a seat
	protected static const float SEARCH_DOWN = 1.3;
	protected static const float UNEVEN = 0.08;
	protected static const int ENDS = 3;				//!< Points to rest on in each half
	protected static const float BESIDE = 0.32;		//!< From the middle, so that two lie next to each other
	protected static const float ABOVE_SEAT = 0.12;	//!< Highest floor, compared to where people sit
	protected static const float CLEARANCE = 0.1;		//!< Above the floor, for ribs and rails
	protected static const float EXIT_DISTANCE = 1;
	protected static const float GRID = 0.05;			//!< Points closer to each other than this are the same
	protected static const float NO_FLOOR = -1000;
	protected static const float QUERY_INTERVAL_MS = 500;
	protected static const float MAX_SPEED = 1;

	protected static IEntity s_Vehicle;		//!< Result and target of the last query
	protected static IEntity s_Found;
	protected static vector s_vQueried;
	protected static float s_fQueryTime = -10000;
	protected static float s_fClosest;

	//------------------------------------------------------------------------------------------------
	//! Closest one that stands still and can take something. Called while somebody looks at an action, so it is remembered for a moment.
	static IEntity FindVehicle(vector position, float radius)
	{
		BaseWorld world = GetGame().GetWorld();
		float time = world.GetWorldTime();
		if (time - s_fQueryTime < QUERY_INTERVAL_MS && time >= s_fQueryTime && vector.DistanceSq(position, s_vQueried) < 0.01)
			return s_Vehicle;

		s_fQueryTime = time;
		s_vQueried = position;
		s_Found = null;
		s_fClosest = float.MAX;
		world.QueryEntitiesBySphere(position, radius, OnFound, null, EQueryEntitiesFlags.DYNAMIC | EQueryEntitiesFlags.WITH_OBJECT);
		s_Vehicle = s_Found;
		return s_Vehicle;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool OnFound(IEntity entity)
	{
		Vehicle vehicle = Vehicle.Cast(SCR_EntityHelper.GetMainParent(entity, true));
		if (!vehicle || vehicle == s_Found || !IsUsable(vehicle))
			return true;

		float distance = vector.DistanceSq(vehicle.GetOrigin(), s_vQueried);
		if (distance >= s_fClosest)
			return true;

		s_Found = vehicle;
		s_fClosest = distance;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool IsUsable(notnull IEntity vehicle)
	{
		Physics physics = vehicle.GetPhysics();
		if (physics && physics.GetVelocity().LengthSq() > MAX_SPEED * MAX_SPEED)
			return false;

		SCR_DamageManagerComponent damage = SCR_DamageManagerComponent.GetDamageManager(vehicle);
		if (damage && damage.GetState() == EDamageState.DESTROYED)
			return false;

		array<vector> seats = {};
		return GetSeats(vehicle, seats) > 1;
	}

	//------------------------------------------------------------------------------------------------
	//! Of passengers, in terms of the vehicle
	protected static int GetSeats(notnull IEntity vehicle, notnull array<vector> seats)
	{
		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (!manager)
			return 0;

		array<BaseCompartmentSlot> slots = {};
		manager.GetCompartments(slots);
		vector seat[4];
		foreach (BaseCompartmentSlot slot : slots)
		{
			if (slot.GetType() != ECompartmentType.CARGO || !slot.GetPassengerPointInfo())
				continue;

			slot.GetPassengerPointInfo().GetWorldTransform(seat);
			seats.Insert(vehicle.CoordToLocal(seat[3]));
		}

		return seats.Count();
	}

	//------------------------------------------------------------------------------------------------
	protected static bool FilterVehicle(notnull IEntity entity, vector start = "0 0 0", vector dir = "0 0 0")
	{
		return BCL_Ground.FilterEntity(entity, start, dir);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] height in terms of the vehicle, where to start
	//! \return false when there is no floor of the vehicle
	protected static bool GetFloor(notnull IEntity vehicle, notnull TraceParam trace, notnull map<int, float> known, float x, float z, float height, out float floor)
	{
		// Most points are needed again for the next places
		int column = Math.Round(x / GRID);
		int row = Math.Round(z / GRID);
		int level = Math.Round(height / GRID);
		int key = ((level + 200) * 1000 + column + 500) * 2000 + row + 1000;
		if (known.Find(key, floor))
			return floor != NO_FLOOR;

		x = column * GRID;
		z = row * GRID;
		height = level * GRID;
		trace.Start = vehicle.CoordToParent(Vector(x, height + SEARCH_UP, z));
		trace.End = vehicle.CoordToParent(Vector(x, height - SEARCH_DOWN, z));
		trace.TraceEnt = null;
		float share = vehicle.GetWorld().TraceMove(trace, FilterVehicle);
		if (share <= 0 || share >= 1 || !trace.TraceEnt || SCR_EntityHelper.GetMainParent(trace.TraceEnt, true) != vehicle)
		{
			known.Insert(key, NO_FLOOR);
			return false;
		}

		floor = height + SEARCH_UP - share * (SEARCH_UP + SEARCH_DOWN);
		known.Insert(key, floor);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] half size of what is loaded, lengthwise along Z
	//! \param[in] from where it is now, it goes in with the same end first
	static bool Find(notnull IEntity vehicle, vector half, vector from, out vector local[4])
	{
		array<vector> seats = {};
		if (GetSeats(vehicle, seats) == 0)
			return false;

		vector low = seats[0];
		vector high = seats[0];
		foreach (vector seat : seats)
		{
			for (int axis; axis < 3; axis++)
			{
				low[axis] = Math.Min(low[axis], seat[axis]);
				high[axis] = Math.Max(high[axis], seat[axis]);
			}
		}

		array<vector> taken = {};
		GetTaken(vehicle, taken);
		array<BCL_LitterComponent> others = {};
		BCL_LitterComponent.GetStowedIn(vehicle, others);
		TraceParam trace = new TraceParam();
		trace.Flags = TraceFlags.ENTS;
		trace.LayerMask = EPhysicsLayerPresets.Projectile;	// Not every vehicle has a floor for characters
		map<int, float> known = new map<int, float>();
		bool found;
		float best;
		for (int attempt; attempt < 4; attempt++)
		{
			// A narrow aisle will do when there is nothing better, straps and edges may touch the seats
			if (attempt == 2)
			{
				if (found)
					break;

				half = Vector(Math.Min(half[0], TIGHT_ASIDE), half[1], Math.Min(half[2], TIGHT_ALONG));
			}

			int turned = attempt % 2;
			vector size = half;
			if (turned == 1)
				size = Vector(half[2], half[1], half[0]);

			for (float z = high[2] + MARGIN_ALONG; z >= low[2] - MARGIN_ALONG; z -= STEP_ALONG)
			{
				for (float x = 0; x <= Math.Max(high[0], -low[0]) + MARGIN_ASIDE; x += STEP_ASIDE)
				{
					for (int side = -1; side < 2; side += 2)
					{
						if (x == 0 && side > 0)
							continue;

						// Along the vehicle and to the front, so that there is room for the next one
						float score = z * 0.3 - Math.AbsFloat(x - BESIDE * (1 - turned)) - turned;
						if (found && score <= best)
							continue;

						float floor, uneven;
						if (!IsRoom(vehicle, trace, known, seats, taken, others, x * side, z, size, floor, uneven))
							continue;

						// Rather on the floor than on seats
						score -= uneven * 3;
						if (found && score <= best)
							continue;

						found = true;
						best = score;
						Math3D.AnglesToMatrix(Vector(turned * 90, 0, 0), local);
						local[3] = Vector(x * side, floor, z);
					}
				}
			}
		}

		// Do not turn it round on the way in
		if (found)
		{
			vector outside = vehicle.CoordToLocal(from);
			if (vector.Dot(outside - local[3], local[2]) > 0 && Math.AbsFloat(local[2][0]) > 0.5)
			{
				local[0] = -local[0];
				local[2] = -local[2];
			}
		}

		return found;
	}

	//------------------------------------------------------------------------------------------------
	protected static float GetOffset(int along, int across, vector size, bool sideways)
	{
		if (sideways)
			return across * Math.Min(size[0], size[2]) * 0.8;

		return along * Math.Max(size[0], size[2]) * 0.92 / ENDS;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] uneven height between the lowest point below and where it rests
	protected static bool IsRoom(notnull IEntity vehicle, notnull TraceParam trace, notnull map<int, float> known, notnull array<vector> seats, notnull array<vector> taken, notnull array<BCL_LitterComponent> others, float x, float z, vector size, out float floor, out float uneven)
	{
		// Next to others
		vector other[4];
		foreach (BCL_LitterComponent litter : others)
		{
			if (!litter.GetStowedTransform(vehicle, other))
				continue;

			vector half = litter.GetHalfSize();
			float aside = half[0];
			float along = half[2];
			if (Math.AbsFloat(other[2][0]) > 0.5)
			{
				aside = half[2];
				along = half[0];
			}

			if (Math.AbsFloat(other[3][0] - x) < aside + size[0] && Math.AbsFloat(other[3][2] - z) < along + size[2])
				return false;
		}

		foreach (vector place : taken)
		{
			if (Math.AbsFloat(place[0] - x) < size[0] + 0.1 && Math.AbsFloat(place[2] - z) < size[2] + 0.1)
				return false;
		}

		// In the room of the passengers, not on the bonnet
		float height;
		float closest = float.MAX;
		foreach (vector seat : seats)
		{
			float distance = Math.Max(Math.AbsFloat(seat[0] - x) - size[0], 0) + Math.Max(Math.AbsFloat(seat[2] - z) - size[2], 0);
			if (distance >= closest)
				continue;

			closest = distance;
			height = seat[1];
		}

		if (closest > 0.8)
			return false;

		// It rests on the highest points, such as the floor or two rows of empty seats. Both halves need one.
		array<float> points = {};
		float lowest = float.MAX;
		floor = -float.MAX;
		bool lengthwise = size[2] > size[0];
		for (int step; step <= ENDS * 2; step++)
		{
			// The ends first, they are the most likely to stick out
			int i = ENDS - step / 2;
			if (step % 2 == 1)
				i = -i;

			for (int j = -1; j < 2; j++)
			{
				float point;
				if (!GetFloor(vehicle, trace, known, x + GetOffset(i, j, size, lengthwise), z + GetOffset(i, j, size, !lengthwise), height, point))
					return false;

				// Too high for the whole thing
				if (point > height + ABOVE_SEAT)
					return false;

				points.Insert(point);
				lowest = Math.Min(lowest, point);
				floor = Math.Max(floor, point);
			}
		}

		bool front, rear;
		foreach (int number, float point : points)
		{
			if (point < floor - UNEVEN)
				continue;

			if (number >= ENDS * 6)
				break;

			if (number / 3 % 2 == 0)
				front = true;
			else
				rear = true;
		}

		if (!front || !rear)
			return false;

		uneven = floor - lowest;

		// Nothing in the way, such as a bench
		TraceOBB box = new TraceOBB();
		vector world[4];
		vehicle.GetWorldTransform(world);
		for (int axis; axis < 3; axis++)
			box.Mat[axis] = world[axis];

		box.Flags = TraceFlags.ENTS;
		box.LayerMask = EPhysicsLayerPresets.Projectile;
		box.Start = vehicle.CoordToParent(Vector(x, floor + CLEARANCE + size[1], z));
		box.End = box.Start;
		box.Mins = Vector(-size[0], -size[1], -size[2]);
		box.Maxs = size;
		return vehicle.GetWorld().TracePosition(box, FilterVehicle) >= 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Where people sit, in terms of the vehicle
	protected static void GetTaken(notnull IEntity vehicle, notnull array<vector> taken)
	{
		SCR_BaseCompartmentManagerComponent manager = SCR_BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!manager)
			return;

		array<IEntity> occupants = {};
		manager.GetOccupants(occupants);
		foreach (IEntity occupant : occupants)
			taken.Insert(vehicle.CoordToLocal(occupant.GetOrigin()));
	}

	//------------------------------------------------------------------------------------------------
	//! On the ground behind the vehicle or next to it, whichever is closer to where it lies
	static void GetExit(notnull IEntity vehicle, notnull IEntity loaded, vector half, out vector exit[4])
	{
		vector mins, maxs;
		vehicle.GetBounds(mins, maxs);
		vector place = vehicle.CoordToLocal(loaded.GetOrigin());
		vector behind = Vector(place[0], 0, mins[2] - half[2] - 0.3);
		float right = maxs[0] + EXIT_DISTANCE;
		if (place[0] < 0)
			right = mins[0] - EXIT_DISTANCE;

		vector aside = Vector(right, 0, place[2]);
		vehicle.GetWorldTransform(exit);
		vector position = vehicle.CoordToParent(behind);
		if (vector.DistanceSq(aside, Vector(place[0], 0, place[2])) < vector.DistanceSq(behind, Vector(place[0], 0, place[2])))
			position = vehicle.CoordToParent(aside);

		vector forward = exit[2];
		forward[1] = 0;
		BCL_CharacterRig.MatrixFromUpAndForward(vector.Up, forward, exit);
		position[1] = GetGround(position, vehicle);
		exit[3] = position;
	}

	//------------------------------------------------------------------------------------------------
	//! Below a vehicle, which may be high above it
	static float GetGround(vector position, notnull IEntity vehicle)
	{
		TraceParam trace = new TraceParam();
		trace.Start = position + vector.Up * 1.5;
		trace.End = position - vector.Up * 50;
		trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
		trace.LayerMask = EPhysicsLayerDefs.CharNoCollide;
		trace.Exclude = vehicle;
		return Math.Lerp(trace.Start[1], trace.End[1], vehicle.GetWorld().TraceMove(trace, FilterVehicle));
	}
}

//------------------------------------------------------------------------------------------------
//! Puts a litter or a body bag into the vehicle next to it
class BCL_StowUserAction : BCL_LitterUserAction
{
	//------------------------------------------------------------------------------------------------
	protected IEntity FindVehicle(IEntity user)
	{
		BCL_LitterComponent litter = GetLitter();
		if (!litter || litter.IsStowed() || (!litter.IsIdle() && user != litter.GetCarrier()))
			return null;

		return BCL_VehicleSpace.FindVehicle(litter.GetOwner().GetOrigin(), BCL_LitterComponent.VEHICLE_RADIUS);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return FindVehicle(user) != null;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		super.PerformAction(pOwnerEntity, pUserEntity);
		IEntity vehicle = FindVehicle(pUserEntity);
		if (!vehicle || GetLitter().Stow(vehicle))
			return;

		SCR_ChimeraCharacter user = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (user)
			SCR_CharacterControllerComponent.Cast(user.GetCharacterController()).BCL_TellNoRoom();
	}
}

//------------------------------------------------------------------------------------------------
class BCL_UnstowUserAction : BCL_LitterUserAction
{
	protected static const float DISTANCE = 1.1;	//!< In front of the user

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		BCL_LitterComponent litter = GetLitter();
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		return litter && litter.IsStowed() && character && !character.IsInVehicle();
	}

	//------------------------------------------------------------------------------------------------
	//! Across in front of the user, on the side away from the vehicle
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		super.PerformAction(pOwnerEntity, pUserEntity);
		if (!CanBeShownScript(pUserEntity))
			return;

		vector away = pUserEntity.GetOrigin() - pOwnerEntity.GetOrigin();
		away[1] = 0;
		if (away.LengthSq() < 0.01)
			away = -pUserEntity.GetWorldTransformAxis(2);

		away.Normalize();
		vector position = pUserEntity.GetOrigin() + away * DISTANCE;
		position[1] = BCL_Ground.GetHeight(position, pUserEntity);
		vector along = Vector(away[2], 0, -away[0]);
		GetLitter().Unstow(position, along.ToYaw());
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_CharacterControllerComponent
{
	//------------------------------------------------------------------------------------------------
	//! Authority: tell the player there is no room in the vehicle
	void BCL_TellNoRoom()
	{
		Rpc(RpcDo_BCL_TellNoRoom);
		if (GetOwner() == SCR_PlayerController.GetLocalControlledEntity())
			RpcDo_BCL_TellNoRoom();
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_BCL_TellNoRoom()
	{
		SCR_HintManagerComponent.ShowCustomHint("There is no room for it in this vehicle.", "", 4);
	}
}
