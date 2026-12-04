#ifndef DEFINITIONS_INTERFACE_H
#define DEFINITIONS_INTERFACE_H
#include "Localization/LocalizationMapper.h"
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>


class Province;


class DefinitionsInterface
{
  public:
	virtual void registerPixel(int x, int y, unsigned char r, unsigned char g, unsigned char b) = 0;
	virtual void registerBorderPixel(int x, int y, unsigned char r, unsigned char g, unsigned char b) = 0;
	virtual void loadLocalizations(const LocalizationMapper& localizationMapper, LocalizationMapper::LocType locType) = 0;
	virtual void loadVic3Regions(const std::filesystem::path& folderPath) = 0;
	virtual void registerNeighbor(unsigned int provinceChroma, unsigned int neighborChroma) = 0;
	virtual void ditchAdjacencies(const std::filesystem::path& fileName) = 0;

	[[nodiscard]] const auto& getProvinces() const { return provinces; }
	[[nodiscard]] virtual std::map<unsigned int, std::set<unsigned int>> getNeighborChromas() const = 0;
	[[nodiscard]] virtual std::optional<std::string> getNameForChroma(unsigned int chroma) = 0;
	[[nodiscard]] virtual std::optional<std::string> getMiscForChroma(unsigned int chroma) = 0;
	[[nodiscard]] virtual std::optional<std::string> getIDForChroma(unsigned int chroma) = 0;
	[[nodiscard]] virtual std::shared_ptr<Province> getProvinceForChroma(unsigned int chroma) = 0;
	[[nodiscard]] virtual std::shared_ptr<Province> getProvinceForID(const std::string& ID) = 0;
	[[nodiscard]] virtual std::shared_ptr<Province> getProvinceByInternalID(int id) = 0;

  protected:
	// provinces is keyed by gameID string for file I/O lookups.
	std::unordered_map<std::string, std::shared_ptr<Province>> provinces;
	// provincesByInternalID allows fast O(1) lookup by integer internalID.
	std::unordered_map<int, std::shared_ptr<Province>> provincesByInternalID;
	// chromaCache: pixel color (packed RGB) → province, for image loading.
	std::unordered_map<unsigned int, std::shared_ptr<Province>> chromaCache;
};



#endif // DEFINITIONS_INTERFACE_H