#include "Setup/GameDataCopy.h"

#include <windows.h>

extern "C"
{
#include "lib9660.h"
}

#include <filesystem>
#include <memory>
#include <vector>

namespace GameDataCopy
{
	namespace
	{
		namespace fs = std::filesystem;

		const uint32_t ISO_SECTOR = 2048;
		const uint32_t COPY_CHUNK = 1024 * 1024;

		bool IsDirectory(const std::wstring& path)
		{
			DWORD attributes = GetFileAttributesW(path.c_str());
			return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
		}

		bool IsFile(const std::wstring& path)
		{
			DWORD attributes = GetFileAttributesW(path.c_str());
			return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
		}

		std::wstring Join(const std::wstring& a, const std::wstring& b)
		{
			if (a.empty())
				return b;

			if (a.back() == L'\\' || a.back() == L'/')
				return a + b;

			return a + L"\\" + b;
		}

		bool SameName(const std::wstring& a, const std::wstring& b)
		{
			return CompareStringOrdinal(a.c_str(), (int)a.size(), b.c_str(), (int)b.size(), TRUE) == CSTR_EQUAL;
		}

		std::string LastErrorText()
		{
			DWORD code = GetLastError();
			wchar_t* buffer = 0;

			FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 0, code, 0,
						   (LPWSTR)&buffer, 0, 0);

			std::wstring text = buffer ? buffer : L"";
			LocalFree(buffer);

			while (! text.empty() && (text.back() == L'\n' || text.back() == L'\r' || text.back() == L'.'))
				text.pop_back();

			return ToUtf8(text);
		}

		// -------------------------------------------------------------------------------------------------------------
		// ISO 9660, read with lib9660

		struct IsoEntry
		{
			std::wstring name;
			bool isDirectory = false;
			uint32_t extent = 0; // first sector
			uint32_t size = 0;
		};

		class IsoImage
		{
		public:
			~IsoImage()
			{
				if (m_file != INVALID_HANDLE_VALUE)
					CloseHandle(m_file);
			}

			bool Open(const std::wstring& path, std::string* error)
			{
				m_file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0);

				if (m_file == INVALID_HANDLE_VALUE)
				{
					*error = "Couldn't open the image: " + LastErrorText() + ".";
					return false;
				}

				// Plain ISOs hold 2048 bytes a sector; raw images (.bin style, mode 1 or mode 2 form 1) wrap each in 2352
				const uint32_t layouts[][2] = {{2048, 0}, {2352, 16}, {2352, 24}};
				uint8_t sector[ISO_SECTOR];
				bool found = false;

				for (const auto& layout : layouts)
				{
					m_sectorSize = layout[0];
					m_dataOffset = layout[1];

					if (ReadSector(16, sector) && sector[0] == 1 && memcmp(sector + 1, "CD001", 5) == 0)
					{
						found = true;
						break;
					}
				}

				if (! found)
				{
					*error = "That file isn't a CD image (no ISO 9660 volume found).";
					return false;
				}

				// lib9660 reads the primary volume descriptor, whose names are 8.3 and upper case ("L_01_IN.DLL"). The
				// Joliet one has the real names ("l 01 in.dll") and the same directory records, so it's handed over in
				// the primary's place (see ReadSectorForLib9660) and the UCS-2 names are decoded here.
				for (uint32_t index = 17; index < 64; index++)
				{
					if (! ReadSector(index, sector) || memcmp(sector + 1, "CD001", 5) != 0 || sector[0] == 255)
						break;

					if (sector[0] == 2 && sector[88] == '%' && sector[89] == '/' && (sector[90] == '@' || sector[90] == 'C' || sector[90] == 'E'))
					{
						m_jolietSector = index;
						break;
					}
				}

				m_fs.owner = this;

				l9660_dir root;

				if (l9660_openfs(&m_fs.fs, ReadSectorForLib9660) != L9660_OK || l9660_fs_open_root(&root, &m_fs.fs) != L9660_OK)
				{
					*error = "Couldn't read the image's file system. It may be damaged.";
					return false;
				}

				m_root.isDirectory = true;
				m_root.extent = root.file.first_sector;
				m_root.size = root.file.length;

				return true;
			}

