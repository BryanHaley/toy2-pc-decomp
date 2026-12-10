#include "Setup/ImGuiSoftware.h"

#include "imgui.h"

#include <math.h>
#include <string.h>

namespace ImGuiSoftware
{
	namespace
	{
		struct Clip
		{
			int32_t x0;
			int32_t y0;
			int32_t x1; // exclusive
			int32_t y1;
		};

		struct Texture
		{
			const uint8_t* pixels;
			int32_t width;
			int32_t height;
			int32_t bytesPerPixel; // 4: RGBA, 1: alpha
		};

		inline float Min3(float a, float b, float c) { return a < b ? (a < c ? a : c) : (b < c ? b : c); }

		inline float Max3(float a, float b, float c) { return a > b ? (a > c ? a : c) : (b > c ? b : c); }

		// A pixel centre exactly on an edge belongs to only one of the two triangles sharing it: the edge as one of them
		// walks it, not as the other (which walks it the opposite way). Translucent shapes would otherwise draw their
		// shared diagonals twice.
		inline bool OwnsEdge(float dx, float dy) { return dy > 0 || (dy == 0 && dx > 0); }

		inline void Blend(uint32_t* dst, int32_t r, int32_t g, int32_t b, int32_t a)
		{
			if (a <= 0)
				return;

			if (a >= 255)
			{
				*dst = (r << 16) | (g << 8) | b;
				return;
			}

			uint32_t d = *dst;
			int32_t inv = 255 - a;
			int32_t dr = (d >> 16) & 0xFF;
			int32_t dg = (d >> 8) & 0xFF;
			int32_t db = d & 0xFF;

			dr = (r * a + dr * inv + 127) / 255;
			dg = (g * a + dg * inv + 127) / 255;
			db = (b * a + db * inv + 127) / 255;

			*dst = (dr << 16) | (dg << 8) | db;
		}

