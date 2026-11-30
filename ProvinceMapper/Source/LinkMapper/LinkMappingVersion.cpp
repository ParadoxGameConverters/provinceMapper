#include "LinkMappingVersion.h"
#include "Provinces/Province.h"
#include <CommonRegexes.h>
#include <Log.h>
#include <ParserHelpers.h>
#include <fstream>
#include <algorithm>
#include <set>
#include <unordered_set>

using Delaunay = tpp::Delaunay;

LinkMappingVersion::LinkMappingVersion(std::istream& theStream,
	 std::string theVersionName,
	 std::shared_ptr<DefinitionsInterface> theSourceDefs,
	 std::shared_ptr<DefinitionsInterface> theTargetDefs,
	 std::string theSourceToken,
	 std::string theTargetToken,
	 int theID):
	 ID(theID),
	 versionName(std::move(theVersionName)), sourceDefs(std::move(theSourceDefs)), targetDefs(std::move(theTargetDefs)), sourceToken(std::move(theSourceToken)),
	 targetToken(std::move(theTargetToken)), triangulationPairs(std::make_shared<std::vector<std::shared_ptr<TriangulationPointPair>>>()),
	 links(std::make_shared<std::vector<std::shared_ptr<LinkMapping>>>()), unmappedSources(std::make_shared<std::vector<std::shared_ptr<Province>>>()),
	 unmappedTargets(std::make_shared<std::vector<std::shared_ptr<Province>>>())
{
	commonItems::parser parser;
	registerKeys(parser);
	parser.parseStream(theStream);
	parser.clearRegisteredKeywords();
	generateUnmapped();
}

LinkMappingVersion::LinkMappingVersion(std::string theVersionName,
	 std::shared_ptr<DefinitionsInterface> theSourceDefs,
	 std::shared_ptr<DefinitionsInterface> theTargetDefs,
	 std::string theSourceToken,
	 std::string theTargetToken,
	 int theID):
	 ID(theID),
	 versionName(std::move(theVersionName)), sourceDefs(std::move(theSourceDefs)), targetDefs(std::move(theTargetDefs)), sourceToken(std::move(theSourceToken)),
	 targetToken(std::move(theTargetToken)), triangulationPairs(std::make_shared<std::vector<std::shared_ptr<TriangulationPointPair>>>()),
	 links(std::make_shared<std::vector<std::shared_ptr<LinkMapping>>>()), unmappedSources(std::make_shared<std::vector<std::shared_ptr<Province>>>()),
	 unmappedTargets(std::make_shared<std::vector<std::shared_ptr<Province>>>())
{
	generateUnmapped();
}