			// Finds a path of names from the root ("Setup", "Toy2", "HD", "data"), ignoring case
			bool Find(const std::vector<std::wstring>& path, IsoEntry* found)
			{
				IsoEntry entry = m_root;

				for (const std::wstring& name : path)
				{
					std::vector<IsoEntry> children;

					if (! entry.isDirectory || ! ReadDirectory(entry, &children))
						return false;

					bool matched = false;

					for (const IsoEntry& child : children)
					{
						if (SameName(child.name, name))
						{
							entry = child;
							matched = true;
							break;
						}
					}

					if (! matched)
						return false;
				}

				*found = entry;
				return true;
			}

			bool ReadDirectory(const IsoEntry& directory, std::vector<IsoEntry>* children)
			{
				l9660_dir dir;
				Open(directory, &dir.file);

				for (;;)
				{
					l9660_dirent* dirent = 0;

					if (l9660_readdir(&dir, &dirent) != L9660_OK)
						return false;

					if (! dirent)
						return true;

					const uint8_t* name = (const uint8_t*)dirent->name;
					uint32_t nameLength = dirent->name_len;

					// "." and ".."
					if (nameLength == 1 && (name[0] == 0 || name[0] == 1))
						continue;

					IsoEntry entry;
					entry.extent = ReadLE32(dirent->sector.le) + dirent->xattr_length;
					entry.size = ReadLE32(dirent->size.le);
					entry.isDirectory = (dirent->flags & 2) != 0;

					if (m_jolietSector)
					{
						for (uint32_t i = 0; i + 1 < nameLength; i += 2)
							entry.name += (wchar_t)((name[i] << 8) | name[i + 1]);
					}
					else
					{
						for (uint32_t i = 0; i < nameLength; i++)
							entry.name += (wchar_t)name[i];
					}

					// "NAME.EXT;1" and the "NAME." of names without an extension
					size_t version = entry.name.find(L';');

					if (version != std::wstring::npos)
						entry.name.resize(version);

					if (! entry.isDirectory && ! entry.name.empty() && entry.name.back() == L'.')
						entry.name.pop_back();

					if (! entry.name.empty())
						children->push_back(entry);
				}
			}

			// A file of the image, ready for l9660_read
			void Open(const IsoEntry& entry, l9660_file* file)
			{
				file->fs = &m_fs.fs;
				file->first_sector = entry.extent;
				file->length = entry.size;
				file->position = 0;
			}

		private:
			struct FileSystem
			{
				l9660_fs fs; // first, so lib9660's pointer to it is one to this
				IsoImage* owner;
			};

