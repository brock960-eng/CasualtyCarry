//------------------------------------------------------------------------------------------------
//! Shows the litter opening up from the folded bundle, or folding again.
//! The bundle is tipped on its end, pulled apart like an accordion, spread sideways and laid on its feet,
//! then the handles slide out. Uses a skinned copy of the litter. Purely visual.
class BCL_LitterFolding
{
	protected IEntity m_Litter;
	protected IEntity m_Model;
	protected ref array<TNodeId> m_aBones = {};
	protected ref array<vector> m_aRest = {};	//!< Four vectors for each bone

	static const float DURATION_S = 3.4;

	// The skinned model. Segments run from the rear to the front.
	protected static const int SEGMENTS = 4;
	protected static const ref array<string> BONES = {
		"poleL0", "poleR0", "cloth0", "poleL1", "poleR1", "cloth1", "poleL2", "poleR2", "cloth2", "poleL3", "poleR3", "cloth3",
		"gripL0", "gripR0", "footL0", "footR0", "barL0", "barR0", "gripL3", "gripR3", "footL3", "footR3", "barL3", "barR3"};
	protected static const float HINGE = 0.47;			//!< Between the segments, also in the middle
	protected static const float END_LENGTH = 0.49;		//!< Of the outer segments with the handles pushed in
	protected static const float POLE_HEIGHT = 0.135;
	protected static const float POLE_OFFSET = 0.264;
	protected static const float FEET = 0.7;
	protected static const float HANDLE_TRAVEL = 0.183;

	// Of the folded item
	protected static const float FOLDED_OFFSET = 0.078;
	protected static const float LAYER = 0.055;
	protected static const float FOLDED_CENTER = 0.1125;
	protected static const float LYING_HEIGHT = 0.035;	//!< Of the poles before the feet are out

	//------------------------------------------------------------------------------------------------
	void BCL_LitterFolding(notnull IEntity litter, ResourceName model)
	{
		m_Litter = litter;
		Resource resource = Resource.Load(model);
		if (!resource || !resource.IsValid())
			return;

		m_Model = GetGame().SpawnEntity(GenericEntity, litter.GetWorld());
		m_Model.SetObject(resource.GetResource().ToVObject(), "");
		litter.AddChild(m_Model, -1);
		Animation animation = m_Model.GetAnimation();
		foreach (string name : BONES)
		{
			TNodeId bone = animation.GetBoneIndex(name);
			vector rest[4];
			animation.GetBoneMatrix(bone, rest);
			m_aBones.Insert(bone);
			for (int i; i < 4; i++)
				m_aRest.Insert(rest[i]);
		}

		litter.ClearFlags(EntityFlags.VISIBLE, false);
	}

	//------------------------------------------------------------------------------------------------
	void ~BCL_LitterFolding()
	{
		if (m_Litter)
			m_Litter.SetFlags(EntityFlags.VISIBLE, false);

		if (m_Model)
			SCR_EntityHelper.DeleteEntityAndChildren(m_Model);
	}

	//------------------------------------------------------------------------------------------------
	protected static float Phase(float progress, float from, float to)
	{
		float value = Math.Clamp((progress - from) / (to - from), 0, 1);
		return value * value * (3 - 2 * value);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] progress 0 folded to 1 open
	//! \param[in] bundle place of the folded item, relative to the litter
	void Update(float progress, vector bundle[4])
	{
		if (!m_Model)
			return;

		float tip = (1 - Phase(progress, 0, 0.2)) * Math.PI * 0.5;
		float open = Phase(progress, 0.12, 0.62);
		float fold = (1 - open) * Math.PI * 0.5;
		float spread = Phase(progress, 0.52, 0.78);
		float feet = Phase(progress, 0.5, 0.72);
		float handles = Phase(progress, 0.76, 1);

		// From where the item was to where the litter will be
		vector identity[4], place[4];
		Math3D.MatrixIdentity4(identity);
		float moved = Phase(progress, 0, 0.3);
		vector forward = vector.Lerp(bundle[2], identity[2], moved);
		if (forward.LengthSq() < 0.01)
			forward = bundle[0];

		BCL_CharacterRig.MatrixFromUpAndForward(vector.Lerp(bundle[1], identity[1], moved), forward, place);
		place[3] = vector.Lerp(bundle[3], vector.Zero, moved);
		m_Model.SetLocalTransform(place);

		float cosine = Math.Cos(fold);
		float sine = Math.Sin(fold);
		float gap = LAYER * sine;
		float base = Math.Lerp(LYING_HEIGHT, POLE_HEIGHT, feet);
		float width = Math.Lerp(FOLDED_OFFSET, POLE_OFFSET, spread);
		float sag = (1 - spread) * (0.015 + 0.09 * (1 - sine));

		// Start of the inner segments at the middle, the outer ones follow at the raised hinges.
		// All points are height and place along the litter.
		float innerZ = gap * 0.5 + HINGE * cosine;
		float innerY = base + HINGE * sine;
		vector segment[4];
		for (int i; i < SEGMENTS; i++)
		{
			float rise = sine;
			if (i % 2 == 1)
				rise = -sine;

			// A point of the segment that is known, at rest and now
			float restZ, z;
			float y = base;
			if (i == 0)
			{
				restZ = -HINGE;
				z = -innerZ - gap;
				y = innerY;
			}
			else if (i == 1)
			{
				z = -gap * 0.5;
			}
			else if (i == 2)
			{
				z = gap * 0.5;
			}
			else
			{
				restZ = HINGE;
				z = innerZ + gap;
				y = innerY;
			}

			vector along = Vector(0, rise, cosine);
			vector up = Vector(0, cosine, -rise);
			segment[0] = vector.Right;
			segment[1] = up;
			segment[2] = along;
			segment[3] = Vector(0, y, z) - along * restZ - up * POLE_HEIGHT;
			Tip(segment, tip, base);

			float shift = POLE_OFFSET - width;
			SetBone(i * 3, segment, Vector(shift, 0, 0));
			SetBone(i * 3 + 1, segment, Vector(-shift, 0, 0));
			SetBone(i * 3 + 2, segment, Vector(0, -sag, 0));
			if (i == 0)
				SetEnd(12, -1, segment, shift, width, feet, handles);
			else if (i == 3)
				SetEnd(18, 1, segment, shift, width, feet, handles);
		}

		m_Model.Update();
	}

