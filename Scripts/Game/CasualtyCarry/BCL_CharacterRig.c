//------------------------------------------------------------------------------------------------
//! Bones driven by BCL_CharacterRig, parents always come before their children
enum BCL_EBone
{
	HIPS,
	SPINE1,
	SPINE2,
	SPINE3,
	SPINE4,
	SPINE5,
	NECK1,
	NECK2,
	NECK3,
	HEAD,
	L_SHOULDER,
	L_ARM,
	L_ARM_TWIST,
	L_FOREARM,
	L_FOREARM_TWIST,
	L_HAND,
	R_SHOULDER,
	R_ARM,
	R_ARM_TWIST,
	R_FOREARM,
	R_FOREARM_TWIST,
	R_HAND,
	L_LEG,
	L_LEG_TWIST,
	L_KNEE,
	L_KNEE_TWIST,
	L_FOOT,
	R_LEG,
	R_LEG_TWIST,
	R_KNEE,
	R_KNEE_TWIST,
	R_FOOT
}

//------------------------------------------------------------------------------------------------
//! One driven bone. Matrices are in the model space of the character.
class BCL_RigBone
{
	TNodeId m_iId;
	int m_iParent;
	bool m_bDriven;
	bool m_bWasDriven;
	bool m_bRead;			//!< Local matrix is from this frame
	bool m_bOutdated;		//!< Model matrix has to be worked out again
	int m_iLastChild;		//!< What hangs on it follows without gaps
	vector m_aLocal[4];		//!< Relative to the parent, as animated by the game
	vector m_aModel[4];		//!< Result after our adjustments
	vector m_aOffset[4];	//!< Adjustment handed to the engine
}

//------------------------------------------------------------------------------------------------
//! Poses a character on top of the animation the game is playing.
//! Animation.SetBoneMatrix() multiplies the animated bone with the given matrix and keeps doing so
//! until it is set to identity, so Release() has to be called once the character is no longer posed.
//! Purely visual, has to run on every machine that shows the character.
class BCL_CharacterRig
{
	protected IEntity m_Character;
	protected TNodeId m_iRootId;
	protected ref array<ref BCL_RigBone> m_aBones = {};
	protected ref array<TNodeId> m_aFingersLeft = {};
	protected ref array<TNodeId> m_aFingersRight = {};
	protected float m_fWeight;
	protected vector m_aRoot[4];
	protected ref array<BCL_EHandPose> m_aHandPoses = {BCL_EHandPose.HANDLE, BCL_EHandPose.HANDLE};
	protected ref array<float> m_aHandWeights = {0, 0};
	protected ref array<vector> m_aHandProbes = {vector.Zero, vector.Zero};	//!< Of a finger as animated when they were posed

	protected static const int PROBE_FINGER = 9;

	// Made when first needed, see BCL_HandPose
	protected static ref array<string> s_aBoneNames;
	protected static ref array<int> s_aBoneParents;
	protected static const float BLEND_TIME_S = 0.35;

	//------------------------------------------------------------------------------------------------
	protected static void CreateLists()
	{
		if (s_aBoneNames)
			return;

		s_aBoneNames = {
			"Hips", "Spine1", "Spine2", "Spine3", "Spine4", "Spine5", "Neck1", "Neck2", "Neck3", "Head",
			"LeftShoulder", "LeftArm", "LeftArmTwist", "LeftForeArm", "LeftForeArmTwist", "LeftHand",
			"RightShoulder", "RightArm", "RightArmTwist", "RightForeArm", "RightForeArmTwist", "RightHand",
			"LeftLeg", "LeftLegTwist", "LeftKnee", "LeftKneeTwist", "LeftFoot",
			"RightLeg", "RightLegTwist", "RightKnee", "RightKneeTwist", "RightFoot"
		};
		s_aBoneParents = {
			-1, 0, 1, 2, 3, 4, 5, 6, 7, 8,
			5, 10, 11, 12, 13, 14,
			5, 16, 17, 18, 19, 20,
			0, 22, 23, 24, 25,
			0, 27, 28, 29, 30
		};
	}

