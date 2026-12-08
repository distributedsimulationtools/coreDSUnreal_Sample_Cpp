require("__CIGIFloat64")

function convertShotFiredFromCIGIEvent(value)
	-- The ShotFired event of a host (see convertShotFiredToCIGIEvent): a Component Control of class Event (12)
	-- and Component ID 1; the other Component Control messages are discarded. Its six Component Data words hold
	-- the latitude and the longitude in degrees and the altitude in meters of the shot, each a float64 in two
	-- words, the most significant first. The sample gets the location in geocentric coordinates (ECEF), in
	-- meters, as Location.x, y and z, as with DIS
	if value['ComponentClass']:toInt() ~= 12 or value['ComponentID']:toInt() ~= 1 then
		discardUpdate()
		return
	end

	local data = value['ComponentData']
	if data:size() ~= 6 then
		discardUpdate()
		return
	end

	local numbers = {}
	for i = 0, 2 do
		numbers[i + 1] = __CIGIWordsToFloat64(data:at(2 * i):toDouble(), data:at(2 * i + 1):toDouble())
	end

	local x, y, z = DegreeLLAToEcef(numbers[1], numbers[2], numbers[3])

	local location = CVariant.new()
	location['Location.x']:set(x)
	location['Location.y']:set(y)
	location['Location.z']:set(z)
	addNewVariables(location)
end