	//------------------------------------------------------------------------------------------------
	//! Tilt the standing bundle until it lies like the item
	protected static void Tip(inout vector segment[4], float angle, float base)
	{
		if (angle <= 0)
			return;

		float cosine = Math.Cos(angle);
		float sine = Math.Sin(angle);
		float center = base + HINGE * 0.5;
		for (int i; i < 4; i++)
		{
			vector v = segment[i];
			if (i == 3)
				v[1] = v[1] - center;

			vector result = Vector(v[0], v[1] * cosine + v[2] * sine, v[2] * cosine - v[1] * sine);
			if (i == 3)
				result[1] = result[1] + center * cosine + FOLDED_CENTER * sine;

			segment[i] = result;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Handles, feet and the halves of the spreader bar at one end
	protected void SetEnd(int first, float end, vector segment[4], float shift, float width, float feet, float handles)
	{
		float turn = (1 - feet) * Math.PI * 0.5;
		float bend = Math.Acos(Math.Clamp((width - 0.012) / (POLE_OFFSET - 0.012), 0, 1));
		for (int i; i < 2; i++)
		{
			float side = 1;
			if (i == 0)
				side = -1;

			SetBone(first + i, segment, Vector(-side * shift, 0, -end * HANDLE_TRAVEL * (1 - handles)));

			// Feet fold inwards round the pole
			vector pivot = Vector(side * POLE_OFFSET, POLE_HEIGHT, 0);
			vector local[4], result[4];
			float cosine = Math.Cos(turn);
			float sine = Math.Sin(turn) * side;
			local[0] = Vector(cosine, -sine, 0);
			local[1] = Vector(sine, cosine, 0);
			local[2] = vector.Forward;
			local[3] = Vector(side * width, POLE_HEIGHT, 0) - local[0] * pivot[0] - local[1] * pivot[1];
			Math3D.MatrixMultiply4(segment, local, result);
			SetBone(first + 2 + i, result, vector.Zero);

			// The bar bends towards the middle of the litter
			pivot = Vector(side * (POLE_OFFSET - 0.012), 0, end * FEET);
			cosine = Math.Cos(bend);
			sine = Math.Sin(bend) * side * end;
			local[0] = Vector(cosine, 0, sine);
			local[1] = vector.Up;
			local[2] = Vector(-sine, 0, cosine);
			local[3] = Vector(side * (width - 0.012), 0.03 * (1 - feet), end * FEET) - local[0] * pivot[0] - local[2] * pivot[2];
			Math3D.MatrixMultiply4(segment, local, result);
			SetBone(first + 4 + i, result, vector.Zero);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] movement from the open litter to the pose, in model space
	//! \param[in] shift done before that
	protected void SetBone(int index, vector movement[4], vector shift)
	{
		vector rest[4], pose[4], offset[4];
		for (int i; i < 4; i++)
			rest[i] = m_aRest[index * 4 + i];

		vector shifted[4];
		Math3D.MatrixCopy(rest, shifted);
		shifted[3] = shifted[3] + shift;
		Math3D.MatrixMultiply4(movement, shifted, pose);
		Math3D.MatrixInvMultiply4(rest, pose, offset);
		m_Model.GetAnimation().SetBoneMatrix(m_Model, m_aBones[index], offset);
	}
}
