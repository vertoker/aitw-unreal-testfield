export module SosLamp.Pattern;

export namespace SosLampPattern
{
	struct FPulse
	{
		int Units;
		bool bLightOn;
	};

	int GetPulseCount();
	FPulse GetPulse(int Index);
}

namespace SosLampPattern
{
	namespace
	{
		constexpr FPulse Pulses[] = {
			// S: three dots, followed by a letter gap.
			{1, true}, {1, false}, {1, true}, {1, false}, {1, true}, {3, false},
			// O: three dashes, followed by a letter gap.
			{3, true}, {1, false}, {3, true}, {1, false}, {3, true}, {3, false},
			// S: three dots, followed by the gap before repeating.
			{1, true}, {1, false}, {1, true}, {1, false}, {1, true}, {7, false},
		};
	}

	int GetPulseCount()
	{
		return static_cast<int>(sizeof(Pulses) / sizeof(Pulses[0]));
	}

	FPulse GetPulse(int Index)
	{
		return Pulses[Index];
	}
}
