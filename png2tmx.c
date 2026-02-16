// png2tmx v0.1 by Orion_ [2017]
// PNG map of tile to Tiled TMX + PNG Tileset

// https://orionsoft.games/

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "lodepng.h"

void	*GetPNG(char *filename, unsigned char *pal, int *w, int *h)
{
	unsigned char	*buffer;
	unsigned char	*image;
	size_t			buffersize, imagesize;
	LodePNG_Decoder	decoder;

	LodePNG_loadFile(&buffer, &buffersize, filename);
	LodePNG_Decoder_init(&decoder);
	decoder.infoRaw.color.colorType = 3;	// Output Paletted !
	LodePNG_decode(&decoder, &image, &imagesize, buffer, buffersize);
	free(buffer);

	if (decoder.error)
		return (NULL);
	if (decoder.infoPng.color.bitDepth != 8)
		return (NULL);

	memcpy(pal, decoder.infoPng.color.palette, decoder.infoPng.color.palettesize*4);
	if (w)	*w = decoder.infoPng.width;
	if (h)	*h = decoder.infoPng.height;

	LodePNG_Decoder_cleanup(&decoder);

	return (image);
}

void	SavePNG(char *filename, unsigned char *image, unsigned char *pal, int w, int h)
{
	unsigned char	*buffer;
	size_t			buffersize, imagesize;
	LodePNG_Encoder	encoder;

	LodePNG_Encoder_init(&encoder);
	encoder.settings.zlibsettings.windowSize = 2048;
	encoder.infoRaw.color.colorType = 3;	// Output Paletted !
	encoder.infoRaw.color.palette = malloc(256*4);
	encoder.infoRaw.color.palettesize = 256*4;
	memcpy(encoder.infoRaw.color.palette, pal, encoder.infoRaw.color.palettesize);
	LodePNG_encode(&encoder, &buffer, &buffersize, image, w, h);
	LodePNG_saveFile(buffer, buffersize, filename);
	LodePNG_Encoder_cleanup(&encoder);
	free(buffer);
}

void	BlitCopy8(unsigned char *src, unsigned char *dst, int srcx, int srcy, int width, int height, int src_width, int dstx, int dsty, int dst_width)
{
	int	ny;

	src = &src[srcx + (srcy * src_width)];
	dst = &dst[dstx + (dsty * dst_width)];
	for (ny = 0; ny < height; ny++)
	{
		memcpy(dst, src, width);
		src = &src[src_width];
		dst = &dst[dst_width];
	}
}

void	BlitCopy32(unsigned int *src, unsigned int *dst, int srcx, int srcy, int width, int height, int src_width, int dstx, int dsty, int dst_width)
{
	int	ny;

	src = &src[srcx + (srcy * src_width)];
	dst = &dst[dstx + (dsty * dst_width)];
	for (ny = 0; ny < height; ny++)
	{
		memcpy(dst, src, width * sizeof(unsigned int));
		src = &src[src_width];
		dst = &dst[dst_width];
	}
}

void	SystemSaveFile(char *filename, void *buffer, int size)
{
	FILE	*f;

	if (f = fopen(filename, "wb"))
	{
		fwrite(buffer, 1, size, f);
		fclose(f);
	}
	else
		printf("Can't create '%s' !\n", filename);

	return;
}

int	GetHexa(char s)
{
	if ((s >= '0') && (s <= '9'))
		return (s - '0');
	if ((s >= 'a') && (s <= 'f'))
		return ((s - 'a') + 0xa);
	if ((s >= 'A') && (s <= 'F'))
		return ((s - 'A') + 0xA);
	return (0);
}

unsigned int	atohex(char *s)
{
	unsigned int	ret = 0;

	if (s)
	{
		while (*s)
		{
			ret += GetHexa(*s);
			s++;
			if (*s)
				ret <<= 4;
		}
	}

	return (ret);
}

