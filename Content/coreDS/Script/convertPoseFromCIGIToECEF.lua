function convertPoseFromCIGIToECEF(value)
	-- An update without a position has nothing to place
	if not value:exists('EntityPosition') then
		discardUpdate()
		return
	end

	-- The latitude and longitude in degrees and the altitude in meters, to geocentric coordinates (ECEF) in
	-- meters; the yaw, pitch and roll in degrees from north, east and down, to the DIS Euler angles psi, theta
	-- and phi in radians, as the DIS and HLA configurations give them
	local lat = value['EntityPosition.LatitudeXOffset']:toDouble()
	local lon = value['EntityPosition.LongitudeYOffset']:toDouble()
	local alt = value['EntityPosition.AltitudeZOffset']:toDouble()

	local x, y, z = DegreeLLAToEcef(lat, lon, alt)
	local psi, theta, phi = HeadingPitchRollToEuler(math.rad(lat), math.rad(lon),
		math.rad(value['EntityPosition.Yaw']:toDouble()), math.rad(value['EntityPosition.Pitch']:toDouble()),
		math.rad(value['EntityPosition.Roll']:toDouble()))

	value['EntityPosition.LatitudeXOffset']:set(x)
	value['EntityPosition.LongitudeYOffset']:set(y)
	value['EntityPosition.AltitudeZOffset']:set(z)
	value['EntityPosition.Yaw']:set(psi)
	value['EntityPosition.Pitch']:set(theta)
	value['EntityPosition.Roll']:set(phi)
end