void LinkMappingVersion::registerKeys(commonItems::parser& parser)
{
	parser.registerKeyword("triangulation_pair", [this](std::istream& theStream) {
		++triangulationPairCounter;
		const auto pair = std::make_shared<TriangulationPointPair>(theStream, triangulationPairCounter);
		triangulationPairs->push_back(pair);
	});
	parser.registerKeyword("link", [this](std::istream& theStream) {
		++linkCounter;
		const auto link = std::make_shared<LinkMapping>(theStream, sourceDefs, targetDefs, sourceToken, targetToken, linkCounter);
		links->push_back(link);
		for (const auto& source: link->getSources())
		{
			if (seenSourceIDs.contains(source->internalID))
				Log(LogLevel::Error) << "Source province " << source->gameID << " is double-mapped!";
			else
				seenSourceIDs.emplace(source->internalID);
		}
		for (const auto& target: link->getTargets())
		{
			if (seenTargetIDs.contains(target->internalID))
				Log(LogLevel::Error) << "Target province " << target->gameID << " is double-mapped!";
			else
				seenTargetIDs.emplace(target->internalID);
		}
	});
	parser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::ostream& operator<<(std::ostream& output, const LinkMappingVersion& linkMappingVersion)
{
	output << linkMappingVersion.versionName << " = {\n";
	for (const auto& triangulationPair: *linkMappingVersion.triangulationPairs)
		output << *triangulationPair;
	for (const auto& link: *linkMappingVersion.links)
		output << *link;
	output << "}\n";
	return output;
}

void LinkMappingVersion::deactivateLink()
{
	if (activeLink)
	{
		if (activeLink->getSources().empty() && activeLink->getTargets().empty() && !activeLink->getComment())
			deleteActiveLink();
	}
	activeLink.reset();
}

void LinkMappingVersion::deactivateTriangulationPair()
{
	if (activeTriangulationPair)
	{
		if (activeTriangulationPair->isEmpty())
			deleteActiveTriangulationPair();
	}
	activeTriangulationPair.reset();
}

void LinkMappingVersion::activateLinkByIndex(const int row)
{
	if (row < static_cast<int>(links->size()))
	{
		activeLink = links->at(row);
		lastActiveLinkIndex = row;
	}
}

void LinkMappingVersion::activateTriangulationPairByIndex(const int row)
{
	if (row < static_cast<int>(triangulationPairs->size()))
	{
		activeTriangulationPair = triangulationPairs->at(row);
		lastActiveTriangulationPairIndex = row;
	}
}

void LinkMappingVersion::activateLinkByID(const int theID)
{
	auto counter = 0;
	for (const auto& link: *links)
	{
		if (link->getID() == theID)
		{
			activeLink = link;
			lastActiveLinkIndex = counter;
			break;
		}
		++counter;
	}
}

void LinkMappingVersion::activateTriangulationPairByID(int theID)
{
	auto counter = 0;
	for (const auto& pair: *triangulationPairs)
	{
		if (pair->getID() == theID)
		{
			activeTriangulationPair = pair;
			lastActiveTriangulationPairIndex = counter;
			break;
		}
		++counter;
	}
}

std::optional<int> LinkMappingVersion::toggleProvinceByID(const std::string& provinceID, const bool isSource, const bool userEdit)
{
	if (activeLink)
	{
		if (isSource)
		{
			const auto result = activeLink->toggleSource(provinceID);
			if (result == Mapping::MAPPED)
				removeUnmappedSourceByID(provinceID);
			else if (result == Mapping::UNMAPPED)
				addUnmappedSourceByID(provinceID);
			// A successful user edit turns an autogenerated link into a manual one.
			if (userEdit && result != Mapping::FAIL && activeLink->isAutogenerated())
				activeLink->setAutogenerated(false);
		}
		else
		{
			const auto result = activeLink->toggleTarget(provinceID);
			if (result == Mapping::MAPPED)
				removeUnmappedTargetByID(provinceID);
			else if (result == Mapping::UNMAPPED)
				addUnmappedTargetByID(provinceID);
			// A successful user edit turns an autogenerated link into a manual one.
			if (userEdit && result != Mapping::FAIL && activeLink->isAutogenerated())
				activeLink->setAutogenerated(false);
		}
		return std::nullopt;
	}
	else
	{
		// Create a new link and activate it.
		const auto link = std::make_shared<LinkMapping>(sourceDefs, targetDefs, sourceToken, targetToken, linkCounter);
		if (isSource)
		{
			const auto result = link->toggleSource(provinceID);
			if (result == Mapping::MAPPED)
				removeUnmappedSourceByID(provinceID);
		}
		else
		{
			const auto result = link->toggleTarget(provinceID);
			if (result == Mapping::MAPPED)
				removeUnmappedTargetByID(provinceID);
		}
		++linkCounter;
		// We're positioning the new link above the last clicked one.
		const auto& positionItr = links->begin() + lastActiveLinkIndex;
		links->insert(positionItr, link);
		activeLink = link;
		return link->getID();
	}
}

void LinkMappingVersion::removeUnmappedSourceByID(const std::string& provinceID) const
{
	auto counter = 0;
	for (const auto& province: *unmappedSources)
	{
		if (province->gameID == provinceID)
		{
			(*unmappedSources).erase((*unmappedSources).begin() + counter);
			break;
		}
		++counter;
	}
}

void LinkMappingVersion::removeUnmappedTargetByID(const std::string& provinceID) const
{
	auto counter = 0;
	for (const auto& province: *unmappedTargets)
	{
		if (province->gameID == provinceID)
		{
			(*unmappedTargets).erase((*unmappedTargets).begin() + counter);
			break;
		}
		++counter;
	}
}

void LinkMappingVersion::addUnmappedSourceByID(const std::string& provinceID) const
{
	const auto& province = sourceDefs->getProvinceForID(provinceID);
	unmappedSources->emplace_back(province);
}

void LinkMappingVersion::addUnmappedTargetByID(const std::string& provinceID) const
{
	const auto& province = targetDefs->getProvinceForID(provinceID);
	unmappedTargets->emplace_back(province);
}

int LinkMappingVersion::addCommentByIndex(const std::string& comment, const int index)
{
	// Create a new link with the comment.
	const auto link = std::make_shared<LinkMapping>(sourceDefs, targetDefs, sourceToken, targetToken, linkCounter);
	link->setComment(comment);
	++linkCounter;
	const auto& positionItr = links->begin() + index;
	links->insert(positionItr, link);
	activeLink = link;
	lastActiveLinkIndex = index;
	return link->getID();
}

void LinkMappingVersion::deleteActiveLink()
{
	if (activeLink)
	{
		auto counter = 0;
		for (const auto& link: *links)
		{
			if (*link == *activeLink)
			{
				// Move all mapped provinces to unmapped.
				for (const auto& province: link->getSources())
					unmappedSources->emplace_back(province);
				for (const auto& province: link->getTargets())
					unmappedTargets->emplace_back(province);
				// we're deleting it.
				links->erase((*links).begin() + counter);
				break;
			}
			++counter;
		}
		activeLink.reset();
	}
}

void LinkMappingVersion::deleteActiveTriangulationPair()
{
	if (activeTriangulationPair)
	{
		auto counter = 0;
		for (const auto& pair: *triangulationPairs)
		{
			if (*pair == *activeTriangulationPair)
			{
				// we're deleting it.
				triangulationPairs->erase((*triangulationPairs).begin() + counter);
				break;
			}
			++counter;
		}
		activeTriangulationPair.reset();
	}
}

int LinkMappingVersion::addRawLink(bool autogenerated)
{
	// Create a new link
	const auto link = std::make_shared<LinkMapping>(sourceDefs, targetDefs, sourceToken, targetToken, linkCounter, autogenerated);
	++linkCounter;
	const auto& positionItr = links->begin() + lastActiveLinkIndex;
	links->insert(positionItr, link);
	activeLink = link;
	return link->getID();
}

int LinkMappingVersion::addRawComment()
{
	// Create a new link with the comment.
	const auto link = std::make_shared<LinkMapping>(sourceDefs, targetDefs, sourceToken, targetToken, linkCounter);
	link->setComment("");
	++linkCounter;
	const auto& positionItr = links->begin() + lastActiveLinkIndex;
	links->insert(positionItr, link);
	activeLink = link;
	return link->getID();
}

int LinkMappingVersion::addRawTriangulationPair()
{
	// Create a new pair.
	const auto pair = std::make_shared<TriangulationPointPair>(triangulationPairCounter);
	++triangulationPairCounter;
	const auto& positionItr = triangulationPairs->begin() + lastActiveTriangulationPairIndex;
	triangulationPairs->insert(positionItr, pair);
	activeTriangulationPair = pair;

	// The pair has no points yet, so we don't need to update the triangulation.

	return pair->getID();
}

void LinkMappingVersion::addAutogeneratedLink(const std::string& srcProvinceID, const std::string& tgtProvinceID)
{
	// Try to find an existing link for the source province.
	std::shared_ptr<LinkMapping> link = getLinkForSourceProvince(srcProvinceID);

	// If not found, try to find an existing link for the target province.
	if (!link)
	{
		link = getLinkForTargetProvince(tgtProvinceID);
	}

	// If still not found, create a new link.
	if (!link)
	{
		[[maybe_unused]] const auto linkID = addRawLink(true);
		link = getActiveLink();
	}

	// Add the provinces to the link.
	link->addSource(srcProvinceID);
	link->addTarget(tgtProvinceID);

	removeUnmappedSourceByID(srcProvinceID);
	removeUnmappedTargetByID(tgtProvinceID);
}

void LinkMappingVersion::moveActiveLinkUp() const
{
	if (activeLink)
	{
		size_t counter = 0;
		for (const auto& link: *links)
		{
			if (*link == *activeLink && counter > 0)
			{
				std::swap((*links)[counter], (*links)[counter - 1]);
				break;
			}
			++counter;
		}
	}

	if (activeTriangulationPair)
	{
		size_t counter = 0;
		for (const auto& pair: *triangulationPairs)
		{
			if (*pair == *activeTriangulationPair && counter > 0)
			{
				std::swap((*triangulationPairs)[counter], (*triangulationPairs)[counter - 1]);
				break;
			}
			++counter;
		}
	}
}

void LinkMappingVersion::moveActiveLinkDown() const
{
	if (activeLink)
	{
		size_t counter = 0;
		for (const auto& link: *links)
		{
			if (*link == *activeLink && counter < links->size() - 1)
			{
				std::swap((*links)[counter], (*links)[counter + 1]);
				break;
			}
			++counter;
		}
	}

	if (activeTriangulationPair)
	{
		size_t counter = 0;
		for (const auto& pair: *triangulationPairs)
		{
			if (*pair == *activeTriangulationPair && counter < triangulationPairs->size() - 1)
			{
				std::swap((*triangulationPairs)[counter], (*triangulationPairs)[counter + 1]);
				break;
			}
			++counter;
		}
	}
}

void LinkMappingVersion::deleteLinkByID(const int theID)
{
	activateLinkByID(theID);
	deleteActiveLink();
}

bool LinkMappingVersion::operator==(const LinkMappingVersion& rhs) const
{
	return ID == rhs.ID;
}

void LinkMappingVersion::generateUnmapped() const
{
	std::unordered_set<int> mappedSourceIDs;
	std::unordered_set<int> mappedTargetIDs;
	for (const auto& link: *links)
	{
		if (link->getComment())
			continue;
		for (const auto& source: link->getSources())
			mappedSourceIDs.insert(source->internalID);
		for (const auto& target: link->getTargets())
			mappedTargetIDs.insert(target->internalID);
	}
	for (const auto& [id, province]: sourceDefs->getProvinces())
	{
		if (!mappedSourceIDs.contains(province->internalID))
			unmappedSources->emplace_back(province);
	}
	for (const auto& [id, province]: targetDefs->getProvinces())
	{
		if (!mappedTargetIDs.contains(province->internalID))
			unmappedTargets->emplace_back(province);
	}
	Log(LogLevel::Info) << "Version " << versionName << " has " << unmappedSources->size() << " unmapped source, " << unmappedTargets->size()
							  << " unmapped target provinces.";
}

Mapping LinkMappingVersion::isProvinceMapped(const std::string& provinceID, const bool isSource) const
{
	if (isSource)
	{
		for (const auto& province: *unmappedSources)
			if (province->gameID == provinceID)
				return Mapping::UNMAPPED;
		for (const auto& link: *links)
			for (const auto& province: link->getSources())
				if (province->gameID == provinceID)
					return Mapping::MAPPED;
	}
	else
	{
		for (const auto& province: *unmappedTargets)
			if (province->gameID == provinceID)
				return Mapping::UNMAPPED;
		for (const auto& link: *links)
			for (const auto& province: link->getTargets())
				if (province->gameID == provinceID)
					return Mapping::MAPPED;
	}
	return Mapping::FAIL;
}

const std::shared_ptr<LinkMapping>& LinkMappingVersion::getLinkForSourceProvince(const std::string& sourceProvinceID) const
{
	static const std::shared_ptr<LinkMapping> nullLink = nullptr;

	for (const auto& province: *unmappedSources)
		if (province->gameID == sourceProvinceID)
			return nullLink;

	for (const auto& link: *links)
		for (const auto& province: link->getSources())
			if (province->gameID == sourceProvinceID)
				return link;

	return nullLink;
}

const std::shared_ptr<LinkMapping>& LinkMappingVersion::getLinkForTargetProvince(const std::string& targetProvinceID) const
{
	static const std::shared_ptr<LinkMapping> nullLink = nullptr;

	for (const auto& province: *unmappedTargets)
		if (province->gameID == targetProvinceID)
			return nullLink;

	for (const auto& link: *links)
		for (const auto& province: link->getTargets())
			if (province->gameID == targetProvinceID)
				return link;

	return nullLink;
}