			static uint32_t ReadLE32(const uint8_t* bytes) { return bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) | ((uint32_t)bytes[3] << 24); }

			static bool ReadSectorForLib9660(l9660_fs* fs, void* buffer, uint32_t index)
			{
				IsoImage* image = ((FileSystem*)fs)->owner;

				// The Joliet descriptor as the primary one: lib9660 takes the volume at 16 as long as its type is 1
				if (index == 16 && image->m_jolietSector)
				{
					if (! image->ReadSector(image->m_jolietSector, (uint8_t*)buffer))
						return false;

					((uint8_t*)buffer)[0] = 1;
					return true;
				}

				return image->ReadSector(index, (uint8_t*)buffer);
			}

			bool ReadSector(uint32_t index, uint8_t* out)
			{
				LARGE_INTEGER to;
				to.QuadPart = (LONGLONG)index * m_sectorSize + m_dataOffset;

				if (! SetFilePointerEx(m_file, to, 0, FILE_BEGIN))
					return false;

				DWORD read = 0;
				return ReadFile(m_file, out, ISO_SECTOR, &read, 0) && read == ISO_SECTOR;
			}

			HANDLE m_file = INVALID_HANDLE_VALUE;
			uint32_t m_sectorSize = ISO_SECTOR;
			uint32_t m_dataOffset = 0;
			uint32_t m_jolietSector = 0;
			FileSystem m_fs = {};
			IsoEntry m_root;
		};

		// -------------------------------------------------------------------------------------------------------------
		// What to copy

		struct CopyItem
		{
			std::wstring destination;
			uint64_t size = 0;
			std::wstring sourcePath; // from a folder
			IsoEntry isoEntry;		 // from an image
		};

		void ListFolder(const std::wstring& source, const std::wstring& destination, std::vector<CopyItem>* items)
		{
			std::error_code error;

			for (fs::recursive_directory_iterator it(source, error), end; ! error && it != end; it.increment(error))
			{
				if (! it->is_regular_file(error))
					continue;

				CopyItem item;
				item.sourcePath = it->path().wstring();
				item.destination = Join(destination, fs::relative(it->path(), source, error).wstring());
				item.size = it->file_size(error);
				items->push_back(item);
			}
		}

		bool ListIso(IsoImage* image, const IsoEntry& directory, const std::wstring& destination, std::vector<CopyItem>* items, int32_t depth)
		{
			std::vector<IsoEntry> children;

			if (depth > 32 || ! image->ReadDirectory(directory, &children))
				return false;

			for (const IsoEntry& child : children)
			{
				if (child.isDirectory)
				{
					if (! ListIso(image, child, Join(destination, child.name), items, depth + 1))
						return false;
				}
				else
				{
					CopyItem item;
					item.destination = Join(destination, child.name);
					item.size = child.size;
					item.isoEntry = child;
					items->push_back(item);
				}
			}

			return true;
		}

		void SetError(Progress* progress, const std::string& error)
		{
			std::lock_guard<std::mutex> lock(progress->mutex);
			progress->error = error;
		}

		bool CopyOne(const CopyItem& item, IsoImage* image, std::vector<uint8_t>* buffer, const std::wstring& shownName, Progress* progress)
		{
			std::error_code ignored;
			fs::create_directories(fs::path(item.destination).parent_path(), ignored);

			// A copy over an earlier one: anything copied straight off a CD is read only
			SetFileAttributesW(item.destination.c_str(), FILE_ATTRIBUTE_NORMAL);

			HANDLE source = INVALID_HANDLE_VALUE;

			if (! image)
			{
				source = CreateFileW(item.sourcePath.c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0);

				if (source == INVALID_HANDLE_VALUE)
				{
					SetError(progress, "Couldn't read " + ToUtf8(shownName) + ": " + LastErrorText() + ".");
					return false;
				}
			}

			HANDLE destination = CreateFileW(item.destination.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);

			if (destination == INVALID_HANDLE_VALUE)
			{
				SetError(progress, "Couldn't write " + ToUtf8(item.destination) + ": " + LastErrorText() + ".");

				if (source != INVALID_HANDLE_VALUE)
					CloseHandle(source);

				return false;
			}

			bool ok = true;
			uint64_t done = 0;
			l9660_file isoFile;

			if (image)
				image->Open(item.isoEntry, &isoFile);

			while (done < item.size || (! image && ok))
			{
				if (progress->cancel)
				{
					ok = false;
					break;
				}

				uint32_t count = COPY_CHUNK;
				DWORD read = 0;

				if (image)
				{
					if (item.size - done < count)
						count = (uint32_t)(item.size - done);

					// lib9660 reads up to the end of a sector at a time
					while (read < count)
					{
						size_t got = 0;

						if (l9660_read(&isoFile, buffer->data() + read, count - read, &got) != L9660_OK || got == 0)
							break;

						read += (DWORD)got;
					}

					if (read < count)
					{
						SetError(progress, "Couldn't read " + ToUtf8(shownName) + " from the image.");
						ok = false;
						break;
					}
				}
				else
				{
					if (! ReadFile(source, buffer->data(), count, &read, 0))
					{
						SetError(progress, "Couldn't read " + ToUtf8(shownName) + ": " + LastErrorText() + ".");
						ok = false;
						break;
					}

					if (read == 0)
						break;
				}

				DWORD written = 0;

				if (! WriteFile(destination, buffer->data(), read, &written, 0) || written != read)
				{
					SetError(progress, "Couldn't write " + ToUtf8(item.destination) + ": " + LastErrorText() + ".");
					ok = false;
					break;
				}

				done += read;
				progress->bytesDone += read;
			}

			if (source != INVALID_HANDLE_VALUE)
				CloseHandle(source);

			CloseHandle(destination);

			// Don't leave half a file that looks whole
			if (! ok)
				DeleteFileW(item.destination.c_str());

			return ok;
		}
	}

	std::string ToUtf8(const std::wstring& text)
	{
		if (text.empty())
			return std::string();

		int32_t length = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), 0, 0, 0, 0);
		std::string result(length, '\0');
		WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), &result[0], length, 0, 0);

		return result;
	}

	bool HasGameData(const std::wstring& gameDir) { return IsDirectory(Join(gameDir, L"data")) && IsFile(Join(gameDir, L"validate.tta")); }

	bool IsDiscFolder(const std::wstring& root)
	{
		std::wstring game = Join(root, L"Setup\\Toy2");
		return IsDirectory(Join(game, L"HD\\data")) && IsFile(Join(game, L"CD\\validate.tta"));
	}

	void Copy(const std::wstring& source, const std::wstring& gameDir, Progress* progress)
	{
		std::vector<CopyItem> items;
		std::unique_ptr<IsoImage> image;
		std::string error;

		progress->running = 1;

		{
			std::lock_guard<std::mutex> lock(progress->mutex);
			progress->currentFile = "Reading the disc...";
			progress->error.clear();
		}

		std::wstring validateDestination = Join(gameDir, L"validate.tta");
		CopyItem validate;

		if (IsFile(source))
		{
			image.reset(new IsoImage());

			IsoEntry data, audio, rtlibs, validateEntry;

			if (! image->Open(source, &error))
			{
				SetError(progress, error);
			}
			else if (! image->Find({L"Setup", L"Toy2", L"HD", L"data"}, &data) || ! image->Find({L"Setup", L"Toy2", L"CD", L"validate.tta"}, &validateEntry))
			{
				SetError(progress, "That image isn't a Toy Story 2 PC disc: it has no Setup\\Toy2\\HD\\data and Setup\\Toy2\\CD\\validate.tta.");
			}
			else
			{
				bool listed = ListIso(image.get(), data, Join(gameDir, L"data"), &items, 0);

				if (listed && image->Find({L"Setup", L"Toy2", L"CD", L"audio"}, &audio))
					listed = ListIso(image.get(), audio, Join(gameDir, L"audio"), &items, 0);

				if (listed && image->Find({L"Setup", L"Toy2", L"CD", L"rtlibs"}, &rtlibs))
					listed = ListIso(image.get(), rtlibs, Join(gameDir, L"rtlibs"), &items, 0);

				if (! listed)
					SetError(progress, "Couldn't read the image's folders. It may be damaged.");

				validate.destination = validateDestination;
				validate.size = validateEntry.size;
				validate.isoEntry = validateEntry;
			}
		}
		else if (! IsDiscFolder(source))
		{
			SetError(progress, "That isn't a Toy Story 2 PC disc: there's no Setup\\Toy2\\HD\\data and Setup\\Toy2\\CD\\validate.tta next to setup.exe.");
		}
		else
		{
			std::wstring game = Join(source, L"Setup\\Toy2");

			ListFolder(Join(game, L"HD\\data"), Join(gameDir, L"data"), &items);
			ListFolder(Join(game, L"CD\\audio"), Join(gameDir, L"audio"), &items);
			ListFolder(Join(game, L"CD\\rtlibs"), Join(gameDir, L"rtlibs"), &items);

			validate.sourcePath = Join(game, L"CD\\validate.tta");
			validate.destination = validateDestination;
			validate.size = fs::file_size(validate.sourcePath, std::error_code());
		}

		if (progress->GetError().empty())
		{
			// What says the copy is complete goes last; from an earlier copy that stopped part way it's already gone
			DeleteFileW(validateDestination.c_str());
			items.push_back(validate);

			uint64_t total = 0;

			for (const CopyItem& item : items)
				total += item.size;

			progress->bytesTotal = total;
			progress->filesTotal = (int32_t)items.size();

			std::vector<uint8_t> buffer(COPY_CHUNK);

			for (const CopyItem& item : items)
			{
				std::wstring shown = item.destination.substr(gameDir.size() + (gameDir.back() == L'\\' ? 0 : 1));

				{
					std::lock_guard<std::mutex> lock(progress->mutex);
					progress->currentFile = ToUtf8(shown);
				}

				if (! CopyOne(item, image.get(), &buffer, shown, progress))
				{
					if (progress->cancel && progress->GetError().empty())
						SetError(progress, "Cancelled.");

					break;
				}

				progress->filesDone++;
			}
		}

		progress->running = 0;
		progress->finished = 1;
	}
}
