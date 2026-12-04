#pragma once
#include "Definitions/DefinitionsInterface.h"
#include "LinkMapper/Automapper.h"

#include <optional>
#include <vector>

class Triangle;
class StatusBar;
class LinkMappingVersion;
class wxSplitterWindow;
class ImageCanvas;
enum class ImageTabSelector;
class Configuration;
class wxAutoBufferedPaintDC;
enum
{
	ID_TOGGLE_HEIGHTMAP = wxID_HIGHEST + 1
};

class ImageFrame final: public wxFrame
{
  public:
	ImageFrame(wxWindow* parent,
		 const wxPoint& position,
		 const wxSize& size,
		 const std::shared_ptr<LinkMappingVersion>& theActiveVersion,
		 wxImage* sourceImg,
		 wxImage* sourceHeightmapImg,
		 wxImage* targetImg,
		 wxImage* targetHeightmapImg,
		 const std::shared_ptr<DefinitionsInterface>& sourceDefs,
		 const std::shared_ptr<DefinitionsInterface>& targetDefs,
		 std::shared_ptr<Configuration> theConfiguration);

	void activateLinkByIndex(int row);
	void activateTriangulationPairByIndex(int row);
	void activateLinkByID(int ID);
	void deactivateLink();
	void highlightRegionByCommentRow(int commentRow);
	void deactivateTriangulationPair();
	void toggleProvinceByID(const std::string& ID, bool sourceImage);
	void shadeProvinceByID(const std::string& ID, bool sourceImage);
	void centerMapToActiveLink();
	void centerMap(int ID);
	void centerMapToTriangulationPair(int pairID);
	void centerProvince(ImageTabSelector selector, const std::string& ID);
	void deleteActiveLink();
	void deleteActiveTriangulationPair();
	void activateTriangulationPairByID(int ID);
	void setVersion(const std::shared_ptr<LinkMappingVersion>& version);
	void showToolbar() const;
	void clearRegionHighlight();
	void autogenerateMappings();

private:
	void onScrollPaint(wxPaintEvent& event);
	void onToggleOrientation(wxCommandEvent& event);
	void onToggleBlack(wxCommandEvent& event);
	void onToggleTriangulationMesh(wxCommandEvent& event);
	void onToggleHeightmap(wxCommandEvent& event);
	void onClose(const wxCloseEvent& event);
	void onRefresh(const wxCommandEvent& event);
	void onTriangulate(wxCommandEvent& event);
	void triangulateAtPoint(const wxCommandEvent& event);
	void onResize(wxSizeEvent& event);
	void onMove(wxMoveEvent& event);
	void onLock(const wxCommandEvent& event);
	void onScrollReleaseH(const wxCommandEvent& event);
	void onScrollReleaseV(const wxCommandEvent& event);
	void onDelaunayTriangulate(const wxCommandEvent& event);
	void centerMap(const std::optional<wxPoint>& sourceMapPoint, const std::optional<wxPoint>& targetMapPoint);

	void render() const;
	void renderSource() const;
	void renderTarget() const;
	void renderTriangulationMesh(wxAutoBufferedPaintDC& paintDC, bool isSourceMap) const;

	void delaunayTriangulate();
	std::vector<std::shared_ptr<Triangle>> triangles;
	bool showTriangulationMesh = false;

	bool tgtPointToProvinceDictInitialized = false;
	PointToProvinceMap tgtPointToLandProvinceMap;
	PointToProvinceMap tgtPointToWaterProvinceMap;

	void determineTriangulationSanity();
	std::optional<wxPoint> sourcePointer;
	std::optional<wxPoint> targetPointer;
	std::shared_ptr<Triangle> manualTriangulationTriangle;

	ImageCanvas* sourceCanvas = nullptr;
	ImageCanvas* targetCanvas = nullptr;
	wxSplitterWindow* splitter = nullptr;
	StatusBar* statusBar = nullptr;
	wxTaskBarButton* taskBarBtn;

	bool black = false;
	bool triangulationIsSane = false;
	bool lock = false;

	std::shared_ptr<Configuration> configuration;
	wxImage* sourcePrimaryImage = nullptr;
	wxImage* sourceHeightmapImage = nullptr;
	wxImage* targetPrimaryImage = nullptr;
	wxImage* targetHeightmapImage = nullptr;
	bool showingHeightmap = false;

  protected:
	wxEvtHandler* eventHandler;
};
