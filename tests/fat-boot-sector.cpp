// g++ -I<dir with fat-body.inc>; the body is extracted from PartitionHandle.cpp
#include <cassert>
#include <cstdio>
#include <cstring>
typedef unsigned char u8; typedef unsigned int u32;
#include "fat-body.inc"
int main(int argc, char **argv)
{
	u8 s[512];
	for (int i = 1; i + 1 < argc; i += 2) // <file> <1 = FAT at sector 0>
	{
		FILE *f = fopen(argv[i], "rb"); assert(f && fread(s, 1, 512, f) == 512); fclose(f);
		bool fat = IsFatBootSector(s);
		printf("%s: %d, %u sectors\n", argv[i], fat, fat ? FatSectorCount(s) : 0);
		assert(fat == (argv[i + 1][0] == '1'));
	}
	memset(s, 0, sizeof(s)); assert(!IsFatBootSector(s));
	return 0;
}
