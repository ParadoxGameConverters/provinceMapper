#include "EU5Area.h"
#include <CommonRegexes.h>
#include <ParserHelpers.h>
#include <ranges>

EU5::EU5Area::EU5Area(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::EU5Area::registerKeys()
{
	registerKeyword("not_eligible_for_dynamic_country_name", commonItems::ignoreItem); // A naming flag sprinkled across every level, not a child.
	registerRegex(R"([\w_]+)", [this](const std::string& provinceName, std::istream& theStream) {
		auto province = std::make_shared<EU5Province>(theStream);
		provinces.emplace(provinceName, province);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

bool EU5::EU5Area::areaContainsLocation(const std::string& location) const
{
	for (const auto& province: provinces | std::views::values)
		if (province->provinceContainsLocation(location))
			return true;
	return false;
}