	//------------------------------------------------------------------------------------------------
	void BCL_CharacterRig(notnull IEntity character)
	{
		m_Character = character;
		CreateLists();

		Animation animation = character.GetAnimation();
		m_iRootId = animation.GetBoneIndex("Root");

		foreach (int i, string name : s_aBoneNames)
		{
			BCL_RigBone bone = new BCL_RigBone();
			bone.m_iId = animation.GetBoneIndex(name);
			bone.m_iParent = s_aBoneParents[i];
			bone.m_iLastChild = i;
			m_aBones.Insert(bone);
		}

		for (int j = s_aBoneNames.Count() - 1; j > 0; j--)
		{
			BCL_RigBone parent = m_aBones[s_aBoneParents[j]];
			parent.m_iLastChild = Math.Max(parent.m_iLastChild, m_aBones[j].m_iLastChild);
		}

		foreach (string finger : BCL_HandPose.GetBones())
		{
			m_aFingersLeft.Insert(animation.GetBoneIndex("LeftHand" + finger));
			m_aFingersRight.Insert(animation.GetBoneIndex("RightHand" + finger));
		}
	}

	//------------------------------------------------------------------------------------------------
	IEntity GetCharacter()
	{
		return m_Character;
	}

	//------------------------------------------------------------------------------------------------
	static vector Cross(vector a, vector b)
	{
		return Vector(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
	}

	//------------------------------------------------------------------------------------------------
	//! Part of a that is perpendicular to the unit vector n
	static vector Perpendicular(vector a, vector n)
	{
		vector result = a - n * vector.Dot(a, n);
		if (result.LengthSq() < 0.000001)
			result = Cross(n, "0.36 0.48 0.8");

		return result.Normalized();
	}

	//------------------------------------------------------------------------------------------------
	static void MatrixFromUpAndForward(vector up, vector forward, out vector mat[4])
	{
		mat[1] = up.Normalized();
		mat[2] = Perpendicular(forward, mat[1]);
		mat[0] = Cross(mat[1], mat[2]);
	}

	//------------------------------------------------------------------------------------------------
	vector ToModel(vector worldPos)
	{
		return m_Character.CoordToLocal(worldPos);
	}

	//------------------------------------------------------------------------------------------------
	vector ToWorld(vector modelPos)
	{
		vector mat[4];
		m_Character.GetWorldTransform(mat);
		return modelPos.Multiply4(mat);
	}

	//------------------------------------------------------------------------------------------------
	vector ToModelDir(vector worldDir)
	{
		return m_Character.VectorToLocal(worldDir).Normalized();
	}

	//------------------------------------------------------------------------------------------------
	//! Read the pose animated by the game. Call before posing anything in a frame.
	void Begin(float timeSlice)
	{
		m_fWeight = Math.Min(m_fWeight + timeSlice / BLEND_TIME_S, 1);

		foreach (BCL_RigBone bone : m_aBones)
		{
			bone.m_bWasDriven = bone.m_bDriven;
			bone.m_bDriven = false;
			bone.m_bRead = false;
			bone.m_bOutdated = true;
		}

		m_Character.GetAnimation().GetBoneMatrix(m_iRootId, m_aRoot);
	}

	//------------------------------------------------------------------------------------------------
	//! Take the pose right away, for characters whose animated pose should not be seen
	void SkipBlend()
	{
		m_fWeight = 1;
	}

	//------------------------------------------------------------------------------------------------
	//! Hand the pose over to the engine
	void End()
	{
		vector offset[4];
		foreach (BCL_RigBone bone : m_aBones)
		{
			if (bone.m_bDriven)
			{
				Math3D.MatrixCopy(bone.m_aOffset, offset);
				if (m_fWeight < 1)
					BlendOffset(offset, m_fWeight);

				m_Character.GetAnimation().SetBoneMatrix(m_Character, bone.m_iId, offset);
			}
			else if (bone.m_bWasDriven)
			{
				Math3D.MatrixIdentity4(offset);
				m_Character.GetAnimation().SetBoneMatrix(m_Character, bone.m_iId, offset);
			}
		}

		BCL_BodyBag.OnPosed(m_Character, this);
	}

	//------------------------------------------------------------------------------------------------
	//! Remember how the bones are turned now, in world space
	static void StorePose(notnull IEntity character, notnull array<vector> pose)
	{
		CreateLists();
		pose.Clear();
		Animation animation = character.GetAnimation();
		vector world[4], bone[4];
		character.GetWorldTransform(world);
		foreach (string name : s_aBoneNames)
		{
			animation.GetBoneMatrix(animation.GetBoneIndex(name), bone);
			for (int i; i < 3; i++)
			{
				vector axis = bone[i];
				pose.Insert(axis.Multiply3(world));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Where the hips are now, in world space
	static vector GetHips(notnull IEntity character)
	{
		CreateLists();
		vector world[4], bone[4];
		character.GetWorldTransform(world);
		Animation animation = character.GetAnimation();
		animation.GetBoneMatrix(animation.GetBoneIndex(s_aBoneNames[BCL_EBone.HIPS]), bone);
		vector position = bone[3];
		return position.Multiply4(world);
	}

	//------------------------------------------------------------------------------------------------
	//! Mix a stored pose into the current one, the hips stay where they are. Call after posing.
	//! \param[in] weight 1 for the stored pose only
	void BlendStoredPose(notnull array<vector> pose, float weight)
	{
		if (pose.Count() < m_aBones.Count() * 3)
			return;

		vector current[4], stored[4], offset[4], mixed[4];
		array<vector> posed = {};
		foreach (int boneIndex, BCL_RigBone bone : m_aBones)
		{
			Refresh(boneIndex);
			for (int i; i < 3; i++)
				posed.Insert(bone.m_aModel[i]);
		}

		for (int index, count = m_aBones.Count(); index < count; index++)
		{
			for (int i; i < 3; i++)
			{
				current[i] = posed[index * 3 + i];
				stored[i] = ToModelDir(pose[index * 3 + i]);
			}

			current[3] = vector.Zero;
			stored[3] = vector.Zero;
			Math3D.MatrixInvMultiply4(current, stored, offset);
			BlendOffset(offset, weight);
			Math3D.MatrixMultiply4(current, offset, mixed);
			SetRotation(index, mixed[0], mixed[1], mixed[2]);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Give the character back to the animations of the game
	void Release()
	{
		if (!m_Character)
			return;

		vector identity[4];
		Math3D.MatrixIdentity4(identity);
		foreach (BCL_RigBone bone : m_aBones)
		{
			if (!bone.m_bDriven)
				continue;

			m_Character.GetAnimation().SetBoneMatrix(m_Character, bone.m_iId, identity);
			bone.m_bDriven = false;
		}

		SetHandPose(true, BCL_EHandPose.HANDLE, 0);
		SetHandPose(false, BCL_EHandPose.HANDLE, 0);
		m_fWeight = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Forget what others have posed
	void BCL_Reset()
	{
		vector identity[4];
		Math3D.MatrixIdentity4(identity);
		foreach (BCL_RigBone bone : m_aBones)
		{
			m_Character.GetAnimation().SetBoneMatrix(m_Character, bone.m_iId, identity);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void BlendOffset(inout vector offset[4], float weight)
	{
		float target[4], identity[4], result[4];
		vector rotation[3];
		rotation[0] = offset[0];
		rotation[1] = offset[1];
		rotation[2] = offset[2];
		Math3D.MatrixToQuat(rotation, target);
		Math3D.QuatIdentity(identity);
		Math3D.QuatLerp(result, identity, target, weight);
		Math3D.QuatToMatrix(result, rotation);
		offset[0] = rotation[0];
		offset[1] = rotation[1];
		offset[2] = rotation[2];
		offset[3] = offset[3] * weight;
	}

	//------------------------------------------------------------------------------------------------
	//! Everything that hangs on a bone has to be looked at again before it is used.
	//! What hangs on an outdated bone is always outdated itself.
	protected void Invalidate(int index)
	{
		int last = m_aBones[index].m_iLastChild;
		for (int i = index + 1; i <= last; i++)
		{
			BCL_RigBone bone = m_aBones[i];
			if (bone.m_bOutdated)
				i = bone.m_iLastChild;
			else
				bone.m_bOutdated = true;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Work out the model matrix of a bone, only when somebody needs it
	protected BCL_RigBone Refresh(int index)
	{
		BCL_RigBone bone = m_aBones[index];
		if (!bone.m_bOutdated)
			return bone;

		vector natural[4];
		GetNatural(bone, natural);

		// Keep what has been adjusted further down the chain
		if (bone.m_bDriven)
			Math3D.MatrixMultiply4(natural, bone.m_aOffset, bone.m_aModel);
		else
			Math3D.MatrixCopy(natural, bone.m_aModel);

		bone.m_bOutdated = false;
		return bone;
	}

	//------------------------------------------------------------------------------------------------
	//! Where the animation of the game would have it on its parent
	protected void GetNatural(notnull BCL_RigBone bone, out vector natural[4])
	{
		if (!bone.m_bRead)
		{
			m_Character.GetAnimation().GetBoneLocalMatrix(bone.m_iId, bone.m_aLocal);
			bone.m_bRead = true;
		}

		vector parentMat[4];
		GetParentMatrix(bone, parentMat);
		Math3D.MatrixMultiply4(parentMat, bone.m_aLocal, natural);
	}

	//------------------------------------------------------------------------------------------------
	protected void GetParentMatrix(BCL_RigBone bone, out vector mat[4])
	{
		if (bone.m_iParent < 0)
			Math3D.MatrixCopy(m_aRoot, mat);
		else
			Math3D.MatrixCopy(Refresh(bone.m_iParent).m_aModel, mat);
	}

	//------------------------------------------------------------------------------------------------
	vector GetPosition(BCL_EBone bone)
	{
		return Refresh(bone).m_aModel[3];
	}

	//------------------------------------------------------------------------------------------------
	void GetMatrix(BCL_EBone bone, out vector mat[4])
	{
		Math3D.MatrixCopy(Refresh(bone).m_aModel, mat);
	}

	//------------------------------------------------------------------------------------------------
	//! Posed model matrix of any other bone that hangs on a posed one
	void GetAttachedMatrix(BCL_EBone base, TNodeId attached, out vector mat[4])
	{
		vector baseMat[4], attachedMat[4], relative[4];
		m_Character.GetAnimation().GetBoneMatrix(m_aBones[base].m_iId, baseMat);
		m_Character.GetAnimation().GetBoneMatrix(attached, attachedMat);
		Math3D.MatrixInvMultiply4(baseMat, attachedMat, relative);
		Math3D.MatrixMultiply4(Refresh(base).m_aModel, relative, mat);
	}

	//------------------------------------------------------------------------------------------------
	//! Put a bone to the given model space transform. Children follow.
	void SetMatrix(BCL_EBone index, vector mat[4])
	{
		BCL_RigBone bone = m_aBones[index];
		if (!bone.m_bOutdated)
			Invalidate(index);

		vector natural[4];
		GetNatural(bone, natural);
		Math3D.MatrixInvMultiply4(natural, mat, bone.m_aOffset);
		Math3D.MatrixCopy(mat, bone.m_aModel);
		bone.m_bDriven = true;
		bone.m_bOutdated = false;
	}

	//------------------------------------------------------------------------------------------------
	//! Rotate a bone, it stays at the joint of its parent
	void SetRotation(BCL_EBone index, vector right, vector up, vector forward)
	{
		vector mat[4];
		mat[0] = right;
		mat[1] = up;
		mat[2] = forward;
		mat[3] = Refresh(index).m_aModel[3];
		SetMatrix(index, mat);
	}

	//------------------------------------------------------------------------------------------------
	//! Pose pelvis and spine, bending evenly from the pelvis to the chest
	void SetTorso(vector hipsPos, vector hipsUp, vector hipsForward, vector chestUp, vector chestForward)
	{
		vector mat[4];
		MatrixFromUpAndForward(hipsUp, hipsForward, mat);
		mat[3] = hipsPos;
		SetMatrix(BCL_EBone.HIPS, mat);

		for (int i = BCL_EBone.SPINE1; i <= BCL_EBone.SPINE5; i++)
		{
			float progress = i * 0.2;
			MatrixFromUpAndForward(vector.Lerp(hipsUp, chestUp, progress), vector.Lerp(hipsForward, chestForward, progress), mat);
			SetRotation(i, mat[0], mat[1], mat[2]);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Neck and head bones point backwards on this skeleton
	void SetHead(vector up, vector forward)
	{
		vector chest[4], mat[4];
		GetMatrix(BCL_EBone.SPINE5, chest);
		for (int i = BCL_EBone.NECK1; i <= BCL_EBone.HEAD; i++)
		{
			float progress = (i - BCL_EBone.NECK1 + 1) * 0.25;
			MatrixFromUpAndForward(vector.Lerp(chest[1], up, progress), vector.Lerp(chest[2], forward, progress), mat);
			SetRotation(i, -mat[0], mat[1], -mat[2]);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Find the middle joint of a two bone chain
	//! \param[inout] target gets pulled in when it is out of reach
	//! \param[out] bend unit vector pointing from the straight line to the joint
	protected static vector SolveJoint(vector start, inout vector target, vector pole, float upperLength, float lowerLength, out vector bend)
	{
		vector line = target - start;
		float distance = Math.Clamp(line.Length(), 0.08, upperLength + lowerLength - 0.002);
		line.Normalize();
		target = start + line * distance;
		bend = Perpendicular(pole, line);
		float cosine = (upperLength * upperLength + distance * distance - lowerLength * lowerLength) / (2 * upperLength * distance);
		cosine = Math.Clamp(cosine, -1, 1);
		return start + line * (upperLength * cosine) + bend * (upperLength * Math.Sqrt(1 - cosine * cosine));
	}

	//------------------------------------------------------------------------------------------------
	//! Bring a hand to a position
	//! \param[in] wrist model space position of the wrist
	//! \param[in] pole direction the elbow points to
	//! \param[in] fingers direction from the wrist to the knuckles
	//! \param[in] palm direction the palm faces
	void SetArm(bool left, vector wrist, vector pole, vector fingers, vector palm)
	{
		int arm = BCL_EBone.R_ARM;
		float side = -1;
		if (left)
		{
			arm = BCL_EBone.L_ARM;
			side = 1;
		}

		vector shoulder = GetPosition(arm);
		vector elbowNow = GetPosition(arm + 2);
		vector handNow = GetPosition(arm + 4);
		vector bend;
		vector elbow = SolveJoint(shoulder, wrist, pole, vector.Distance(shoulder, elbowNow), vector.Distance(elbowNow, handNow), bend);
		vector upperDir = (elbow - shoulder).Normalized();
		vector lowerDir = (wrist - elbow).Normalized();
		vector hinge = Cross(bend, (wrist - shoulder).Normalized());

		SetRotation(arm, Cross(upperDir * side, hinge), upperDir * side, hinge);
		SetRotation(arm + 2, hinge, lowerDir * side, Cross(hinge, lowerDir * side));

		fingers.Normalize();
		palm = Perpendicular(palm, fingers);
		vector handUp = fingers * side;
		vector handForward = palm * -side;
		vector handRight = Cross(handUp, handForward);

		// Spread the roll of the hand over the forearm
		vector twist = Perpendicular(hinge + Perpendicular(handRight, lowerDir), lowerDir);
		SetRotation(arm + 3, twist, lowerDir * side, Cross(twist, lowerDir * side));
		SetRotation(arm + 4, handRight, handUp, handForward);
	}

	//------------------------------------------------------------------------------------------------
	//! Bring a foot to a position
	//! \param[in] ankle model space position of the ankle
	//! \param[in] pole direction the knee points to
	//! \param[in] footForward direction from heel to toes
	void SetLeg(bool left, vector ankle, vector pole, vector footForward, vector footUp)
	{
		int leg = BCL_EBone.R_LEG;
		float side = -1;
		if (left)
		{
			leg = BCL_EBone.L_LEG;
			side = 1;
		}

		vector hip = GetPosition(leg);
		vector kneeNow = GetPosition(leg + 2);
		vector ankleNow = GetPosition(leg + 4);
		vector bend;
		vector knee = SolveJoint(hip, ankle, pole, vector.Distance(hip, kneeNow), vector.Distance(kneeNow, ankleNow), bend);
		vector upperDir = (knee - hip).Normalized();
		vector lowerDir = (ankle - knee).Normalized();
		vector upperFront = Perpendicular(bend, upperDir);
		vector lowerFront = Perpendicular(bend, lowerDir);

		SetRotation(leg, Cross(upperDir, upperFront), upperDir * side, upperFront * side);
		SetRotation(leg + 2, Cross(lowerDir, lowerFront), lowerDir * side, lowerFront * side);

		// The foot bone runs from the ankle down to the ball of the foot
		footForward.Normalize();
		footUp = Perpendicular(footUp, footForward);
		vector footDir = footForward * 0.862 - footUp * 0.507;
		vector footFront = footForward * 0.507 + footUp * 0.862;
		SetRotation(leg + 4, Cross(footDir, footFront), footDir * side, footFront * side);
	}

	//------------------------------------------------------------------------------------------------
	//! Bring a hand to a full transform in model space
	//! \param[in] pole direction the elbow points to
	void SetArmTransform(bool left, vector hand[4], vector pole)
	{
		float side = -1;
		if (left)
			side = 1;

		SetArm(left, hand[3], pole, hand[1] * side, hand[2] * -side);
	}

	//------------------------------------------------------------------------------------------------
	//! Transform of a hand that is closed around a handle
	//! \param[in] center of the grip, model space
	//! \param[in] along direction of the handle, to the side of the thumb
	void GetHandleGrip(bool left, vector center, vector along, out vector hand[4])
	{
		GetGrip(left, center, along, BCL_HandPose.HANDLE_CENTER, 0, hand);
	}

	//------------------------------------------------------------------------------------------------
	//! Transform of a hand that carries something long, hanging from the shoulder
	//! \param[in] center of the thing, model space
	//! \param[in] along its direction, to the side of the thumb
	//! \param[in] handCenter where it is in the space of the right hand
	//! \param[in] roll degrees the wrist is turned to the outside, which brings the fingers further below
	void GetGrip(bool left, vector center, vector along, vector handCenter, float roll, out vector hand[4])
	{
		int arm = BCL_EBone.R_ARM;
		float side = -1;
		if (left)
		{
			arm = BCL_EBone.L_ARM;
			side = 1;
		}

		along.Normalize();
		vector up = Perpendicular(GetPosition(arm) - center, along);
		vector outside = Cross(along, up) * side;
		up = up * Math.Cos(roll * Math.DEG2RAD) + outside * Math.Sin(roll * Math.DEG2RAD);
		hand[0] = along * -side;
		hand[1] = up * -side;
		hand[2] = Cross(hand[0], hand[1]);
		vector offset = handCenter * -side;
		hand[3] = center - hand[0] * offset[0] - hand[1] * offset[1] - hand[2] * offset[2];
	}

	//------------------------------------------------------------------------------------------------
	//! Where a posed hand holds something, in world space
	//! \param[in] handCenter where it is in the space of the right hand
	//! \param[out] along direction of the thing
	void GetHeld(bool left, vector handCenter, out vector center, out vector along)
	{
		vector hand[4];
		if (left)
		{
			GetMatrix(BCL_EBone.L_HAND, hand);
			handCenter = -handCenter;
		}
		else
		{
			GetMatrix(BCL_EBone.R_HAND, hand);
		}

		center = ToWorld(handCenter.Multiply4(hand));
		along = m_Character.VectorToParent(hand[0]);
	}

	//------------------------------------------------------------------------------------------------
	protected static void RotateMatrix(inout vector mat[4], vector axis, float degrees)
	{
		float sine = Math.Sin(degrees * Math.DEG2RAD);
		float cosine = Math.Cos(degrees * Math.DEG2RAD);
		for (int i; i < 3; i++)
		{
			vector v = mat[i];
			mat[i] = v * cosine + Cross(axis, v) * sine + axis * (vector.Dot(axis, v) * (1 - cosine));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Turn a bone and everything on it around an axis in model space
	void Rotate(BCL_EBone index, vector axis, float degrees)
	{
		vector mat[4];
		GetMatrix(index, mat);
		RotateMatrix(mat, axis, degrees);
		SetMatrix(index, mat);
	}

	//------------------------------------------------------------------------------------------------
	//! Bend the back, spread over the spine
	//! \param[in] right degrees to the right
	//! \param[in] forward degrees to the front
	void Lean(float right, float forward)
	{
		if (right == 0 && forward == 0)
			return;

		for (int i = BCL_EBone.SPINE1; i <= BCL_EBone.SPINE4; i++)
		{
			LeanBone(i, -right * 0.25, forward * 0.25);
		}

		// The head stays level
		LeanBone(BCL_EBone.NECK1, right * 0.8, -forward * 0.8);
	}

	//------------------------------------------------------------------------------------------------
	//! Go only part of the way from the animation of the game to what has been posed so far
	void Soften(float weight)
	{
		if (weight >= 1)
			return;

		foreach (BCL_RigBone bone : m_aBones)
		{
			if (bone.m_bDriven)
				BlendOffset(bone.m_aOffset, weight);

			bone.m_bOutdated = true;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void LeanBone(BCL_EBone index, float roll, float pitch)
	{
		vector mat[4];
		GetMatrix(index, mat);
		if (roll != 0)
			RotateMatrix(mat, "0 0 1", roll);

		RotateMatrix(mat, "1 0 0", pitch);
		SetMatrix(index, mat);
	}

	//------------------------------------------------------------------------------------------------
	//! A load pulls the shoulder down. Call before posing the arm.
	void DropShoulder(bool left, float degrees)
	{
		if (left)
			Rotate(BCL_EBone.L_SHOULDER, "0 0 1", degrees);
		else
			Rotate(BCL_EBone.R_SHOULDER, "0 0 1", -degrees);
	}

	//------------------------------------------------------------------------------------------------
	//! Pose the fingers. Stays until changed or released.
	//! \param[in] weight 0 for the animation of the game, 1 for the pose
	void SetHandPose(bool left, BCL_EHandPose pose, float weight)
	{
		array<TNodeId> bones = m_aFingersRight;
		if (left)
			bones = m_aFingersLeft;

		// They keep the pose on their own for as long as the game moves no fingers
		int hand = left;
		vector probe[4];
		m_Character.GetAnimation().GetBoneLocalMatrix(bones[PROBE_FINGER], probe);
		if (m_aHandWeights[hand] == weight && (weight <= 0 || (m_aHandPoses[hand] == pose && vector.DistanceSq(probe[2], m_aHandProbes[hand]) < 0.0001)))
			return;

		m_aHandWeights[hand] = weight;
		m_aHandPoses[hand] = pose;
		m_aHandProbes[hand] = probe[2];
		array<vector> axes = BCL_HandPose.Get(pose);
		vector animated[4], target[4], offset[4];
		foreach (int i, TNodeId bone : bones)
		{
			Math3D.MatrixIdentity4(offset);
			if (weight > 0)
			{
				m_Character.GetAnimation().GetBoneLocalMatrix(bone, animated);
				target[1] = axes[i * 2];
				target[2] = axes[i * 2 + 1];
				target[0] = Cross(target[1], target[2]);
				target[3] = animated[3];
				Math3D.MatrixInvMultiply4(animated, target, offset);
				if (weight < 1)
					BlendOffset(offset, weight);
			}

			m_Character.GetAnimation().SetBoneMatrix(m_Character, bone, offset);
		}
	}
}
