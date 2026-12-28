#include <malloc.h>
#include <string.h>
#include <sys/stat.h>
#include <new>

#include "CoverCache.hpp"
#include "GUI/gui.h"
#include "ImageOperations/TextureConverter.h"
#include "memory/mem2.h"

//! Enough for about 50 covers
#define MAX_CACHE_SIZE		(8 * 1024 * 1024)
#define MAX_COVER_SIZE		(1024 * 1024)
//! Memory that has to stay available for everything else, e.g. banners
#define MIN_FREE_MEMORY		(16 * 1024 * 1024)

CoverCache::EntryMap CoverCache::entries;
u32 CoverCache::totalSize = 0;
u32 CoverCache::useCount = 0;
mutex_t CoverCache::mutex = LWP_MUTEX_NULL;

void CoverCache::Init()
{
	if (mutex == LWP_MUTEX_NULL)
		LWP_MutexInit(&mutex, false);
}

void CoverCache::Shutdown()
{
	if (mutex == LWP_MUTEX_NULL)
		return;

	LWP_MutexLock(mutex);
	while (!entries.empty())
		Remove(entries.begin());
	mutex_t oldMutex = mutex;
	mutex = LWP_MUTEX_NULL;
	LWP_MutexUnlock(oldMutex);
	LWP_MutexDestroy(oldMutex);
}

GuiImageData *CoverCache::Load(const char *path)
{
	struct stat st;
	if (stat(path, &st) != 0)
		return NULL;

	GuiImageData *image = Find(path, st.st_size, st.st_mtime);
	if (image)
		return image;

	image = new (std::nothrow) GuiImageData(path);
	if (image && !image->GetImage())
	{
		delete image;
		image = NULL;
	}
	if (image)
		Add(path, st.st_size, st.st_mtime, image);

	return image;
}

GuiImageData *CoverCache::Find(const char *path, u32 fileSize, time_t fileTime)
{
	if (mutex == LWP_MUTEX_NULL)
		return NULL;

	GuiImageData *image = NULL;

	LWP_MutexLock(mutex);
	EntryMap::iterator itr = entries.find(path);
	if (itr != entries.end())
	{
		Entry &entry = itr->second;
		if (entry.fileSize == fileSize && entry.fileTime == fileTime)
		{
			entry.lastUsed = ++useCount;
			//! The caller gets its own copy because images can be modified and are deleted at any time
			image = new (std::nothrow) GuiImageData(entry.data, entry.size, entry.width, entry.height, GX_TF_RGBA8);
			if (image && !image->GetImage())
			{
				delete image;
				image = NULL;
			}
		}
		else
			Remove(itr);
	}
	LWP_MutexUnlock(mutex);

	return image;
}

void CoverCache::Add(const char *path, u32 fileSize, time_t fileTime, GuiImageData *image)
{
	if (mutex == LWP_MUTEX_NULL || image->GetTextureFormat() != GX_TF_RGBA8)
		return;

	u32 size = datasizeRGBA8(image->GetWidth(), image->GetHeight());
	if (size > MAX_COVER_SIZE)
		return;

	LWP_MutexLock(mutex);
	EntryMap::iterator itr = entries.find(path);
	if (itr != entries.end())
		Remove(itr);

	while (totalSize + size > MAX_CACHE_SIZE || MEM2_freesize() < MIN_FREE_MEMORY + size)
	{
		if (!RemoveOldest())
			break;
	}

	u8 *data = NULL;
	if (MEM2_freesize() >= MIN_FREE_MEMORY + size)
		data = (u8 *)MEM2_alloc(size);

	if (data)
	{
		memcpy(data, image->GetImage(), size);

		Entry entry;
		entry.data = data;
		entry.size = size;
		entry.width = image->GetWidth();
		entry.height = image->GetHeight();
		entry.fileSize = fileSize;
		entry.fileTime = fileTime;
		entry.lastUsed = ++useCount;
		entries[path] = entry;
		totalSize += size;
	}
	LWP_MutexUnlock(mutex);
}

void CoverCache::Remove(EntryMap::iterator itr)
{
	totalSize -= itr->second.size;
	MEM2_free(itr->second.data);
	entries.erase(itr);
}

bool CoverCache::RemoveOldest()
{
	if (entries.empty())
		return false;

	EntryMap::iterator oldest = entries.begin();
	for (EntryMap::iterator itr = entries.begin(); itr != entries.end(); ++itr)
	{
		if (itr->second.lastUsed < oldest->second.lastUsed)
			oldest = itr;
	}
	Remove(oldest);

	return true;
}
