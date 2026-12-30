//------------------------------------------------------------------------------------------------
//! How closely the local player can look at something, which decides how often it has to be posed
class BCL_View
{
	protected static const float ALWAYS = 12;	//!< Also behind the camera, for shadows and quick turns
	protected static const float NEAR = 60;
	protected static const float MIDDLE = 150;
	protected static const float FAR = 400;

	protected static const float WIDE_FOV = 50;

	static const float UNSEEN_S = 0.1;

	//------------------------------------------------------------------------------------------------
	//! \param[out] seen false when nobody can see poses
	//! \return seconds between two updates
	static float GetInterval(vector position, out bool seen)
	{
		seen = false;
		if (System.IsConsoleApp())
			return UNSEEN_S;

		vector camera[4];
		GetCamera(camera);
		vector line = position - camera[3];
		float distance = line.Length() * GetZoom();
		if (distance > ALWAYS && (distance > FAR || vector.Dot(line, camera[2]) < 0))
			return UNSEEN_S;

		seen = true;
		if (distance > MIDDLE)
			return 0.1;

		if (distance > NEAR)
			return 0.033;

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Sights bring things closer
	protected static float GetZoom()
	{
		CameraManager manager = GetGame().GetCameraManager();
		if (!manager || !manager.CurrentCamera())
			return 1;

		return Math.Min(manager.CurrentCamera().GetVerticalFOV() / WIDE_FOV, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected static void GetCamera(out vector camera[4])
	{
		GetGame().GetWorld().GetCurrentCamera(camera);
	}
}