		void DrawTriangle(const Target& target, const Clip& clip, const Texture* texture, ImVec2 origin, const ImDrawVert* v0,
						  const ImDrawVert* v1, const ImDrawVert* v2)
		{
			float x0 = v0->pos.x - origin.x;
			float y0 = v0->pos.y - origin.y;
			float x1 = v1->pos.x - origin.x;
			float y1 = v1->pos.y - origin.y;
			float x2 = v2->pos.x - origin.x;
			float y2 = v2->pos.y - origin.y;

			float area = (x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0);

			if (fabsf(area) < 1e-6f)
				return;

			// One winding for everything below
			if (area < 0)
			{
				const ImDrawVert* swapVert = v1;
				v1 = v2;
				v2 = swapVert;

				float swap = x1;
				x1 = x2;
				x2 = swap;
				swap = y1;
				y1 = y2;
				y2 = swap;
				area = -area;
			}

			int32_t minX = (int32_t)floorf(Min3(x0, x1, x2));
			int32_t minY = (int32_t)floorf(Min3(y0, y1, y2));
			int32_t maxX = (int32_t)ceilf(Max3(x0, x1, x2));
			int32_t maxY = (int32_t)ceilf(Max3(y0, y1, y2));

			if (minX < clip.x0)
				minX = clip.x0;

			if (minY < clip.y0)
				minY = clip.y0;

			if (maxX > clip.x1)
				maxX = clip.x1;

			if (maxY > clip.y1)
				maxY = clip.y1;

			if (minX >= maxX || minY >= maxY)
				return;

			// Edge functions: w0 is the weight of v0 (the edge v1 -> v2), and so on. Each grows by stepX a pixel right
			// and stepY a row down.
			float e0dx = x2 - x1, e0dy = y2 - y1;
			float e1dx = x0 - x2, e1dy = y0 - y2;
			float e2dx = x1 - x0, e2dy = y1 - y0;

			bool own0 = OwnsEdge(e0dx, e0dy);
			bool own1 = OwnsEdge(e1dx, e1dy);
			bool own2 = OwnsEdge(e2dx, e2dy);

			float px = minX + 0.5f;
			float py = minY + 0.5f;

			float row0 = e0dx * (py - y1) - e0dy * (px - x1);
			float row1 = e1dx * (py - y2) - e1dy * (px - x2);
			float row2 = e2dx * (py - y0) - e2dy * (px - x0);

			float invArea = 1.0f / area;

			ImU32 c0 = v0->col;
			ImU32 c1 = v1->col;
			ImU32 c2 = v2->col;
			bool flatColor = c0 == c1 && c1 == c2;

			float r0 = (float)((c0 >> IM_COL32_R_SHIFT) & 0xFF), g0 = (float)((c0 >> IM_COL32_G_SHIFT) & 0xFF);
			float b0 = (float)((c0 >> IM_COL32_B_SHIFT) & 0xFF), a0 = (float)((c0 >> IM_COL32_A_SHIFT) & 0xFF);
			float r1 = (float)((c1 >> IM_COL32_R_SHIFT) & 0xFF), g1 = (float)((c1 >> IM_COL32_G_SHIFT) & 0xFF);
			float b1 = (float)((c1 >> IM_COL32_B_SHIFT) & 0xFF), a1 = (float)((c1 >> IM_COL32_A_SHIFT) & 0xFF);
			float r2 = (float)((c2 >> IM_COL32_R_SHIFT) & 0xFF), g2 = (float)((c2 >> IM_COL32_G_SHIFT) & 0xFF);
			float b2 = (float)((c2 >> IM_COL32_B_SHIFT) & 0xFF), a2 = (float)((c2 >> IM_COL32_A_SHIFT) & 0xFF);

			// Untextured, or every corner on the same texel (ImGui's solid shapes all use its white pixel)
			bool flatTexel = ! texture || (v0->uv.x == v1->uv.x && v1->uv.x == v2->uv.x && v0->uv.y == v1->uv.y && v1->uv.y == v2->uv.y);
			int32_t flatTr = 255, flatTg = 255, flatTb = 255, flatTa = 255;

			auto sample = [texture](float u, float v, int32_t* r, int32_t* g, int32_t* b, int32_t* a) {
				int32_t tx = (int32_t)(u * texture->width);
				int32_t ty = (int32_t)(v * texture->height);

				if (tx < 0)
					tx = 0;
				else if (tx >= texture->width)
					tx = texture->width - 1;

				if (ty < 0)
					ty = 0;
				else if (ty >= texture->height)
					ty = texture->height - 1;

				const uint8_t* texel = texture->pixels + (ty * texture->width + tx) * texture->bytesPerPixel;

				if (texture->bytesPerPixel == 4)
				{
					*r = texel[0];
					*g = texel[1];
					*b = texel[2];
					*a = texel[3];
				}
				else
				{
					*r = 255;
					*g = 255;
					*b = 255;
					*a = texel[0];
				}
			};

			if (texture && flatTexel)
				sample(v0->uv.x, v0->uv.y, &flatTr, &flatTg, &flatTb, &flatTa);

			for (int32_t y = minY; y < maxY; y++)
			{
				float w0 = row0;
				float w1 = row1;
				float w2 = row2;
				uint32_t* dst = target.pixels + y * target.width + minX;

				for (int32_t x = minX; x < maxX; x++, dst++, w0 -= e0dy, w1 -= e1dy, w2 -= e2dy)
				{
					if (w0 < 0 || w1 < 0 || w2 < 0)
						continue;

					if ((w0 == 0 && ! own0) || (w1 == 0 && ! own1) || (w2 == 0 && ! own2))
						continue;

					float l0 = w0 * invArea;
					float l1 = w1 * invArea;
					float l2 = w2 * invArea;

					int32_t r, g, b, a;

					if (flatColor)
					{
						r = (int32_t)r0;
						g = (int32_t)g0;
						b = (int32_t)b0;
						a = (int32_t)a0;
					}
					else
					{
						r = (int32_t)(l0 * r0 + l1 * r1 + l2 * r2 + 0.5f);
						g = (int32_t)(l0 * g0 + l1 * g1 + l2 * g2 + 0.5f);
						b = (int32_t)(l0 * b0 + l1 * b1 + l2 * b2 + 0.5f);
						a = (int32_t)(l0 * a0 + l1 * a1 + l2 * a2 + 0.5f);
					}

					int32_t tr = flatTr, tg = flatTg, tb = flatTb, ta = flatTa;

					if (! flatTexel)
						sample(l0 * v0->uv.x + l1 * v1->uv.x + l2 * v2->uv.x, l0 * v0->uv.y + l1 * v1->uv.y + l2 * v2->uv.y, &tr, &tg, &tb, &ta);

					Blend(dst, r * tr / 255, g * tg / 255, b * tb / 255, a * ta / 255);
				}

				row0 += e0dx;
				row1 += e1dx;
				row2 += e2dx;
			}
		}

