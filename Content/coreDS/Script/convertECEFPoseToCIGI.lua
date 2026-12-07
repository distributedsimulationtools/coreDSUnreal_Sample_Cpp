function convertECEFPoseToCIGI(value)
	-- The Entity Position of a local object given in geocentric coordinates (ECEF), in meters: CIGI gives the
	-- latitude and longitude in degrees and the altitude in meters
	local lat, lon, alt = EcefToLLARadian(value['LatitudeXOffset']:toDouble(), value['LongitudeYOffset']:toDouble(),
		value['AltitudeZOffset']:toDouble())

	value['LatitudeXOffset']:set(math.deg(lat))
	value['LongitudeYOffset']:set(math.deg(lon))
	value['AltitudeZOffset']:set(alt)

	-- The DIS Euler angles psi, theta and phi in radians, mapped to Yaw, Pitch and Roll, to the yaw, pitch and
	-- roll CIGI wants: in degrees, from north, east and down where the entity is. An object sent without an
	-- orientation keeps 0
	if value:exists('Yaw') and value:exists('Pitch') and value:exists('Roll') then
		local heading, pitch, roll = EulerToHeadingPitchRoll(lat, lon, value['Yaw']:toDouble(), value['Pitch']:toDouble(),
			value['Roll']:toDouble())

		value['Yaw']:set(math.deg(heading) % 360)
		value['Pitch']:set(math.deg(pitch))
		value['Roll']:set(math.deg(roll))
	end
end
