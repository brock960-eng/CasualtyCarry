//------------------------------------------------------------------------------------------------
//! Poses for bodies. The dead can not play the animations of ACE Carrying, so they are posed the same way.
//! Up and forward axis of each bone in BCL_EBone, in terms of whatever holds the body.
class BCL_BodyPose
{
	// Made when first needed, see BCL_HandPose
	protected static ref array<vector> s_aCarried;
	protected static ref array<vector> s_aDragged;

	protected static const vector CARRIED_HIPS = "-0.1913 0.2951 -0.1851";
	protected static const vector DRAGGED_HIPS = "0.006878 0.09767 -0.0366";

	//------------------------------------------------------------------------------------------------
	//! Over the shoulder
	protected static array<vector> CreateCarried()
	{
		return {
			"0.8281 0.4741 -0.2992", "0.5606 -0.7003 0.4419", "0.8682 0.4197 -0.2648", "0.4963 -0.7359 0.4606", "0.9008 0.3673 -0.2318", "0.4343 -0.7621 0.4801", "0.9459 0.2744 -0.1732", "0.3245 -0.8003 0.5042",
			"0.9387 0.2915 -0.1839", "0.3446 -0.794 0.5008", "0.9996 -0.02284 0.01442", "-0.02701 -0.8454 0.5335", "0.7209 -0.6824 0.1208", "0.6362 0.5826 -0.5058", "0.7553 -0.6489 0.09241", "0.5951 0.6198 -0.5116",
			"0.8042 -0.5924 0.0475", "0.5269 0.6738 -0.518", "0.8452 -0.5298 0.07036", "0.5011 0.7397 -0.4491", "-0.01387 0.5833 0.8122", "0.9937 -0.08225 0.07604", "-0.1542 -0.8334 0.5307", "0.6516 0.318 0.6887",
			"-0.1542 -0.8334 0.5307", "0.6437 0.3227 0.6939", "0.348 -0.9347 0.07194", "0.6762 0.1971 -0.7099", "0.348 -0.9347 0.07191", "0.7807 0.2465 -0.5742", "0.1567 -0.9853 0.06729", "0.0552 0.07676 0.9955",
			"0.01387 0.4821 0.876", "-0.9937 0.104 -0.0415", "0.02722 0.9982 0.05329", "-0.9481 0.008878 0.3179", "0.02722 0.9982 0.0533", "-0.9145 0.003344 0.4045", "-0.1487 0.943 -0.2978", "-0.4567 -0.3326 -0.8251",
			"-0.1488 0.9429 -0.2978", "-0.7731 -0.2987 -0.5595", "0.0856 0.9952 -0.04822", "0.1352 0.03635 0.9902", "-0.03863 -0.9772 0.2089", "0.9918 -0.01205 0.1271", "-0.03793 -0.9772 0.209", "0.8388 0.08252 0.5381",
			"-0.7841 -0.5386 -0.3084", "0.05111 -0.5513 0.8327", "-0.7833 -0.5385 -0.3106", "0.2488 -0.7294 0.6372", "-0.1301 -0.9305 0.3423", "0.8709 0.05769 0.488", "-0.09614 0.9864 -0.1337", "-0.9671 -0.1243 -0.2218",
			"-0.0954 0.9864 -0.1341", "-0.973 -0.06396 0.2217", "0.8523 0.5089 -0.1208", "-0.3989 0.7818 0.4793", "0.8554 0.5086 -0.09797", "-0.5088 0.8605 0.02438", "0.03972 0.9634 -0.2651", "-0.9655 -0.03133 -0.2585"};
	}

	//------------------------------------------------------------------------------------------------
	//! Pulled backwards by the shoulders
	protected static array<vector> CreateDragged()
	{
		return {
			"0.01695 0.03649 -0.9992", "0.09255 0.995 0.03791", "0.02206 0.1333 -0.9908", "0.09262 0.9865 0.1348", "0.009836 0.2944 -0.9556", "0.08583 0.9519 0.2941", "0.001394 0.4902 -0.8716", "0.08678 0.8683 0.4884",
			"-0.01901 0.5533 -0.8328", "0.08227 0.831 0.5502", "-0.006811 0.8698 -0.4933", "0.08347 0.4921 0.8665", "0.01889 0.8103 -0.5858", "-0.07169 -0.5833 -0.8091", "0.01764 0.8109 -0.5849", "-0.07181 -0.5824 -0.8097",
			"0.03133 0.8288 -0.5587", "-0.04713 -0.5571 -0.8291", "-0.003854 0.7314 -0.6819", "-0.01082 -0.6819 -0.7313", "-0.9378 0.2867 -0.1958", "0.3448 0.8357 -0.4274", "-0.4222 -0.8575 0.2939", "-0.9031 0.4259 -0.05456",
			"-0.4198 -0.8585 0.2945", "-0.8302 0.232 -0.507", "-0.1123 -0.4357 0.893", "0.4313 0.7883 0.4389", "-0.1061 -0.4255 0.8987", "0.6976 0.6122 0.3722", "-0.1276 -0.008999 0.9918", "-0.3555 0.9339 -0.03726",
			"-0.9039 -0.4213 0.07388", "0.3784 -0.7072 0.5973", "-0.4893 0.7865 -0.3767", "-0.8688 -0.4774 0.1316", "-0.4833 0.7865 -0.3845", "-0.607 -0.6175 -0.5002", "-0.2012 0.5511 -0.8098", "0.5634 -0.6111 -0.5559",
			"-0.2009 0.5513 -0.8098", "0.7136 -0.4839 -0.5065", "-0.05369 -0.09146 -0.9944", "-0.1478 -0.9841 0.09849", "-0.1097 -0.06312 0.992", "0.3123 0.9453 0.0947", "-0.0858 -0.03993 0.9955", "-0.3169 0.9484 0.01073",
			"-0.07562 -0.07464 0.9943", "-0.9607 0.2727 -0.05259", "-0.08499 -0.08388 0.9928", "-0.9443 0.3248 -0.05338", "-0.6483 0.5934 0.477", "-0.3225 0.3535 -0.8781", "-0.08674 0.01566 -0.9961", "-0.3098 -0.9507 0.01203",
			"-0.0883 -0.01691 -0.996", "-0.7962 -0.5996 0.08077", "-0.01325 0.0568 -0.9983", "-0.9987 -0.05064 0.01037", "-0.04287 0.08108 -0.9958", "-0.9665 -0.2559 0.02077", "-0.3228 -0.8346 -0.4463", "-0.4627 -0.2721 0.8437"};
	}