		// The textures are drawn straight from ImGui's pixels, so there's nothing to upload: just acknowledge them
		void UpdateTextures(ImDrawData* drawData)
		{
			if (! drawData->Textures)
				return;

			for (ImTextureData* texture : *drawData->Textures)
			{
				switch (texture->Status)
				{
					case ImTextureStatus_WantCreate:
					case ImTextureStatus_WantUpdates:
						texture->SetTexID((ImTextureID)(intptr_t)texture);
						texture->SetStatus(ImTextureStatus_OK);
						break;

					case ImTextureStatus_WantDestroy:
						texture->SetTexID(ImTextureID_Invalid);
						texture->SetStatus(ImTextureStatus_Destroyed);
						break;

					default:
						break;
				}
			}
		}
	}

	void Init()
	{
		ImGuiIO& io = ImGui::GetIO();

		io.BackendRendererName = "toy2_software";
		io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset | ImGuiBackendFlags_RendererHasTextures;
	}

	void Render(ImDrawData* drawData, const Target& target, const uint32_t* background, uint32_t clearColor)
	{
		if (background)
			memcpy(target.pixels, background, (size_t)target.width * target.height * sizeof(uint32_t));
		else
			for (int32_t i = 0; i < target.width * target.height; i++)
				target.pixels[i] = clearColor;

		if (! drawData)
			return;

		UpdateTextures(drawData);

		ImVec2 origin = drawData->DisplayPos;

		for (const ImDrawList* drawList : drawData->CmdLists)
		{
			const ImDrawVert* vertices = drawList->VtxBuffer.Data;
			const ImDrawIdx* indices = drawList->IdxBuffer.Data;

			for (const ImDrawCmd& cmd : drawList->CmdBuffer)
			{
				if (cmd.UserCallback)
				{
					if (cmd.UserCallback != ImDrawCallback_ResetRenderState)
						cmd.UserCallback(drawList, &cmd);

					continue;
				}

				Clip clip;
				clip.x0 = (int32_t)floorf(cmd.ClipRect.x - origin.x);
				clip.y0 = (int32_t)floorf(cmd.ClipRect.y - origin.y);
				clip.x1 = (int32_t)ceilf(cmd.ClipRect.z - origin.x);
				clip.y1 = (int32_t)ceilf(cmd.ClipRect.w - origin.y);

				if (clip.x0 < 0)
					clip.x0 = 0;

				if (clip.y0 < 0)
					clip.y0 = 0;

				if (clip.x1 > target.width)
					clip.x1 = target.width;

				if (clip.y1 > target.height)
					clip.y1 = target.height;

				if (clip.x0 >= clip.x1 || clip.y0 >= clip.y1)
					continue;

				Texture texture;
				Texture* texturePtr = 0;
				ImTextureData* textureData = (ImTextureData*)(intptr_t)cmd.GetTexID();

				if (textureData && textureData->Pixels)
				{
					texture.pixels = textureData->Pixels;
					texture.width = textureData->Width;
					texture.height = textureData->Height;
					texture.bytesPerPixel = textureData->BytesPerPixel;
					texturePtr = &texture;
				}

				const ImDrawVert* base = vertices + cmd.VtxOffset;

				for (uint32_t index = 0; index + 2 < cmd.ElemCount; index += 3)
				{
					const ImDrawIdx* triangle = indices + cmd.IdxOffset + index;
					DrawTriangle(target, clip, texturePtr, origin, base + triangle[0], base + triangle[1], base + triangle[2]);
				}
			}
		}
	}
}
