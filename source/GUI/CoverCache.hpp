#ifndef COVERCACHE_HPP_
#define COVERCACHE_HPP_

#include <time.h>
#include <map>
#include <string>
#include <gccore.h>

class GuiImageData;

//! Keeps the most recently used covers in memory as ready to use textures,
//! so that the image files don't have to be read and decoded again.
class CoverCache
{
	public:
		//! Has to be called once before the cache is used, it stays disabled otherwise
		static void Init();
		//! Free all the covers and disable the cache
		static void Shutdown();
		//! Load a cover from memory or from the file if it's new or was changed
		//! Returns NULL if there is no valid image. The caller has to delete the result.
		static GuiImageData *Load(const char *path);
	private:
		struct Entry
		{
			u8 *data;
			u32 size;
			int width;
			int height;
			u32 fileSize;
			time_t fileTime;
			u32 lastUsed;
		};
		typedef std::map<std::string, Entry> EntryMap;

		static GuiImageData *Find(const char *path, u32 fileSize, time_t fileTime);
		static void Add(const char *path, u32 fileSize, time_t fileTime, GuiImageData *image);
		static void Remove(EntryMap::iterator itr);
		static bool RemoveOldest();

		static EntryMap entries;
		static u32 totalSize;
		static u32 useCount;
		static mutex_t mutex;
};

#endif
