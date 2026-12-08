require("__CIGIFloat64")

function convertShotFiredToCIGIEvent(value)
	-- CIGI has no fire message: the host sends ShotFired as an IG-defined event, a Component Control of class
	-- Event (12) and Component ID 1. Its six Component Data words hold the latitude and the longitude in
	-- degrees and the altitude in meters (WGS 84) of the shot, each a float64 in two words, the most
	-- significant first. The sample gives the location in geocentric coordinates (ECEF), in meters
	local locals = localValues()
	if not (locals:exists('Location.x') and locals:exists('Location.y') and locals:exists('Location.z')) then
		discardUpdate()
		return
	end

	local lat, lon, alt = EcefToLLARadian(locals['Location.x']:toDouble(), locals['Location.y']:toDouble(),
		locals['Location.z']:toDouble())

	local data = value['ComponentData']
	data:clear()
	for _, number in ipairs({ math.deg(lat), math.deg(lon), alt }) do
		local high, low = __CIGIFloat64ToWords(number)
		data:append():setUInt64Octets(__CIGIWordToOctets(high))
		data:append():setUInt64Octets(__CIGIWordToOctets(low))
	end
end
