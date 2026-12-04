#include "PixelReader.h"
#include <Log.h>

void* PixelReader::Entry()
{
	const unsigned char* rgb = image->GetData();
	for (auto y = 0; y < image->GetSize().GetY(); y++)
	{
		for (auto x = 0; x < image->GetSize().GetX(); x++)
		{
			auto border = false;
			const auto offs = coordsToOffset(x, y, image->GetSize().GetX());
			// border or regular pixel?
			if (!isSameColorAtCoords(x, y, x - 1, y))
			{
				border = true;
			}
			if (!isSameColorAtCoords(x, y, x + 1, y))
			{
				border = true;
			}
			if (!isSameColorAtCoords(x, y, x, y - 1))
			{
				border = true;
			}
			if (!isSameColorAtCoords(x, y, x, y + 1))
			{
				border = true;
			}

			if (ditchAdjacencies)
				registerNeighbors(x, y);

			if (border == true)
				definitions->registerBorderPixel(x, y, rgb[offs], rgb[offs + 1], rgb[offs + 2]);
			else
				definitions->registerPixel(x, y, rgb[offs], rgb[offs + 1], rgb[offs + 2]);
		}
	}
	Log(LogLevel::Info) << "Parsed " << image->GetSize().GetX() << "x" << image->GetSize().GetY() << " source pixels.";
	Log(LogLevel::Info) << "Neighbor chroma cache has " << definitions->getNeighborChromas().size() << " entries.";
	return nullptr;
}

bool PixelReader::isSameColorAtCoords(const int ax, const int ay, const int bx, const int by) const
{
	const auto height = image->GetSize().GetY();
	const auto width = image->GetSize().GetX();
	if (ax > width - 1 || ax < 0 || bx > width - 1 || bx < 0)
		return false;
	if (ay > height - 1 || ay < 0 || by > height - 1 || by < 0)
		return false;
	const auto offsetA = coordsToOffset(ax, ay, width);
	const auto offsetB = coordsToOffset(bx, by, width);
	const unsigned char* rgb = image->GetData();

	// Override for river colors which are hardcoded at 200/200/200. They are always true so adjacent pixels are not border pixels.
	if (rgb[offsetA] == 200 && rgb[offsetA + 1] == 200 && rgb[offsetA + 2] == 200)
		return true;
	if (rgb[offsetB] == 200 && rgb[offsetB + 1] == 200 && rgb[offsetB + 2] == 200)
		return true;

	// Otherwise compare them normally.
	if (rgb[offsetA] == rgb[offsetB] && rgb[offsetA + 1] == rgb[offsetB + 1] && rgb[offsetA + 2] == rgb[offsetB + 2])
		return true;
	else
		return false;
}

unsigned int PixelReader::getOriginalChroma(const int offset) const
{
	// Rivers were merged over map pixels. For adjacencies we want what was there originally, or every border along a river is lost.
	if (riverPixels)
		if (const auto& riverItr = riverPixels->find(offset); riverItr != riverPixels->end())
			return riverItr->second;

	const unsigned char* rgb = image->GetData();
	return pixelPack(rgb[offset], rgb[offset + 1], rgb[offset + 2]);
}

void PixelReader::registerNeighbors(const int x, const int y) const
{
	const auto width = image->GetSize().GetX();
	const auto height = image->GetSize().GetY();
	const auto chroma = getOriginalChroma(coordsToOffset(x, y, width));

	// Looking right and down covers every pair once, so register both ways.
	if (x < width - 1)
		if (const auto neighborChroma = getOriginalChroma(coordsToOffset(x + 1, y, width)); neighborChroma != chroma)
		{
			definitions->registerNeighbor(chroma, neighborChroma);
			definitions->registerNeighbor(neighborChroma, chroma);
		}
	if (y < height - 1)
		if (const auto neighborChroma = getOriginalChroma(coordsToOffset(x, y + 1, width)); neighborChroma != chroma)
		{
			definitions->registerNeighbor(chroma, neighborChroma);
			definitions->registerNeighbor(neighborChroma, chroma);
		}
}
