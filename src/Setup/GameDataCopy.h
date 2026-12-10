#pragma once

#include <stdint.h>

#include <atomic>
#include <mutex>
#include <string>

// Not in the original game: copies the game data from a Toy Story 2 PC disc into the folder toy2.exe runs from, the
// same files extract_assets.bat copies. The disc can be a drive or folder (the folder setup.exe is in, its root) or an
// ISO image, which is read directly: ISO 9660 with Joliet names (the data has long names with spaces), as 2048 byte
// sectors or raw 2352 byte ones.
//
//   <disc>\Setup\Toy2\HD\data\         > data\
//   <disc>\Setup\Toy2\CD\audio\        > audio\
//   <disc>\Setup\Toy2\CD\rtlibs\       > rtlibs\
//   <disc>\Setup\Toy2\CD\validate.tta  > validate.tta, copied last: having it means the copy finished
namespace GameDataCopy
{
	// Whether the folder has the game data (what FileUtils::ValidateInstall and the build's copy look for)
	bool HasGameData(const std::wstring& gameDir);

	// Whether a folder (a drive root, say) is a Toy Story 2 disc
	bool IsDiscFolder(const std::wstring& root);

	struct Progress
	{
		std::atomic<int32_t> running{0};
		std::atomic<int32_t> finished{0}; // ok or not: see error
		std::atomic<int32_t> cancel{0};
		std::atomic<uint64_t> bytesDone{0};
		std::atomic<uint64_t> bytesTotal{0};
		std::atomic<int32_t> filesDone{0};
		std::atomic<int32_t> filesTotal{0};

		std::mutex mutex;
		std::string currentFile; // UTF-8
		std::string error;		 // UTF-8, empty on success

		std::string GetCurrentFile()
		{
			std::lock_guard<std::mutex> lock(mutex);
			return currentFile;
		}

		std::string GetError()
		{
			std::lock_guard<std::mutex> lock(mutex);
			return error;
		}
	};

	// Copies from source (a disc folder, or an .iso file) into gameDir. Blocking: run it on a thread. progress->error
	// is empty afterwards when it worked.
	void Copy(const std::wstring& source, const std::wstring& gameDir, Progress* progress);

	std::string ToUtf8(const std::wstring& text);
}