	//------------------------------------------------------------------------------------------------
	//! local: how the body really sits in the holder, the game turns those who just died.
	//! \param[in] local transform of the body on what holds it, the pose is relative to the holder
	static void PoseHeld(notnull BCL_CharacterRig rig, bool dragged, vector local[4])
	{
		if (!s_aCarried)
		{
			s_aCarried = CreateCarried();
			s_aDragged = CreateDragged();
		}

		array<vector> axes = s_aCarried;
		vector hips = CARRIED_HIPS;
		if (dragged)
		{
			axes = s_aDragged;
			hips = DRAGGED_HIPS;
		}

		rig.SkipBlend();
		rig.Begin(0);
		vector mat[4], model[4];
		for (int i, count = axes.Count() / 2; i < count; i++)
		{
			mat[1] = axes[i * 2];
			mat[2] = axes[i * 2 + 1];
			mat[0] = BCL_CharacterRig.Cross(mat[1], mat[2]);
			mat[3] = hips;
			Math3D.MatrixInvMultiply4(local, mat, model);
			if (i > 0)
				model[3] = rig.GetPosition(i);

			rig.SetMatrix(i, model);
		}

		rig.End();
	}

	//------------------------------------------------------------------------------------------------
	//! Straight on the back with the arms at the sides
	//! \param[in] frame on the ground below the hips, feet at the front
	static void PoseLaidOut(notnull BCL_CharacterRig rig, vector frame[4])
	{
		rig.SkipBlend();
		rig.Begin(0);
		vector up = rig.ToModelDir(frame[1]);
		vector feet = rig.ToModelDir(frame[2]);
		vector right = rig.ToModelDir(frame[0]);
		vector ground = rig.ToModel(frame[3]);
		rig.SetTorso(ground + up * HIPS_HEIGHT, -feet, up, -feet + up * 0.03, up);
		rig.SetHead(-feet + up * 0.1, up + feet * 0.1);
		for (int i; i < 2; i++)
		{
			bool left = i == 0;
			float side = 1;
			if (left)
				side = -1;

			rig.SetArm(left, ground + right * (side * 0.27) + feet * 0.1 + up * 0.1, right * side - up * 0.3, feet, right * -side);
			rig.SetLeg(left, ground + right * (side * 0.09) + feet * 0.86 + up * 0.08, up, up + feet * 0.5 + right * (side * 0.2), up * 0.5 - feet);
		}

		rig.End();
	}

	//------------------------------------------------------------------------------------------------
	//! On the back in a bag that is held by its ends
	//! \param[in] frame below the hips, feet at the front
	//! \param[in] head, feet degrees each half is raised
	static void PoseInBag(notnull BCL_CharacterRig rig, vector frame[4], float head, float feet)
	{
		rig.SkipBlend();
		rig.Begin(0);
		vector up = rig.ToModelDir(frame[1]);
		vector forward = rig.ToModelDir(frame[2]);
		vector right = rig.ToModelDir(frame[0]);
		vector hips = rig.ToModel(frame[3]) + up * HIPS_HEIGHT;
		vector torso = up * Math.Sin(head * Math.DEG2RAD) - forward * Math.Cos(head * Math.DEG2RAD);
		vector chest = up * Math.Cos(head * Math.DEG2RAD) + forward * Math.Sin(head * Math.DEG2RAD);
		vector legs = up * Math.Sin(feet * Math.DEG2RAD) + forward * Math.Cos(feet * Math.DEG2RAD);
		vector front = up * Math.Cos(feet * Math.DEG2RAD) - forward * Math.Sin(feet * Math.DEG2RAD);
		rig.SetTorso(hips, vector.Lerp(-legs, torso, 0.5).Normalized(), vector.Lerp(front, chest, 0.5).Normalized(), torso + chest * 0.03, chest);
		rig.SetHead(torso + chest * 0.1, chest - torso * 0.1);
		for (int i; i < 2; i++)
		{
			bool left = i == 0;
			float side = 1;
			if (left)
				side = -1;

			rig.SetArm(left, hips + right * (side * 0.27) + legs * 0.1 - front * 0.02, right * side - up * 0.3, legs, right * -side);
			rig.SetLeg(left, hips + right * (side * 0.09) + legs * 0.86 - front * 0.04, front, front + legs * 0.5 + right * (side * 0.2), front * 0.5 - legs);
		}

		rig.End();
	}

	static const float HIPS_HEIGHT = 0.12;
}
