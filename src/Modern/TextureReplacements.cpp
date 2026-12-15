#include "Modern/TextureReplacements.h"

#ifdef APPLY_FIXES

	#include "Logger.h"
	#include <string.h>

	#define STB_IMAGE_IMPLEMENTATION
	#define STBI_ONLY_PNG
	#define STBI_NO_STDIO_WIDE
	#include "stb_image.h"

namespace TextureReplacements
{
	struct Replacement
	{
		const char* fileName;
		const char* texName;
		int32_t x; // the cell, in the page's pixels from the top left
		int32_t y;
		int32_t width;
		int32_t height;
		uint32_t originalHash; // of the cell's original pixels, so another page of the same name is left alone
	};

	const Replacement g_replacements[] = {
		{ "buzz_visor_face.png", "tex16", 64, 64, 64, 64, 0x94587692 },
	};

	// FNV-1a over the cell's BGR bytes, top row first
	uint32_t HashCell(const uint8_t* bits, int32_t stride, int32_t height, int32_t bottomUp, const Replacement* replacement)
	{
		uint32_t hash = 2166136261u;

		for (int32_t y = replacement->y; y < replacement->y + replacement->height; y++)
		{
			const uint8_t* row = bits + stride * (bottomUp ? height - 1 - y : y) + replacement->x * 3;

			for (int32_t i = 0; i < replacement->width * 3; i++)
				hash = (hash ^ row[i]) * 16777619u;
		}

		return hash;
	}

	void ApplyReplacement(const Replacement* replacement, const DIBSECTION* dib)
	{
		int32_t width = dib->dsBmih.biWidth;
		int32_t height = dib->dsBmih.biHeight < 0 ? -dib->dsBmih.biHeight : dib->dsBmih.biHeight;
		int32_t bottomUp = dib->dsBmih.biHeight > 0;
		int32_t stride = dib->dsBm.bmWidthBytes;
		uint8_t* bits = (uint8_t*)dib->dsBm.bmBits;

		if (dib->dsBm.bmBitsPixel != 24 || ! bits || replacement->x + replacement->width > width || replacement->y + replacement->height > height)
			return;

		if (HashCell(bits, stride, height, bottomUp, replacement) != replacement->originalHash)
			return;

		char path[MAX_PATH];
		DWORD length = GetModuleFileNameA(0, path, sizeof(path));
		char* slash = length ? strrchr(path, '\\') : 0;

		if (! slash || (size_t)(slash + 1 - path) + strlen(replacement->fileName) >= sizeof(path))
			return;

		strcpy(slash + 1, replacement->fileName);

		int32_t imageWidth;
		int32_t imageHeight;
		int32_t channels;
		uint8_t* image = stbi_load(path, &imageWidth, &imageHeight, &channels, 4);

		if (! image)
		{
			if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES)
				Logger::Log("TextureReplacements : %s couldn't be read (%s)\n", replacement->fileName, stbi_failure_reason());

			return;
		}

		if (imageWidth != replacement->width || imageHeight != replacement->height)
		{
			Logger::Log("TextureReplacements : %s is %dx%d, it has to be %dx%d\n", replacement->fileName, imageWidth, imageHeight,
				replacement->width, replacement->height);
			stbi_image_free(image);
			return;
		}

		for (int32_t y = 0; y < replacement->height; y++)
		{
			uint8_t* row = bits + stride * (bottomUp ? height - 1 - (replacement->y + y) : replacement->y + y) + replacement->x * 3;

			for (int32_t x = 0; x < replacement->width; x++)
			{
				const uint8_t* pixel = image + 4 * (y * imageWidth + x);
				uint8_t* out = row + x * 3;

				if (pixel[3] < 128)
				{
					// transparent: the colour key, pure green
					out[0] = 0;
					out[1] = 255;
					out[2] = 0;
				}
				else
				{
					out[0] = pixel[2];
					out[1] = pixel[1];
					out[2] = pixel[0];

					// an opaque pure green would turn transparent
					if (out[0] == 0 && out[1] == 255 && out[2] == 0)
						out[1] = 254;
				}
			}
		}

		stbi_image_free(image);

		Logger::Log("TextureReplacements : %s replaced part of %s\n", replacement->fileName, replacement->texName);
	}

	void Apply(HBITMAP bitmap, const char* texName)
	{
		if (! bitmap || ! texName)
			return;

		for (size_t i = 0; i < sizeof(g_replacements) / sizeof(g_replacements[0]); i++)
		{
			if (_stricmp(texName, g_replacements[i].texName))
				continue;

			DIBSECTION dib;

			if (GetObjectA(bitmap, sizeof(dib), &dib) == sizeof(dib))
				ApplyReplacement(&g_replacements[i], &dib);
		}
	}
}

#endif
