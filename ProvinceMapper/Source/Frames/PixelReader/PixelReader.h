#pragma once
#include <wx/wxprec.h>
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif
#include "Definitions/DefinitionsInterface.h"
#include "Frames/Images/ImageCanvas.h"
#include <map>
#include <wx/thread.h>

class PixelReader final: public wxThread
{
  public:
	PixelReader(wxEvtHandler* parent): wxThread(wxTHREAD_JOINABLE), eventHandler(parent) {}
	void prepare(wxImage* theImage,
		 const std::shared_ptr<DefinitionsInterface>& theDefinitions,
		 const bool theDitch,
		 const std::map<int, unsigned int>* theRiverPixels)
	{
		image = theImage;
		definitions = theDefinitions;
		ditchAdjacencies = theDitch;
		riverPixels = theRiverPixels;
	}

  private:
	void* Entry() override;
	wxImage* image = nullptr;
	std::shared_ptr<DefinitionsInterface> definitions;
	bool ditchAdjacencies = false;
	const std::map<int, unsigned int>* riverPixels = nullptr;

	[[nodiscard]] bool isSameColorAtCoords(int ax, int ay, int bx, int by) const;
	[[nodiscard]] unsigned int getOriginalChroma(int offset) const;
	void registerNeighbors(int x, int y) const;


  protected:
	wxEvtHandler* eventHandler;
};