int	main(int argc, char* argv[])
{
	unsigned char	*curtile;
	unsigned char	*tilebuffer, *tilebufferPNG;
	FILE			*mapfile;
	char			*mapname, *tilesetname, *ptr;
	int				xsize, ysize, i, x, y, k, l, tilecnt, tilesize, texsize, NTILEPLINE, transparent;
	unsigned char	*pngimage, pngpal[256*4];

	printf("png2tmx v0.2 by Orion_ [2017/2026] https://orionsoft.games/\n\n"\
		"Convert a PNG map file to a Tiled Map + TileSet\n\n");

	if (argc < 2)
	{
		printf("usage: png2tmx <png_file> [tile size] [texture size] [transparent color]\n\n");
		printf("tile size default is 8\n");
		printf("texture size default is 256\n");
		printf("example: png2tmx bg.png 16 512 FF00FF\n\n");
		printf("If a transparent color is specified, a tile full of this color will be\nconsidered as tile 0 (blank) and will not be incorporated\nin the final tileset\n\n");
		return (1);
	}

	if (argc >= 3)	tilesize = atoi(argv[2]);
	else			tilesize = 8;
	if (argc >= 4)	texsize = atoi(argv[3]);
	else			texsize = 256;
	if (argc >= 5)	transparent = atohex(argv[4]);
	else			transparent = -1;

	NTILEPLINE = texsize / tilesize;
	if ((NTILEPLINE * tilesize) != texsize)
	{
		printf("ERROR: Texture size %d must be multiple of tile size %d.\n", texsize, tilesize);
		return (1);
	}

	mapname = strdup(argv[1]);
	ptr = strstr(mapname, ".png");
	if (ptr)	strcpy(ptr, ".tmx");
	else
	{
		free(mapname);
		printf("ERROR: '%s' must end with .PNG extension.\n", argv[1]);
		return (1);
	}

	tilesetname = malloc(strlen(argv[1]) + strlen("_tileset") + 1);
	strcpy(tilesetname, argv[1]);
	ptr = strstr(tilesetname, ".png");
	strcpy(ptr, "_tileset.png");

	pngimage = GetPNG(argv[1], pngpal, &xsize, &ysize);
	if (!pngimage)
	{
		printf("Error while loading PNG image '%s' (should be 256 colors).\n", argv[1]);
		free(mapname);
		free(tilesetname);
		return (1);
	}

	for (l = 0; l < 256*4; l += 4)
		if (transparent == ((pngpal[l] << 16) | (pngpal[l+1] << 8) | (pngpal[l+2])))
		{
			transparent = l/4;
			break;
		}
	if (l == 256*4)
		transparent = -1;

	printf("Width: %d\nHeight: %d\n\n", xsize, ysize);
	printf("Transparent color index: %d\n\n", transparent);

	if ((xsize % tilesize) || (ysize % tilesize))
	{
		free(pngimage);
		free(mapname);
		free(tilesetname);
		printf("ERROR: PNG width and height must be multiple of TileSize = %d !\n", tilesize);
		return (1);
	}

	mapfile = fopen(mapname, "w");
	if (!mapfile)
	{
		printf("ERROR: Can't create file '%s'.\n", mapname);
		free(pngimage);
		free(mapname);
		free(tilesetname);
		return (1);
	}
	free(mapname);

	curtile = malloc(tilesize*tilesize);
	tilebuffer = malloc(xsize*ysize);
	tilebufferPNG = malloc(xsize*ysize);

	fprintf(mapfile, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
	fprintf(mapfile, "<map version=\"1.0\" orientation=\"orthogonal\" renderorder=\"left-up\" width=\"%d\" height=\"%d\" tilewidth=\"%d\" tileheight=\"%d\" nextobjectid=\"1\">\n", xsize / tilesize, ysize / tilesize, tilesize, tilesize);
	fprintf(mapfile, " <tileset firstgid=\"1\" name=\"tile\" tilewidth=\"%d\" tileheight=\"%d\">\n", tilesize, tilesize);
	fprintf(mapfile, "  <image source=\"%s\"/>\n", tilesetname);
	fprintf(mapfile, " </tileset>\n");
	fprintf(mapfile, " <layer name=\"BG\" width=\"%d\" height=\"%d\">\n", xsize / tilesize, ysize / tilesize);
	fprintf(mapfile, "  <data>\n");

	tilecnt = 0;
	x = y = 0;
	while (42)
	{
		BlitCopy8(pngimage, curtile, x, y, tilesize, tilesize, xsize, 0, 0, tilesize);

		if (transparent >= 0)
		{
			for (l = 0; l < tilesize*tilesize; l++)
				if (curtile[l] != transparent)
					break;
			if (l == tilesize*tilesize)	// This tile is fully empty with given transparent color
			{
				l = -1;
				goto foundit;
			}
		}

		// Compare the current tile with others in buffer to see if duplicated
		for (l = 0; l < tilecnt; l++)
			if (memcmp(&tilebuffer[l * tilesize*tilesize], curtile, tilesize*tilesize) == 0)
				break;

		if ((l != tilecnt) && (tilecnt))	// found one !
		{
foundit:
			fprintf(mapfile, "   <tile gid=\"%d\"/>\n", l + 1);
		}
		else	// didn't find one ! so write it
		{
			fprintf(mapfile, "   <tile gid=\"%d\"/>\n", tilecnt + 1);
			memcpy(&tilebuffer[tilecnt * tilesize*tilesize], curtile, tilesize*tilesize);
			BlitCopy8(pngimage, tilebufferPNG, x, y, tilesize, tilesize, xsize, (tilecnt%NTILEPLINE)*tilesize, (tilecnt/NTILEPLINE)*tilesize, tilesize*NTILEPLINE);
			tilecnt++;
		}

		x += tilesize;
		if (x == xsize)
		{
			x = 0;
			y += tilesize;
			if (y >= ysize)
				break;
		}
	}

	fprintf(mapfile, "  </data>\n");
	fprintf(mapfile, " </layer>\n");
	fprintf(mapfile, "</map>\n");

//	strcpy(strstr(tilesetname, ".png"), ".raw");
	printf("Tileset saved as '%s' Size: %dx%d\n", tilesetname, tilesize * NTILEPLINE, ((tilecnt + NTILEPLINE - 1) / NTILEPLINE) * tilesize);
	//SystemSaveFile(tilesetname, tilebufferPNG, tilesize * NTILEPLINE * ((tilecnt + NTILEPLINE - 1) / NTILEPLINE) * tilesize);
	SavePNG(tilesetname, tilebufferPNG, pngpal, tilesize * NTILEPLINE, ((tilecnt + NTILEPLINE - 1) / NTILEPLINE) * tilesize);

	free(curtile);
	free(tilebuffer);
	free(tilebufferPNG);
	free(pngimage);
	fclose(mapfile);
	free(tilesetname);
	printf("done...\n");
	return (0);
}
