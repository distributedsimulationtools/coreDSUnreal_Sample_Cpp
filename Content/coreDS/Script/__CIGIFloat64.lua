-- A float64 in two 32-bit words, the most significant first, as the CIGI Component Data words of the
-- ShotFired event carry the latitude, the longitude and the altitude (see convertShotFiredToCIGIEvent and
-- convertShotFiredFromCIGIEvent). Written in plain Lua: a word is a number from 0 to 2^32 - 1.

local TWO_20 = 2 ^ 20
local TWO_31 = 2 ^ 31
local TWO_32 = 2 ^ 32
local TWO_52 = 2 ^ 52

-- The most significant and the least significant words of the IEEE 754 binary64 encoding of a number
function __CIGIFloat64ToWords(number)
	local sign = 0
	if number < 0 or (number == 0 and 1 / number < 0) then
		sign = 1
		number = -number
	end

	local exponent, fraction
	if number ~= number then
		-- NaN
		exponent, fraction = 2047, 2 ^ 51
	elseif number == math.huge then
		exponent, fraction = 2047, 0
	elseif number == 0 then
		exponent, fraction = 0, 0
	else
		-- number = mantissa * 2^power, 0.5 <= mantissa < 1
		local mantissa, power = math.frexp(number)
		exponent = power + 1022
		if exponent >= 2047 then
			exponent, fraction = 2047, 0
		elseif exponent <= 0 then
			-- Subnormal: the value is fraction * 2^-1074
			exponent, fraction = 0, math.floor(math.ldexp(mantissa, power + 1074) + 0.5)
		else
			fraction = (mantissa * 2 - 1) * TWO_52
		end
	end

	local high = sign * TWO_31 + exponent * TWO_20 + math.floor(fraction / TWO_32)
	local low = fraction % TWO_32
	return high, low
end

-- The number of the most significant and the least significant words of an IEEE 754 binary64 encoding
function __CIGIWordsToFloat64(high, low)
	local sign = 1
	if high >= TWO_31 then
		sign = -1
		high = high - TWO_31
	end

	local exponent = math.floor(high / TWO_20)
	local fraction = (high % TWO_20) * TWO_32 + low
	if exponent == 2047 then
		if fraction == 0 then
			return sign * math.huge
		end
		return 0 / 0
	end
	if exponent == 0 then
		return sign * math.ldexp(fraction, -1074)
	end
	return sign * math.ldexp(1 + fraction / TWO_52, exponent - 1023)
end

-- The 4 octets of a word, the most significant first, as setUInt64Octets takes them: set() would give a
-- word of 2^31 or more as a signed int
function __CIGIWordToOctets(word)
	return string.char(math.floor(word / 2 ^ 24) % 256, math.floor(word / 2 ^ 16) % 256,
		math.floor(word / 2 ^ 8) % 256, word % 256)
end
