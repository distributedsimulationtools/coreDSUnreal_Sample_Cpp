function convertECEFVelocityToCIGI(value)
	-- The velocity of a local object given in geocentric coordinates (ECEF), in meters per second. Velocity
	-- Control in the World coordinate system wants it north, east and down, where the entity is: the host
	-- moves the entity with it at every frame (extrapolation) between two updates of the sample
	local values = localValues()
	local x = values['Location.x']:toDouble()
	local y = values['Location.y']:toDouble()
	local z = values['Location.z']:toDouble()

	local lat, lon, alt = EcefToLLADegree(x, y, z)
	local east, north, up = EcefToEnu(x + value['XLinearVelocity']:toDouble(), y + value['YLinearVelocity']:toDouble(),
		z + value['ZLinearVelocity']:toDouble(), lat, lon, alt)

	value['XLinearVelocity']:set(north)
	value['YLinearVelocity']:set(east)
	value['ZLinearVelocity']:set(-up)
end
